#ifndef AMNI_CORE_UPDATER_H
#define AMNI_CORE_UPDATER_H
#include <stdint.h>
#define AMNI_UPDATER_SLOTS 2u
#define AMNI_UPDATER_SIG_BYTES 64u
#define AMNI_UPDATER_HASH_BYTES 32u
#define AMNI_UPDATER_STATE_IDLE 0u
#define AMNI_UPDATER_STATE_VERIFIED 1u
#define AMNI_UPDATER_STATE_APPLIED 2u
#define AMNI_UPDATER_STATE_ROLLBACK 3u
typedef struct{
    uint32_t in_use;
    uint32_t version;
    uint8_t hash[AMNI_UPDATER_HASH_BYTES];
    uint64_t applied_at_ms;
}amni_updater_slot_t;
typedef struct{
    amni_updater_slot_t slots[AMNI_UPDATER_SLOTS];
    uint32_t active_slot;
    uint32_t staged_slot;
    uint32_t state;
    uint32_t current_version;
    uint64_t now_ms;
    uint64_t verified;
    uint64_t applied;
    uint64_t rolled_back;
    uint64_t rejected_signature;
    uint64_t rejected_version;
    uint64_t rejected_hash;
}amni_updater_ctx_t;
void amni_updater_init(amni_updater_ctx_t* ctx, uint32_t current_version, const uint8_t* current_hash);
int amni_updater_verify(amni_updater_ctx_t* ctx, uint32_t new_version, const uint8_t* new_hash, const uint8_t* signature, uint32_t sig_len);
int amni_updater_apply(amni_updater_ctx_t* ctx);
int amni_updater_rollback(amni_updater_ctx_t* ctx);
uint32_t amni_updater_active_version(const amni_updater_ctx_t* ctx);
#endif
