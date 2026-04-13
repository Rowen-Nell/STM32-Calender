#include "task_main.h"
#include "font.h"
#include "oled.h"
#include "rtc_user.h"
#include "stm32f1xx_hal.h"
#include <stdint.h>
#include <stdio.h>
#include <sys/_intsup.h>

char weekday_str[7][10] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

void MainTaskInit() {
  HAL_Delay(20);
  OLED_Init();
  RTC_USER_Init();

}

void MainTask() {
  OLED_NewFrame();

  // 显示日期
  struct tm *now = RTC_USER_GetTime();
  char time_str[20];
  sprintf(time_str, "%04d-%02d-%02d", now->tm_year + 1900, now->tm_mon + 1, now->tm_mday);
  OLED_PrintASCIIString(24, 0, time_str, &afont16x8, OLED_COLOR_NORMAL);

  // 显示时间
  sprintf(time_str, "%02d:%02d:%02d", now->tm_hour, now->tm_min, now->tm_sec);
  OLED_PrintASCIIString(16, 20, time_str, &afont24x12, OLED_COLOR_NORMAL);

  // 显示星期
  char *weekday = weekday_str[now->tm_wday];
  uint8_t x_week = (128 - strlen(weekday) * 8) / 2; // 计算星期字符串的水平居中位置
  OLED_PrintASCIIString(x_week, 40, weekday, &afont16x8, OLED_COLOR_NORMAL);

  OLED_ShowFrame();
}