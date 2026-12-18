#ifndef CRID_ALERT_H
#define CRID_ALERT_H

#include <stdbool.h>
#include <stdint.h>
#include "sdkconfig.h"
#include "crid_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file crid_alert.h
 * @brief 双模 C-RID 接收提示：板载 WS2812 闪灯 + 蜂鸣器（复用 common/panel/buzzer）
 *
 * 收到无人机信号时，按在线目标数响 1 / 2 / 3 声（蜂鸣器由 panel/buzzer 驱动，
 * 受全局静音统一管控），同时 LED 同步闪 1 / 2 / 3 下（绿色，60 ms 亮/灭）。
 * 网页可配置开关与针脚：
 *   - 蜂鸣器开关 = 全局静音状态（NVS "crid"/"mute"，与 launcher / SDR / LCD 共用）
 *   - 蜂鸣器针脚：buzzer_set_pin() 热切换，默认取板级 BUZZER_PIN（25）
 *   - LED 开关 / 针脚：RMT 驱动 WS2812，默认 C5 GPIO27 / S3 GPIO48
 * 针脚填 -1 表示不驱动该外设。
 */

#if defined(CONFIG_IDF_TARGET_ESP32C5)
#define CRID_ALERT_DEFAULT_BUZZER_PIN 25
#define CRID_ALERT_DEFAULT_LED_PIN    27
#define CRID_ALERT_MAX_GPIO           28
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
#define CRID_ALERT_DEFAULT_BUZZER_PIN 25
#define CRID_ALERT_DEFAULT_LED_PIN    48
#define CRID_ALERT_MAX_GPIO           48
#else
#define CRID_ALERT_DEFAULT_BUZZER_PIN 25
#define CRID_ALERT_DEFAULT_LED_PIN    -1
#define CRID_ALERT_MAX_GPIO           48
#endif

int crid_alert_default_buzzer_pin(void);
int crid_alert_default_led_pin(void);
int crid_alert_max_gpio(void);

/**
 * @brief 网页针脚下拉的候选与说明
 *
 * crid_alert_pin_usable(gpio)：该 GPIO 能否用作蜂鸣器 / LED 输出脚
 *   （排除芯片保留的 Flash/PSRAM、USB、UART0、strapping、未引出脚；
 *     -1 不在此判断，由网页单独作为「不驱动」选项）。
 * crid_alert_pin_note(role, gpio)：返回板载占用说明（"板载默认"、"屏幕占用"、
 *   "按键占用"、"RTC I2C 占用"、"BOOT 键" 等），空闲脚返回 ""。
 * role：0 = 蜂鸣器，1 = LED。
 */
bool crid_alert_pin_usable(int gpio);
const char *crid_alert_pin_note(int role, int gpio);

/** @brief 创建 LED 提示任务（上电一次；需在 panel_init()/buzzer_init() 之后调用） */
void crid_alert_init(void);

/**
 * @brief 应用配置里的外设开关与针脚（开机、网页保存、恢复初始后调用，可重复调用）
 *
 * LED：按 led_en / led_pin 重建 RMT 通道或释放；蜂鸣器：按 buzzer_pin 切换引脚
 * （buzzer_en 对应全局静音，由网页接口在保存时写入 buzzer_mute_set）。
 */
void crid_alert_apply(const cn_crid_config_t *cfg);

/** @brief 触发一次提示：蜂鸣器 1/2/3 声 + LED 同步闪 1/2/3 下（>=3 统一 3） */
void crid_alert_rx(int online);

/** @brief 立即熄灭 LED（蜂鸣器由 buzzer_mute_set/队列清空处理） */
void crid_alert_all_off(void);

#ifdef __cplusplus
}
#endif

#endif // CRID_ALERT_H
