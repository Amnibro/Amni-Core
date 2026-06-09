#ifndef AMNI_CORE_AIRFLOW_H
#define AMNI_CORE_AIRFLOW_H
#include <stdint.h>
#define AMNI_AIRFLOW_MAX_DAGS 16u
#define AMNI_AIRFLOW_MAX_TASKS 32u
typedef struct { char id[64]; int parent; uint32_t done; } amni_airflow_task_t;
typedef struct { char name[64]; amni_airflow_task_t tasks[AMNI_AIRFLOW_MAX_TASKS]; uint32_t n_tasks; } amni_airflow_dag_t;
typedef struct { amni_airflow_dag_t dags[AMNI_AIRFLOW_MAX_DAGS]; uint32_t n_dags; uint32_t tasks_run; uint32_t rejected_dep_unmet; } amni_airflow_t;
void amni_airflow_init(amni_airflow_t*);
uint32_t amni_airflow_add_dag(amni_airflow_t*, const char*);
uint32_t amni_airflow_add_task(amni_airflow_t*, uint32_t, const char*, int);
uint32_t amni_airflow_run_task(amni_airflow_t*, uint32_t, uint32_t);
#endif
