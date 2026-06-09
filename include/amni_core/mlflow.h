#ifndef AMNI_CORE_MLFLOW_H
#define AMNI_CORE_MLFLOW_H
#include <stdint.h>
#define AMNI_MLFLOW_MAX_EXPS 16u
#define AMNI_MLFLOW_MAX_RUNS 32u
#define AMNI_MLFLOW_ACTIVE 0u
#define AMNI_MLFLOW_FINISHED 1u
#define AMNI_MLFLOW_FAILED 2u
typedef struct { uint32_t status; uint32_t n_metrics; } amni_mlflow_run_t;
typedef struct { char name[64]; amni_mlflow_run_t runs[AMNI_MLFLOW_MAX_RUNS]; uint32_t n_runs; } amni_mlflow_exp_t;
typedef struct { amni_mlflow_exp_t exps[AMNI_MLFLOW_MAX_EXPS]; uint32_t n_exps; uint32_t metrics_logged; uint32_t rejected_not_active; } amni_mlflow_t;
void amni_mlflow_init(amni_mlflow_t*);
uint32_t amni_mlflow_create_exp(amni_mlflow_t*, const char*);
uint32_t amni_mlflow_start_run(amni_mlflow_t*, uint32_t);
uint32_t amni_mlflow_log_metric(amni_mlflow_t*, uint32_t, uint32_t);
uint32_t amni_mlflow_finish_run(amni_mlflow_t*, uint32_t, uint32_t, uint32_t);
#endif
