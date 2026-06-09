#ifndef AMNI_CORE_XKB_LAYOUT_H
#define AMNI_CORE_XKB_LAYOUT_H
#include <stdint.h>
#define AMNI_XKB_MAX 8u
#define AMNI_XKB_CODE_MAX 8u
#define AMNI_XKB_VARIANT_MAX 16u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char code[AMNI_XKB_CODE_MAX];
    char variant[AMNI_XKB_VARIANT_MAX];
}amni_xkb_layout_t;
typedef struct{
    amni_xkb_layout_t layouts[AMNI_XKB_MAX];
    uint32_t next_id;
    uint32_t active_id;
    uint64_t switches;
    uint64_t rejected_dup;
    uint64_t rejected_unknown;
}amni_xkb_ctx_t;
void amni_xkb_init(amni_xkb_ctx_t* ctx);
uint32_t amni_xkb_add(amni_xkb_ctx_t* ctx, const char* code, const char* variant);
int amni_xkb_switch(amni_xkb_ctx_t* ctx, uint32_t id);
int amni_xkb_cycle(amni_xkb_ctx_t* ctx);
amni_xkb_layout_t* amni_xkb_active(amni_xkb_ctx_t* ctx);
uint32_t amni_xkb_count(const amni_xkb_ctx_t* ctx);
#endif
