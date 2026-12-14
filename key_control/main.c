/*
 * main.c - minimal entry point for the key-controlled LED / buzzer demo
 * Fire "Zhizhe" (Guide) board, STM32F103VET6
 *
 * Only key control runs here: nothing starts by itself.
 *     K1 (PA0)  : press once = 7-color LED cycle, press again = stop
 *     K2 (PC13) : press once = alarm pattern, press again = stop
 *
 * If your existing main.c already does something else, keep it and only
 * replace the auto-running part with APP_KEY_Init() + APP_KEY_Task().
 */

#include "stm32f10x.h"
#include "app_key.h"

int main(void)
{
    APP_KEY_Init();

    while (1) {
        APP_KEY_Task();
    }
}
