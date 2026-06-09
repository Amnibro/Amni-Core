#ifndef AMNI_CORE_UPOWER_H
#define AMNI_CORE_UPOWER_H
#include <stdint.h>
#define AMNI_UP_MAX 8u
#define AMNI_UP_NAME_MAX 32u
#define AMNI_UP_TYPE_AC       0u
#define AMNI_UP_TYPE_BATTERY  1u
#define AMNI_UP_TYPE_UPS      2u
#define AMNI_UP_TYPE_MOUSE    3u
#define AMNI_UP_TYPE_KEYBOARD 4u
#define AMNI_UP_TYPE_PHONE    5u
#define AMNI_UP_STATE_UNKNOWN     0u
#define AMNI_UP_STATE_CHARGING    1u
#define AMNI_UP_STATE_DISCHARGING 2u
#define AMNI_UP_STATE_EMPTY       3u
#define AMNI_UP_STATE_FULL        4u
typedef struct{
    uint32_t in_use;
    uint32_t type;
    uint32_t state;
    uint32_t percentage;
    uint32_t is_present;
    char name[AMNI_UP_NAME_MAX];
}amni_up_dev_t;
typedef struct{
    amni_up_dev_t devs[AMNI_UP_MAX];
    uint64_t adds;
    uint64_t state_changes;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_type;
    uint64_t rejected_bad_state;
    uint64_t rejected_bad_pct;
}amni_up_ctx_t;
void amni_up_init(amni_up_ctx_t* ctx);
int amni_up_add(amni_up_ctx_t* ctx, const char* name, uint32_t type);
int amni_up_set_state(amni_up_ctx_t* ctx, const char* name, uint32_t state, uint32_t percentage);
int amni_up_present(amni_up_ctx_t* ctx, const char* name, uint32_t is_present);
uint32_t amni_up_on_battery(const amni_up_ctx_t* ctx);
uint32_t amni_up_count(const amni_up_ctx_t* ctx);
#endif
