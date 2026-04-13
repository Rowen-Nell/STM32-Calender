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

char weekday_str[7][10] = {"Sunday",   "Monday", "Tuesday", "Wednesday",
                           "Thursday", "Friday", "Saturday"};

void onKnobForward() {
char message[] = "Forward";
  HAL_UART_Transmit(&huart2, (uint8_t *)message, strlen(message), HAL_MAX_DELAY);
}

void onKnobBackward() {
  char message[] = "Backward";
  HAL_UART_Transmit(&huart2, (uint8_t *)message, strlen(message), HAL_MAX_DELAY);
}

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
  OLED_PrintASCIIString(x_week, 40, weekday, &afont16x8, OLED_COLOR_NORMAL);
}

void MainTaskInit() {
  HAL_Delay(20);
  OLED_Init();
  RTC_USER_Init();
  KnobUser_Init();
  Knob_setForwardCallback(onKnobForward);
  Knob_setBackwardCallback(onKnobBackward);
}

void MainTask() {
  KnobLoop();
  OLED_NewFrame();

  struct tm *now = RTC_USER_GetTime();
  showTime(now);

  OLED_ShowFrame();
}