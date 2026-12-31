#ifndef __APP_BOOT_LOADER_H__
#define __APP_BOOT_LOADER_H__

#include "api_util.h"
#include "api_uart.h"
#include "api_ymodem.h"
#include "api_flash.h"
#include <stdbool.h>

typedef enum {
    BOOT_TYPE_CONSOLE_WAIT,
    BOOT_TYPE_CONSOLE_MENU,
} BOOT_TYPE;

#define BOOT_TIME 3000
#define BOOT_PRINT_INTERVAL 1000
#define BOOT_VERSION "1.00"

#endif