#ifndef __API_LINKED_LIST_H__
#define __API_LINKED_LIST_H__

#include "api_config.h"
#include "api_util.h"

typedef struct linked_node_t{
    struct linked_node_t *prev; /*!< 다음 노드 */
    struct linked_node_t *next; /*!< 이전 노드 */
    void *data;                 /*!< 데이터 */
    uint32_t data_size;         /*!< 데이터 크기 */
} linked_node_t;

typedef struct {
    linked_node_t *head; /*!< 머리 */
    linked_node_t *tail; /*!< 꼬리 */
} linked_list_t;

/**
 * @brief 연결리스트 꼬리에 추가
 * 
 * @param list 연결리스트 구조체
 * @param node 노드
 * @param data 데이터
 * @param data_size 데이터 크기
 */
void linked_list_add_to_tail(linked_list_t *list, linked_node_t *node, void *data, uint32_t data_size);

/**
 * @brief 연결리스트 머리에 추가
 * 
 * @param list 연결리스트 구조체
 * @param node 노드
 * @param data 데이터
 * @param data_size 데이터 크기
 */
void linked_list_add_to_head(linked_list_t *list, linked_node_t *node, void *data, uint32_t data_size);

/**
 * @brief tail에서 부터 탐색하여 노드 제거
 * 
 * @param list 연결리스트 구조체
 * @param node 노드
 */
void linked_list_remove_from_tail(linked_list_t *list, linked_node_t *node);

/**
 * @brief head에서 부터 탐색하여 노드 제거
 * 
 * @param list 연결리스트 구조체
 * @param node 노드
 */
void linked_list_remove_from_tail(linked_list_t *list, linked_node_t *node);
#endif
