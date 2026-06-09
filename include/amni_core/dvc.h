#ifndef AMNI_CORE_DVC_H
#define AMNI_CORE_DVC_H
#include <stdint.h>
#define AMNI_DVC_MAX_STAGES 16u
#define AMNI_DVC_MAX_DEPS 16u
#define AMNI_DVC_MAX_OUTS 16u
#define AMNI_DVC_MAX_TRACKED 128u
typedef struct { char name[64]; uint32_t deps[AMNI_DVC_MAX_DEPS]; uint32_t n_deps; uint32_t outs[AMNI_DVC_MAX_OUTS]; uint32_t n_outs; uint32_t ran; } amni_dvc_stage_t;
typedef struct { amni_dvc_stage_t stages[AMNI_DVC_MAX_STAGES]; uint32_t n_stages; uint32_t tracked[AMNI_DVC_MAX_TRACKED]; uint32_t n_tracked; uint32_t stages_run; uint32_t rejected_dep_missing; } amni_dvc_t;
void amni_dvc_init(amni_dvc_t*);
uint32_t amni_dvc_track(amni_dvc_t*, uint32_t);
uint32_t amni_dvc_add_stage(amni_dvc_t*, const char*);
uint32_t amni_dvc_add_dep(amni_dvc_t*, uint32_t, uint32_t);
uint32_t amni_dvc_add_out(amni_dvc_t*, uint32_t, uint32_t);
uint32_t amni_dvc_run(amni_dvc_t*, uint32_t);
#endif
