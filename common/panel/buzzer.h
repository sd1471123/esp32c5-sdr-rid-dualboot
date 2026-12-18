#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    UI_BUZZ_BOOT = 0,
    UI_BUZZ_BAND,
    UI_BUZZ_MODE,
    UI_BUZZ_CHANNEL,
    UI_BUZZ_TOP,
    UI_BUZZ_BOTTOM,
    UI_BUZZ_COUNTDOWN,
    UI_BUZZ_RESET,
    UI_BUZZ_RX_1,               /* RX 扫描提示：1 架无人机响 1 声 */
    UI_BUZZ_RX_2,               /* RX 扫描提示：2 架响 2 声 */
    UI_BUZZ_RX_3,               /* RX 扫描提示：3 架及以上响 3 声 */
    UI_BUZZ_COUNT
} ui_buzz_t;

void buzzer_init(void);
void buzzer_play(ui_buzz_t sound);
void buzzer_enable(bool enabled);

/* 运行时改蜂鸣器引脚（需在 buzzer_init() 之后调用）：-1 = 不驱动任何引脚；
 * 旧引脚先拉低再释放，之后按新引脚输出。C-RID 网页保存针脚后热应用。 */
void buzzer_set_pin(int pin);

/* 全局静音：launcher / SDR / C-RID 三套固件共用同一状态，只存一处 ——
 * NVS 命名空间 "crid"、键 "mute"。静音时 buzzer_play() 一律丢弃、正在响的
 * 提示立即停止，没有绕过静音的特殊提示音。调用前需已完成 nvs_flash_init()。 */
bool buzzer_mute_init(bool *had_key);   /* 读 NVS 并应用，返回当前是否静音 */
bool buzzer_muted(void);
void buzzer_mute_set(bool muted);       /* 应用并写回 NVS */
bool buzzer_mute_toggle(void);          /* 返回切换后的状态，并写回 NVS */
