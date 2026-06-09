#ifndef AMNI_CORE_REDIS_H
#define AMNI_CORE_REDIS_H
#include <stdint.h>
#define AMNI_REDIS_MAX 32
#define AMNI_REDIS_KEY_MAX 32
#define AMNI_REDIS_VAL_MAX 64
typedef struct{
    uint32_t in_use;
    char key[AMNI_REDIS_KEY_MAX];
    char val[AMNI_REDIS_VAL_MAX];
    uint32_t expired;
}amni_redis_kv_t;
typedef struct{
    amni_redis_kv_t kv[AMNI_REDIS_MAX];
    uint64_t sets;
    uint64_t gets;
    uint64_t hits;
    uint64_t dels;
    uint64_t expires;
    uint64_t rejected_empty_key;
    uint64_t rejected_full;
    uint64_t rejected_missing;
}amni_redis_ctx_t;
void amni_redis_init(amni_redis_ctx_t* ctx);
int amni_redis_set(amni_redis_ctx_t* ctx, const char* key, const char* val);
int amni_redis_get(amni_redis_ctx_t* ctx, const char* key, char* out, uint32_t cap);
int amni_redis_del(amni_redis_ctx_t* ctx, const char* key);
int amni_redis_expire(amni_redis_ctx_t* ctx, const char* key);
uint32_t amni_redis_size(const amni_redis_ctx_t* ctx);
#endif
