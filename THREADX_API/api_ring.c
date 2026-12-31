#include "api_ring.h"
#include "api_util.h"

int ring_init(ring_buf_t *r, uint8_t *buf, uint32_t buf_size)
{
    r->buf = buf;
    r->buf_size = buf_size;
    r->pop_idx = 0;
    r->push_idx = 0;
    /* 버퍼 명시적 초기화 */
    memset(r->buf, 0, r->buf_size);
    /* 2바이트 정렬 체크 */
    if ((r->buf_size != 0) && (((r->buf_size - 1) & (r->buf_size)) == 0)) {
        /* 성공 */
        return 1;
    } else {
        /* 이상한 정렬 방식 */
        return EINVAL;
    }
}

uint32_t ring_get_filled_size(ring_buf_t *r)
{
    /* 2지수승 마스크 계산법 활용 */
    return (r->push_idx - r->pop_idx) & (r->buf_size - 1);
}

uint32_t ring_get_buf(ring_buf_t *r, uint8_t *buf, uint32_t buf_size)
{
    uint32_t require_size = ring_get_filled_size(r);
    require_size = (require_size > buf_size) ? buf_size : require_size;
    uint32_t copy_size = require_size;

    if (require_size == 0) {
        return 0;
    } 
    /* 링 버퍼에 담겨있는 사이즈 만큼 복사 */
    for (; require_size != 0; require_size--) {
        /* 버퍼 다음 주소에 링버퍼의 팝 인덱스 만큼 복사 */
        *(buf++) = r->buf[r->pop_idx];
        /* 팝 인덱스 2지수 마스크 계산법 사용 */
        r->pop_idx = (r->pop_idx + 1) & (r->buf_size - 1);
    }
    /* 복사한 크기 반환 */
    return copy_size;
}

uint32_t ring_set_buf(ring_buf_t *r, uint8_t *buf, uint32_t buf_size)
{
    uint32_t copy_size = buf_size;
    /* 복사할 버퍼크기 0 체크 */
    if (buf_size == 0) {
        /* 0임 그대로 반환 */
        return 0;
    } 
    /* 버퍼 크기만큼 복사 수행 */
    for (; buf_size != 0; buf_size--) {
        r->buf[r->push_idx] = *(buf++);
        /* 푸쉬 인덱스 2지수 마스크 계산법 사용 */
        r->push_idx = (r->push_idx + 1) & (r->buf_size - 1);
    }
    /* 복사한 크기 반환 */
    return copy_size;
}

void ring_set_pop_idx(ring_buf_t *r, uint32_t pop_idx)
{
    /* 팝 인덱스 설정 */
    r->pop_idx = pop_idx;
}

void ring_set_push_idx(ring_buf_t *r, uint32_t push_idx)
{
    /* 푸쉬 인덱스 설정 */
    r->push_idx = push_idx;
}