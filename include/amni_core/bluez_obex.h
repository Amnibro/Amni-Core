#ifndef AMNI_CORE_BLUEZ_OBEX_H
#define AMNI_CORE_BLUEZ_OBEX_H
#include <stdint.h>
#define AMNI_OBEX_MAX 8u
#define AMNI_OBEX_ADDR_MAX 20u
#define AMNI_OBEX_PATH_MAX 96u
#define AMNI_OBEX_STATE_IDLE    0u
#define AMNI_OBEX_STATE_SENDING 1u
#define AMNI_OBEX_STATE_DONE    2u
#define AMNI_OBEX_STATE_FAILED  3u
typedef struct{
    uint32_t in_use;
    uint32_t state;
    uint64_t bytes_total;
    uint64_t bytes_sent;
    char addr[AMNI_OBEX_ADDR_MAX];
    char path[AMNI_OBEX_PATH_MAX];
}amni_obex_xfer_t;
typedef struct{
    amni_obex_xfer_t xfers[AMNI_OBEX_MAX];
    uint64_t starts;
    uint64_t completes;
    uint64_t fails;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_empty_path;
}amni_obex_ctx_t;
void amni_obex_init(amni_obex_ctx_t* ctx);
int amni_obex_start(amni_obex_ctx_t* ctx, const char* addr, const char* path, uint64_t bytes_total);
int amni_obex_progress(amni_obex_ctx_t* ctx, const char* addr, uint64_t bytes_delta);
int amni_obex_complete(amni_obex_ctx_t* ctx, const char* addr);
int amni_obex_fail(amni_obex_ctx_t* ctx, const char* addr);
uint32_t amni_obex_active_count(const amni_obex_ctx_t* ctx);
#endif
