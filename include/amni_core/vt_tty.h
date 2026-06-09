#ifndef AMNI_CORE_VT_TTY_H
#define AMNI_CORE_VT_TTY_H
#include <stdint.h>
#define AMNI_VT_MAX 6u
typedef struct{
    uint32_t active;
    uint32_t opened;
    uint32_t switches;
}amni_vt_tty_t;
typedef struct{
    amni_vt_tty_t ttys[AMNI_VT_MAX];
    uint32_t current;
    uint64_t opens;
    uint64_t closes;
    uint64_t switches;
    uint64_t rejected_unknown;
    uint64_t rejected_already_open;
    uint64_t rejected_not_open;
}amni_vt_ctx_t;
void amni_vt_init(amni_vt_ctx_t* ctx);
int amni_vt_open(amni_vt_ctx_t* ctx, uint32_t vt_id);
int amni_vt_close(amni_vt_ctx_t* ctx, uint32_t vt_id);
int amni_vt_switch(amni_vt_ctx_t* ctx, uint32_t vt_id);
uint32_t amni_vt_current(const amni_vt_ctx_t* ctx);
uint32_t amni_vt_opened_count(const amni_vt_ctx_t* ctx);
#endif
