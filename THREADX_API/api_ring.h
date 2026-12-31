#ifndef __API_RING_H__
#define __API_RING_H__

#include "api_config.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

typedef struct {
    uint8_t *buf;       /*!< 버퍼 */
    uint32_t buf_size;  /*!< 버퍼 크기 */
    uint32_t pop_idx;   /*!< 팝 인덱스 */
    uint32_t push_idx;  /*!< 푸쉬 인덱스 */
} ring_buf_t;

/**
 * @brief 링 버퍼 초기화
 * 
 * @param r 링 버퍼 구조체
 * @param buf 링 버퍼
 * @param buf_size 링 버퍼크기 
 * @return int 성공 = 1, 실패 = errno
 */
int ring_init(ring_buf_t *r, uint8_t *buf, uint32_t buf_size);
/**
 * @brief 링 버퍼 내부에 담겨진 크기 얻어오기
 * 
 * @param r 링 버퍼 구조체
 * @return uint32_t 링 버퍼 채워진 크기 반환
 */
uint32_t ring_get_filled_size(ring_buf_t *r);
/**
 * @brief 링 버퍼 가져오기
 * 
 * @param r 링 버퍼 구조체
 * @param buf 복사할 버퍼 주소
 * @param buf_size 복사할 링 버퍼크기 
 * @return int 성공 = 복사 크기, 실패 = errno
 */
uint32_t ring_get_buf(ring_buf_t *r, uint8_t *buf, uint32_t buf_size);
/**
 * @brief 링 버퍼 가져오기
 * 
 * @param r 링 버퍼 구조체
 * @param buf 설정할 버퍼 주소
 * @param buf_size 설정할 링 버퍼크기 
 * @return int 성공 = 복사 크기, 실패 = errno
 */
uint32_t ring_set_buf(ring_buf_t *r, uint8_t *buf, uint32_t buf_size);
/**
 * @brief 링 버퍼의 팝 인덱스 설정
 * 
 * @param r 링 버퍼 구조체
 * @param pop_idx 팝 인덱스
 */
void ring_set_pop_idx(ring_buf_t *r, uint32_t pop_idx);
/**
 * @brief 링 버퍼의 푸쉬 인덱스 설정
 * 
 * @param r 링 버퍼 구조체
 * @param pop_idx 푸쉬 인덱스
 */
void ring_set_push_idx(ring_buf_t *r, uint32_t push_idx);

#endif