#ifndef __API_UART_H__
#define __API_UART_H__

#include "api_config.h"
#include "api_ring.h"
#include "api_util.h"
#include "api_linked_list.h"
#include "usart.h"
#include "tx_api.h"

#ifdef API_UART

#define STDOUT_BUF_SIZE 512
#define UART_EVENT_TIMEOUT 10 * 1000

typedef struct uart_operation_t uart_operation_t;
typedef struct uart_handle_t uart_handle_t;

typedef enum {
    UART_BIT7, /*!< 패리티 포함 7비트 */
    UART_BIT8, /*!< 패리티 포함 8비트 */
    UART_BIT9, /*!< 패리티 포함 9비트 */
} UART_BIT;

typedef enum {
    UART_STOPB_1,   /*<! 스탑비트 1 */
    UART_STOPB_2,   /*<! 스탑비트 2 */
} UART_STOP_BIT;

typedef enum {
    UART_PAR_DISABLE,   /*<! 패리티 비활성 */
    UART_PAR_EVEN,      /*<! 패리티 활성 */
    UART_PAR_ODD,       /*<! 패리티 홀수 */
} UART_PARITY;

typedef struct {
    uint32_t baud_rate;      /*!< 바우드 레이트 */
    UART_BIT bit;            /*!< 비트 */
    UART_STOP_BIT stop_bit;  /*!< 스탑 비트 */
    UART_PARITY parity;      /*!< 패리티 */
} uart_config_t;


struct uart_handle_t {
    void *ops_arg;          /*!< uart 핸들 operation argument */
    uart_operation_t *ops;  /*!< operation 함수 */
    linked_node_t node;     /*!< 연결리스트 등록을 위한 노드 */
    TX_MUTEX mutex;         /*!< 뮤텍스 */
};

struct uart_operation_t {
    int (*func_init)(void *ops_arg, uart_handle_t *parent);             /*!< 초기화 함수 */
    int (*func_reset)(void *ops_arg);                                   /*!< 리셋 함수 */
    int (*func_set_config)(void *ops_arg, uart_config_t *config);       /*!< 설정 함수 */
    int (*func_get_config)(void *ops_arg, uart_config_t *config);       /*!< 설정 가져오는 함수 */
    int (*func_send)(void *ops_arg, uint8_t *buf, uint32_t buf_size);   /*!< 전송 함수 */
    int (*func_receive)(void *ops_arg, uint8_t *buf, uint32_t buf_size);/*!< 수신 함수 */
    int (*func_ioctl)(void *ops_arg, uint32_t cmd, void *arg);
};

#if (defined(API_UART_STM32_INTTERUPT) || defined(API_UART_STM32_DMA))
typedef enum {
    UART_EVT_FIN = (1 << 0),    /*!< uart 전송 완료 플래그 */
    UART_EVT_ERR = (1 << 1),    /*!< uart 에러 플래그 */
} UART_EVT;

typedef struct {
    UART_HandleTypeDef *handle; /*!< uart hal 핸들 */
    uint8_t *buf;               /*!< uart 버퍼 크기 */
    uint32_t buf_size;          /*!< uart 버퍼 크기 */
} uart_stm32_arg_t;

typedef struct {
    uart_handle_t *parent;      /*!< parent 핸들 */
    uart_stm32_arg_t arg;       /*!< stm32 argument */
    ring_buf_t ring;            /*!< 링 버퍼 핸들 */
    TX_EVENT_FLAGS_GROUP evt;   /*!< 이벤트 핸들  */
    int err;                    /*!< 에러 */
} uart_stm32_handle_t;

/**
 * @brief uart 링 버퍼를 sdram 영역에 할당한다.
 * 
 * @param name uart 이름
 * @param hal_handle hal uart 핸들 huartx
 * @param rx_buf_size uart 링 수신 버퍼 크기
 * @param section 버퍼가 선언될 섹션
 */
#define UART_STM32_DEFINE(name, hal_handle, rx_buf_size, section) \
section uint8_t name ## _buf[rx_buf_size];  \
uart_stm32_handle_t name = {\
    .arg.handle = hal_handle, \
    .arg.buf = name ## _buf, \
    .arg.buf_size = rx_buf_size, \
};

#endif

#ifdef API_UART_STM32_INTTERUPT
extern uart_operation_t uart_stm32_int_ops;
#endif

#ifdef API_UART_STM32_DMA
extern uart_operation_t uart_stm32_dma_ops;
#endif

extern uart_handle_t *console;

/**
 * @brief uart를 초기화한다.
 * 
 * @param ops operation 함수 핸들
 * @param ops_arg operation 함수에서 사용할 인자
 * 
 * @return errrno, 성공 시 1
 */
int uart_init(uart_handle_t *handle, uart_operation_t *ops, void *ops_arg);
/**
 * @brief uart를 초기화한다.
 * 
 * @param handle uart 핸들
 * 
 * @return errrno, 성공 시 1
 */
int uart_set_console(uart_handle_t *handle);
/**
 * @brief uart를 리셋한다.
 * 
 * @param handle uart 핸들
 * 
 * @return errrno, 성공 시 1
 */
int uart_reset(uart_handle_t *handle);
/**
 * @brief uart를 설정한다.
 * 
 * @param handle uart 핸들
 * @param config config 구조체
 * 
 * @return errrno, 성공 시 1
 */
int uart_set_config(uart_handle_t *handle, uart_config_t *config);
/**
 * @brief uart를 설정을 가져온다.
 * 
 * @param handle uart 핸들
 * @param config config 구조체
 * 
 * @return errrno, 성공 시 1
 */
int uart_get_config(uart_handle_t *handle, uart_config_t *config);
/**
 * @brief uart 링 버퍼에 쌓인 값을 가져온다.
 * 
 * @param handle uart 핸들
 * @param buf 복사될 버퍼
 * @param buf_size 버퍼 크기
 * 
 * @return errrno, 수신 크기
 */
int uart_receive(uart_handle_t *handle, uint8_t *buf, uint32_t buf_size);
/**
 * @brief uart 링 버퍼에 쌓인 값을 가져온다.
 * 
 * @param handle uart 핸들
 * @param buf 복사될 버퍼
 * @param buf_size 버퍼 크기
 * 
 * @return errrno, 수신 크기
 */
int uart_send(uart_handle_t *handle, uint8_t *buf, uint32_t buf_size);
/**
 * @brief uart ioctl 함수
 * 
 * @param handle uart 핸들
 * @param cmd ioctl 커맨드
 * @param arg ioctl 아규먼트
 * 
 * @return errrno, 수신 크기
 */
int uart_ioctl(uart_handle_t *handle, uint32_t cmd, void *arg);
/**
 * @brief 뮤텍스 적용된 uart print 함수
 */
#define printk(fmt, ...) \
({ \
    int __r = 0; \
    if (console != NULL) { \
        if (tx_mutex_get(&console->mutex, TX_WAIT_FOREVER) == TX_SUCCESS) { \
            printf(fmt, ##__VA_ARGS__); \
            tx_mutex_put(&console->mutex); \
            __r = 1; \
        } else { \
            __r = -EIO; \
        } \
    } else { \
        __r = -ENODEV; \
    } \
    __r; \
})
#endif
#endif