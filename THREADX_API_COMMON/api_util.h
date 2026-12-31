#ifndef __API_UTIL_H__
#define __API_UTIL_H__

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include "tx_api.h"
#include "api_start.h"

#define API_SECTION_NONE
#define API_DTCM_SECTION_DATA __attribute__((section(".dtcm_data")))
#define API_SRAM1_SECTION_DATA __attribute__((section(".sram1_data")))
#define API_SRAM2_SECTION_DATA __attribute__((section(".sram2_data")))
#define API_SRAM3_SECTION_DATA __attribute__((section(".sram3_data")))
#define API_ITCM_SECTION_DATA __attribute__((section(".itcm_data")))
#define API_DTCM_SECTION_BSS __attribute__((section(".dtcm_bss")))
#define API_SRAM1_SECTION_BSS __attribute__((section(".sram1_bss")))
#define API_SRAM2_SECTION_BSS __attribute__((section(".sram2_bss")))
#define API_SRAM3_SECTION_BSS __attribute__((section(".sram3_bss")))
#define API_ITCM_SECTION_BSS __attribute__((section(".itcm_bss")))

#define __API_THREAD_DEFINE(thread_name, arg_name, stack_size, section) \
    section TX_THREAD thread_name##_tcb;                                \
    section uint8_t thread_name##_stack[stack_size];                    \
    void thread_name(ULONG arg_name)

#define __API_THREAD_CREATE(thread_name, priority, arg, time_slice) \
    tx_thread_create(&thread_name##_tcb, #thread_name, thread_name, arg, thread_name##_stack, sizeof(thread_name##_stack), priority, priority, time_slice, TX_AUTO_START)

#define API_THREAD_DEFINE(thread_name, arg_name, stack_size, section) \
    __API_THREAD_DEFINE(thread_name, arg_name, stack_size, section)

/**
 * @brief thread x api 리턴을 errno로 변환
 *
 * @param status return status
 * @return int errno or 1
 */
static inline int tx_convert_errno(UINT status)
{
    switch (status)
    {
    case TX_SUCCESS:
        return 1;

    case TX_DELETED:
        return -EIDRM;

    case TX_PTR_ERROR:
        return -EFAULT;

    case TX_SIZE_ERROR:
        return -EMSGSIZE;

    case TX_POOL_ERROR:
    case TX_GROUP_ERROR:
    case TX_QUEUE_ERROR:
    case TX_SEMAPHORE_ERROR:
    case TX_THREAD_ERROR:
    case TX_TIMER_ERROR:
    case TX_MUTEX_ERROR:
        return -EINVAL;

    case TX_WAIT_ERROR:
    case TX_OPTION_ERROR:
    case TX_PRIORITY_ERROR:
    case TX_TICK_ERROR:
    case TX_THRESH_ERROR:
    case TX_INHERIT_ERROR:
    case TX_INVALID_CEILING:
        return -EINVAL;

    case TX_NO_EVENTS:
    case TX_QUEUE_EMPTY:
    case TX_NO_INSTANCE:
    case TX_NOT_AVAILABLE:
        return -EAGAIN;

    case TX_QUEUE_FULL:
        return -ENOSPC;

    case TX_NO_MEMORY:
        return -ENOMEM;

    case TX_DELETE_ERROR:
    case TX_RESUME_ERROR:
    case TX_SUSPEND_ERROR:
    case TX_ACTIVATE_ERROR:
        return -EBUSY;

    case TX_CALLER_ERROR:
    case TX_NOT_OWNED:
        return -EPERM;

    case TX_SUSPEND_LIFTED:
        return -EINTR;

    case TX_WAIT_ABORTED:
        return -ECANCELED;

    case TX_WAIT_ABORT_ERROR:
        return -EINVAL;

    case TX_NOT_DONE:
        return -EINPROGRESS;

    case TX_CEILING_EXCEEDED:
        return -EOVERFLOW;

    case TX_FEATURE_NOT_ENABLED:
        return -ENOTSUP;

    default:
        return -EIO;
    }
}

static inline bool check_expired(uint32_t *time, uint32_t goal)
{
    uint32_t cur = tx_time_get();

    if (cur - *time > goal) {
        *time = tx_time_get();
        return true;
    }
    return false;
}

#endif