#include "usart.h"
#include <stdio.h>

int __io_putchar(int ch)
{
    if (HAL_UART_Transmit(&huart1, (uint8_t*)&ch, 1, 100) != HAL_OK)
    {
        return EOF;
    }

    return ch;
}