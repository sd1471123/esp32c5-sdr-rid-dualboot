/* Non-blocking buzzer on a plain GPIO. Patterns are millisecond on/off pairs;
 * a higher-priority pattern preempts the one currently sounding. */
#include "buzzer.h"
#include "board.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#define BUZZ_MUTE_NVS_NS  "crid"
#define BUZZ_MUTE_NVS_KEY "mute"

static const char *TAG = "buzzer";

typedef struct {
    const uint16_t *pattern; /* 0 terminates */
    uint8_t priority;
} buzz_pattern_t;

static const uint16_t pat_boot[] = {60, 60, 60, 0};
static const uint16_t pat_band[] = {120, 0};
static const uint16_t pat_mode[] = {40, 40, 40, 0};
static const uint16_t pat_channel[] = {20, 0};
static const uint16_t pat_top[] = {30, 0};
static const uint16_t pat_bottom[] = {30, 30, 30, 0};
static const uint16_t pat_countdown[] = {30, 0};
static const uint16_t pat_reset[] = {80, 80, 80, 80, 80, 0};
/* RX 扫描提示：每声 60ms on / 60ms off，连续 N 声后以 0 结束。
 * 用低优先级 0，按键/复位等交互音（>=1）可抢占，不会被提示音拖住。 */
static const uint16_t pat_rx_1[] = {60, 0};
static const uint16_t pat_rx_2[] = {60, 60, 60, 0};
static const uint16_t pat_rx_3[] = {60, 60, 60, 60, 60, 0};

static const buzz_pattern_t patterns[UI_BUZZ_COUNT] = {
    [UI_BUZZ_BOOT] = {pat_boot, 0},
    [UI_BUZZ_BAND] = {pat_band, 1},
    [UI_BUZZ_MODE] = {pat_mode, 1},
    [UI_BUZZ_CHANNEL] = {pat_channel, 0},
    [UI_BUZZ_TOP] = {pat_top, 0},
    [UI_BUZZ_BOTTOM] = {pat_bottom, 0},
    [UI_BUZZ_COUNTDOWN] = {pat_countdown, 0},
    [UI_BUZZ_RESET] = {pat_reset, 2},
    [UI_BUZZ_RX_1] = {pat_rx_1, 0},
    [UI_BUZZ_RX_2] = {pat_rx_2, 0},
    [UI_BUZZ_RX_3] = {pat_rx_3, 0},
};

static QueueHandle_t buzz_queue;

/* ---- 全局静音：唯一状态存 NVS，三套固件共用 ---- */
static volatile bool buzz_enabled = true;
static bool buzz_inited;
static bool s_muted;

/* ---- 蜂鸣器引脚：默认取板级 BUZZER_PIN，C-RID 网页保存新针脚后运行时可改 ---- */
static SemaphoreHandle_t s_pin_lock;
static int s_pin = BUZZER_PIN;

bool buzzer_mute_init(bool *had_key) {
    bool muted = false, had = false;
    nvs_handle_t h;
    if (nvs_open(BUZZ_MUTE_NVS_NS, NVS_READONLY, &h) == ESP_OK) {
        uint8_t v = 0;
        if (nvs_get_u8(h, BUZZ_MUTE_NVS_KEY, &v) == ESP_OK) {
            muted = (v != 0);
            had = true;
        }
        nvs_close(h);
    }
    s_muted = muted;
    buzz_enabled = !muted;
    if (had_key) *had_key = had;
    return muted;
}

bool buzzer_muted(void) { return s_muted; }

/* 串行化任务打拍与运行时改脚，避免旧脚在切换瞬间被重新拉高。 */
static void bz_pin_write(int level) {
    if (s_pin_lock == NULL) return;
    xSemaphoreTake(s_pin_lock, portMAX_DELAY);
    if (s_pin >= 0) gpio_set_level((gpio_num_t)s_pin, level);
    xSemaphoreGive(s_pin_lock);
}

void buzzer_mute_set(bool muted) {
    s_muted = muted;
    buzz_enabled = !muted;
    if (muted) {
        /* 立刻静音：丢弃排队中的提示音并把引脚拉低，打断正在响的那一声。 */
        if (buzz_queue) {
            uint8_t drop;
            while (xQueueReceive(buzz_queue, &drop, 0) == pdTRUE) {}
        }
        if (buzz_inited) bz_pin_write(0);
    }
    nvs_handle_t h;
    if (nvs_open(BUZZ_MUTE_NVS_NS, NVS_READWRITE, &h) == ESP_OK) {
        if (nvs_set_u8(h, BUZZ_MUTE_NVS_KEY, muted ? 1 : 0) == ESP_OK) nvs_commit(h);
        nvs_close(h);
    }
}

bool buzzer_mute_toggle(void) {
    buzzer_mute_set(!s_muted);
    return s_muted;
}

/* 兼容旧接口：全局静音开启时任何调用方都无法绕过它重新打开蜂鸣器。 */
void buzzer_enable(bool enabled) { buzz_enabled = enabled && !s_muted; }

void buzzer_set_pin(int pin) {
    if (!buzz_inited || s_pin_lock == NULL) return;
    xSemaphoreTake(s_pin_lock, portMAX_DELAY);
    int old = s_pin;
    if (old >= 0 && old != pin) {
        gpio_set_level((gpio_num_t)old, 0);
        gpio_reset_pin((gpio_num_t)old);
    }
    s_pin = -1;
    if (pin >= 0 && pin <= 48) {
        const gpio_config_t config = {
            .pin_bit_mask = 1ULL << pin,
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        if (gpio_config(&config) == ESP_OK) {
            gpio_set_level((gpio_num_t)pin, 0);
            s_pin = pin;
        } else {
            ESP_LOGW(TAG, "buzzer GPIO%d config failed", pin);
        }
    }
    xSemaphoreGive(s_pin_lock);
}

static void buzzer_task(void *arg) {
    (void)arg;
    uint8_t sound;
    for (;;) {
        if (xQueueReceive(buzz_queue, &sound, portMAX_DELAY) != pdTRUE) continue;
        if (!buzz_enabled || sound >= UI_BUZZ_COUNT) continue;
        uint8_t priority = patterns[sound].priority;
        const uint16_t *step = patterns[sound].pattern;
        bz_pin_write(1);
        while (*step && buzz_enabled) {
            vTaskDelay(pdMS_TO_TICKS(*step));
            bz_pin_write(0);
            step++;
            if (!*step) break;
            vTaskDelay(pdMS_TO_TICKS(*step));
            step++;
            if (!buzz_enabled) break;
            bz_pin_write(1);
            uint8_t next;
            if (xQueuePeek(buzz_queue, &next, 0) == pdTRUE && patterns[next].priority >= priority) break;
        }
        bz_pin_write(0);
    }
}

void buzzer_init(void) {
    const gpio_config_t config = {
        .pin_bit_mask = UI_PIN_MASK(BUZZER_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&config);
    gpio_set_level(BUZZER_PIN, 0);
    s_pin = BUZZER_PIN;
    s_pin_lock = xSemaphoreCreateMutex();
    buzz_inited = true;
    buzz_queue = xQueueCreate(8, sizeof(uint8_t));
    if (!buzz_queue) return;
    xTaskCreate(buzzer_task, "ui_buzz", 2048, NULL, 4, NULL);
}

void buzzer_play(ui_buzz_t sound) {
    if (!buzz_enabled || !buzz_queue || sound >= UI_BUZZ_COUNT) return;
    uint8_t v = (uint8_t)sound;
    xQueueSend(buzz_queue, &v, 0);
}
