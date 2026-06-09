#ifndef AMNI_CORE_XDG_PORTAL_H
#define AMNI_CORE_XDG_PORTAL_H
#include <stdint.h>
#define AMNI_PORTAL_MAX 8u
#define AMNI_PORTAL_PERMS_MAX 16u
#define AMNI_PORTAL_APP_MAX 32u
typedef enum{
    AMNI_PORTAL_FILE_CHOOSER=0,
    AMNI_PORTAL_SCREENSHOT=1,
    AMNI_PORTAL_CAMERA=2,
    AMNI_PORTAL_LOCATION=3,
    AMNI_PORTAL_PRINT=4,
    AMNI_PORTAL_CLIPBOARD=5,
    AMNI_PORTAL_NOTIFICATION=6,
    AMNI_PORTAL_OPEN_URI=7
}amni_portal_kind_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    amni_portal_kind_t kind;
    char app[AMNI_PORTAL_APP_MAX];
    uint32_t granted;
}amni_portal_perm_t;
typedef struct{
    amni_portal_perm_t perms[AMNI_PORTAL_PERMS_MAX];
    uint32_t next_id;
    uint64_t requests;
    uint64_t grants;
    uint64_t revokes;
    uint64_t rejected_kind;
    uint64_t rejected_unknown;
}amni_portal_ctx_t;
void amni_portal_init(amni_portal_ctx_t* ctx);
uint32_t amni_portal_request(amni_portal_ctx_t* ctx, amni_portal_kind_t kind, const char* app, int grant);
int amni_portal_revoke(amni_portal_ctx_t* ctx, uint32_t id);
int amni_portal_is_granted(const amni_portal_ctx_t* ctx, amni_portal_kind_t kind, const char* app);
#endif
