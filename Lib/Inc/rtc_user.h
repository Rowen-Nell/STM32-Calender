/*
 * rtc_user.h
 *
 *  Created on: Feb 24, 2026
 *      Author: ROWEN-DESKTOP
 */

#ifndef INC_RTC_USER_H_
#define INC_RTC_USER_H_

#include "rtc.h"
#include "stm32f1xx_hal.h"
#include "time.h"


// RTC时间设置函数
HAL_StatusTypeDef RTC_USER_SetTime(struct tm *time);

// RTC时间读取函数
struct tm *RTC_USER_GetTime();
void RTC_USER_Init();

#endif /* INC_RTC_USER_H_ */