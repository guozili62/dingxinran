/*
 * beeper.c - buzzer driver for the Fire "Zhizhe" (Guide) board, STM32F103VET6
 * NO main() in this file. Call BEEP_Init() once, then BEEP_Play() when needed.
 *
 * Pattern: three short beeps -> three long beeps -> three short beeps, repeat
 * three times then stop. BEEP_Play() blocks; the key module plays the same
 * pattern through BEEP_On() / BEEP_Off() as a step machine instead, so the
 * keys stay responsive while the alarm is sounding.
 *
 * Hardware connections (Fire Zhizhe schematic):
 *   PA8 (net BEEP) -> R19 (1K) -> base of Q4 (S8550 PNP)
 *   Q4 emitter -> buzzer -> 3V3, collector -> GND
 *   R12 (10K) pulls the base down to GND
 *   Therefore PA8 low turns the buzzer on, PA8 high turns it off.
 *
 * Pure ASCII, safe with any Keil editor encoding.
 */

#include "beeper.h"

/* ---- Buzzer pin ---- */
#define BEEP_GPIO_PORT   GPIOA
#define BEEP_GPIO_CLK    RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN    GPIO_Pin_8

/* ---- Active level: PNP driver, low level = on ---- */
#define BEEP_ON          GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF         GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

/*
 * System clock in Hz.
 * Delays are calculated directly from this value instead of SystemCoreClock,
 * so a project that never sets that variable will not have all its timings
 * compressed and make short/long beeps indistinguishable.
 * Fire Zhizhe runs at 72MHz; change this if you use another board or clock.
 */
#define BEEP_SYSCLK      72000000UL

/* ---- Timing parameters (ms); adjust only here if the sound is off ---- */
#define SHORT_MS     150        /* Short beep: buzzer on-time */
#define LONG_MS      2000       /* Long beep: 2 seconds on-time per beep */
#define LONG_GAP     500        /* Gap between long beeps */
#define GAP_MS       150        /* Interval between every two beeps, all uniform */
#define GROUP_GAP    1000       /* Interval between groups */
#define BEEP_ROUNDS  3          /* How many times the whole pattern is repeated */

/*
 * Millisecond delay on SysTick, no interrupt.
 * LOAD / VAL / CTRL are saved and restored, so a 1 ms SysTick time base
 * owned by the main project is not left switched off afterwards.
 */
void BEEP_Delay_ms(uint32_t ms)
{
    uint32_t i;
    uint32_t load_save = SysTick->LOAD;
    uint32_t val_save  = SysTick->VAL;
    uint32_t ctrl_save = SysTick->CTRL;

    SysTick->LOAD = (BEEP_SYSCLK / 1000) - 1;       /* Reload value for 1 ms */
    SysTick->VAL  = 0;
    SysTick->CTRL = (1 << 2) | (1 << 0);            /* Core clock, enable, no IRQ */

    for (i = 0; i < ms; i++) {
        while ((SysTick->CTRL & (1 << 16)) == 0) {  /* Wait for count flag */
        }
    }

    SysTick->CTRL = 0;                              /* Stop while restoring */
    SysTick->LOAD = load_save;
    SysTick->VAL  = val_save;
    SysTick->CTRL = ctrl_save;
}

void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    /*
     * R12 pulls the base low, so a floating pin would turn the buzzer on.
     * Set the output data register high first, then configure as push-pull,
     * to avoid a spurious beep at power-on.
     */
    BEEP_OFF;

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    BEEP_OFF;
}

/* One beep of on_ms milliseconds */
void BEEP_Beep(uint32_t on_ms)
{
    BEEP_ON;
    BEEP_Delay_ms(on_ms);
    BEEP_OFF;
}

/* Direct level control; used by the non-blocking sequence in app_key.c */
void BEEP_On(void)
{
    BEEP_ON;
}

void BEEP_Off(void)
{
    BEEP_OFF;
}

/* Play the whole pattern once (BEEP_ROUNDS rounds), then return */
void BEEP_Play(void)
{
    uint8_t i;

    for (i = 0; i < BEEP_ROUNDS; i++) {  /* Repeat three times */
        /* Three short beeps */
        BEEP_ON;  BEEP_Delay_ms(SHORT_MS);  BEEP_OFF;  BEEP_Delay_ms(GAP_MS);
        BEEP_ON;  BEEP_Delay_ms(SHORT_MS);  BEEP_OFF;  BEEP_Delay_ms(GAP_MS);
        BEEP_ON;  BEEP_Delay_ms(SHORT_MS);  BEEP_OFF;  BEEP_Delay_ms(GAP_MS);

        /* Three long beeps: 2 seconds each */
        BEEP_ON;  BEEP_Delay_ms(LONG_MS);   BEEP_OFF;  BEEP_Delay_ms(LONG_GAP);
        BEEP_ON;  BEEP_Delay_ms(LONG_MS);   BEEP_OFF;  BEEP_Delay_ms(LONG_GAP);
        BEEP_ON;  BEEP_Delay_ms(LONG_MS);   BEEP_OFF;  BEEP_Delay_ms(GAP_MS);

        /* Three short beeps again */
        BEEP_ON;  BEEP_Delay_ms(SHORT_MS);  BEEP_OFF;  BEEP_Delay_ms(GAP_MS);
        BEEP_ON;  BEEP_Delay_ms(SHORT_MS);  BEEP_OFF;  BEEP_Delay_ms(GAP_MS);
        BEEP_ON;  BEEP_Delay_ms(SHORT_MS);  BEEP_OFF;  BEEP_Delay_ms(GROUP_GAP);
    }
}
