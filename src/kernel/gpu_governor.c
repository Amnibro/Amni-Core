#include "amni_core/gpu_governor.h"
void amni_governor_default_policy(amni_governor_policy_t* out_policy) {
    out_policy->util_high = 0.92f;
    out_policy->temp_high_c = 84.0f;
    out_policy->frame_budget_ms = 16.6f;
    out_policy->idle_hold_ms = 500.0f;
}
amni_governor_state_t amni_governor_decide(const amni_gpu_metrics_t* m, const amni_governor_policy_t* p, float idle_elapsed_ms) {
    if (!m->has_user_input && idle_elapsed_ms >= p->idle_hold_ms) return AMNI_GOV_IDLE_FRAMEBUFFER;
    if (m->gpu_util >= p->util_high || m->gpu_temp_c >= p->temp_high_c || m->frame_time_ms > (p->frame_budget_ms * 1.75f)) return AMNI_GOV_CPU_HANDOFF;
    return AMNI_GOV_ACTIVE_GPU;
}
uint32_t amni_governor_target_fps(amni_governor_state_t state) {
    return state == AMNI_GOV_ACTIVE_GPU ? 60u : (state == AMNI_GOV_IDLE_FRAMEBUFFER ? 12u : 24u);
}
