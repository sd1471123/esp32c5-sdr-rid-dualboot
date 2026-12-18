/**
 * @file crid_alert.c
 * @brief 双模 C-RID 接收提示：板载 WS2812 闪灯（RMT）+ 蜂鸣器（common/panel/buzzer）
 *
 * LED 驱动与独立 repo-rid 的 crid_alert.c 同源（WS2812 类，RMT 20 MHz 单总线，
 * GRB 顺序，绿色提示）；蜂鸣器沿用 panel 驱动以保持开机音、按键音、全局静音
 * （NVS "crid"/"mute"）在 launcher / SDR / C-RID 三套固件间一致。
 */
#include "crid_alert.h"
#include "board.h"
#include "buzzer.h"

#include "driver/gpio.h"
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "CN_C-RID_ALERT";

#define ALERT_STEP_MS 60u          /* 每下亮灭时长，与 RX 提示音 60ms 对齐 */
#define ALERT_LED_R   0
#define ALERT_LED_G   96           /* 绿色提示，亮度适中不刺眼 */
#define ALERT_LED_B   0

/* WS2812B 时序（20 MHz RMT，50 ns/tick，位周期 25 tick = 1.25 us） */
#define LED_RESOLUTION_HZ 20000000u
#define LED_T0H 8
#define LED_T0L 17
#define LED_T1H 16
#define LED_T1L 9

static SemaphoreHandle_t s_lock;     /* 保护 LED 状态与 RMT 通道生命周期 */
static QueueHandle_t     s_queue;    /* 待闪烁下数（1~3） */
static bool              s_inited;

static rmt_channel_handle_t s_led_ch;
static rmt_encoder_handle_t s_led_enc;
static int s_led_pin = -1;           /* -1 = 未驱动 LED */

int crid_alert_default_buzzer_pin(void) { return CRID_ALERT_DEFAULT_BUZZER_PIN; }
int crid_alert_default_led_pin(void) { return CRID_ALERT_DEFAULT_LED_PIN; }
int crid_alert_max_gpio(void) { return CRID_ALERT_MAX_GPIO; }

bool crid_alert_pin_usable(int gpio) {
    if (gpio < 0) return false;
#if defined(CONFIG_IDF_TARGET_ESP32C5)
    if (gpio > 28) return false;
    if (gpio == 2 || gpio == 15) return false;      // strapping / 排针未引出
    if (gpio == 11 || gpio == 12) return false;     // UART0（板载 USB-UART 桥）
    if (gpio == 13 || gpio == 14) return false;     // 原生 USB
    if (gpio >= 16 && gpio <= 22) return false;     // SPI Flash / PSRAM
    return true;
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
    if (gpio > 48) return false;
    if (gpio == 19 || gpio == 20) return false;     // 原生 USB
    if (gpio >= 26 && gpio <= 37) return false;     // SPI Flash / PSRAM（含八线 PSRAM）
    if (gpio == 45 || gpio == 46) return false;     // strapping
    return true;
#else
    return gpio <= CRID_ALERT_MAX_GPIO;
#endif
}

const char *crid_alert_pin_note(int role, int gpio) {
    const int def_buz = CRID_ALERT_DEFAULT_BUZZER_PIN;
    const int def_led = CRID_ALERT_DEFAULT_LED_PIN;
    if (gpio == (role ? def_led : def_buz)) return "板载默认";
    if (role == 0 && gpio == def_led) return "板载 WS2812";
    if (role == 1 && gpio == def_buz) return "板载蜂鸣器";
    if (gpio == LCD_PIN_SCK || gpio == LCD_PIN_MOSI || gpio == LCD_PIN_CS ||
        gpio == LCD_PIN_DC || gpio == LCD_PIN_RST || gpio == LCD_PIN_BL) return "屏幕占用";
    if (gpio == BTN_PIN_LEFT || gpio == BTN_PIN_RIGHT || gpio == BTN_PIN_BAND ||
        gpio == BTN_PIN_MODE || gpio == BTN_PIN_ROT) return "按键占用";
    if (gpio == RTC_I2C_SDA_PIN || gpio == RTC_I2C_SCL_PIN) return "RTC I2C 占用";
    if (gpio == BOARD_BOOT_BTN_GPIO) return "BOOT 键";
    return "";
}

/* ---- LED 底层（调用方必须持有 s_lock） ---- */

static bool led_hw_set(uint8_t r, uint8_t g, uint8_t b) {
    if (s_led_ch == NULL || s_led_enc == NULL) return false;
    /* WS2812 先绿后红再蓝，每字节 MSB 在前 */
    const uint8_t bytes[3] = {g, r, b};
    rmt_symbol_word_t symbols[24];
    unsigned n = 0;
    for (unsigned i = 0; i < 3; ++i) {
        for (int bit = 7; bit >= 0; --bit) {
            const bool one = (bytes[i] >> bit) & 1;
            symbols[n].level0 = 1;
            symbols[n].duration0 = one ? LED_T1H : LED_T0H;
            symbols[n].level1 = 0;
            symbols[n].duration1 = one ? LED_T1L : LED_T0L;
            ++n;
        }
    }
    const rmt_transmit_config_t transmit_config = {.loop_count = 0};
    if (rmt_transmit(s_led_ch, s_led_enc, symbols, sizeof(symbols), &transmit_config) != ESP_OK)
        return false;
    if (rmt_tx_wait_all_done(s_led_ch, 100) != ESP_OK) return false;
    /* 线保持低电平 >50 us 后 WS2812 才锁存，一个 tick 足够 */
    vTaskDelay(1);
    return true;
}

static void led_release_locked(void) {
    if (s_led_ch != NULL) {
        led_hw_set(0, 0, 0);
        rmt_tx_wait_all_done(s_led_ch, 100);
        rmt_disable(s_led_ch);
        rmt_del_channel(s_led_ch);
        s_led_ch = NULL;
    }
    if (s_led_enc != NULL) {
        rmt_del_encoder(s_led_enc);
        s_led_enc = NULL;
    }
    if (s_led_pin >= 0) {
        gpio_reset_pin((gpio_num_t)s_led_pin);
        s_led_pin = -1;
    }
}

static bool led_acquire_locked(int pin) {
    const rmt_tx_channel_config_t channel_config = {
        .gpio_num = pin,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = LED_RESOLUTION_HZ,
        .mem_block_symbols = 48,
        .trans_queue_depth = 2,
        .flags.invert_out = false,
        .flags.with_dma = false,
    };
    if (rmt_new_tx_channel(&channel_config, &s_led_ch) != ESP_OK) {
        ESP_LOGW(TAG, "LED GPIO%d: 没有可用的 RMT 通道", pin);
        s_led_ch = NULL;
        return false;
    }
    const rmt_copy_encoder_config_t encoder_config; /* 结构体本身为空 */
    if (rmt_new_copy_encoder(&encoder_config, &s_led_enc) != ESP_OK ||
        rmt_enable(s_led_ch) != ESP_OK) {
        ESP_LOGW(TAG, "LED GPIO%d: RMT 编码器初始化失败", pin);
        if (s_led_ch != NULL) {
            rmt_del_channel(s_led_ch);
            s_led_ch = NULL;
        }
        s_led_enc = NULL;
        return false;
    }
    s_led_pin = pin;
    led_hw_set(0, 0, 0);
    return true;
}

static void led_set(bool on) {
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (s_led_ch != NULL) {
        led_hw_set(on ? ALERT_LED_R : 0, on ? ALERT_LED_G : 0, on ? ALERT_LED_B : 0);
    }
    xSemaphoreGive(s_lock);
}

static void led_task(void *arg) {
    (void)arg;
    uint8_t n;
    for (;;) {
        if (xQueueReceive(s_queue, &n, portMAX_DELAY) != pdTRUE) continue;
        if (n < 1) n = 1;
        if (n > 3) n = 3;
        for (uint8_t i = 0; i < n; i++) {
            led_set(true);
            vTaskDelay(pdMS_TO_TICKS(ALERT_STEP_MS));
            led_set(false);
            vTaskDelay(pdMS_TO_TICKS(ALERT_STEP_MS));
        }
    }
}

void crid_alert_init(void) {
    if (s_inited) return;
    s_lock = xSemaphoreCreateMutex();
    s_queue = xQueueCreate(4, sizeof(uint8_t));
    if (s_lock == NULL || s_queue == NULL) {
        ESP_LOGW(TAG, "LED 提示初始化失败（内存不足）");
        if (s_lock) { vSemaphoreDelete(s_lock); s_lock = NULL; }
        if (s_queue) { vQueueDelete(s_queue); s_queue = NULL; }
        return;
    }
    if (xTaskCreate(led_task, "crid_alert", 2048, NULL, 4, NULL) != pdPASS) {
        ESP_LOGW(TAG, "创建 LED 提示任务失败");
        vSemaphoreDelete(s_lock);
        s_lock = NULL;
        vQueueDelete(s_queue);
        s_queue = NULL;
        return;
    }
    s_inited = true;
}

void crid_alert_apply(const cn_crid_config_t *cfg) {
    if (cfg == NULL) return;

    /* 蜂鸣器针脚：buzzer_init() 已在 panel_init() 里按板级 BUZZER_PIN 建好，
     * 这里按配置热切换；buzzer_en（开关）对应全局静音，由网页保存时同步。 */
    const int max_gpio = crid_alert_max_gpio();
    int buz_pin = cfg->buzzer_pin;
    if (buz_pin < -1 || buz_pin > max_gpio) buz_pin = crid_alert_default_buzzer_pin();
    buzzer_set_pin(buz_pin >= 0 ? buz_pin : -1);

    if (!s_inited) return;

    int  led_pin = cfg->led_pin;
    bool led_en  = cfg->led_en != 0;
    if (led_pin < 0 || led_pin > max_gpio) led_en = false;

    xSemaphoreTake(s_lock, portMAX_DELAY);
    led_release_locked();
    if (led_en) {
        if (!led_acquire_locked(led_pin)) {
            ESP_LOGW(TAG, "LED GPIO%d 初始化失败", led_pin);
        }
    }
    const bool led_ok = (s_led_ch != NULL);
    const int led_now = s_led_pin;
    xSemaphoreGive(s_lock);

    ESP_LOGI(TAG, "蜂鸣器提示: GPIO%d (%s)  LED 提示: %s GPIO%d",
             buz_pin, buzzer_muted() ? "全局静音" : "开",
             led_ok ? "开" : "关", led_ok ? led_now : -1);
}

void crid_alert_rx(int online) {
    if (online <= 0) return;
    uint8_t n = (online >= 3) ? 3 : (uint8_t)online;
    /* 蜂鸣器：与双模原有 RX 提示音一致，受全局静音 buzz_enabled 统一拦截 */
    buzzer_play(n >= 3 ? UI_BUZZ_RX_3 : (n == 2 ? UI_BUZZ_RX_2 : UI_BUZZ_RX_1));
    /* LED：与蜂鸣器同一节奏闪 1/2/3 下；队列满则丢弃本轮，不积压过期提示 */
    if (s_inited) (void)xQueueSend(s_queue, &n, 0);
}

void crid_alert_all_off(void) {
    if (!s_inited) return;
    uint8_t drop;
    while (xQueueReceive(s_queue, &drop, 0) == pdTRUE) {}
    led_set(false);
}
