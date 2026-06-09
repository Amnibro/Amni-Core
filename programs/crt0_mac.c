#include "amni.h"
amni_kernel_api_t* __amni_api;
void start(amni_kernel_api_t* api) {
    __amni_api = api;
    int ret = main();
    api->sys_exit(ret);
    for (;;) {}
}
