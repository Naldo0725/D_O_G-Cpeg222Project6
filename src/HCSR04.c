#include "stm32f4xx.h"
#include "HCSR04.h"
#include <stdint.h>
/*
2. Which pins and peripherals does the HC-SR04 use?
PE3 sends the trigger, 
PG1 receives the ECHO signal,
TIM7 measures time, 
EXTI1 detects signal changes.
*/
#define TRIG_PIN 3U  
#define ECHO_PIN 1U  


//
static uint32_t APB1_Divider(void)
{
    uint32_t bits = (RCC->CFGR >> 10U) & 7U;
    return (bits < 4U) ? 1U : (1UL << (bits - 3U));
}

void HCSR04_Init(void)//
{
uint32_t div = APB1_Divider();
uint32_t timer_clock = SystemCoreClock / div;
if (div != 1U) {
timer_clock *= 2U; // STM32 timers use 2*PCLK1 if APB1 divider > 1.
}
RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOGEN;
RCC->APB1ENR |= RCC_APB1ENR_TIM7EN;
RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
(void)RCC->AHB1ENR;

// PE3 trigger: push-pull output, start LOW.
GPIOE->MODER = (GPIOE->MODER & ~(3UL << (2U * TRIG_PIN)))
                   | (1UL << (2U * TRIG_PIN));
GPIOE->OTYPER &= ~(1UL << TRIG_PIN);
GPIOE->BSRR = 1UL << (TRIG_PIN + 16U);

// PG1 echo: digital input.
GPIOG->MODER &= ~(3UL << (2U * ECHO_PIN));
GPIOG->PUPDR &= ~(3UL << (2U * ECHO_PIN));

// TIM7 continuously counts from 0..65535 at 1 count per microsecond.
// With Project 5's 180 MHz configuration: APB1=45 MHz, TIM7=90 MHz,
// prescaler PSC=89 => 1 MHz timer counter.
TIM7->CR1 = 0U;
TIM7->PSC = timer_clock / 1000000U - 1U;
TIM7->ARR = 0xFFFFU;
TIM7->EGR = TIM_EGR_UG;
TIM7->SR = 0U;
TIM7->CNT = 0U;
TIM7->CR1 = TIM_CR1_CEN;
// EXTI line 1 must be connected to Port G (port code 6).
SYSCFG->EXTICR[0] = (SYSCFG->EXTICR[0] & ~(15UL << 4U))
| (6UL << 4U);
EXTI->RTSR |= 1UL << ECHO_PIN;  // Rising ECHO edge.
EXTI->FTSR |= 1UL << ECHO_PIN;  // Falling ECHO edge.
EXTI->PR = 1UL << ECHO_PIN;    // Clear any pending request.
EXTI->IMR |= 1UL << ECHO_PIN;
NVIC_SetPriority(EXTI1_IRQn, 2U);
NVIC_EnableIRQ(EXTI1_IRQn);
}

uint16_t HCSR04_TimerNowUs(void)
{
    return (uint16_t)TIM7->CNT;
}
uint8_t HCSR04_EchoHigh(void)
{
return (GPIOG->IDR & (1UL << ECHO_PIN)) ? 1U : 0U;
}
void delay_us(uint16_t microseconds)
{
    uint16_t start = HCSR04_TimerNowUs();
    // Unsigned 16-bit subtraction correctly handles one TIM7 rollover.
    while ((uint16_t)(HCSR04_TimerNowUs() - start) < microseconds) { }
}
/*
3.
TRIG needs a 10 micro second HIGH pulse. 
ECHO produces a HIGH pulse whose duration represents the sound's round-trip time.
*/
void HCSR04_Trigger(void)
{
// Low at least 2 , then high for 10 , then back low.
GPIOE->BSRR = 1UL << (TRIG_PIN + 16U);
delay_us(2U);
GPIOE->BSRR = 1UL << TRIG_PIN;
delay_us(10U);
GPIOE->BSRR = 1UL << (TRIG_PIN + 16U);
}
//