/*
 * task_main.h
 *
 *  Created on: 2024年6月20日
 *
 *      Author: RN
 */


#ifndef INC_TASK_MAIN_H_
#define INC_TASK_MAIN_H_

#include "main.h"
#include "usart.h"
#include "oled.h"
#include "rtc_user.h"
#include "knob_user.h"

#include <stdio.h>
#include <string.h>

void MainTaskInit();
void MainTask();
void KnobUser_Init();
void KnobLoop();

#endif /* INC_TASK_MAIN_H_ */