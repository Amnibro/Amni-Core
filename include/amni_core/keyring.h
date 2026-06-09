#ifndef AMNI_CORE_KEYRING_H
#define AMNI_CORE_KEYRING_H
#include <stdint.h>
#define AMNI_KEYRING_COLLECTIONS_MAX 4u
#define AMNI_KEYRING_ITEMS_MAX 32u
#define AMNI_KEYRING_NAME_MAX 48u
#define AMNI_KEYRING_SECRET_MAX 256u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_KEYRING_NAME_MAX];
    uint32_t unlocked;
}amni_keyring_collection_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t collection_id;
    char label[AMNI_KEYRING_NAME_MAX];
    uint8_t secret[AMNI_KEYRING_SECRET_MAX];
    uint32_t secret_len;
}amni_keyring_item_t;
typedef struct{
    amni_keyring_collection_t collections[AMNI_KEYRING_COLLECTIONS_MAX];
    amni_keyring_item_t items[AMNI_KEYRING_ITEMS_MAX];
    uint32_t next_id;
    uint64_t stored;
    uint64_t retrieved;
    uint64_t rejected_locked;
    uint64_t rejected_duplicate;
    uint64_t rejected_empty;
    uint64_t rejected_oversize;
}amni_keyring_ctx_t;
void amni_keyring_init(amni_keyring_ctx_t* ctx);
uint32_t amni_keyring_collection_create(amni_keyring_ctx_t* ctx, const char* name);
int amni_keyring_unlock(amni_keyring_ctx_t* ctx, uint32_t collection_id);
int amni_keyring_lock(amni_keyring_ctx_t* ctx, uint32_t collection_id);
uint32_t amni_keyring_store(amni_keyring_ctx_t* ctx, uint32_t collection_id, const char* label, const uint8_t* secret, uint32_t secret_len);
int amni_keyring_lookup(amni_keyring_ctx_t* ctx, uint32_t collection_id, const char* label, uint8_t* out, uint32_t cap, uint32_t* out_len);
int amni_keyring_delete(amni_keyring_ctx_t* ctx, uint32_t item_id);
#endif
