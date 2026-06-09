#ifndef AMNI_CORE_KUBEFLOW_H
#define AMNI_CORE_KUBEFLOW_H
#include <stdint.h>
#define AMNI_KUBEFLOW_MAX_PIPES 16u
#define AMNI_KUBEFLOW_MAX_COMPS 32u
typedef struct { char name[64]; int parent; uint32_t done; } amni_kubeflow_comp_t;
typedef struct { char name[64]; amni_kubeflow_comp_t comps[AMNI_KUBEFLOW_MAX_COMPS]; uint32_t n_comps; } amni_kubeflow_pipe_t;
typedef struct { amni_kubeflow_pipe_t pipes[AMNI_KUBEFLOW_MAX_PIPES]; uint32_t n_pipes; uint32_t comps_run; uint32_t rejected_parent_unfinished; } amni_kubeflow_t;
void amni_kubeflow_init(amni_kubeflow_t*);
uint32_t amni_kubeflow_create_pipe(amni_kubeflow_t*, const char*);
uint32_t amni_kubeflow_add_comp(amni_kubeflow_t*, uint32_t, const char*, int);
uint32_t amni_kubeflow_run_comp(amni_kubeflow_t*, uint32_t, uint32_t);
#endif
