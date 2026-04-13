/*
 * knob_user.c
 *
 *  Created on: 2024年6月20日
 *              Author: RN
 */

#include "knob_user.h"
#include "stm32f1xx_hal_tim.h"
#include "tim.h"
#include <stdint.h>

// 定义旋钮的计数器初始值
#define COUNTER_INIT_VALUE (65535 / 2)

//设置旋钮计数器的值
void setCounter(int value) {
  __HAL_TIM_SET_COUNTER(&htim1, value);
}

// 获取旋钮计数器的值
int getCounter() { return __HAL_TIM_GET_COUNTER(&htim1); }

KnobCallback onForwardCallback = NULL;// 顺时针旋转回调函数
KnobCallback onBackwardCallback = NULL; // 逆时针旋转回调函数

void Knob_setForwardCallback(KnobCallback callback) {
  onForwardCallback = callback;
}
void Knob_setBackwardCallback(KnobCallback callback) {
  onBackwardCallback = callback;
}
// 旋钮初始化函数
void KnobUser_Init() {
  HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
  setCounter(COUNTER_INIT_VALUE);
}

void KnobLoop() {
  uint32_t counter_value = getCounter();
  if (counter_value > COUNTER_INIT_VALUE) {
    // 旋钮顺时针旋转
    if (onForwardCallback != NULL) {
      onForwardCallback();
    }
  } else if (counter_value < COUNTER_INIT_VALUE) {
    // 旋钮逆时针旋转
    if (onBackwardCallback != NULL) {
      onBackwardCallback();
    }
  }
  setCounter(COUNTER_INIT_VALUE);
}