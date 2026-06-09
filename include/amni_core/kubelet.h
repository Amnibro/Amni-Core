#ifndef AMNI_CORE_KUBELET_H
#define AMNI_CORE_KUBELET_H
#include <stdint.h>
#define AMNI_KUBELET_POD_MAX 16
#define AMNI_KUBELET_NAME_MAX 32
#define AMNI_KUBELET_PHASE_PENDING 0u
#define AMNI_KUBELET_PHASE_RUNNING 1u
#define AMNI_KUBELET_PHASE_SUCCEEDED 2u
#define AMNI_KUBELET_PHASE_FAILED 3u
typedef struct{
    uint32_t in_use;
    char name[AMNI_KUBELET_NAME_MAX];
    uint32_t phase;
    uint32_t ready;
    uint64_t restarts;
}amni_kubelet_pod_t;
typedef struct{
    amni_kubelet_pod_t pods[AMNI_KUBELET_POD_MAX];
    uint64_t schedules;
    uint64_t transitions;
    uint64_t reports;
    uint64_t rejected_dup_pod;
    uint64_t rejected_bad_phase;
    uint64_t rejected_unknown;
    uint64_t rejected_full;
}amni_kubelet_ctx_t;
void amni_kubelet_init(amni_kubelet_ctx_t* ctx);
int amni_kubelet_schedule(amni_kubelet_ctx_t* ctx, const char* name);
int amni_kubelet_transition(amni_kubelet_ctx_t* ctx, const char* name, uint32_t phase);
int amni_kubelet_report(amni_kubelet_ctx_t* ctx, const char* name, uint32_t ready);
int amni_kubelet_restart(amni_kubelet_ctx_t* ctx, const char* name);
#endif
