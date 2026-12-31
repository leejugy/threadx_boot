#include "app_boot_loader.h"

static int boot_download_ymodem_conosole_rx(struct ymodem_t *y, uint8_t *buf, uint32_t buf_size)
{
    return uart_receive(console, buf, buf_size);
}

static int boot_download_ymodem_conosole_tx(struct ymodem_t *y, uint8_t *buf, uint32_t buf_size)
{
    return uart_send(console, buf, buf_size);
}

static int boot_download_ymodem_conosole_rx_file(struct ymodem_t *y, uint8_t *buf, uint32_t buf_size)
{
    return flash_sequential_write(&flash_stm32_internal, y->arg, buf, buf_size);
}

static int boot_download_ymodem_conosole_tx_file(struct ymodem_t *y, uint8_t *buf, uint32_t buf_size)
{
    int ret = 0;
    uint32_t *address = y->arg;

    ret = flash_read(&flash_stm32_internal, *address, buf, buf_size);
    *address += ret;
    return ret;
}

static void boot_download_ymodem_console()
{
    uint32_t app_address = API_FLASH_APP_ADDRESS;

    ymodem_rx_t ymodem_rx = {
        .rx = boot_download_ymodem_conosole_rx,
        .tx = boot_download_ymodem_conosole_tx,
        .rx_file = boot_download_ymodem_conosole_rx_file,
        .arg = &app_address
    };

    ymodem_t ymodem = {
        0,
    };

    int ret = ymodem_recv_start(&ymodem, &ymodem_rx);
    if (ret < 0) {
        printk("fail to receive ymodem - %s\r\n", strerror(-ret));
    }
}

static bool boot_detect_app()
{
    volatile uint32_t *address = (void *)API_FLASH_APP_ADDRESS + 4;

    if (((*address) & 0xff000000) == 0x08000000) {
        return true;
    }
    return false;
}

static void boot_print_info()
{
    printk("\r\n============================================\r\n");
    printk("Boot Loader : " BOOT_VERSION "\r\n");
    printk("App Address : 0x%08lx\r\n", API_FLASH_STM32_START_ADDR);
    printk("App Detect  : %s\r\n", 
           boot_detect_app() ? "\x1b[32mV\x1b[0m" : "\x1b[31mX\x1b[0m");
    printk("============================================\r\n");
}

static void boot_print_menu()
{
    printk("\r\n============================================\r\n");
    printk("1 ... Update Program\r\n");
    printk("2 ... Boot Application\r\n");
    printk("============================================\r\n");
}

static void boot_jump_app()
{
    if (!boot_detect_app()) {
        printk("Reset handler is not detect - can't boot\r\n");
        return;
    }

    volatile uint32_t *app_end_stack = (uint32_t *)API_FLASH_APP_ADDRESS;
    const volatile void (*app_reset_handler)(void) = 
            (void *)*((uint32_t *)(API_FLASH_APP_ADDRESS + 4));
    uint32_t i = 0;
    /* 캐시 비활성 */
    SCB_InvalidateDCache();
    SCB_DisableDCache();
    SCB_DisableICache();
    /* nvic 비활성 */
    for (; i < (sizeof(NVIC->ICER) / sizeof(uint32_t)); i++) {
        NVIC->ICER[i] = 0xFFFFFFFFU;
        NVIC->ICPR[i] = 0xFFFFFFFFU;
    }
    /* SysTick 정지 */
    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL  = 0;
    HAL_DeInit();
    /* psp -> msp */
    __set_CONTROL(0U);
    __set_MSP(*app_end_stack);
    /* 베리어 */
    __DSB();
    __ISB();
    __DMB();
    /* 앱 리셋 핸들러로 점프 */
    app_reset_handler();
}

static void boot_console_wait(BOOT_TYPE *type, uint32_t *boot_time)
{
    uint8_t buf[256] = {
        0,
    };
    static uint32_t pr_remian_time = 0;
    int ret = 0;
    int i = 0;

    ret = uart_receive(console, buf, sizeof(buf));
    if (ret < 0) {
        return;
    }

    for(; i < ret; i++) {
        if (buf[i] == '\r' || buf[i] =='\n') {
            boot_print_menu();
            *type = BOOT_TYPE_CONSOLE_MENU;
        }
    }

    if (check_expired(boot_time, BOOT_TIME)) {
        boot_jump_app();
    }

    if (check_expired(&pr_remian_time, BOOT_PRINT_INTERVAL)) {
        printk("boot start at ... %ld\r", 
               (BOOT_TIME + *boot_time - tx_time_get()) / 1000);
    }
}

static void boot_console_menu()
{
    uint8_t buf[256] = {
        0,
    };
    int ret = 0;
    int i = 0;

    ret = uart_receive(console, buf, sizeof(buf));
    if (ret < 0) {
        return;
    }

    for(; i < ret; i++) {
        if (buf[i] == '\r' || buf[i] =='\n') {
            boot_print_menu();
        } else if (buf[i] == '1') {
            boot_download_ymodem_console();
        } else if (buf[i] == '2') {
            boot_jump_app();
        }
    }
}

__attribute__((always_inline)) static inline void boot_process(BOOT_TYPE *type, uint32_t *boot_time)
{
    switch (*type) {
    case BOOT_TYPE_CONSOLE_WAIT:
        boot_console_wait(type, boot_time);
        break;

    case BOOT_TYPE_CONSOLE_MENU:
        boot_console_menu();
        break;
    }
}

static void boot_logic()
{
    BOOT_TYPE type = BOOT_TYPE_CONSOLE_WAIT;
    uint32_t boot_time = tx_time_get();
    boot_print_info();

    while (1) {
        boot_process(&type, &boot_time);
        tx_thread_sleep(1);
    }
}

void after_func_register_boot_loader()
{
    start_register_after_work_thread(boot_logic);
}
INIT_LV3_REIGSTER(after_func_register_boot_loader);