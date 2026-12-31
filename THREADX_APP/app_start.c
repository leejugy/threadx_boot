#include "app_start.h"
#include "api_uart.h"

uart_handle_t uart1_handle = {
    0,
};
UART_STM32_DEFINE(stm32_uart1, &huart1, 64, API_SRAM1_SECTION);

void uart1_init()
{
    uart_init(&uart1_handle, &uart_stm32_dma_ops, &stm32_uart1);
    uart_set_console(&uart1_handle);
}
INIT_LV0_REIGSTER(uart1_init);

void after_start()
{
    uint8_t buf[256] = {
        0,
    };
    int ret = 0;

    while (1) {
        ret = uart_receive(&uart1_handle, buf, sizeof(buf));
        if (ret < 0) {
            return;
        }

        if (ret > 0) {
            printk("%s\r\n", buf);
            memset(buf, 0, ret);
        }
        tx_thread_sleep(1);
    }
}

void after_func_register()
{
    start_register_after_work_thread(after_start);
}
INIT_LV3_REIGSTER(after_func_register);