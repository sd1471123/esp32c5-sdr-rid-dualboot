/* ESP32-C5-DevKitC-1 with an 8-pin ST7789 320x240 SPI panel and five keys. */
#pragma once
#include <stdint.h>

/* 板载按键与状态灯 */
#define BOARD_BOOT_BTN_GPIO   28
#define BOARD_STATUS_LED_GPIO 27

/* LCD (SPI2_HOST). The panel header is GND VCC SCL SDI RESET AO CS BL,
 * where AO is the A0/DC line and SDI is MOSI (write-only, no MISO). */
#define LCD_PIN_SCK   6
#define LCD_PIN_MOSI  7
#define LCD_PIN_CS    10
#define LCD_PIN_DC    4
#define LCD_PIN_RST   5
#define LCD_PIN_BL    23

/* Keys, active low (internal pull-up). */
#define BTN_PIN_LEFT  0
#define BTN_PIN_RIGHT 1
#define BTN_PIN_BAND  8
#define BTN_PIN_MODE  9
#define BTN_PIN_ROT   24

/* Buzzer driven as a plain GPIO (no LEDC tone needed). */
#define BUZZER_PIN    25

/* PCF8563T external RTC (I2C, 7-bit address 0x51): only SDA / SCL are wired,
 * INT and COT are left unconnected. Pin choice (ESP32-C5, GPIO0~28):
 *   - already used: 0/1/8/9/24 keys, 4/5/6/7/10/23 LCD, 25 buzzer, 27 RGB, 28 BOOT;
 *   - unusable: 2/7/27/28 strapping, 11/12 UART0 (on-board USB-UART bridge),
 *     13/14 native USB, 16~22 SPI flash/PSRAM, 15 is SPICS1 on PSRAM modules (header NC);
 *   - left over: 3 and 26. GPIO3 is on the DevKitC header J1-4 (MTDI, but debugging
 *     uses USB-JTAG on 13/14, so it is free); GPIO26 is on J1-12. Both support the
 *     internal pull-up; a module with its own 4.7k~10k pull-ups is more reliable. */
#define RTC_I2C_SDA_PIN 3
#define RTC_I2C_SCL_PIN 26

#define UI_PIN_MASK(n) (UINT64_C(1) << (n))

/* Pins owned by the local UI / on-board peripherals; the serial GPIO command must never touch them. */
#define UI_RESERVED_PINS                                                                              \
    (UI_PIN_MASK(BUZZER_PIN) | UI_PIN_MASK(BTN_PIN_LEFT) | UI_PIN_MASK(BTN_PIN_MODE) |                \
     UI_PIN_MASK(BTN_PIN_BAND) | UI_PIN_MASK(BTN_PIN_ROT) | UI_PIN_MASK(BTN_PIN_RIGHT) |              \
     UI_PIN_MASK(LCD_PIN_SCK) | UI_PIN_MASK(LCD_PIN_MOSI) | UI_PIN_MASK(LCD_PIN_CS) |                 \
     UI_PIN_MASK(LCD_PIN_DC) | UI_PIN_MASK(LCD_PIN_RST) | UI_PIN_MASK(LCD_PIN_BL) |                   \
     UI_PIN_MASK(RTC_I2C_SDA_PIN) | UI_PIN_MASK(RTC_I2C_SCL_PIN))
