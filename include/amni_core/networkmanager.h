#ifndef AMNI_CORE_NETWORKMANAGER_H
#define AMNI_CORE_NETWORKMANAGER_H
#include <stdint.h>
#define AMNI_NM_MAX 16u
#define AMNI_NM_UUID_MAX 40u
#define AMNI_NM_NAME_MAX 48u
#define AMNI_NM_TYPE_ETHERNET 0u
#define AMNI_NM_TYPE_WIFI     1u
#define AMNI_NM_TYPE_VPN      2u
#define AMNI_NM_TYPE_BRIDGE   3u
typedef struct{
    uint32_t in_use;
    uint32_t type;
    uint32_t autoconnect;
    uint32_t active;
    char uuid[AMNI_NM_UUID_MAX];
    char name[AMNI_NM_NAME_MAX];
}amni_nm_conn_t;
typedef struct{
    amni_nm_conn_t conns[AMNI_NM_MAX];
    uint64_t adds;
    uint64_t activations;
    uint64_t deactivations;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_type;
    uint64_t rejected_already_active;
    uint64_t rejected_not_active;
}amni_nm_ctx_t;
void amni_nm_init(amni_nm_ctx_t* ctx);
int amni_nm_add(amni_nm_ctx_t* ctx, const char* uuid, const char* name, uint32_t type, uint32_t autoconnect);
int amni_nm_activate(amni_nm_ctx_t* ctx, const char* uuid);
int amni_nm_deactivate(amni_nm_ctx_t* ctx, const char* uuid);
int amni_nm_remove(amni_nm_ctx_t* ctx, const char* uuid);
uint32_t amni_nm_active_count(const amni_nm_ctx_t* ctx);
uint32_t amni_nm_count(const amni_nm_ctx_t* ctx);
#endif
