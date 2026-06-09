/*
 * Amni-Core Minimal C Runtime
 *
 * Entry point: _start(amni_kernel_api_t* api)
 * Stores the API pointer globally, calls main(), then calls sys_exit().
 */
#include "amni.h"

amni_kernel_api_t* __amni_api;

void _start(amni_kernel_api_t* api) {
    __amni_api = api;
    int ret = main();
    api->sys_exit(ret);
    /* Should never reach here */
    for (;;) {}
}
