#ifndef AMNI_CORE_KBD_SHORTCUTS_H
#define AMNI_CORE_KBD_SHORTCUTS_H
#include <stdint.h>
#define AMNI_KBDSC_MAX 32u
#define AMNI_KBDSC_ACTION_MAX 48u
#define AMNI_KBDSC_MOD_SHIFT 0x01u
#define AMNI_KBDSC_MOD_CTRL  0x02u
#define AMNI_KBDSC_MOD_ALT   0x04u
#define AMNI_KBDSC_MOD_SUPER 0x08u
typedef struct{
    uint32_t in_use;
    uint32_t mods;
    uint32_t key;
    char action[AMNI_KBDSC_ACTION_MAX];
}amni_kbdsc_bind_t;
typedef struct{
    amni_kbdsc_bind_t binds[AMNI_KBDSC_MAX];
    uint64_t binds_ok;
    uint64_t unbinds_ok;
    uint64_t dispatches;
    uint64_t misses;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_kbdsc_ctx_t;
void amni_kbdsc_init(amni_kbdsc_ctx_t* ctx);
int amni_kbdsc_bind(amni_kbdsc_ctx_t* ctx, uint32_t mods, uint32_t key, const char* action);
int amni_kbdsc_unbind(amni_kbdsc_ctx_t* ctx, uint32_t mods, uint32_t key);
const char* amni_kbdsc_dispatch(amni_kbdsc_ctx_t* ctx, uint32_t mods, uint32_t key);
uint32_t amni_kbdsc_count(const amni_kbdsc_ctx_t* ctx);
#endif
