/*
 * app_key.h - key control: K1 -> RGB LED (bsp_led), K2 -> buzzer (beeper)
 * Fire "Zhizhe" (Guide) board, STM32F103VET6
 *
 * Both outputs work as a toggle switch:
 *     press once  = start
 *     press again = stop
 *
 * This module has NO main(). Add app_key.c together with bsp_led.c and
 * beeper.c, then call these two functions from your own main():
 *
 *     #include "app_key.h"
 *
 *     int main(void)
 *     {
 *         APP_KEY_Init();
 *         while (1) {
 *             APP_KEY_Task();
 *         }
 *     }
 *
 * Behaviour:
 *     K1 (PA0)  : 1st press -> 7-color LED cycle starts (500 ms per color)
 *                 2nd press -> cycle stops, LED off immediately
 *     K2 (PC13) : 1st press -> alarm pattern sounds, repeats until stopped
 *                 2nd press -> buzzer stops immediately
 *
 * APP_KEY_Task() is fully non-blocking for the user: both keys are sampled
 * on every 20 ms tick, so pressing K1 while the buzzer is sounding (or the
 * other way round) is answered at once. Nothing is started at power-on.
 *
 * Pure ASCII, safe with any Keil editor encoding.
 */

#ifndef __APP_KEY_H
#define __APP_KEY_H

#include <stdint.h>
#include "stm32f10x.h"

/* Initialise RGB LED, buzzer and keys (K1 = PA0, K2 = PC13) */
void APP_KEY_Init(void);

/* Call repeatedly in the main loop; contains its own 20 ms tick */
void APP_KEY_Task(void);

#endif /* __APP_KEY_H */
