#ifndef AMNI_CORE_MODEM_MANAGER_H
#define AMNI_CORE_MODEM_MANAGER_H
#include <stdint.h>
#define AMNI_MM_MAX 4u
#define AMNI_MM_ID_MAX 32u
#define AMNI_MM_IMEI_MAX 20u
#define AMNI_MM_OP_MAX 24u
#define AMNI_MM_TECH_2G 0u
#define AMNI_MM_TECH_3G 1u
#define AMNI_MM_TECH_4G 2u
#define AMNI_MM_TECH_5G 3u
typedef struct{
    uint32_t in_use;
    uint32_t technology;
    uint32_t sim_locked;
    int32_t signal_dbm;
    char device_id[AMNI_MM_ID_MAX];
    char imei[AMNI_MM_IMEI_MAX];
    char operator[AMNI_MM_OP_MAX];
}amni_mm_modem_t;
typedef struct{
    amni_mm_modem_t modems[AMNI_MM_MAX];
    uint64_t registers;
    uint64_t unlocks;
    uint64_t signal_updates;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_tech;
    uint64_t rejected_sim_locked;
    uint64_t rejected_bad_pin;
}amni_mm_ctx_t;
void amni_mm_init(amni_mm_ctx_t* ctx);
int amni_mm_register(amni_mm_ctx_t* ctx, const char* device_id, const char* imei, uint32_t technology, uint32_t sim_locked);
int amni_mm_unlock(amni_mm_ctx_t* ctx, const char* device_id, uint32_t pin);
int amni_mm_set_signal(amni_mm_ctx_t* ctx, const char* device_id, int32_t dbm);
int amni_mm_register_operator(amni_mm_ctx_t* ctx, const char* device_id, const char* op);
uint32_t amni_mm_count(const amni_mm_ctx_t* ctx);
#endif
