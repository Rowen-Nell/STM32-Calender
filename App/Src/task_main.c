/*
 * task_main.c
 *
 *  Created on: 2024年6月20日
 *              Author: RN
 */

#include "task_main.h"
#include "font.h"
#include "oled.h"
#include "rtc_user.h"
#include "stm32f1xx_hal.h"
#include "stm32f1xx_hal_uart.h"
#include "usart.h"
#include <stdint.h>
#include <stdio.h>
#include <sys/_intsup.h>

#define COURSE_FLASH_INTERVAL 500 // 光标闪烁间隔（毫秒）

// 星期字符串数组
char weekday_str[7][10] = {"Sunday",   "Monday", "Tuesday", "Wednesday",
                           "Thursday", "Friday", "Saturday"};

// 时间显示状态枚举
typedef enum {
  CalendarState_Normal, // 正常显示时间
  CalendarState_SetTime // 设置时间状态
} CalendarState;

typedef enum { Year = 0, Month, Day, Hour, Minute, Second } SettingState;

typedef struct {
  uint8_t x1;
  uint8_t y1;
  uint8_t x2;
  uint8_t y2;
} CursorPosition;

CursorPosition cursorPositions[6] = {
    {24 + 0 * 8,  17, 24 + 4 * 8,  17},   // 年
    {24 + 5 * 8,  17, 24 + 7 * 8,  17},   // 月
    {24 + 8 * 8,  17, 24 + 10 * 8, 17},   // 日
    {16 + 0 * 12, 46, 16 + 2 * 12, 46},   // 时
    {16 + 3 * 12, 46, 16 + 5 * 12, 46},   // 分
    {16 + 6 * 12, 46, 16 + 8 * 12, 46}    // 秒
};

CalendarState calendarState = CalendarState_Normal; // 设置时间的临时变量

SettingState settingState = Year;

struct tm settingTime;// 设置时间的临时变量

// 旋钮顺时针旋转回调函数
void onKnobForward() {
  if (calendarState == CalendarState_SetTime) {
    switch (settingState) {
    case Year:
        settingTime.tm_year = (settingTime.tm_year + 1) % 200; // 年份范围0-99
        break; case Month:
      settingTime.tm_mon = (settingTime.tm_mon + 1) % 12; // 月份范围0-11
      break;
    case Day:
      settingTime.tm_mday = (settingTime.tm_mday % 31) + 1; // 日期范围1-31
      break;
    case Hour:
      settingTime.tm_hour = (settingTime.tm_hour + 1) % 24; // 小时范围0-23
      break;
    case Minute:
      settingTime.tm_min = (settingTime.tm_min + 1) % 60; // 分钟范围0-59
      break;
    case Second:
      settingTime.tm_sec = (settingTime.tm_sec + 1) % 60; // 秒钟范围0-59
      break;
    default:
      break;
    }
  }
}


// 旋钮逆时针旋转回调函数
void onKnobBackward() {
  if (calendarState == CalendarState_SetTime) {
    switch (settingState) {
      case Year:
        settingTime.tm_year = (settingTime.tm_year - 1 + 200) % 200; // 年份范围0-199
        break;
      case Month:
        settingTime.tm_mon = (settingTime.tm_mon - 1 + 12) % 12; // 月份范围0-11
        break;
      case Day:
        settingTime.tm_mday = (settingTime.tm_mday - 2 + 31) % 31 + 1; // 日期范围1-31
        break;
      case Hour:
        settingTime.tm_hour = (settingTime.tm_hour - 1 + 24) % 24; // 小时范围0-23
        break;
      case Minute:
        settingTime.tm_min = (settingTime.tm_min - 1 + 60) % 60; // 分钟范围0-59
        break;
      case Second:
        settingTime.tm_sec = (settingTime.tm_sec - 1 + 60) % 60; // 秒钟范围0-59
        break;
      default:
        break;
    }
  }
}

// 旋钮按压回调函数
void onKnobPress() {
  if (calendarState == CalendarState_Normal) {
    settingTime = *RTC_USER_GetTime();
    settingState = Year;
    calendarState = CalendarState_SetTime;
  } else {
    if (settingState == Second) {
      RTC_USER_SetTime(&settingTime);
      calendarState = CalendarState_Normal;
    }else {
      settingState++;
    }
  }
}

// 显示时间信息
void showTime(struct tm *time) {
  // 显示日期
  char time_str[30];
  sprintf(time_str, "%04d-%02d-%02d", time->tm_year + 1900, time->tm_mon + 1, time->tm_mday);
  OLED_PrintASCIIString(24, 0, time_str, &afont16x8, OLED_COLOR_NORMAL);

  // 显示时间
  sprintf(time_str, "%02d:%02d:%02d", time->tm_hour, time->tm_min, time->tm_sec);
  OLED_PrintASCIIString(16, 20, time_str, &afont24x12, OLED_COLOR_NORMAL);

  // 显示星期
  char *weekday = weekday_str[time->tm_wday];
  uint8_t x_week = (128 - strlen(weekday) * 8) / 2; // 计算星期字符串的水平居中位置
  OLED_PrintASCIIString(x_week, 48, weekday, &afont16x8, OLED_COLOR_NORMAL);
}

// 显示闪烁的光标
void showCursor() {
  static uint32_t startTime = 0;
  uint32_t difftime = HAL_GetTick() - startTime;
  if (difftime > 2 * COURSE_FLASH_INTERVAL) {
    startTime = HAL_GetTick();
  } else if (difftime > COURSE_FLASH_INTERVAL) {
    CursorPosition position = cursorPositions[settingState];
    OLED_DrawLine(position.x1, position.y1, position.x2, position.y2, OLED_COLOR_NORMAL);
  }
}

void MainTaskInit() {
  HAL_Delay(20);
  OLED_Init();
  RTC_USER_Init();
  KnobUser_Init();
  Knob_setForwardCallback(onKnobForward);
  Knob_setBackwardCallback(onKnobBackward);
  Knob_setPressCallback(onKnobPress);
}

void MainTask() {
  KnobLoop();
  OLED_NewFrame();

  if (calendarState == CalendarState_Normal) {
    struct tm *now = RTC_USER_GetTime();
    showTime(now);
  } else {
    showTime(&settingTime);
    showCursor();
  }
  OLED_ShowFrame();
}