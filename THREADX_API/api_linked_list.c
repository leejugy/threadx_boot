#include "api_linked_list.h"

void linked_list_add_to_tail(linked_list_t *list, linked_node_t *node, void *data, uint32_t data_size)
{
    /* 노드에 데이터 정보를 복제 */
    node->data = data;
    node->data_size = data_size;
    /* 첫 노드 삽입인지 체크 */
    if (list->head == NULL && list->tail == NULL) {
        /* 첫 번째 노드 삽입 */
        list->head = node;
        list->tail = node;
        /* 노드 null 초기화 */
        node->next = NULL;
        node->prev = NULL;
    } else {
        /* [null] <- [노드] <-> [tail] */
        node->next = list->tail;
        node->prev = NULL;
        list->tail->prev = node;
        /* tail 최신화 */
        list->tail = node;
    }
}

void linked_list_add_to_head(linked_list_t *list, linked_node_t *node, void *data, uint32_t data_size)
{
    /* 노드에 데이터 정보를 복제 */
    node->data = data;
    node->data_size = data_size;
    /* 첫 노드 삽입인지 체크 */
    if (list->head == NULL && list->tail == NULL) {
        /* 첫 번째 노드 삽입 */
        list->head = node;
        list->tail = node;
        /* 노드 null 초기화 */
        node->next = NULL;
        node->prev = NULL;
    } else {
        /* [head] <-> [노드] -> [null] */
        node->prev = list->head;
        node->next = NULL;
        list->head->next = node;
        /* head 최신화 */
        list->head = node;
    }
}

static void linked_list_unlink(linked_list_t *list, linked_node_t *node)
{
    linked_node_t *next = node->next;
    linked_node_t *prev = node->prev;
    /* 다음 노드가 없는 경우? */
    if (next != NULL) {
        /* head 노드가 아님, 단순하게 next->prev와 현재 노드 연결 제거 */
        next->prev = prev;
    } else {
        /* head 노드, head 노드를 직전 노드로 설정 */
        list->head = prev;
    }
    /* 이전 노드가 없는 경우? */
    if (prev != NULL) {
        /* tail 노드가 아님, 단순하게, prev->next와 현재 노드 연결 제거 */
        prev->next = next;
    } else {
        /* tail 노드임, tail 노드를 다음 노드로 설정 */
        list->tail = next;
    }
    /* 노드 연결 해제 */
    node->next = NULL;
    node->prev = NULL;
}

void linked_list_remove_from_tail(linked_list_t *list, linked_node_t *node)
{
    linked_node_t *search = list->tail;
    /* 데이터 없는지 체크 */
    if (search == NULL) {
        return;
    }
    /* 전체 노드 탐색 */
    for (; search != NULL; search = search->next) {
        /* 노드를 찾았는지 */
        if (search == node) {
            /* 노드 연결 해제 */
            linked_list_unlink(list, node);
            return; 
        }
    }
}

void linked_list_remove_from_head(linked_list_t *list, linked_node_t *node)
{
    linked_node_t *search = list->head;
    /* 데이터 없는지 체크 */
    if (search == NULL) {
        return;
    }
    /* 전체 노드 탐색 */
    for (; search != NULL; search = search->prev) {
        /* 노드를 찾았는지 */
        if (search == node) {
            /* 노드 연결 해제 */
            linked_list_unlink(list, node);
            return; 
        }
    }
}