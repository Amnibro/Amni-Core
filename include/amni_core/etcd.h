#ifndef AMNI_CORE_ETCD_H
#define AMNI_CORE_ETCD_H
#include <stdint.h>
#define AMNI_ETCD_KV_MAX 32
#define AMNI_ETCD_KEY_MAX 32
#define AMNI_ETCD_VAL_MAX 48
typedef struct{
    uint32_t in_use;
    char key[AMNI_ETCD_KEY_MAX];
    char val[AMNI_ETCD_VAL_MAX];
    uint64_t mod_revision;
}amni_etcd_kv_t;
typedef struct{
    amni_etcd_kv_t kv[AMNI_ETCD_KV_MAX];
    uint64_t revision;
    uint64_t puts;
    uint64_t gets;
    uint64_t dels;
    uint64_t cas_ok;
    uint64_t rejected_empty_key;
    uint64_t rejected_full;
    uint64_t rejected_missing;
    uint64_t rejected_cas_mismatch;
}amni_etcd_ctx_t;
void amni_etcd_init(amni_etcd_ctx_t* ctx);
int amni_etcd_put(amni_etcd_ctx_t* ctx, const char* key, const char* val);
int amni_etcd_get(amni_etcd_ctx_t* ctx, const char* key);
int amni_etcd_cas(amni_etcd_ctx_t* ctx, const char* key, uint64_t expected_rev, const char* new_val);
int amni_etcd_del(amni_etcd_ctx_t* ctx, const char* key);
#endif
