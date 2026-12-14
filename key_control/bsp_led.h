/*
 * bsp_led.h - RGB LED driver for the Fire "Zhizhe" (Guide) board, STM32F103VET6
 *
 * LED_R = PB5, LED_G = PB0, LED_B = PB1
 * Common anode: GPIO LOW = on, HIGH = off.
 *
 * Pure ASCII, safe with any Keil editor encoding.
 */

#ifndef __BSP_LED_H
#define __BSP_LED_H

#include <stdint.h>
#include "stm32f10x.h"

#define LED_GPIO_PORT       GPIOB
#define LED_GPIO_CLK        RCC_APB2Periph_GPIOB

#define LED_R_PIN           GPIO_Pin_5
#define LED_G_PIN           GPIO_Pin_0
#define LED_B_PIN           GPIO_Pin_1

/* Low level lights the LED (common anode) */
#define LED_R_ON            GPIO_ResetBits(LED_GPIO_PORT, LED_R_PIN)
#define LED_R_OFF           GPIO_SetBits(LED_GPIO_PORT, LED_R_PIN)
#define LED_G_ON            GPIO_ResetBits(LED_GPIO_PORT, LED_G_PIN)
#define LED_G_OFF           GPIO_SetBits(LED_GPIO_PORT, LED_G_PIN)
#define LED_B_ON            GPIO_ResetBits(LED_GPIO_PORT, LED_B_PIN)
#define LED_B_OFF           GPIO_SetBits(LED_GPIO_PORT, LED_B_PIN)

/* Configure PB5 / PB0 / PB1 as push-pull outputs, all LEDs off */
void LED_GPIO_Config(void);

/* r/g/b: 1 = channel on, 0 = channel off */
void LED_SetColor(uint8_t r, uint8_t g, uint8_t b);

/* Switch to the next color of the 7-color table (does not wait) */
void LED_NextColor(void);

/* Run the 7-color sequence once, blocking, hold_ms per color */
void LED_ColorCycle(uint16_t hold_ms);

/* Millisecond delay that leaves SysTick as it found it */
void LED_Delay_ms(uint32_t ms);

#endif /* __BSP_LED_H */
