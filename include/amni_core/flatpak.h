#ifndef AMNI_CORE_FLATPAK_H
#define AMNI_CORE_FLATPAK_H
#include <stdint.h>
#define AMNI_FLATPAK_MAX 8u
#define AMNI_FLATPAK_APPID_MAX 64u
#define AMNI_FLATPAK_RUNTIME_MAX 48u
#define AMNI_FLATPAK_PERM_NETWORK  (1u<<0)
#define AMNI_FLATPAK_PERM_CAMERA   (1u<<1)
#define AMNI_FLATPAK_PERM_AUDIO    (1u<<2)
#define AMNI_FLATPAK_PERM_HOME     (1u<<3)
#define AMNI_FLATPAK_PERM_BLUETOOTH (1u<<4)
#define AMNI_FLATPAK_PERM_LOCATION (1u<<5)
typedef struct{
    uint32_t in_use;
    uint32_t permissions;
    char app_id[AMNI_FLATPAK_APPID_MAX];
    char runtime[AMNI_FLATPAK_RUNTIME_MAX];
}amni_flatpak_app_t;
typedef struct{
    amni_flatpak_app_t apps[AMNI_FLATPAK_MAX];
    uint64_t installs;
    uint64_t uninstalls;
    uint64_t grants;
    uint64_t revokes;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_no_runtime;
}amni_flatpak_ctx_t;
void amni_flatpak_init(amni_flatpak_ctx_t* ctx);
int amni_flatpak_install(amni_flatpak_ctx_t* ctx, const char* app_id, const char* runtime);
int amni_flatpak_uninstall(amni_flatpak_ctx_t* ctx, const char* app_id);
int amni_flatpak_grant(amni_flatpak_ctx_t* ctx, const char* app_id, uint32_t perm);
int amni_flatpak_revoke(amni_flatpak_ctx_t* ctx, const char* app_id, uint32_t perm);
int amni_flatpak_has(const amni_flatpak_ctx_t* ctx, const char* app_id, uint32_t perm);
uint32_t amni_flatpak_count(const amni_flatpak_ctx_t* ctx);
#endif
