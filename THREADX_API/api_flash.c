#include "api_flash.h"

#ifdef API_FLASH
int flash_init(flash_t *flash, flash_operation_t *ops, void *ops_arg)
{
    int ret = 0;

    if (flash == NULL || ops == NULL || ops_arg == NULL) {
        return -EINVAL;
    }

    if (flash->allign == 0 || flash->sector_size == 0) {
        return -EINVAL;
    }

    flash->ops = ops;
    flash->ops_arg = ops_arg;

    ret = tx_mutex_create(&flash->mutex, "m", TX_INHERIT);
    if (ret != TX_SUCCESS) {
        return tx_convert_errno(ret);
    }

    if (flash->ops->flash_init == NULL) {
        return -ENOTSUP;
    }

    tx_mutex_get(&flash->mutex, TX_WAIT_FOREVER);
    ret = flash->ops->flash_init(flash->ops_arg);
    tx_mutex_put(&flash->mutex);

    return ret;
}

int flash_write(flash_t *flash, uint32_t address, uint8_t *buf, uint32_t buf_size)
{
    int ret = 0;

    if (flash == NULL || (buf == NULL && buf_size != 0)) {
        return -EINVAL;
    }

    if (buf_size == 0) {
        return 0;
    }

    if (flash->ops->flash_write == NULL) {
        return -ENOTSUP;
    }

    if (flash->allign == 0 || flash->sector_size == 0) {
        return -EINVAL;
    }

    if (buf_size % flash->allign != 0) {
        return -EINVAL;
    }

    if (address % flash->allign != 0) {
        return -EINVAL;
    }

    tx_mutex_get(&flash->mutex, TX_WAIT_FOREVER);
    ret = flash->ops->flash_write(flash->ops_arg, address, buf, buf_size);
    tx_mutex_put(&flash->mutex);

    return ret;
}

int flash_read(flash_t *flash, uint32_t address, uint8_t *buf, uint32_t buf_size)
{
    int ret = 0;

    if (flash == NULL || (buf == NULL && buf_size != 0)) {
        return -EINVAL;
    }

    if (buf_size == 0) {
        return 1;
    }

    if (flash->ops->flash_read == NULL) {
        return -ENOTSUP;
    }

    if (flash->allign == 0 || flash->sector_size == 0) {
        return -EINVAL;
    }

    if (buf_size % flash->allign != 0) {
        return -EINVAL;
    }

    if (address % flash->allign != 0) {
        return -EINVAL;
    }

    tx_mutex_get(&flash->mutex, TX_WAIT_FOREVER);
    ret = flash->ops->flash_read(flash->ops_arg, address, buf, buf_size);
    tx_mutex_put(&flash->mutex);

    return ret;
}

int flash_erase(flash_t *flash, uint32_t address)
{
    int ret = 0;

    if (flash == NULL) {
        return -EINVAL;
    }

    if (address % flash->sector_size != 0) {
        return 1;
    }

    if (flash->ops->flash_erase == NULL) {
        return -ENOTSUP;
    }

    if (flash->allign == 0 || flash->sector_size == 0) {
        return -EINVAL;
    }

    if (address % flash->allign != 0) {
        return -EINVAL;
    }

    tx_mutex_get(&flash->mutex, TX_WAIT_FOREVER);
    ret = flash->ops->flash_erase(flash->ops_arg, address);
    tx_mutex_put(&flash->mutex);

    return ret;
}

static int __flash_sequential_write(flash_t *flash, uint32_t *address, uint8_t *buf, uint32_t buf_size)
{
    int ret = 0;
    uint32_t cp_size;

    cp_size = (buf_size > flash->sector_size) ? flash->sector_size : buf_size;

    switch (flash->w_step) {
    case FLASH_SEQENTAIL_IDLE:
        /* 시작 주소는 섹터 경계여야 한다. */
        if ((*address) % flash->sector_size != 0) {
            return -EINVAL;
        }
        ret = flash->ops->flash_erase(flash->ops_arg, *address);
        if (ret < 0) {
            return ret;
        }
        ret = flash->ops->flash_write(flash->ops_arg, *address, buf, cp_size);
        if (ret < 0) {
            return ret;
        }
        ret = cp_size;
        *address += cp_size;
        flash->sector_remain = flash->sector_size - cp_size;
        flash->w_step = FLASH_SEQENTAIL_START;
        return ret;

    case FLASH_SEQENTAIL_START:
        if (flash->sector_remain != 0) {
            cp_size = (cp_size > flash->sector_remain) ? flash->sector_remain : cp_size;
        } else {
            flash->sector_remain = flash->sector_size;
        }
        if ((*address) % flash->sector_size == 0) {
            ret = flash->ops->flash_erase(flash->ops_arg, *address);
            if (ret < 0) {
                return ret;
            }
        }
        ret = flash->ops->flash_write(flash->ops_arg, *address, buf, cp_size);
        if (ret < 0) {
            return ret;
        }
        ret = cp_size;
        *address += cp_size;
        flash->sector_remain -= cp_size;
        return ret;
    
    default:
        return -ENODEV;
    }
}

int flash_sequential_write(flash_t *flash, uint32_t *address, uint8_t *buf, uint32_t buf_size)
{
    if (flash == NULL || address == NULL || 
        (buf == NULL && buf_size != 0)) {
        return -EINVAL;
    }

    if (buf_size == 0) {
        return 1;
    }

    if (flash->allign == 0 || flash->sector_size == 0) {
        return -EINVAL;
    }

    if (buf_size % flash->allign != 0) {
        return -EINVAL;
    }

    if ((*address) % flash->allign != 0) {
        return -EINVAL;
    }

    if (flash->ops->flash_erase == NULL || 
        flash->ops->flash_write == NULL) {
        return -ENOTSUP;
    }

    int ret = 0;
    uint32_t cp_size = buf_size;

    tx_mutex_get(&flash->mutex, TX_WAIT_FOREVER);

    while (buf_size != 0) {
        ret = __flash_sequential_write(flash, address, buf, buf_size);
        if (ret < 0) {
            goto out;
        }

        buf_size -= ret;
        buf += ret;
    }

    ret = cp_size;
out:
    tx_mutex_put(&flash->mutex);
    return ret;
}

int flash_sequential_write_end(flash_t *flash)
{
    if (flash == NULL) {
        return -EINVAL;
    }

    tx_mutex_get(&flash->mutex, TX_WAIT_FOREVER);
    flash->sector_remain = 0;
    flash->w_step = FLASH_SEQENTAIL_IDLE;
    tx_mutex_put(&flash->mutex);
    return 1;
}

#ifdef API_FLASH_STM32
flash_stm32_t flash_stm32 = {
    .start_address = API_FLASH_STM32_START_ADDR,
    .end_address   = API_FLASH_STM32_END_ADDR,
};

flash_t flash_stm32_internal = {
    .allign        = API_FLASH_STM32_ALLIGN,
    .sector_size   = API_FLASH_STM32_SECTOR_SIZE,
    .sector_remain = 0,
    .w_step        = FLASH_SEQENTAIL_IDLE,
};

int flash_stm32_internal_init(void)
{
    return flash_init(
        &flash_stm32_internal,
        &flash_stm32_ops,
        &flash_stm32);
}
/* FLASH 접근 허용 범위 검사 */
static int flash_stm32_check_valid(flash_stm32_t *st_fs,
                                   uint32_t address,
                                   uint32_t size)
{
    if (address < st_fs->start_address ||
        address >= st_fs->end_address) {
        return -EINVAL;
    }

    if (address + size > st_fs->end_address) {
        return -EINVAL;
    }

    if (st_fs->fault) {
        return -EFAULT;
    }

    return 1;
}
/* FLASH 초기화 */
static int flash_stm32_init(void *ops_arg)
{
    flash_stm32_t *st_fs = ops_arg;
    int ret = 0;
    /* 물리적인 FLASH 주소 범위 검사 */
    if (st_fs->start_address < API_FLASH_STM32_START_ADDR ||
        st_fs->end_address > API_FLASH_STM32_END_ADDR ||
        st_fs->start_address >= st_fs->end_address) {
        return -EINVAL;
    }
    /* 파티션 시작 및 종료 주소 검사 */
    if (st_fs->start_address % API_FLASH_STM32_SECTOR_SIZE != 0 ||
        st_fs->end_address % API_FLASH_STM32_SECTOR_SIZE != 0) {
        return -EINVAL;
    }
    /* 이벤트 플래그 생성 */
    ret = tx_event_flags_create(&st_fs->evt, "e");
    if (ret != TX_SUCCESS) {
        return tx_convert_errno(ret);
    }
    return 1;
}
/* FLASH 읽기 */
static int flash_stm32_read(void *ops_arg,
                            uint32_t address,
                            uint8_t *buf,
                            uint32_t buf_size)
{
    flash_stm32_t *st_fs = ops_arg;
    int ret;
    /* 접근 범위 검사 */
    ret = flash_stm32_check_valid(st_fs, address, buf_size);
    if (ret < 0) {
        return ret;
    }
    /* FLASH 읽기 */
    memcpy(buf, (const void *)(uintptr_t)address, buf_size);
    return buf_size;
}
/* FLASH 쓰기 */
static int flash_stm32_write(void *ops_arg,
                             uint32_t address,
                             uint8_t *buf,
                             uint32_t buf_size)
{
    flash_stm32_t *st_fs = ops_arg;
    ULONG actual_flag = 0;
    uint32_t cp_size = buf_size;
    int ret = 0;
    /* 소스 데이터의 4바이트 정렬 보장 */
    uint32_t word_buf[API_FLASH_STM32_ALLIGN / sizeof(uint32_t)];
    /* 접근 범위 검사 */
    ret = flash_stm32_check_valid(st_fs, address, buf_size);
    if (ret < 0) {
        return ret;
    }
    /* FLASH 제어 레지스터 잠금 해제 */
    ret = HAL_FLASH_Unlock();
    if (ret != HAL_OK) {
        return -EIO;
    }

    /* FLASH Word 단위로 기록 */
    while (buf_size != 0) {
        /* 정렬된 임시 버퍼로 데이터 복사 */
        memcpy(word_buf, buf, API_FLASH_STM32_ALLIGN);
        /* 32바이트 FLASH Word 기록 */
        ret = HAL_FLASH_Program_IT(
                    FLASH_TYPEPROGRAM_FLASHWORD,
                    address,
                    (uint32_t)(uintptr_t)word_buf);
        if (ret != HAL_OK) {
            ret = -EIO;
            goto out;
        }
        /* 5초간 완료 플래그/에러 대기 */
        ret = tx_event_flags_get(&st_fs->evt, 
                    FLASH_STM32_END | FLASH_STM32_ERR, 
                    TX_OR_CLEAR, &actual_flag, API_FLASH_STM32_TIMEOUT);
        if (ret == TX_NO_EVENTS) { 
            st_fs->fault = true;
            ret = -ETIMEDOUT;
            goto out;
        } else if (ret != TX_SUCCESS) {
            st_fs->fault = true;
            ret = tx_convert_errno(ret);
            goto out;
        } 
        /* 에러 발생 시 */
        if (actual_flag & FLASH_STM32_ERR) {
            ret = -EIO;
            goto out;
        }
        /* 기록 영역의 D-Cache 무효화 */
        if (SCB->CCR & SCB_CCR_DC_Msk) {
            SCB_InvalidateDCache_by_Addr(
                (uint32_t *)(uintptr_t)address,
                API_FLASH_STM32_ALLIGN);
        }
        /* 다음 FLASH Word로 이동 */
        address += API_FLASH_STM32_ALLIGN;
        buf += API_FLASH_STM32_ALLIGN;
        buf_size -= API_FLASH_STM32_ALLIGN;
    }

    ret = cp_size;
out:
    int _r = 0;
    /* FLASH 제어 레지스터 잠금 */
    _r = HAL_FLASH_Lock();
    if (_r != HAL_OK) {
        st_fs->fault = true;
        return -EIO;
    }
    return ret;
}
/* FLASH 섹터 삭제 */
static int flash_stm32_erase(void *ops_arg, uint32_t address)
{
    flash_stm32_t *st_fs = ops_arg;
    FLASH_EraseInitTypeDef erase = {
        0,
    };
    ULONG actual_flag = 0;
    uint32_t offset;
    int ret;
    /* 삭제 대상 섹터 전체의 접근 범위 검사 */
    ret = flash_stm32_check_valid(
        st_fs, address, API_FLASH_STM32_SECTOR_SIZE);

    if (ret < 0) {
        return ret;
    }
    /* FLASH 시작 주소 기준 Offset 계산 */
    offset = address - API_FLASH_STM32_START_ADDR;
    /* 삭제 대상 Bank 계산 */
    erase.Banks = (offset < API_FLASH_STM32_BANK_SIZE)
                      ? FLASH_BANK_1
                      : FLASH_BANK_2;
    /* Bank 내부의 섹터 번호 계산 */
    erase.Sector = (offset % API_FLASH_STM32_BANK_SIZE)
                    / API_FLASH_STM32_SECTOR_SIZE;
    /* 섹터 단위 삭제 */
    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    /* 삭제할 섹터 개수 */
    erase.NbSectors = 1;
    /* 3.3V 전원 기준 */
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    /* FLASH 제어 레지스터 잠금 해제 */
    ret = HAL_FLASH_Unlock();
    if (ret != HAL_OK) {
        return -EIO;
    }
    /* FLASH 섹터 삭제 */
    ret = HAL_FLASHEx_Erase_IT(&erase);
    if (ret != HAL_OK) {
        ret = -EIO;
        goto out;
    }
     /* 5초간 완료 플래그/에러 대기 */
    ret = tx_event_flags_get(&st_fs->evt, 
                FLASH_STM32_END | FLASH_STM32_ERR, 
                TX_OR_CLEAR, &actual_flag, API_FLASH_STM32_TIMEOUT);
    if (ret == TX_NO_EVENTS) { 
        st_fs->fault = true;
        ret = -ETIMEDOUT;
        goto out;
    } else if (ret != TX_SUCCESS) {
        st_fs->fault = true;
        ret = tx_convert_errno(ret);
        goto out;
    } 
    /* 에러 발생 시 */
    if (actual_flag & FLASH_STM32_ERR) {
        ret = -EIO;
        goto out;
    }
    ret = 1;
out:
    int _r = 0;
    /* FLASH 제어 레지스터 잠금 */
    _r = HAL_FLASH_Lock();
    if (_r != HAL_OK) {
        st_fs->fault = true;
        return -EIO;
    }
    /* 삭제 영역의 D-Cache 무효화 */
    if (SCB->CCR & SCB_CCR_DC_Msk) {
        SCB_InvalidateDCache_by_Addr(
            (uint32_t *)(uintptr_t)address,
            API_FLASH_STM32_SECTOR_SIZE);
    }
    return ret;
}

void HAL_FLASH_EndOfOperationCallback(uint32_t ReturnValue)
{
    tx_event_flags_set(&flash_stm32.evt, FLASH_STM32_END, TX_OR);
}

void HAL_FLASH_OperationErrorCallback(uint32_t ReturnValue)
{
    tx_event_flags_set(&flash_stm32.evt, FLASH_STM32_ERR, TX_OR);
}
/* FLASH 드라이버 Operation */
flash_operation_t flash_stm32_ops = {
    .flash_init  = flash_stm32_init,
    .flash_write = flash_stm32_write,
    .flash_read  = flash_stm32_read,
    .flash_erase = flash_stm32_erase,
};
#endif
#endif