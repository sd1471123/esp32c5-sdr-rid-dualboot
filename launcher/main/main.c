/* ESP32-C5 双固件开机选择菜单
 *
 * 接线 / 5 个按键 / ST7789 屏完全沿用 esp-sdr tft 分支：
 *   SCK=6 MOSI=7 CS=10 DC=4 RST=5 BL=23
 *   LEFT=0 RIGHT=1 B=8 M=9 ROT=24 BEEP=25
 *
 * 按 ← 进入 SDR 频谱仪，按 → 进入 C-RID。B / M 也可作为快捷键。
 * 进入的固件会在启动时把 otadata 清回 factory，所以下次开机又回到这里。
 *
 * 没有屏幕的核心板：开机 5 秒内按板载 BOOT（GPIO28）进入无屏选择，
 * 每次按键在两个固件之间切换，板载 RGB 灯（GPIO27）闪两下，
 * 红色 = SDR 频谱，蓝色 = C-RID；最后一次按键 5 秒后启动。
 * S3 的 BOOT=GPIO0 与面板 LEFT 同脚，所以任意时刻按 BOOT 都进入无屏选择。
 * 有屏幕的设备不按 BOOT 就一直停在菜单。 */
#include "dual_boot.h"
#include "panel_draw.h"
#include "font5x7.h"
#include "buttons.h"
#include "buzzer.h"
#include "status_led.h"
#include "board.h"
#include "crid_rtc.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include <stdio.h>
#include <string.h>

static const char *TAG = "launcher";

/* 板载按键与状态灯由板级头文件提供（C5: BOOT=28 / RGB=27，S3: BOOT=0 / RGB=48）。 */
#define BOOT_BTN_GPIO BOARD_BOOT_BTN_GPIO
#define BOOT_DEBOUNCE_US 30000
#define HEADLESS_WINDOW_US (5LL * 1000 * 1000)
/* S3 的板载 BOOT 就是面板 LEFT（GPIO0），而 panel_init() 在没接屏时也会成功，
 * 于是按 BOOT 会先被菜单当成“选 SDR”直接启动，红蓝闪灯的无屏选择永远走不到。
 * 这种板子上把 BOOT 完全留给无屏选择：菜单忽略 LEFT，也不限制在开机 5 秒内。 */
#define BOOT_IS_PANEL_LEFT (BOARD_BOOT_BTN_GPIO == BTN_PIN_LEFT)
#define MODE_RED_R 200
#define MODE_BLUE_B 200

static bool s_panel_ok;

/* 菜单右上角常驻本地时间，位置/字号与 C-RID 标题栏右上角的时钟一致：
 * 经典 5x7 放大 2 倍（5 字符宽 58px）、距右边 8 px、在标题栏内垂直居中。
 * 时间源是开机时从 PCF8563 读到的 UTC 毫秒，之后用 esp_timer 单调时钟推进；
 * 没接 RTC 或 VL 置位时显示 --:--。 */
#define MENU_HDR_H 34
#define CLOCK_W (5 * ((FONT5X7_W + 1) * 2) - 2)
#define CLOCK_X (PANEL_W - 8 - CLOCK_W)
static bool s_rtc_ok;
static int64_t s_rtc_epoch_ms;
static int64_t s_rtc_boot_us;
static char s_clock_last[8];
static bool s_muted;

static void draw_clock(bool force) {
    if (!s_panel_ok) return;
    char buf[8];
    if (s_rtc_ok) {
        int64_t now_ms = s_rtc_epoch_ms + (esp_timer_get_time() - s_rtc_boot_us) / 1000;
        crid_rtc_fmt_hhmm((uint64_t)now_ms, crid_rtc_tz_offset_min(), buf, sizeof(buf));
    } else {
        snprintf(buf, sizeof(buf), "--:--");
    }
    if (!force && strcmp(buf, s_clock_last) == 0) return;
    snprintf(s_clock_last, sizeof(s_clock_last), "%s", buf);
    /* 只清时钟所在的一小块标题栏（不含最下面的分隔线），这样每分钟局部重画时
     * 不会把标题和分隔线擦掉。 */
    panel_rect(CLOCK_X, 0, PANEL_W - CLOCK_X, MENU_HDR_H - 1, COL_PANEL);
    panel_text(CLOCK_X, (MENU_HDR_H - FONT5X7_H * 2) / 2, buf,
               s_rtc_ok ? COL_TEXT : COL_DIM, COL_PANEL, false, 2);
}

/* 全局静音图标：与 C-RID 标题栏同款「喇叭 + 叉号」，放在标题与时钟之间
 * （x=240，宽 10px，两侧各留 4px）。静音状态由 buzzer 驱动统一存 NVS，
 * launcher / SDR / C-RID 共用同一键；静音时本页所有蜂鸣（选固件、调背光、
 * 失败提示、开机音）也全部无声。 */
#define MUTE_ICON_W 10
#define MUTE_ICON_X (CLOCK_X - 14)

static void mute_icon_paint(void) {
    panel_rect(MUTE_ICON_X - 2, 0, MUTE_ICON_W + 4, MENU_HDR_H - 1, COL_PANEL);
    if (!s_muted) return;
    const unsigned x = MUTE_ICON_X;
    const unsigned cy = MENU_HDR_H / 2;
    panel_rect(x, cy - 1, 3, 3, COL_AMBER);
    panel_rect(x + 2, cy - 3, 2, 7, COL_AMBER);
    for (unsigned i = 0; i < 4; i++) {
        panel_rect(x + 6 + i, cy - 2 + i, 1, 1, COL_AMBER);
        panel_rect(x + 9 - i, cy - 2 + i, 1, 1, COL_AMBER);
    }
}

static void draw_menu(void) {
    panel_fill(COL_BG);

    /* 标题条：右上角留给时钟（与 C-RID 一致），16MB 挪到右下角 */
    panel_rect(0, 0, PANEL_W, MENU_HDR_H, COL_PANEL);
    panel_hline(0, MENU_HDR_H - 1, PANEL_W, COL_ACCENT);
    panel_text(10, 8, "ESP32-C5  DUAL BOOT", COL_TEXT, COL_PANEL, false, 2);
    draw_clock(true);
    mute_icon_paint();

    /* 选项卡片：大标题只放短名（经典 5x7 放大 3 倍，18px/字符、21px 高），
     * 说明放到下一行小字，这样 320 宽的屏不会被长标题截断。 */
    panel_rect(10, 42, 300, 78, COL_PANEL);
    panel_rect(10, 42, 4, 78, COL_ACCENT);
    panel_text(24, 52, "< SDR", COL_ACCENT, COL_PANEL, false, 3);
    panel_text(24, 80, "SPECTRUM ANALYZER", COL_DIM, COL_PANEL, false, 2);
    panel_text(24, 100, "2.4G / 5.8G   5 keys + ST7789", COL_DIM, COL_PANEL, false, 1);

    panel_rect(10, 126, 300, 78, COL_PANEL);
    panel_rect(10, 126, 4, 78, COL_AMBER);
    panel_text(24, 136, "> C-RID", COL_AMBER, COL_PANEL, false, 3);
    panel_text(24, 164, "REMOTE ID  TX/RX", COL_DIM, COL_PANEL, false, 2);
    panel_text(24, 184, "GB42590 / GB46750", COL_DIM, COL_PANEL, false, 1);

    panel_hline(0, 210, PANEL_W, COL_GRID);
    panel_text(10, 216, "LEFT/B: SDR   RIGHT/M: RID   ROT: light", COL_DIM, COL_BG, false, 1);
    /* 容量信息放右下角（经典 5x7 放大 2 倍，距右边 10px）；提示行到 x≈255，不重叠 */
    const unsigned info_w = 4 * ((FONT5X7_W + 1) * 2) - 2;
    panel_text(PANEL_W - 10 - info_w, 214, "16MB", COL_ACCENT, COL_BG, false, 2);
}

static void show_booting(const char *label, const char *name) {
    panel_fill(COL_BG);
    /* 整页统一用 5x7 字库（big=false）：大字靠整数倍放大，保持与菜单/正文同一套
     * 经典字形；之前这里的前两行用 7x12，切换模式时看起来像没换字体。 */
    panel_text(20, 56, "BOOTING", COL_TEXT, COL_BG, false, 4);
    panel_text(20, 102, name, COL_ACCENT, COL_BG, false, 3);
    panel_printf(20, 150, COL_DIM, COL_BG, false, 2, "partition: %s", label);
    panel_text(20, 200, "Return to this menu: B + M hold 1.5s", COL_AMBER, COL_BG, false, 1);
}

/* 选中固件后统一走这里：上屏提示、切分区、重启；失败就留在菜单。
 * screen_menu = true：从屏幕菜单按面板键选的（LEFT/BAND/RIGHT/MODE），说明带屏；
 * false：开机 5 秒内按 BOOT 键的无屏选择流程。标记写入共享 NVS 供 C-RID 读取。 */
static void boot_selected(const char *label, const char *name, bool screen_menu) {
    if (s_panel_ok) show_booting(label, name);
    buzzer_play(UI_BUZZ_BOOT);
    dualboot_set_panel_used(screen_menu);
    vTaskDelay(pdMS_TO_TICKS(350));
    esp_err_t e = dualboot_boot_label(label);
    /* RID 有两个槽：A 槽镜像坏了就退到 B 槽。 */
    if (e != ESP_OK && strcmp(label, DUALBOOT_LABEL_RID_A) == 0) {
        e = dualboot_boot_label(DUALBOOT_LABEL_RID_B);
    }
    if (e != ESP_OK) {
        ESP_LOGE(TAG, "boot %s failed: %s", label, esp_err_to_name(e));
        if (s_panel_ok) {
            panel_printf(20, 200, COL_RED, COL_BG, false, 2,
                         "boot failed: %s", esp_err_to_name(e));
            vTaskDelay(pdMS_TO_TICKS(2500));
            draw_menu();
        }
        return;
    }
    esp_restart();
}

/* 红灯 = SDR 频谱，蓝灯 = C-RID；切换后闪两下。 */
static void blink_mode(bool sdr) {
    uint8_t r = sdr ? MODE_RED_R : 0;
    uint8_t b = sdr ? 0 : MODE_BLUE_B;
    for (int i = 0; i < 2; i++) {
        status_led_set(r, 0, b);
        vTaskDelay(pdMS_TO_TICKS(140));
        status_led_set(0, 0, 0);
        vTaskDelay(pdMS_TO_TICKS(160));
    }
}

/* BOOT 键 30 ms 消抖，按住只上报一次。 */
static bool boot_button_pressed(void) {
    static bool down, fired;
    static int64_t down_at;
    int64_t now = esp_timer_get_time();
    if (gpio_get_level(BOOT_BTN_GPIO) == 0) {
        if (!down) {
            down = true;
            down_at = now;
        } else if (!fired && now - down_at >= BOOT_DEBOUNCE_US) {
            fired = true;
            return true;
        }
    } else {
        down = false;
        fired = false;
    }
    return false;
}

void app_main(void) {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    /* 全局静音：与 SDR / C-RID 共用同一个 NVS 键（"crid"/"mute"），先读再响开机音。 */
    s_muted = buzzer_mute_init(NULL);

    /* launcher 自己从 factory 启动，通常没有待确认状态；保留此调用是为了
     * 万一 bootloader 因其它 OTA 流程把它当成待确认镜像。 */
    dualboot_confirm_running();

    /* 到了 factory 就说明本次没有正在运行的 OTA 槽，顺手把 otadata 清干净。
     * 之前 S3 上选的 SDR 还没跑到“交还 launcher”就复位了，残留的有效条目
     * 让 bootloader 每次都直接进 SDR，菜单和 BOOT 选择再也不出现。 */
    dualboot_release_to_launcher();

    gpio_config_t boot_cfg = {
        .pin_bit_mask = 1ULL << BOOT_BTN_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&boot_cfg);
    status_led_init();
    status_led_set(0, 0, 0);

    s_panel_ok = panel_init();
    if (s_panel_ok) {
        /* lcd_init() leaves the PWM backlight at 0 %. Restore full brightness
         * now that the timer is really running (XTAL-clocked), otherwise the menu
         * would come up dark. */
        panel_backlight(100);
        /* 菜单显示时间：探测 PCF8563 并读一次；没接模块只是不显示时间，不影响菜单。 */
        if (crid_rtc_init() == ESP_OK) {
            uint64_t ms = 0;
            if (crid_rtc_read_epoch_ms(&ms)) {
                s_rtc_epoch_ms = (int64_t)ms;
                s_rtc_boot_us = esp_timer_get_time();
                s_rtc_ok = true;
            }
        }
        draw_menu();
    }
    buzzer_play(UI_BUZZ_BOOT);
    ESP_LOGI(TAG, "boot menu ready, running from '%s' (panel %s)",
             dualboot_running_label(), s_panel_ok ? "ok" : "absent");

    const int64_t boot_us = esp_timer_get_time();
    bool headless = false;
    const char *sel_label = NULL;
    const char *sel_name = NULL;
    int64_t last_press_us = 0;
    int64_t last_clock_us = 0;

    for (;;) {
        int64_t now = esp_timer_get_time();

        if (!headless && s_panel_ok) {
            ui_button_event_t ev;
            buttons_poll(&ev);
            if (ev.chord_mute) {
                /* ← + → 同时按：切换全局静音（三套固件共用），图标立即更新。 */
                s_muted = buzzer_mute_toggle();
                mute_icon_paint();
                buzzer_play(UI_BUZZ_BAND);   /* 静音时被驱动丢弃，解除静音时响一声 */
            }
            const char *label = NULL;
            const char *name = NULL;
            if (!BOOT_IS_PANEL_LEFT && (ev.short_press & (1u << UI_BTN_LEFT))) {
                label = DUALBOOT_LABEL_SDR;
                name = "SDR SPECTRUM";
            } else if (ev.short_press & (1u << UI_BTN_BAND)) {
                label = DUALBOOT_LABEL_SDR;
                name = "SDR SPECTRUM";
            } else if (ev.short_press & (1u << UI_BTN_RIGHT)) {
                label = DUALBOOT_LABEL_RID_A;
                name = "C-RID REMOTE ID";
            } else if (ev.short_press & (1u << UI_BTN_MODE)) {
                label = DUALBOOT_LABEL_RID_A;
                name = "C-RID REMOTE ID";
            } else if (ev.short_press & (1u << UI_BTN_ROT)) {
                /* 背光档位：100% -> 10% -> 0%（背光全关）-> 100%。
                 * 用下标循环而不是真假判断：10 和 0 混在一起没法用布尔表达；
                 * 0% 时屏是黑的，但 ROT 按键不依赖屏幕，再按一次就回到 100%。 */
                static const uint8_t k_bright[] = {100, 10, 0};
                static uint8_t bidx;
                bidx = (uint8_t)((bidx + 1) % (sizeof(k_bright) / sizeof(k_bright[0])));
                panel_backlight(k_bright[bidx]);
                buzzer_play(UI_BUZZ_BAND);
            }
            if (label) {
                boot_selected(label, name, true);
                continue;
            }
        }

        /* 无屏幕核心板：开机 5 秒内按 BOOT 进入选择；之后每按一次换一个
         * 固件，最后一次按键 5 秒后启动。有屏幕时不按 BOOT 就一直留在菜单。 */
        bool window = headless || BOOT_IS_PANEL_LEFT || (now - boot_us <= HEADLESS_WINDOW_US);
        if (window && boot_button_pressed()) {
            if (!headless) {
                headless = true;
                sel_label = DUALBOOT_LABEL_SDR;
                sel_name = "SDR SPECTRUM";
            } else if (strcmp(sel_label, DUALBOOT_LABEL_SDR) == 0) {
                sel_label = DUALBOOT_LABEL_RID_A;
                sel_name = "C-RID REMOTE ID";
            } else {
                sel_label = DUALBOOT_LABEL_SDR;
                sel_name = "SDR SPECTRUM";
            }
            ESP_LOGI(TAG, "headless select: %s", sel_label);
            blink_mode(strcmp(sel_label, DUALBOOT_LABEL_SDR) == 0);
            last_press_us = esp_timer_get_time();
        }

        if (headless && esp_timer_get_time() - last_press_us >= HEADLESS_WINDOW_US) {
            boot_selected(sel_label, sel_name, false);
            /* 启动失败：再等 5 秒重试，避免刷屏。 */
            last_press_us = esp_timer_get_time();
        }
        /* 菜单时间每 200ms 检查一次，只有分钟变化时才局部重画右上区域。 */
        if (s_panel_ok && !headless && now - last_clock_us >= 200000) {
            last_clock_us = now;
            draw_clock(false);
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
