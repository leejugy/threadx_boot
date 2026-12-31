#ifndef __API_START_H__
#define __API_START_H__

#include "main.h"
#include "api_config.h"
#include <stdint.h>
#include <stdio.h>

typedef enum {
#ifdef API_START_LV0
    INIT_LV0,
#endif
#ifdef API_START_LV1
    INIT_LV1,
#endif
#ifdef API_START_LV2
    INIT_LV2,
#endif
#ifdef API_START_LV3
    INIT_LV3,
#endif
#ifdef API_START_THREAD
    THREAD_START,
#endif
    START_LV_MAX,
} START_LV;

#ifdef API_START_LV0
#define INIT_LV0_REIGSTER(func) void(*const func ## _init_lv0)(void) __attribute__((section("init_lv0"))) = func;
#endif
#ifdef API_START_LV1
#define INIT_LV1_REIGSTER(func) void(*const func ## _init_lv1)(void) __attribute__((section("init_lv1"))) = func;
#endif
#ifdef API_START_LV2
#define INIT_LV2_REIGSTER(func) void(*const func ## _init_lv2)(void) __attribute__((section("init_lv2"))) = func;
#endif
#ifdef API_START_LV3
#define INIT_LV3_REIGSTER(func) void(*const func ## _init_lv3)(void) __attribute__((section("init_lv3"))) = func;
#endif
#ifdef API_START_THREAD
#define THREAD_START_REGISTER(func) void(*const func ## _thread_start)(void) __attribute__((section("thread_start"))) = func;
#endif

void start_register_after_work_thread(void (*func)()) ;
void start_kernel();

#endif