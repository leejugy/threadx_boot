#include "api_uart.h"
#include "api_util.h"

#ifdef API_UART

linked_list_t uart_list = {
    0,
};
uart_handle_t *console = NULL;

API_SRAM1_SECTION static char stdout_buf[STDOUT_BUF_SIZE];

int uart_init(uart_handle_t *handle, uart_operation_t *ops, void *ops_arg)
{
    if (handle == NULL) {
        return -EINVAL;
    }

    if (ops == NULL || ops_arg == NULL) {
        return -EINVAL;
    }
   
    if (ops->func_init == NULL) {
        return -ENOTSUP;
    }

    int ret = 0;
    /* ops 핸들 등록 */
    handle->ops = ops;
    handle->ops_arg = ops_arg;
    /* uart 뮤텍스 만들기 */
    ret = tx_mutex_create(&handle->mutex, "m", TX_INHERIT);
    if (ret != TX_SUCCESS) {
        return tx_convert_errno(ret);
    }
    /* 뮤텍스 획득 */
    tx_mutex_get(&handle->mutex, TX_WAIT_FOREVER);
    /* uart 연결 리스트에 노드 추가, ISR/list 탐색에서 검색 시 사용 */
    linked_list_add_to_head(&uart_list, &handle->node, handle, sizeof(*handle));
    /* 초기화 함수 실행 */
    ret = ops->func_init(handle->ops_arg, handle);
    if (ret < 0) {
        /* 초기화 실패 시 연결리스트에서 제거 */
        linked_list_remove_from_tail(&uart_list, &handle->node);
        goto out;
    }
out:
    /* 뮤텍스 해제 */
    tx_mutex_put(&handle->mutex);
    return ret;
}

int uart_set_console(uart_handle_t *handle)
{
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 콘솔 핸들을 지정 */
    console = handle;
    /* stdout 버퍼 초기화 */
    memset(stdout_buf, 0, sizeof(stdout_buf));
    /* stdout 버퍼 설정, 기본 stdout 버퍼는 dma 사용 불가능, 개행 문자/버퍼 가득찼을 때만 flush */
    setvbuf(stdout, stdout_buf, _IOLBF, sizeof(stdout_buf));
    /* 성공 반환 */ 
    return 1;
}

int uart_reset(uart_handle_t *handle)
{
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 핸들 가져오기 */
    uart_operation_t *ops = handle->ops;
    int ret = 0;

    if (ops == NULL) {
        return -ENODEV;
    }
    /* 리셋 함수 등록 체크 */
    if (ops->func_reset == NULL) {
        return -ENOTSUP;
    }
    /* 뮤텍스 획득 */
    tx_mutex_get(&handle->mutex, TX_WAIT_FOREVER);
    /* 리셋 함수 실행 */
    ret = ops->func_reset(handle->ops_arg);
    /* 뮤텍스 해제 */
    tx_mutex_put(&handle->mutex);
    /* 리턴 값 반환 */
    return ret;
}

int uart_set_config(uart_handle_t *handle, uart_config_t *config)
{
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 핸들 가져오기 */
    uart_operation_t *ops = handle->ops;
    int ret = 0;

    if (ops == NULL) {
        return -ENODEV;
    }
    /* 설정 함수 등록 체크 */
    if (ops->func_set_config == NULL) {
        return -ENOTSUP;
    }
    /* 뮤텍스 획득 */
    tx_mutex_get(&handle->mutex, TX_WAIT_FOREVER);
    /* uart 설정 */
    ret = ops->func_set_config(handle->ops_arg, config);
    /* 뮤텍스 해제 */
    tx_mutex_put(&handle->mutex);
    /* 리턴 값 반환 */
    return ret;
}

int uart_get_config(uart_handle_t *handle, uart_config_t *config)
{
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 핸들 가져오기 */
    uart_operation_t *ops = handle->ops;
    int ret = 0;

    if (ops == NULL) {
        return -ENODEV;
    }
    /* 설정 함수 등록 체크 */
    if (ops->func_get_config == NULL) {
        return -ENOTSUP;
    }
    /* 뮤텍스 획득 */
    tx_mutex_get(&handle->mutex, TX_WAIT_FOREVER);
    /* uart 설정 가져오기 */
    ret = ops->func_get_config(handle->ops_arg, config);
    tx_mutex_put(&handle->mutex);
    /* 리턴 값 반환 */
    return ret;
}

int uart_receive(uart_handle_t *handle, uint8_t *buf, uint32_t buf_size)
{
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 핸들 가져오기 */
    uart_operation_t *ops = handle->ops;
    int ret = 0;

    if (ops == NULL) {
        return -ENODEV;
    }

    if (ops->func_receive == NULL) {
        return -ENOTSUP;
    }
    /* 뮤텍스 가져오기 */
    tx_mutex_get(&handle->mutex, TX_WAIT_FOREVER);
    /* 수신 함수 실행 */
    ret = ops->func_receive(handle->ops_arg, buf, buf_size);
    /* 뮤텍스 획득 */
    tx_mutex_put(&handle->mutex);
    /* 리턴 값 반환 */
    return ret;
}

int uart_send(uart_handle_t *handle, uint8_t *buf, uint32_t buf_size)
{
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 핸들 가져오기 */
    uart_operation_t *ops = handle->ops;
    int ret = 0;

    if (ops == NULL) {
        return -ENODEV;
    }
    /* 전송함수 등록 체크 */
    if (ops->func_send == NULL) {
        return -ENOTSUP;
    }
    /* 뮤텍스 획득하기 */
    tx_mutex_get(&handle->mutex, TX_WAIT_FOREVER);
    /* 전송 함수 실행 */
    ret = ops->func_send(handle->ops_arg, buf, buf_size);
    /* 뮤텍스 획득 */
    tx_mutex_put(&handle->mutex);
    /* 리턴 값 반환 */
    return ret;
}

int uart_ioctl(uart_handle_t *handle, uint32_t cmd, void *arg)
{
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 핸들 가져오기 */
    uart_operation_t *ops = handle->ops;
    int ret = 0;

    if (ops == NULL) {
        return -ENODEV;
    }
    /* ioctl 등록 체크 */
    if (ops->func_ioctl == NULL) {
        return -ENOTSUP;
    }
    /* 뮤텍스 획득 */
    tx_mutex_get(&handle->mutex, TX_WAIT_FOREVER);
    /* ioctl 함수 실행 */
    ret = ops->func_ioctl(handle->ops_arg, cmd, arg);
    /* 뮤텍스 해제 */
    tx_mutex_put(&handle->mutex);
    /* 리턴 값 반환 */
    return ret;
}

#if (defined(API_UART_STM32_INTTERUPT) || defined(API_UART_STM32_DMA))
int uart_stm32_reset(void *ops_arg)
{
    uart_stm32_handle_t *ut = ops_arg;
    if (ut == NULL) {
        return -EINVAL;
    }
    UART_HandleTypeDef *handle = ut->arg.handle;
    if (handle == NULL) {
        return -EINVAL;
    }
    /* uart 해제 */
    HAL_UART_DeInit(handle);
    /* 인스턴스 가지고 분기 */
    switch ((uint32_t)handle->Instance) {
    case (uint32_t)USART1:
        __HAL_RCC_USART1_FORCE_RESET();
        tx_thread_sleep(1);
        __HAL_RCC_USART1_RELEASE_RESET();
        break;
    
    case (uint32_t)USART2:
        __HAL_RCC_USART2_FORCE_RESET();
        tx_thread_sleep(1);
        __HAL_RCC_USART2_RELEASE_RESET();
        break;

    case (uint32_t)USART3:
        __HAL_RCC_USART3_FORCE_RESET();
        tx_thread_sleep(1);
        __HAL_RCC_USART3_RELEASE_RESET();
        break;

    case (uint32_t)UART4:
        __HAL_RCC_UART4_FORCE_RESET();
        tx_thread_sleep(1);
        __HAL_RCC_UART4_RELEASE_RESET();
        break;

    case (uint32_t)UART5:
        __HAL_RCC_UART5_FORCE_RESET();
        tx_thread_sleep(1);
        __HAL_RCC_UART5_RELEASE_RESET();
        break;

    case (uint32_t)UART7:
        __HAL_RCC_UART7_FORCE_RESET();
        tx_thread_sleep(1);
        __HAL_RCC_UART7_RELEASE_RESET();
        break;

    case (uint32_t)UART8:
        __HAL_RCC_UART8_FORCE_RESET();
        tx_thread_sleep(1);
        __HAL_RCC_UART8_RELEASE_RESET();
        break;

    case (uint32_t)LPUART1:
        __HAL_RCC_LPUART1_FORCE_RESET();
        tx_thread_sleep(1);
        __HAL_RCC_LPUART1_RELEASE_RESET();
        break;

    default:
        /* 알 수 없는 값 에러 */
        return -EINVAL;
    }
    /* 성공 반환 */
    return 1;
}

int uart_stm32_set_config(void *ops_arg, uart_config_t *config)
{
    uart_stm32_handle_t *ut = ops_arg;
    if (ut == NULL) {
        return -EINVAL;
    }
    UART_HandleTypeDef *handle = ut->arg.handle;
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 바우드레이트 가져옴 */
    handle->Init.BaudRate = config->baud_rate;
    /* uart 비트 따라서 설정 분기 */
    switch (config->bit) {
    case UART_BIT7:
        /* 7비트, 패리티 포함 시 6비트 */
        handle->Init.WordLength = UART_WORDLENGTH_7B;
        break;

    case UART_BIT8:
        /* 8비트, 패리티 포함 시 7비트 */
        handle->Init.WordLength = UART_WORDLENGTH_8B;
        break;

    case UART_BIT9:
        /* 9비트, 패리티 포함 시 8비트 */
        handle->Init.WordLength = UART_WORDLENGTH_9B;
        break;
    
    default:
        /* 지원되지 않는 설정 */
        return -ENOTSUP;
    }
    /* 스탑 비트 설정 */
    switch (config->stop_bit) {
    case UART_STOPB_1:
        /* 스탑비트 1비트 */
        handle->Init.StopBits = UART_STOPBITS_1;
        break;

    case UART_STOPB_2:
        /* 스탑비트 2비트 */
        handle->Init.StopBits = UART_STOPBITS_2;
        break;
    
    default:
        /* 지원하지 않는 설정 */
        return -ENOTSUP;
    }
    /* 패리티 설정 */
    switch (config->parity) {
    case UART_PAR_DISABLE:
        /* 패리티 비활성 */
        handle->Init.Parity = UART_PARITY_NONE;
        break;

    case UART_PAR_EVEN:
        /* 패리티 짝수 */
        handle->Init.Parity = UART_PARITY_EVEN;
        break;

    case UART_PAR_ODD:
        /* 패리티 홀수 */
        handle->Init.Parity = UART_PARITY_ODD;
        break;
    
    default:
        /* 지원되지 않는 설정 */
        return -ENOTSUP;
    }
    /* uart 초기화 */
    if (HAL_UART_Init(handle) != HAL_OK) {
        return -EIO;
    }
    /* fifo tx 설정 1/8 */
    if (HAL_UARTEx_SetTxFifoThreshold(handle, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK) {
        return -EIO;
    }
    /* fifo rx 설정 1/8 */
    if (HAL_UARTEx_SetRxFifoThreshold(handle, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK) {
        return -EIO;
    }
    /* fifo모드 비활성 */
    if (HAL_UARTEx_DisableFifoMode(handle) != HAL_OK) {
        return -EIO;
    }
    /* 성공 반환 */
    return 1;
}

int uart_stm32_get_config(void *ops_arg, uart_config_t *config)
{
    uart_stm32_handle_t *ut = ops_arg;
    if (ut == NULL) {
        return -EINVAL;
    }
    UART_HandleTypeDef *handle = ut->arg.handle;
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 바우드 레이트 설정 가져온다. */
    config->baud_rate = handle->Init.BaudRate;
    /* 워드 길이 설정 가져온다 */
    switch (handle->Init.WordLength) {
    case UART_WORDLENGTH_7B:
        config->bit = UART_BIT7;
        break;

    case UART_WORDLENGTH_8B:
        config->bit = UART_BIT8;
        break;

    case UART_WORDLENGTH_9B:
        config->bit = UART_BIT9;
        break;
    
    default:
        return -ENOTSUP;
    }
    /* 스탑비트 설정 가져온다. */
    switch (handle->Init.StopBits) {
    case UART_STOPBITS_1:
        config->stop_bit = UART_STOPB_1;
        break;

    case UART_STOPBITS_2:
        config->stop_bit = UART_STOPB_2;
        break;
    
    default:
        return -ENOTSUP;
    }
    /* 패리티 설정 가져온다. */
    switch (handle->Init.Parity) {
    case UART_PARITY_NONE:
        config->parity = UART_PAR_DISABLE;
        break;

    case UART_PARITY_EVEN:
        config->parity = UART_PAR_EVEN;
        break;

    case UART_PARITY_ODD:
        config->parity = UART_PAR_ODD;
        break;
    
    default:
        return -ENOTSUP;
    }
    return 1;
}

static uart_stm32_handle_t *uart_stm32_search_handle(UART_HandleTypeDef *huart)
{
    linked_node_t *search = uart_list.tail;
    uart_handle_t *handle = NULL;
    uart_stm32_handle_t *ut = NULL;
    /* 연결리스트 탐색 */
    for (; search != NULL; search = search->next) {
        /* 데이터 가져옴 */
        handle = search->data;
        if (handle == NULL) {
            /* 널이면 다음 노드 탐색 */
            continue;
        }
        /* stm32 dma/interrupt 노드가 아닌 경우 */
        if (handle->ops != &uart_stm32_int_ops &&
            handle->ops != &uart_stm32_dma_ops) {
            /* 다음 노드 탐색 */
            continue;
        } 
        /* uart 핸들을 가져온다. */
        ut = handle->ops_arg;
        if (ut == NULL) {
            /* 널이면 다음 노드 탐색 */
            continue;
        }
        /* uart 핸들이 일치하는지 체크 */
        if (ut->arg.handle != huart) {
            /* 다음 노드 탐색 */
            continue;
        }
        /* uart 핸들 반환 */
        return ut;
    }
    /* 널 반환 */
    return NULL;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    uart_stm32_handle_t *ut = uart_stm32_search_handle(huart);
    if (ut == NULL) {
        return;
    }
    /* interrupt인지? */
    if (ut->parent->ops == &uart_stm32_int_ops) {
        /* 인터럽트 초기화 */
        HAL_UART_Receive_IT(ut->arg.handle, ut->arg.buf, ut->arg.buf_size);
    }
    /* dma인지? */
    if (ut->parent->ops == &uart_stm32_dma_ops) {
        /* dma 초기화 */
        HAL_UART_Receive_DMA(ut->arg.handle, ut->arg.buf, ut->arg.buf_size);
    }
}

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    uart_stm32_handle_t *ut = uart_stm32_search_handle(huart);
    if (ut == NULL) {
        return;
    }
    /* 이벤트 플래그, 전송 완료 */
    tx_event_flags_set(&ut->evt, UART_EVT_FIN, TX_OR);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    uart_stm32_handle_t *ut = uart_stm32_search_handle(huart);
    if (ut == NULL) {
        return;
    }
    /* 이벤트 플래그, 에러 */
    tx_event_flags_set(&ut->evt, UART_EVT_ERR, TX_OR);
    /* 에러 코드 저장 */
    ut->err = ut->arg.handle->ErrorCode;
}

int _write(int file, char *ptr, int len)
{
    if (console == NULL) {
        return len;
    }
    /* uart 전송 수행 */
    uart_send(console, (uint8_t *)ptr, len);
    /* 전송 길이 반환 */
    return len;
}
#endif

#ifdef API_UART_STM32_INTTERUPT
int uart_stm32_int_init(void *ops_arg, uart_handle_t *parent)
{
    uart_stm32_handle_t *ut = ops_arg;
    if (ut == NULL) {
        return -EINVAL;
    }
    UART_HandleTypeDef *handle = ut->arg.handle;
    if (handle == NULL) {
        return -EINVAL;
    }
    int ret = 0;
    /* parent 등록 */
    ut->parent = parent;
    /* 이벤트 플래그 생성 */
    ret = tx_event_flags_create(&ut->evt, "e");
    if (ret != TX_SUCCESS) {
        /* threadx err -> errno로 */
        return tx_convert_errno(ret);
    }
    /* 링 버퍼 초기화 */
    ret = ring_init(&ut->ring, ut->arg.buf, ut->arg.buf_size);
    if (ret < 0) {
        return ret;
    }
    /* uart 수신 인터럽트 시작 */
    ret = HAL_UART_Receive_IT(handle, ut->arg.buf, ut->arg.buf_size);
    if (ret != HAL_OK) {
        return -EIO;
    }
    /* 1 반환 */
    return 1;
}

int uart_stm32_int_receive(void *ops_arg, uint8_t *buf, uint32_t buf_size)
{
    uart_stm32_handle_t *ut = ops_arg;
    if (ut == NULL) {
        return -EINVAL;
    }
    UART_HandleTypeDef *handle = ut->arg.handle;
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 링 버퍼 수신 인덱스 계산 */
    int push_idx = handle->RxXferSize - handle->RxXferCount;
    /* 수신 인덱스 설정 */
    ring_set_push_idx(&ut->ring, push_idx);
    /* 링 버퍼 수신 수행 */
    return ring_get_buf(&ut->ring, buf, buf_size);
}

int uart_stm32_int_send(void *ops_arg, uint8_t *buf, uint32_t buf_size)
{
    uart_stm32_handle_t *ut = ops_arg;
    if (ut == NULL) {
        return -EINVAL;
    }
    UART_HandleTypeDef *handle = ut->arg.handle;
    if (handle == NULL) {
        return -EINVAL;
    }
    int ret = 0;
    ULONG actual_flag = 0;
    /* 인터럽트 전송 시작 */
    ret = HAL_UART_Transmit_IT(handle, buf, buf_size);
    if (ret != HAL_OK) {
        return -EIO;
    }
    /* uart 이벤트 에러, uart 전송 완료 플래그 체크 */
    ret = tx_event_flags_get(&ut->evt, UART_EVT_ERR | UART_EVT_FIN, 
                             TX_OR_CLEAR, &actual_flag, UART_EVENT_TIMEOUT);
    /* 이벤트 플래그 없음 */
    if (ret == TX_NO_EVENTS) {
        /* 타임아웃 에러 반환 */
        ret = -ETIME;
        /* 중단 수행 */
        goto abort_out;    
    } else if (ret != TX_SUCCESS) {
        /* threadx err -> errno */
        return tx_convert_errno(ret);
    }
    /* 이벤트 플래그 에러 */
    if (actual_flag & UART_EVT_ERR) {
        /* IO 에러 반환 */
        ret = -EIO;
        /* 중단 수행 */
        goto abort_out;
    }
    /* 전송 완료 이벤트 플래그 체크 */
    if (actual_flag & UART_EVT_FIN) {
        /* 버퍼 사이즈 반환 */
        return buf_size;
    }
    /* 이벤트 플래그 성공했지만 어떤 이벤트도 해당되지 않음 */
    ret = -EFAULT;

abort_out:
    /* uart 전송 중단 */
    HAL_UART_AbortTransmit(handle);
    /* 이벤트 플래그 클리어 */
    tx_event_flags_get(&ut->evt, UART_EVT_ERR | UART_EVT_FIN, 
                        TX_OR_CLEAR, &actual_flag, TX_NO_WAIT);
    /* 리턴 */
    return ret;
}

uart_operation_t uart_stm32_int_ops = {
    .func_get_config = uart_stm32_get_config,
    .func_set_config = uart_stm32_set_config,
    .func_reset = uart_stm32_reset,
    .func_init = uart_stm32_int_init,
    .func_send = uart_stm32_int_send,
    .func_receive = uart_stm32_int_receive,
};
#endif


#ifdef API_UART_STM32_DMA
int uart_stm32_dma_init(void *ops_arg, uart_handle_t *parent)
{
    uart_stm32_handle_t *ut = ops_arg;
    if (ut == NULL) {
        return -EINVAL;
    }
    UART_HandleTypeDef *handle = ut->arg.handle;
    if (handle == NULL) {
        return -EINVAL;
    }
    int ret = 0;
    /* 부모 등록 */
    ut->parent = parent;
    /* 이벤트 플래그 생성 */
    ret = tx_event_flags_create(&ut->evt, "e");
    if (ret != TX_SUCCESS) {
        /* threadx err -> errno */
        return tx_convert_errno(ret);
    }
    /* 링 버퍼 초기화 */
    ret = ring_init(&ut->ring, ut->arg.buf, ut->arg.buf_size);
    if (ret < 0) {
        return ret;
    }
    /* dma 수신 시작 */
    ret = HAL_UART_Receive_DMA(handle, ut->arg.buf, ut->arg.buf_size);
    if (ret != HAL_OK) {
        return -EIO;
    }
    /* 성공 반환 */
    return 1;
}

int uart_stm32_dma_receive(void *ops_arg, uint8_t *buf, uint32_t buf_size)
{
    uart_stm32_handle_t *ut = ops_arg;
    if (ut == NULL) {
        return -EINVAL;
    }
    UART_HandleTypeDef *handle = ut->arg.handle;
    if (handle == NULL) {
        return -EINVAL;
    }
    /* 링 버퍼 수신 인덱스 계산 */
    int push_idx = handle->RxXferSize - __HAL_DMA_GET_COUNTER(handle->hdmarx);
    /* 링 버퍼 수신 인덱스 설정 */
    ring_set_push_idx(&ut->ring, push_idx);
    /* 링 버퍼 수신 */
    return ring_get_buf(&ut->ring, buf, buf_size);
}

int uart_stm32_dma_send(void *ops_arg, uint8_t *buf, uint32_t buf_size)
{
    uart_stm32_handle_t *ut = ops_arg;
    if (ut == NULL) {
        return -EINVAL;
    }
    UART_HandleTypeDef *handle = ut->arg.handle;
    if (handle == NULL) {
        return -EINVAL;
    }
    int ret = 0;
    ULONG actual_flag = 0;
    /* dma 전송 시작 */
    ret = HAL_UART_Transmit_DMA(handle, buf, buf_size);
    if (ret != HAL_OK) {
        return -EIO;
    }
    /* uart 에러/끝내기 플래그 체크 */
    ret = tx_event_flags_get(&ut->evt, UART_EVT_ERR | UART_EVT_FIN, 
                             TX_OR_CLEAR, &actual_flag, UART_EVENT_TIMEOUT);
    if (ret == TX_NO_EVENTS) {
        /* 타임아웃 반환 */
        ret = -ETIME;
        /* 중단 라벨 이동 */
        goto abort_out;    
    } else if (ret != TX_SUCCESS) {
        /* tx 에러 -> errno */
        return tx_convert_errno(ret);
    }
    /* 에러 플래그 */
    if (actual_flag & UART_EVT_ERR) {
        /* IO 에러 반환 */
        ret = -EIO;
        /* 중단 라벨 이동 */
        goto abort_out;
    }
    /* FIN 플래그 */
    if (actual_flag & UART_EVT_FIN) {
        /* 버퍼 크기 반환 */
        return buf_size;
    }
    /* 이벤트 플래그 성공했지만 어떤 이벤트도 해당되지 않음 */
    ret = -EFAULT;

abort_out:
    /* uart 전송 중단 */
    HAL_UART_AbortTransmit(handle);
    /* 이벤트 플래그 클리어 */
    tx_event_flags_get(&ut->evt, UART_EVT_ERR | UART_EVT_FIN, 
                        TX_OR_CLEAR, &actual_flag, TX_NO_WAIT);
    /* 반환 */
    return ret;
}

uart_operation_t uart_stm32_dma_ops = {
    .func_get_config = uart_stm32_get_config,
    .func_set_config = uart_stm32_set_config,
    .func_reset = uart_stm32_reset,
    .func_init = uart_stm32_dma_init,
    .func_send = uart_stm32_dma_send,
    .func_receive = uart_stm32_dma_receive,
};
#endif

#endif