
#include "stm32f4xx.h"
#include "SysClock180MHz.h"
#include "OLED.h"
#include "UART3.h"
#include "HCSR04.h"
#include <stdint.h>
#include <stdio.h>
#define SWITCH_PIN 8U
#define ECHO_PIN 1U
#define READ_INTERVAL_MS 500U
#define ECHO_TIMEOUT_US 30000U
static volatile uint8_t measurement_due = 0U;
static volatile uint8_t echo_state = 0U; // 0 idle, 1 rising, 2 falling
static volatile uint8_t echo_ready = 0U;
static volatile uint16_t rise_time_us = 0U;
static volatile uint16_t echo_width_us = 0U;
static uint16_t trigger_time_us = 0U;
// Configure switch S1 on PC8
static void Switch_Init(void)
{
RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
(void)RCC->AHB1ENR;
GPIOC->MODER &= ~(3UL << (2U * SWITCH_PIN));
GPIOC->PUPDR = (GPIOC->PUPDR & ~(3UL << (2U * SWITCH_PIN))) | (2UL << (2U * SWITCH_PIN));
}
// Request a reading every 500 ms
void SysTick_Handler(void)
{
static uint16_t ms_count = 0U;
if (++ms_count >= READ_INTERVAL_MS) {
ms_count = 0U;
measurement_due = 1U;
}
}
// Measure ECHO using rising and falling edges
void EXTI1_IRQHandler(void)
{
if ((EXTI->PR & (1UL << ECHO_PIN)) != 0U) {
uint16_t now = HCSR04_TimerNowUs();
uint8_t is_high = HCSR04_EchoHigh();
EXTI->PR = 1UL << ECHO_PIN; // Clear interrupt flag
if ((echo_state == 1U) && is_high) {






/*Q4 TIM7 counts once every microsecond. 
EXTI detects when ECHO (rising edge) and (falling edge). 
subtracts the starting timer count from the ending count 
to find the pulse width. */
rise_time_us = now; // Save starting time
echo_state = 2U;









} else if ((echo_state == 2U) && !is_high) {
echo_width_us = (uint16_t)(now - rise_time_us); // Calculate pulse width
echo_state = 0U;
echo_ready = 1U;
}
}
}
static void ShowReading(uint16_t width_us, uint8_t valid)
{
char oled_text[32];
char serial_text[96];
uint8_t inches = (GPIOC->IDR & (1UL << SWITCH_PIN)) ? 1U : 0U;
const char *units = inches ? "in" : "cm";
OLED_Clear();
OLED_Print(0, 0, "CPEG222 Project 6");
if (!valid) {
OLED_Print(2, 0, "Pulse: -- us");
snprintf(oled_text, sizeof(oled_text), "Dist: -- %s", units);
OLED_Print(4, 0, oled_text);
snprintf(serial_text, sizeof(serial_text), "Pulse: timeout us, Distance: out of range %s\r\n", units);
UART3_Send(serial_text);
OLED_Print(6, 0, inches ? "S1: 1 inches" : "S1: 0 cm");
return;
}





// 7. Convert pulse width into distance
float distance = inches ? (float)width_us / 148.1f : (float)width_us / 58.0f;

//343(5967*10^-6)
//      /             = 102.33 cm
// divided by 2

// Round distance to 2 decimal places


//8. max range-4meters
//TIM7 is long enough- it can measure 11.24 meters- the sensor only reaches 4 meters.



uint32_t scaled = (uint32_t)(distance * 100.0f + 0.5f);
snprintf(oled_text, sizeof(oled_text), "Pulse: %u us", (unsigned)width_us);
OLED_Print(2, 0, oled_text);
snprintf(oled_text, sizeof(oled_text), "Dist: %lu.%02lu %s",
(unsigned long)(scaled / 100U),
(unsigned long)(scaled % 100U), units);
OLED_Print(4, 0, oled_text);
OLED_Print(6, 0, inches ? "S1: 1 inches" : "S1: 0 cm");
snprintf(serial_text, sizeof(serial_text),
"Pulse: %u us, Distance: %lu.%02lu %s\r\n",
(unsigned)width_us,
(unsigned long)(scaled / 100U),
(unsigned long)(scaled % 100U), units);
UART3_Send(serial_text);
}
int main(void)//Q5 systick
{
SCB->CPACR |= (0xFUL << 20U);
__DSB();
__ISB();
SystemClock_Config();
SystemCoreClockUpdate();
OLED_Init();
UART3_Init();
HCSR04_Init();
Switch_Init();
OLED_Clear();
OLED_Print(0, 0, "CPEG222 Project 6");
OLED_Print(3, 0, "Starting...");
UART3_Send("CPEG222 Project 6 - Ultrasonic Range Finder\r\n");





// Q5 Configure SysTick for 1 ms interrupts
/*SysTick controls how often we measure distance.
 I divide the 180 MHz clock by 1,000 to get an interrupt every millisecond. 
 After 500 interrupts, the program starts another measurement. 
*/
if (SysTick_Config(SystemCoreClock / 1000U) != 0U) {
while (1) { }
}









NVIC_SetPriority(SysTick_IRQn, 3U);
while (1) {
if (echo_ready) {
uint16_t width;
__disable_irq();
width = echo_width_us;
echo_ready = 0U;
__enable_irq();
ShowReading(width, (width >= 100U && width <= 26000U));
}
if ((echo_state != 0U) &&
((uint16_t)(HCSR04_TimerNowUs() - trigger_time_us) >= ECHO_TIMEOUT_US)) {
echo_state = 0U;
ShowReading(0U, 0U);
}
if (measurement_due && (echo_state == 0U) && !echo_ready) {
measurement_due = 0U;
echo_ready = 0U;
echo_state = 1U;
HCSR04_Trigger();
trigger_time_us = HCSR04_TimerNowUs();
}
}
}
