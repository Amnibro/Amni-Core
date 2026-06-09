#ifndef AMNI_CORE_PHP_FPM_H
#define AMNI_CORE_PHP_FPM_H
#include <stdint.h>
#define AMNI_PHP_POOL_MAX 8
#define AMNI_PHP_WORKER_MAX 16
#define AMNI_PHP_NAME_MAX 32
typedef struct{
    uint32_t in_use;
    char name[AMNI_PHP_NAME_MAX];
    uint32_t open;
    uint32_t worker_count;
}amni_php_pool_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t pool_idx;
    uint64_t requests;
}amni_php_worker_t;
typedef struct{
    amni_php_pool_t pools[AMNI_PHP_POOL_MAX];
    amni_php_worker_t workers[AMNI_PHP_WORKER_MAX];
    uint32_t next_id;
    uint64_t pool_opens;
    uint64_t pool_closes;
    uint64_t spawns;
    uint64_t requests;
    uint64_t rejected_dup_pool;
    uint64_t rejected_no_pool;
    uint64_t rejected_pool_closed;
    uint64_t rejected_unknown;
    uint64_t rejected_full;
}amni_php_ctx_t;
void amni_php_init(amni_php_ctx_t* ctx);
int amni_php_pool_open(amni_php_ctx_t* ctx, const char* name);
uint32_t amni_php_spawn(amni_php_ctx_t* ctx, const char* pool);
int amni_php_request(amni_php_ctx_t* ctx, uint32_t id);
int amni_php_pool_close(amni_php_ctx_t* ctx, const char* name);
#endif
