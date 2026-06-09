#ifndef AMNI_CORE_WANDB_H
#define AMNI_CORE_WANDB_H
#include <stdint.h>
#define AMNI_WANDB_MAX_PROJS 16u
#define AMNI_WANDB_MAX_RUNS 32u
#define AMNI_WANDB_RUNNING 0u
#define AMNI_WANDB_FINISHED 1u
typedef struct { uint32_t status; uint32_t n_logs; } amni_wandb_run_t;
typedef struct { char name[64]; amni_wandb_run_t runs[AMNI_WANDB_MAX_RUNS]; uint32_t n_runs; } amni_wandb_proj_t;
typedef struct { amni_wandb_proj_t projs[AMNI_WANDB_MAX_PROJS]; uint32_t n_projs; uint32_t logs_total; uint32_t rejected_not_running; } amni_wandb_t;
void amni_wandb_init(amni_wandb_t*);
uint32_t amni_wandb_create_proj(amni_wandb_t*, const char*);
uint32_t amni_wandb_start_run(amni_wandb_t*, uint32_t);
uint32_t amni_wandb_log(amni_wandb_t*, uint32_t, uint32_t);
uint32_t amni_wandb_finish(amni_wandb_t*, uint32_t, uint32_t);
#endif
