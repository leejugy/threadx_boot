#ifndef __API_FLASH_H__
#define __API_FLASH_H__

#include "stm32h7xx_hal.h"
#include "api_config.h"
#include "api_util.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#ifdef API_FLASH
typedef enum {
    FLASH_SEQENTAIL_IDLE,
    FLASH_SEQENTAIL_START,
} FLASH_SEQENTAIL_OPERATION;


typedef struct {
    int (*flash_init)(void *ops_arg);
    int (*flash_write)(void *ops_arg, uint32_t address, uint8_t *buf, uint32_t buf_size);
    int (*flash_read)(void *ops_arg, uint32_t address, uint8_t *buf, uint32_t buf_size);
    int (*flash_erase)(void *ops_arg, uint32_t address);
} flash_operation_t;

typedef struct {
    void *ops_arg;
    flash_operation_t *ops;
    uint32_t sector_size;
    uint32_t sector_remain;
    uint32_t allign;
    TX_MUTEX mutex;    
    FLASH_SEQENTAIL_OPERATION w_step;
} flash_t;

typedef enum {
    FLASH_STM32_END = (1 << 0),
    FLASH_STM32_ERR = (1 << 1),
} FLASH_STM32_EVENT;

typedef struct {
    uint32_t start_address;
    uint32_t end_address;
    TX_EVENT_FLAGS_GROUP evt;
    bool fault;
} flash_stm32_t;

extern flash_operation_t flash_stm32_ops;
extern flash_t flash_stm32_internal;

int flash_init(flash_t *flash, flash_operation_t *ops, void *ops_arg);
int flash_write(flash_t *flash, uint32_t address, uint8_t *buf, uint32_t buf_size);
int flash_read(flash_t *flash, uint32_t address, uint8_t *buf, uint32_t buf_size);
int flash_erase(flash_t *flash, uint32_t address);
int flash_sequential_write(flash_t *flash, uint32_t *address, uint8_t *buf, uint32_t buf_size);
int flash_sequential_write_end(flash_t *flash);
int flash_stm32_internal_init(void);
#endif
#endif