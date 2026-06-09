#ifndef AMNI_CORE_CAPABILITIES_H
#define AMNI_CORE_CAPABILITIES_H
#include <stdint.h>
#define AMNI_CAP_MAX_PIDS 64u
#define AMNI_CAP_CHOWN (1ull<<0)
#define AMNI_CAP_DAC_OVERRIDE (1ull<<1)
#define AMNI_CAP_FOWNER (1ull<<2)
#define AMNI_CAP_KILL (1ull<<3)
#define AMNI_CAP_NET_BIND (1ull<<4)
#define AMNI_CAP_NET_ADMIN (1ull<<5)
#define AMNI_CAP_SYS_ADMIN (1ull<<6)
#define AMNI_CAP_SYS_BOOT (1ull<<7)
#define AMNI_CAP_SYS_TIME (1ull<<8)
#define AMNI_CAP_MAC_ADMIN (1ull<<9)
#define AMNI_CAP_AUDIT_WRITE (1ull<<10)
#define AMNI_CAP_SETUID (1ull<<11)
#define AMNI_CAP_SETGID (1ull<<12)
#define AMNI_CAP_FULL 0x1FFFull
typedef struct{
    uint32_t in_use;
    uint32_t pid;
    uint64_t bounding;
    uint64_t effective;
}amni_cap_entry_t;
typedef struct{
    amni_cap_entry_t entries[AMNI_CAP_MAX_PIDS];
    uint64_t drops;
    uint64_t rejected_regrant;
    uint64_t rejected_full;
    uint64_t checks_pass;
    uint64_t checks_fail;
}amni_cap_ctx_t;
void amni_cap_init(amni_cap_ctx_t* ctx);
int amni_cap_register(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t bounding);
amni_cap_entry_t* amni_cap_find(amni_cap_ctx_t* ctx, uint32_t pid);
int amni_cap_drop_bounding(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t mask);
int amni_cap_set_effective(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t mask);
int amni_cap_exec_file(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t file_caps);
int amni_cap_check(amni_cap_ctx_t* ctx, uint32_t pid, uint64_t cap);
#endif
