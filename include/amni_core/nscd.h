#ifndef AMNI_CORE_NSCD_H
#define AMNI_CORE_NSCD_H
#include <stdint.h>
#define AMNI_NSCD_MAX 32
#define AMNI_NSCD_KEY_MAX 48
#define AMNI_NSCD_VAL_MAX 64
#define AMNI_NSCD_DB_PASSWD 0u
#define AMNI_NSCD_DB_GROUP  1u
#define AMNI_NSCD_DB_HOSTS  2u
#define AMNI_NSCD_DB_SERVICES 3u
typedef struct{
    uint32_t in_use;
    uint32_t db;
    char key[AMNI_NSCD_KEY_MAX];
    char value[AMNI_NSCD_VAL_MAX];
    uint64_t ttl_until;
}amni_nscd_entry_t;
typedef struct{
    amni_nscd_entry_t entries[AMNI_NSCD_MAX];
    uint64_t now_ts;
    uint64_t puts;
    uint64_t hits;
    uint64_t misses;
    uint64_t expired;
    uint64_t invalidates;
    uint64_t rejected_bad_db;
    uint64_t rejected_empty_key;
    uint64_t rejected_full;
}amni_nscd_ctx_t;
void amni_nscd_init(amni_nscd_ctx_t* ctx);
void amni_nscd_set_now(amni_nscd_ctx_t* ctx, uint64_t now_ts);
int amni_nscd_put(amni_nscd_ctx_t* ctx, uint32_t db, const char* key, const char* value, uint64_t ttl_s);
const char* amni_nscd_get(amni_nscd_ctx_t* ctx, uint32_t db, const char* key);
int amni_nscd_invalidate(amni_nscd_ctx_t* ctx, uint32_t db);
uint32_t amni_nscd_count(const amni_nscd_ctx_t* ctx);
#endif
