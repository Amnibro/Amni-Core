#ifndef AMNI_CORE_GPU_GOVERNOR_H
#define AMNI_CORE_GPU_GOVERNOR_H
#include <stdint.h>
typedef enum {
    AMNI_GOV_ACTIVE_GPU = 0,
    AMNI_GOV_IDLE_FRAMEBUFFER = 1,
    AMNI_GOV_CPU_HANDOFF = 2
} amni_governor_state_t;
typedef struct {
    float gpu_util;
    float gpu_temp_c;
    float frame_time_ms;
    uint8_t has_user_input;
} amni_gpu_metrics_t;
typedef struct {
    float util_high;
    float temp_high_c;
    float frame_budget_ms;
    float idle_hold_ms;
} amni_governor_policy_t;
void amni_governor_default_policy(amni_governor_policy_t* out_policy);
amni_governor_state_t amni_governor_decide(const amni_gpu_metrics_t* metrics, const amni_governor_policy_t* policy, float idle_elapsed_ms);
uint32_t amni_governor_target_fps(amni_governor_state_t state);
#endif
