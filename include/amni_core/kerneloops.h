#ifndef AMNI_CORE_KERNELOOPS_H
#define AMNI_CORE_KERNELOOPS_H
#include <stdint.h>
#define AMNI_KOOPS_MAX 16
#define AMNI_KOOPS_SUBSYS_MAX 24
#define AMNI_KOOPS_MSG_MAX 96
typedef struct{
    uint32_t in_use;
    uint64_t ts;
    char subsys[AMNI_KOOPS_SUBSYS_MAX];
    char msg[AMNI_KOOPS_MSG_MAX];
    uint32_t severity;
}amni_koops_rec_t;
typedef struct{
    amni_koops_rec_t recs[AMNI_KOOPS_MAX];
    uint64_t submits;
    uint64_t clears;
    uint64_t rejected_empty_msg;
    uint64_t rejected_full;
}amni_koops_ctx_t;
void amni_koops_init(amni_koops_ctx_t* ctx);
int amni_koops_submit(amni_koops_ctx_t* ctx, uint64_t ts, const char* subsys, const char* msg, uint32_t severity);
int amni_koops_clear(amni_koops_ctx_t* ctx);
uint32_t amni_koops_count(const amni_koops_ctx_t* ctx);
#endif
