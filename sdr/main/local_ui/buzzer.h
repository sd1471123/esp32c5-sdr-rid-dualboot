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
    UI_BUZZ_COUNT
} ui_buzz_t;

void buzzer_init(void);
void buzzer_play(ui_buzz_t sound);
void buzzer_enable(bool enabled);

/* 全局静音：与 launcher / C-RID 共用同一个 NVS 键（"crid"/"mute"），
 * 静音时 buzzer_play() 一律丢弃、正在响的提示立即停止。调用前需完成 nvs_flash_init()。 */
bool buzzer_mute_init(bool *had_key);   /* 读 NVS 并应用，返回当前是否静音 */
bool buzzer_muted(void);
void buzzer_mute_set(bool muted);       /* 应用并写回 NVS */
bool buzzer_mute_toggle(void);          /* 返回切换后的状态，并写回 NVS */
