/*
 * beeper.h - buzzer driver for the Fire "Zhizhe" (Guide) board, STM32F103VET6
 *
 * Buzzer is on PA8 through a PNP (S8550) driver:
 *     PA8 low  = buzzer on
 *     PA8 high = buzzer off
 *
 * Pure ASCII, safe with any Keil editor encoding.
 */

#ifndef __BEEPER_H
#define __BEEPER_H

#include <stdint.h>
#include "stm32f10x.h"

/* Configure PA8 as push-pull output, buzzer silent */
void BEEP_Init(void);

/* Direct level control; used by the non-blocking sequence in app_key.c */
void BEEP_On(void);
void BEEP_Off(void);

/* One beep of on_ms milliseconds (blocking) */
void BEEP_Beep(uint32_t on_ms);

/* Play the whole pattern once (3 rounds) and return (blocking) */
void BEEP_Play(void);

/* Millisecond delay that leaves SysTick as it found it */
void BEEP_Delay_ms(uint32_t ms);

#endif /* __BEEPER_H */
