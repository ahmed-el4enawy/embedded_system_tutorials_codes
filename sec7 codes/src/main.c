/*
 * main.c
 *
 *  Created on: Feb 18, 2025
 *  Author: AbdullahDarwish
 */


#include "Gpio.h"
#include "Rcc.h"
#include "Timer.h"
#include "Pwm.h"
#include "Utils.h"

void OnDelayDone(void); /* async callback */

#define Timer_Delay

int main(void) {
    Rcc_Init();
    Rcc_Enable(RCC_GPIOA);
    Rcc_Enable(RCC_GPIOB);
    Rcc_Enable(RCC_TIM2);
    Rcc_Enable(RCC_TIM3);

    Gpio_Init(GPIO_B, 0, GPIO_OUTPUT, GPIO_PUSH_PULL);
    Gpio_Init(GPIO_B, 1, GPIO_OUTPUT, GPIO_PUSH_PULL);
    
    
#ifdef Timer_Delay
    Gpio_WritePin(GPIO_B, 0, 1);
    Timer_DelayMs(TIMER3, 1000);
    Gpio_WritePin(GPIO_B, 0, 0);


    Timer_DelayMsAsync(TIMER3, 1000, OnDelayDone);

    
    Gpio_WritePin(GPIO_B, 1, 1);
    DelayMs(1000);
    Gpio_WritePin(GPIO_B, 1, 0);
#else
    
    Gpio_Init(GPIO_A, 0, GPIO_AF, GPIO_PUSH_PULL);
    Gpio_SetAF(GPIO_A, 0, GPIO_AF1);  // AF1 = TIM2
    // OC Toggle: pin flips every 1 second
    // PSC=15999 → 1kHz
    Timer_OcToggleInit(TIMER2, CH1, 15999 / 3, 1000);


    Pwm_Init(TIMER3, CH2, 159, 1999);   // 16MHz/160=100kHz, 2000/100kHz=20ms=50Hz

    Gpio_Init(GPIO_A, 7, GPIO_AF, GPIO_PUSH_PULL);
    Gpio_SetAF(GPIO_A, 7, GPIO_AF2);


    Pwm_SetDutyPercent(TIMER3, CH2, 20); // 50% duty cycle

    Pwm_Start(TIMER3, CH2);
#endif
    while (1) {
    }


    return 0;
}

void OnDelayDone(void) {
    Gpio_WritePin(GPIO_B, 0, 1);
    DelayMs(1000);
    Gpio_WritePin(GPIO_B, 0, 0);
}
