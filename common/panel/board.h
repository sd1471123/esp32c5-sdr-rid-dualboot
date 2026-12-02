/* 板级引脚选择的唯一入口：按目标芯片包含对应的板级头文件。
 * 新增板子时只改这里和对应的 board_xxx.h，不要在各 .c 里散落 #if。 */
#pragma once

#if CONFIG_IDF_TARGET_ESP32S3
#include "board_s3.h"
#else
#include "board_c5_lcd.h"
#endif
