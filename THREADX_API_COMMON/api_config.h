#ifndef __API_CONFIG_H__
#define __API_CONFIG_H__

#include <errno.h>

/* use 설정 */
/* ymodem 사용 설정 */
#define API_YMODEM
/* i2c 사용 설정 */
#define API_I2C
/* uart 사용 설정 */
#define API_UART
/* 쉘 사용 설정 */
#define API_SHELL
/* flash 사용 설정 */
#define API_FLASH

/* ymodem 사용 설정하는 경우 */
#ifdef API_YMODEM
#define API_YMODEM_RX_TIMEOUT 1000 * 10
#define API_YMODEM_NACK_MAX_COUNT 100
#endif

/* start 레벨 사용 설정 */
/* 가장 높은 우선순위, 콘솔 메시지, 메모리 관련 설정 */
#define API_START_LV0
#define API_START_LV1
// #define API_START_LV2
#define API_START_LV3
// #define API_START_THREAD
/* 시작 스레드 우선순위 설정 */
#define API_START_THREAD_PRIORITY 20
/* 시작 스레드 스택 크기 설정 */
#define API_START_THREAD_STACK_SIZE 16384

#ifdef API_UART
#define API_UART_STM32_INTTERUPT
#define API_UART_STM32_DMA

#ifdef API_FLASH
/* stm32 내부 플래시 사용 */
#define API_FLASH_STM32
#ifdef API_FLASH_STM32
/* stm32 시작 주소 */
#define API_FLASH_STM32_START_ADDR  0x08000000UL
/* stm32 끝 주소 */
#define API_FLASH_STM32_END_ADDR    0x08200000UL
/* stm32 뱅크 크기 */
#define API_FLASH_STM32_BANK_SIZE   (1024UL * 1024UL)
/* stm32 섹터 크기 */
#define API_FLASH_STM32_SECTOR_SIZE (128UL * 1024UL)
/* stm32 실제 필요한 정렬 */
#define API_FLASH_STM32_ALLIGN      32UL
/* flash api의 stm32 정렬 최소 허용 */
#define API_FLASH_STM32_ALLIGN_BUF_SIZE      4UL
/* stm32 타임아웃 */
#define API_FLASH_STM32_TIMEOUT 5000
/* stm32 어플 시작 주소 */
#define API_FLASH_APP_ADDRESS 0x08040000UL
#endif
#endif

#endif

#endif