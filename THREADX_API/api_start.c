#include "api_start.h"
void (*func_after_start)() = NULL;

#ifdef API_START_LV0
extern void (*__start_init_lv0[])(void);
extern void (*__stop_init_lv0[])(void);
#endif
#ifdef API_START_LV1
extern void (*__start_init_lv1[])(void);
extern void (*__stop_init_lv1[])(void);
#endif
#ifdef API_START_LV2
extern void (*__start_init_lv2[])(void);
extern void (*__stop_init_lv2[])(void);
#endif
#ifdef API_START_LV3
extern void (*__start_init_lv3[])(void);
extern void (*__stop_init_lv3[])(void);
#endif
#ifdef API_START_THREAD
extern void (*__start_thread_start[])(void);
extern void (*__stop_thread_start[])(void);
#endif

static void start_init(uint32_t lv)
{
    void(**func_arr[][2])() = {
#ifdef API_START_LV0
        {
            __start_init_lv0,
            __stop_init_lv0,
        },
#endif
#ifdef API_START_LV1
        {
            __start_init_lv1,
            __stop_init_lv1,
        },
#endif
#ifdef API_START_LV2
        {
            __start_init_lv2,
            __stop_init_lv2,
        },
#endif
#ifdef API_START_LV3
        {
            __start_init_lv3,
            __stop_init_lv3,
        },
#endif
#ifdef API_START_THREAD
        {
            __start_thread_start,
            __stop_thread_start,
        },
#endif
    };

    void (**func)(void) = NULL; 

    for (func = func_arr[lv][0]; (uint32_t)func < (uint32_t)func_arr[lv][1]; func++) {
        (*func)();
    }
}

void start_register_after_work_thread(void (*func)()) 
{
    func_after_start = func;
}

void start_kernel()
{
#ifdef API_START_LV0
    start_init(INIT_LV0);
#endif
#ifdef API_START_LV1
    start_init(INIT_LV1);
#endif
#ifdef API_START_LV2
    start_init(INIT_LV2);
#endif
#ifdef API_START_LV3
    start_init(INIT_LV3);
#endif
#ifdef API_START_THREAD
    start_init(THREAD_START);
#endif
    if (func_after_start) {
        func_after_start();
    }
}