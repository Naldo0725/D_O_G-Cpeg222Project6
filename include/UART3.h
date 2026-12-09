#ifndef UART3_H
#define UART3_H

// USART3 uses PD8 TX / PD9 RX, 115200 baud.
void UART3_Init(void);
void UART3_Send(const char *text);

#endif
