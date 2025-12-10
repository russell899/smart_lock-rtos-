#ifndef __USART2_H
#define __USART2_H

#include "stm32f10x.h"

void USART2_Init(uint32_t baudrate);
void USART2_SendData(uint8_t data);
uint8_t USART2_ReceiveData(void);
void USART_ClearRxBuffer(USART_TypeDef *USARTx);

#endif
