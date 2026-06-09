#ifndef AMNI_CORE_AUTOTOOLS_H
#define AMNI_CORE_AUTOTOOLS_H
#include <stdint.h>
#define AMNI_AUTO_PKG_MAX 8
#define AMNI_AUTO_NAME_MAX 48
#define AMNI_AUTO_PHASE_INIT 0u
#define AMNI_AUTO_PHASE_CONFIGURED 1u
#define AMNI_AUTO_PHASE_MADE 2u
#define AMNI_AUTO_PHASE_INSTALLED 3u
typedef struct{
    uint32_t in_use;
    char name[AMNI_AUTO_NAME_MAX];
    uint32_t phase;
}amni_auto_pkg_t;
typedef struct{
    amni_auto_pkg_t pkgs[AMNI_AUTO_PKG_MAX];
    uint64_t adds;
    uint64_t configures;
    uint64_t makes;
    uint64_t installs;
    uint64_t rejected_dup_pkg;
    uint64_t rejected_no_pkg;
    uint64_t rejected_bad_phase;
    uint64_t rejected_full;
}amni_auto_ctx_t;
void amni_auto_init(amni_auto_ctx_t* ctx);
int amni_auto_add(amni_auto_ctx_t* ctx, const char* name);
int amni_auto_configure(amni_auto_ctx_t* ctx, const char* name);
int amni_auto_make(amni_auto_ctx_t* ctx, const char* name);
int amni_auto_install(amni_auto_ctx_t* ctx, const char* name);
#endif
