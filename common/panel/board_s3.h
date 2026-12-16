/* ESP32-S3-DevKitC-1：板载 BOOT 键 + WS2812，屏幕接线沿用 C5 的 8 针 ST7789。
 *
 * 与 C5 的差异只在“板载按键 / 状态灯”两处：
 *   - BOOT 键：C5 = GPIO28，S3 = GPIO0
 *   - WS2812：C5 = GPIO27，S3 = GPIO48（部分版本在 GPIO38）
 * GPIO26~32 在 S3 上是 Flash/PSRAM 专用脚，不能沿用 C5 的 27/28。
 *
 * 屏幕引脚保持与 C5 相同的编号，方便以后给 S3 接同款屏。 */
#pragma once
#include <stdint.h>

/* 板载按键与状态灯 */
#define BOARD_BOOT_BTN_GPIO   0
#define BOARD_STATUS_LED_GPIO 48

/* LCD (SPI)。面板排线：GND VCC SCL SDI RESET AO CS BL，
 * AO 即 DC，SDI 即 MOSI（只写，无 MISO）。 */
#define LCD_PIN_SCK   6
#define LCD_PIN_MOSI  7
#define LCD_PIN_CS    10
#define LCD_PIN_DC    4
#define LCD_PIN_RST   5
#define LCD_PIN_BL    23

/* 按键，低有效（内部上拉）。S3 板载只有 BOOT，其余为预留编号。 */
#define BTN_PIN_LEFT  0
#define BTN_PIN_RIGHT 1
#define BTN_PIN_BAND  8
#define BTN_PIN_MODE  9
#define BTN_PIN_ROT   24

/* 蜂鸣器按普通 GPIO 驱动。 */
#define BUZZER_PIN    25

/* PCF8563T 外部 RTC（I2C，7 位地址 0x51）只需 SDA / SCL 两根线，INT、COT 不接。
 * 选脚依据（ESP32-S3 57x28 板）：已占用 0/1/8/9/24 按键、4/5/6/7/10/23 屏、
 * 25 蜂鸣器、48 RGB、0 BOOT；不能用 3/45/46 strapping（0 已占）、19/20 USB、
 * 26~32 Flash/PSRAM、33~37（N16R8 的八线 PSRAM）。GPIO15/16 都在排针上、
 * 相邻好接线，也不与任何板载外设冲突。 */
#define RTC_I2C_SDA_PIN 15
#define RTC_I2C_SCL_PIN 16

#define UI_PIN_MASK(n) (UINT64_C(1) << (n))

/* 本地 UI / 板载外设占用的引脚；串口 GPIO 命令不得触碰。 */
#define UI_RESERVED_PINS                                                                              \
    (UI_PIN_MASK(BUZZER_PIN) | UI_PIN_MASK(BTN_PIN_LEFT) | UI_PIN_MASK(BTN_PIN_MODE) |                \
     UI_PIN_MASK(BTN_PIN_BAND) | UI_PIN_MASK(BTN_PIN_ROT) | UI_PIN_MASK(BTN_PIN_RIGHT) |              \
     UI_PIN_MASK(LCD_PIN_SCK) | UI_PIN_MASK(LCD_PIN_MOSI) | UI_PIN_MASK(LCD_PIN_CS) |                 \
     UI_PIN_MASK(LCD_PIN_DC) | UI_PIN_MASK(LCD_PIN_RST) | UI_PIN_MASK(LCD_PIN_BL) |                   \
     UI_PIN_MASK(RTC_I2C_SDA_PIN) | UI_PIN_MASK(RTC_I2C_SCL_PIN))
