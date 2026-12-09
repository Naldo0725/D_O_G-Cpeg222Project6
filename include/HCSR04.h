#ifndef HCSR04_H
#define HCSR04_H

#include <stdint.h>

// Uses PE3 (TRIG), PG1 (ECHO/EXTI1), and TIM7 (1 MHz free-running).
void HCSR04_Init(void);
void HCSR04_Trigger(void);
void delay_us(uint16_t microseconds);
uint16_t HCSR04_TimerNowUs(void);
uint8_t HCSR04_EchoHigh(void);

#endif
