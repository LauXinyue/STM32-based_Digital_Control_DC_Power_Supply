#ifndef __BUTTON4_4_H
#define __BUTTON4_4_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

void Button4_4_Init(void);
int Button4_4_Scan(void);
float Button4_4_GetFloat(void);
const char* Button4_4_GetInputString(void);
void Button4_4_ClearInput(void);
uint8_t Button4_4_GetOnOffState(void);
void Button4_4_SetOnOffState(uint8_t state);
uint8_t Button4_4_CheckOnOffPressed(void);

#ifdef __cplusplus
}
#endif

#endif /* __BUTTON4_4_H */
