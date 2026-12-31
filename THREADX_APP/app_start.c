#include "app_start.h"
#include "api_uart.h"

uart_handle_t uart1_handle = {
    0,
};
UART_STM32_DEFINE(stm32_uart1, &huart1, 4096, API_SRAM1_SECTION_BSS);

void uart1_init()
{
    uart_init(&uart1_handle, &uart_stm32_dma_ops, &stm32_uart1);
    uart_set_console(&uart1_handle);
}
INIT_LV0_REIGSTER(uart1_init);