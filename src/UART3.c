#include "stm32f4xx.h"
#include "UART3.h"
#include <stdint.h>
#define UART_BAUD 115200UL
static uint32_t APB1_Divider(void)
{
    uint32_t bits = (RCC->CFGR >> 10U) & 7U;
    return (bits < 4U) ? 1U : (1UL << (bits - 3U));
}
void UART3_Init(void)
{
    uint32_t pclk1 = SystemCoreClock / APB1_Divider();

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;
    (void)RCC->AHB1ENR;

    // PD8 = USART3_TX, PD9 = USART3_RX, alternate function AF7.
    GPIOD->MODER &= ~((3UL << 16U) | (3UL << 18U));
    GPIOD->MODER |= (2UL << 16U) | (2UL << 18U);
    GPIOD->AFR[1] &= ~((15UL << 0U) | (15UL << 4U));
    GPIOD->AFR[1] |= (7UL << 0U) | (7UL << 4U);

    USART3->CR1 = 0U;
    USART3->CR2 = 0U;
    USART3->CR3 = 0U;
    // USART mantissa/fraction encoding: BRR approximately PCLK1 / baud.
    USART3->BRR = (pclk1 + UART_BAUD / 2U) / UART_BAUD;
    USART3->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}
void UART3_Send(const char *text)
{
    while (*text != '\0') {
        while ((USART3->SR & USART_SR_TXE) == 0U) { }
        USART3->DR = (uint8_t)*text++;
    }
}
