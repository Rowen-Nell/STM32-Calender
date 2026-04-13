/*
 * rtc_user.c
 *
 *  Created on: Feb 24, 2026
 *      Author: ROWEN-DESKTOP
 */

#include "rtc_user.h"

#define RTC_INIT_FLAG 0x2333

/**
 * @brief  Enters the RTC Initialization mode.
 * @param  hrtc   pointer to a RTC_HandleTypeDef structure that contains
 *                the configuration information for RTC.
 * @retval HAL status
 */
static HAL_StatusTypeDef RTC_EnterInitMode(RTC_HandleTypeDef *hrtc) {
  uint32_t tickstart = 0U;

  tickstart = HAL_GetTick();
  /* Wait till RTC is in INIT state and if Time out is reached exit */
  while ((hrtc->Instance->CRL & RTC_CRL_RTOFF) == (uint32_t)RESET) {
    if ((HAL_GetTick() - tickstart) > RTC_TIMEOUT_VALUE) {
      return HAL_TIMEOUT;
    }
  }

  /* Disable the write protection for RTC registers */
  __HAL_RTC_WRITEPROTECTION_DISABLE(hrtc);

  return HAL_OK;
}

/**
 * @brief  Exit the RTC Initialization mode.
 * @param  hrtc   pointer to a RTC_HandleTypeDef structure that contains
 *                the configuration information for RTC.
 * @retval HAL status
 */
static HAL_StatusTypeDef RTC_ExitInitMode(RTC_HandleTypeDef *hrtc) {
  uint32_t tickstart = 0U;

  /* Disable the write protection for RTC registers */
  __HAL_RTC_WRITEPROTECTION_ENABLE(hrtc);

  tickstart = HAL_GetTick();
  /* Wait till RTC is in INIT state and if Time out is reached exit */
  while ((hrtc->Instance->CRL & RTC_CRL_RTOFF) == (uint32_t)RESET) {
    if ((HAL_GetTick() - tickstart) > RTC_TIMEOUT_VALUE) {
      return HAL_TIMEOUT;
    }
  }

  return HAL_OK;
}

/**
 * @brief  Read the time counter available in RTC_CNT registers.
 * @param  hrtc   pointer to a RTC_HandleTypeDef structure that contains
 *                the configuration information for RTC.
 * @retval Time counter
 */
static uint32_t RTC_ReadTimeCounter(RTC_HandleTypeDef *hrtc) {
  uint16_t high1 = 0U, high2 = 0U, low = 0U;
  uint32_t timecounter = 0U;

  high1 = READ_REG(hrtc->Instance->CNTH & RTC_CNTH_RTC_CNT);
  low = READ_REG(hrtc->Instance->CNTL & RTC_CNTL_RTC_CNT);
  high2 = READ_REG(hrtc->Instance->CNTH & RTC_CNTH_RTC_CNT);

  if (high1 != high2) {
    /* In this case the counter roll over during reading of CNTL and CNTH
       registers, read again CNTL register then return the counter value */
    timecounter = (((uint32_t)high2 << 16U) |
                   READ_REG(hrtc->Instance->CNTL & RTC_CNTL_RTC_CNT));
  } else {
    /* No counter roll over during reading of CNTL and CNTH registers, counter
       value is equal to first value of CNTL and CNTH */
    timecounter = (((uint32_t)high1 << 16U) | low);
  }

  return timecounter;
}

/**
 * @brief  Write the time counter in RTC_CNT registers.
 * @param  hrtc   pointer to a RTC_HandleTypeDef structure that contains
 *                the configuration information for RTC.
 * @param  TimeCounter: Counter to write in RTC_CNT registers
 * @retval HAL status
 */
static HAL_StatusTypeDef RTC_WriteTimeCounter(RTC_HandleTypeDef *hrtc,
                                              uint32_t TimeCounter) {
  HAL_StatusTypeDef status = HAL_OK;

  /* Set Initialization mode */
  if (RTC_EnterInitMode(hrtc) != HAL_OK) {
    status = HAL_ERROR;
  } else {
    /* Set RTC COUNTER MSB word */
    WRITE_REG(hrtc->Instance->CNTH, (TimeCounter >> 16U));
    /* Set RTC COUNTER LSB word */
    WRITE_REG(hrtc->Instance->CNTL, (TimeCounter & RTC_CNTL_RTC_CNT));

    /* Wait for synchro */
    if (RTC_ExitInitMode(hrtc) != HAL_OK) {
      status = HAL_ERROR;
    }
  }

  return status;
}

// RTC时间设置函数
HAL_StatusTypeDef RTC_USER_SetTime(struct tm *time) {
  uint32_t unixTime =
      mktime(time); // 将tm类型转换为UNIX时间戳 传入参数未tm的指针类型
  return RTC_WriteTimeCounter(
      &hrtc,
      unixTime); // 将UNIX时间戳设置到RTC计数器 参数：rtc操作句柄指针，时间戳
}

// RTC时间读取函数
struct tm *RTC_USER_GetTime() {
  time_t unixTime = RTC_ReadTimeCounter(&hrtc); // time_t类型的本质是64位整数
  return gmtime(&unixTime); // time.h提供的时间戳转换为结构体tm的函数
}

// RCT初始化
void RTC_USER_Init() {
  uint32_t initFlag = HAL_RTCEx_BKUPRead(
      &hrtc,
      RTC_BKP_DR1); // 读取备份寄存器到一个变量中 参数：句柄指针 选择备份寄存器
  if (initFlag == RTC_INIT_FLAG)
    return;

  // 在rtc.c中HAL_RTC_Init在初始化RTC中会使RTC停止运行
  // 将rtc.c中的HAL_RTC_Init的调用移动到此处RTC初始化函数中
  // 只有当没有设置过时间时才会调用
  if (HAL_RTC_Init(&hrtc) != HAL_OK) {
    Error_Handler();
  }

  struct tm time = {
      .tm_year = 2026 - 1900, // tm类型定义 年的成员变量是年份跟1900的差值
      .tm_mon = 2 - 1, // 月的取值为 0 - 11
      .tm_mday = 1,    // 从 1 开始
      .tm_hour = 22,   // 从 0 开始
      .tm_min = 59,    // 从 0 开始
      .tm_sec = 10,    // 从 0 开始
  };
  RTC_USER_SetTime(&time);
  HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, RTC_INIT_FLAG);
}

