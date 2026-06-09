#ifndef AMNI_CORE_GNOME_KEYRING_H
#define AMNI_CORE_GNOME_KEYRING_H
#include <stdint.h>
#define AMNI_GK_MAX 16
#define AMNI_GK_LABEL_MAX 48
#define AMNI_GK_SECRET_MAX 96
#define AMNI_GK_TYPE_PASSWORD 0u
#define AMNI_GK_TYPE_NOTE     1u
#define AMNI_GK_TYPE_KEY      2u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t type;
    char label[AMNI_GK_LABEL_MAX];
    char secret[AMNI_GK_SECRET_MAX];
}amni_gk_item_t;
typedef struct{
    amni_gk_item_t items[AMNI_GK_MAX];
    uint32_t next_id;
    uint32_t locked;
    uint64_t stores;
    uint64_t fetches;
    uint64_t deletes;
    uint64_t locks;
    uint64_t unlocks;
    uint64_t rejected_bad_type;
    uint64_t rejected_dup_label;
    uint64_t rejected_locked;
    uint64_t rejected_unknown;
    uint64_t rejected_full;
}amni_gk_ctx_t;
void amni_gk_init(amni_gk_ctx_t* ctx);
void amni_gk_lock(amni_gk_ctx_t* ctx);
void amni_gk_unlock(amni_gk_ctx_t* ctx);
uint32_t amni_gk_store(amni_gk_ctx_t* ctx, uint32_t type, const char* label, const char* secret);
const char* amni_gk_fetch(amni_gk_ctx_t* ctx, uint32_t id);
int amni_gk_delete(amni_gk_ctx_t* ctx, uint32_t id);
uint32_t amni_gk_count(const amni_gk_ctx_t* ctx);
#endif
