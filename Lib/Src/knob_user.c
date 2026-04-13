/*
 * knob_user.c
 *
 *  Created on: 2024年6月20日
 *              Author: RN
 */

#include "knob_user.h"
#include "stm32f1xx_hal_gpio.h"
#include "stm32f1xx_hal_tim.h"
#include "tim.h"
#include <stdint.h>

// 定义旋钮的计数器初始值
#define COUNTER_INIT_VALUE (65535 / 2)
// 按键消抖时间
#define BTN_DEBOUNCE_TICKS 20

// 旋钮状态枚举
typedef enum {PressState_Idle, PressState_Pressed} PressState;

//设置旋钮计数器的值
void setCounter(int value) {
  __HAL_TIM_SET_COUNTER(&htim1, value);
}

// 获取旋钮计数器的值
int getCounter() { return __HAL_TIM_GET_COUNTER(&htim1); }

// 获取按键状态
PressState getButtonState() {
  return HAL_GPIO_ReadPin(KnobBtn_GPIO_Port, KnobBtn_Pin) == GPIO_PIN_RESET
             ? PressState_Pressed
             : PressState_Idle;
}

// 获取系统运行时间（毫秒）
uint32_t getTick() {
  return HAL_GetTick();
  }


KnobCallback onForwardCallback = NULL;// 顺时针旋转回调函数
KnobCallback onBackwardCallback = NULL; // 逆时针旋转回调函数
KnobCallback onPressCallback = NULL;    // 按压回调函数

void Knob_setForwardCallback(KnobCallback callback) {
  onForwardCallback = callback;
}
void Knob_setBackwardCallback(KnobCallback callback) {
  onBackwardCallback = callback;
}
void Knob_setPressCallback(KnobCallback callback) {
  onPressCallback = callback;
}

// 旋钮初始化函数
void KnobUser_Init() {
  HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
  setCounter(COUNTER_INIT_VALUE);
}

// 旋钮循环检测函数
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

  // 检测按压状态
  PressState button_state = getButtonState();
  static uint32_t PressStartTime = 0;
  static uint8_t isTiming = 0;

  if (button_state == PressState_Pressed) {
    if (!isTiming) {
      PressStartTime = getTick();
      isTiming = 1;
    }
  } else {
    if (isTiming && (getTick() - PressStartTime > BTN_DEBOUNCE_TICKS)) {
      if (onPressCallback)
        onPressCallback();
    }

    isTiming = 0;
  }
}