/*
 * app_key.c - K1 -> bsp_led (RGB), K2 -> beeper, both toggle style
 * Fire "Zhizhe" (Guide) board, STM32F103VET6.  NO main() in this file.
 *
 *   K1 (PA0)  : press once = 7-color LED cycle starts (500 ms per color)
 *               press again = stop, LED off at once
 *   K2 (PC13) : press once = alarm pattern starts and repeats
 *               press again = stop at once
 *
 * Nothing runs at power-on: both outputs wait for the first key press.
 *
 * Key handling is a 20 ms sampled state machine, not a wait-for-release
 * loop. That is what makes the second press land immediately even while
 * the buzzer is in the middle of a 2 s long beep, and it keeps the two keys
 * independent of each other.
 *
 * It only calls public functions of bsp_led / beeper:
 *   bsp_led.h : LED_GPIO_Config(), LED_NextColor(), LED_SetColor(),
 *               LED_Delay_ms()
 *   beeper.h  : BEEP_Init(), BEEP_On(), BEEP_Off()
 *
 * Keys (Fire Zhizhe schematic): the other side of each key goes to 3V3,
 * so a pressed key reads HIGH; no external pull-down -> GPIO_Mode_IPD.
 *
 * Pure ASCII, safe with any Keil editor encoding.
 */

#include "app_key.h"
#include "bsp_led.h"
#include "beeper.h"

#define KEY1_PORT           GPIOA
#define KEY1_CLK            RCC_APB2Periph_GPIOA
#define KEY1_PIN            GPIO_Pin_0

#define KEY2_PORT           GPIOC
#define KEY2_CLK            RCC_APB2Periph_GPIOC
#define KEY2_PIN            GPIO_Pin_13

#define KEY1_DOWN           (GPIO_ReadInputDataBit(KEY1_PORT, KEY1_PIN) == 1)
#define KEY2_DOWN           (GPIO_ReadInputDataBit(KEY2_PORT, KEY2_PIN) == 1)

#define LOOP_TICK_MS        20      /* task period */
#define KEY_DEBOUNCE_TICKS  2       /* 2 x 20 ms = 40 ms debounce */
#define COLOR_HOLD_MS       500     /* one color per 500 ms */

/* 1 = the alarm pattern repeats until K2 is pressed again
   0 = the pattern plays 3 rounds and stops by itself (old behaviour) */
#define BEEP_REPEAT_FOREVER 1

/* ---- buzzer pattern: three short, three long, three short ---- */
typedef struct {
    uint16_t on_ms;     /* buzzer on time */
    uint16_t off_ms;    /* silence after it */
} BEEP_STEP;

static const BEEP_STEP BEEP_STEPS[9] = {
    {150,  150},        /* short 1 */
    {150,  150},        /* short 2 */
    {150,  150},        /* short 3 */
    {2000, 500},        /* long 1 */
    {2000, 500},        /* long 2 */
    {2000, 150},        /* long 3 */
    {150,  150},        /* short 4 */
    {150,  150},        /* short 5 */
    {150,  1000}        /* short 6 + group gap */
};

#define BEEP_STEP_COUNT     9
#define BEEP_ROUNDS         3

/* ---- key state ---- */
typedef struct {
    uint8_t stable;     /* debounced level: 1 = down */
    uint8_t count;      /* samples that disagree with stable */
    uint8_t fired;      /* 1 = this press was already reported */
} KEY_STATE;

static KEY_STATE s_key1;
static KEY_STATE s_key2;

/* ---- output state ---- */
static uint8_t  s_led_on   = 0;     /* 1 = LED cycle running */
static uint16_t s_led_tick = 0;

static uint8_t  s_beep_on      = 0; /* 1 = buzzer switched on by the user */
static uint8_t  s_beep_step    = 0;
static uint8_t  s_beep_round   = 0;
static uint8_t  s_beep_phase_on = 0;
static uint16_t s_beep_left    = 0;

static void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(KEY2_CLK, ENABLE);

    /* Pressed = HIGH, so pull the pin down and read the level */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;

    GPIO_InitStructure.GPIO_Pin = KEY1_PIN;
    GPIO_Init(KEY1_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = KEY2_PIN;
    GPIO_Init(KEY2_PORT, &GPIO_InitStructure);
}

/*
 * Sample one key. Returns 1 exactly once per press (on the falling edge of
 * "not pressed -> pressed" after debounce) and never blocks.
 */
static uint8_t KEY_Scan(KEY_STATE *k, uint8_t down)
{
    uint8_t level;

    level = (down != 0) ? 1 : 0;

    if (level != k->stable) {
        k->count++;
        if (k->count >= KEY_DEBOUNCE_TICKS) {
            k->stable = level;
            k->count  = 0;
            if (level != 0) {
                if (k->fired == 0) {        /* new press */
                    k->fired = 1;
                    return 1;
                }
            } else {
                k->fired = 0;               /* released, ready for next press */
            }
        }
    } else {
        k->count = 0;
    }

    return 0;
}

/* ---- buzzer step machine (non-blocking) ---- */
static void BEEP_SeqStart(void)
{
    s_beep_on       = 1;
    s_beep_step     = 0;
    s_beep_round    = 0;
    s_beep_phase_on = 1;
    s_beep_left     = BEEP_STEPS[0].on_ms;
    BEEP_On();
}

static void BEEP_SeqStop(void)
{
    s_beep_on       = 0;
    s_beep_phase_on = 0;
    s_beep_left     = 0;
    s_beep_step     = 0;
    s_beep_round    = 0;
    BEEP_Off();
}

/* Advance the pattern by dt milliseconds; call it once per loop tick */
static void BEEP_SeqTick(uint16_t dt)
{
    if (s_beep_on == 0) {
        return;
    }

    if (s_beep_left > dt) {
        s_beep_left = (uint16_t)(s_beep_left - dt);
        return;
    }

    if (s_beep_phase_on != 0) {
        /* end of a beep -> switch to the gap */
        BEEP_Off();
        s_beep_phase_on = 0;
        s_beep_left = BEEP_STEPS[s_beep_step].off_ms;
        return;
    }

    /* end of a gap -> move to the next step */
    s_beep_step++;
    if (s_beep_step >= BEEP_STEP_COUNT) {
        s_beep_step = 0;
        s_beep_round++;
        if (s_beep_round >= BEEP_ROUNDS) {
#if (BEEP_REPEAT_FOREVER == 0)
            BEEP_SeqStop();                 /* old behaviour: stop by itself */
            return;
#else
            s_beep_round = 0;               /* keep repeating until K2 again */
#endif
        }
    }

    s_beep_phase_on = 1;
    s_beep_left = BEEP_STEPS[s_beep_step].on_ms;
    BEEP_On();
}

void APP_KEY_Init(void)
{
    LED_GPIO_Config();      /* PB5 / PB0 / PB1, all off */
    BEEP_Init();            /* PA8, stays silent */
    KEY_GPIO_Config();      /* PA0 / PC13 */

    s_key1.stable = 0;
    s_key1.count  = 0;
    s_key1.fired  = 0;
    s_key2.stable = 0;
    s_key2.count  = 0;
    s_key2.fired  = 0;

    s_led_on   = 0;         /* do not start anything at power-on */
    s_led_tick = 0;

    BEEP_SeqStop();         /* make sure the buzzer is quiet at power-on */
}

void APP_KEY_Task(void)
{
    /* K1: press once to start the color cycle, press again to stop */
    if (KEY_Scan(&s_key1, KEY1_DOWN)) {
        if (s_led_on == 0) {
            s_led_on   = 1;
            s_led_tick = 0;
            LED_NextColor();                /* show a color at once */
        } else {
            s_led_on = 0;
            s_led_tick = 0;
            LED_SetColor(0, 0, 0);          /* all channels off */
        }
    }

    /* K2: press once to start the alarm, press again to stop it */
    if (KEY_Scan(&s_key2, KEY2_DOWN)) {
        if (s_beep_on != 0) {
            BEEP_SeqStop();
        } else {
            BEEP_SeqStart();
        }
    }

    /* buzzer timing */
    BEEP_SeqTick(LOOP_TICK_MS);

    /* advance the LED color every COLOR_HOLD_MS, no timer needed */
    if (s_led_on != 0) {
        s_led_tick = (uint16_t)(s_led_tick + LOOP_TICK_MS);
        if (s_led_tick >= COLOR_HOLD_MS) {
            s_led_tick = 0;
            LED_NextColor();
        }
    }

    LED_Delay_ms(LOOP_TICK_MS);             /* this is the 20 ms tick */
}
