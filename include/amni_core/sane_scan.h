#ifndef AMNI_CORE_SANE_SCAN_H
#define AMNI_CORE_SANE_SCAN_H
#include <stdint.h>
#define AMNI_SANE_MAX 2u
#define AMNI_SANE_NAME_MAX 32u
#define AMNI_SANE_VENDOR_MAX 32u
#define AMNI_SANE_DEV_IDLE    0u
#define AMNI_SANE_DEV_SCANNING 1u
typedef struct{
    uint32_t in_use;
    uint32_t state;
    uint32_t dpi;
    uint32_t pages;
    char name[AMNI_SANE_NAME_MAX];
    char vendor[AMNI_SANE_VENDOR_MAX];
}amni_sane_dev_t;
typedef struct{
    amni_sane_dev_t devs[AMNI_SANE_MAX];
    uint64_t adds;
    uint64_t begins;
    uint64_t commits;
    uint64_t aborts;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_busy;
    uint64_t rejected_not_scanning;
    uint64_t rejected_bad_dpi;
}amni_sane_ctx_t;
void amni_sane_init(amni_sane_ctx_t* ctx);
int amni_sane_add(amni_sane_ctx_t* ctx, const char* name, const char* vendor);
int amni_sane_begin(amni_sane_ctx_t* ctx, const char* name, uint32_t dpi);
int amni_sane_commit(amni_sane_ctx_t* ctx, const char* name);
int amni_sane_abort(amni_sane_ctx_t* ctx, const char* name);
uint32_t amni_sane_count(const amni_sane_ctx_t* ctx);
uint32_t amni_sane_scanning_count(const amni_sane_ctx_t* ctx);
#endif
