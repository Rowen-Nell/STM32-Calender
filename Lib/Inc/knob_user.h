/*
 * knob_user.h
 *
 *  Created on: 2024年6月20日
 *              Author: RN
 */

#ifndef __KNOB_USER_H
#define __KNOB_USER_H

#include "tim.h"

typedef void(*KnobCallback) (void);

void KnobUser_Init();
void KnobLoop();
void Knob_setForwardCallback(KnobCallback callback);
void Knob_setBackwardCallback(KnobCallback callback);
void Knob_setPressCallback(KnobCallback callback);
    
#endif // __KNOB_USER_H