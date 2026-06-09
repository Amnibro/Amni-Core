#ifndef AMNI_CORE_VAULT_H
#define AMNI_CORE_VAULT_H
#include <stdint.h>
#define AMNI_VAULT_SECRET_MAX 16
#define AMNI_VAULT_LEASE_MAX 16
#define AMNI_VAULT_NAME_MAX 32
#define AMNI_VAULT_VAL_MAX 48
typedef struct{
    uint32_t in_use;
    char path[AMNI_VAULT_NAME_MAX];
    char val[AMNI_VAULT_VAL_MAX];
    uint32_t version;
}amni_vault_secret_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t secret_idx;
    uint32_t ttl_s;
    uint32_t revoked;
}amni_vault_lease_t;
typedef struct{
    amni_vault_secret_t secrets[AMNI_VAULT_SECRET_MAX];
    amni_vault_lease_t leases[AMNI_VAULT_LEASE_MAX];
    uint32_t next_lease;
    uint32_t sealed;
    uint64_t unseals;
    uint64_t seals;
    uint64_t writes;
    uint64_t reads;
    uint64_t lease_issues;
    uint64_t lease_revokes;
    uint64_t rejected_sealed;
    uint64_t rejected_no_secret;
    uint64_t rejected_full;
    uint64_t rejected_unknown_lease;
    uint64_t rejected_empty_path;
}amni_vault_ctx_t;
void amni_vault_init(amni_vault_ctx_t* ctx);
int amni_vault_unseal(amni_vault_ctx_t* ctx);
int amni_vault_seal(amni_vault_ctx_t* ctx);
int amni_vault_write(amni_vault_ctx_t* ctx, const char* path, const char* val);
int amni_vault_read(amni_vault_ctx_t* ctx, const char* path);
uint32_t amni_vault_lease(amni_vault_ctx_t* ctx, const char* path, uint32_t ttl_s);
int amni_vault_revoke(amni_vault_ctx_t* ctx, uint32_t lease_id);
#endif
