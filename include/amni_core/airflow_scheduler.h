#ifndef AMNI_CORE_AIRFLOW_SCHEDULER_H
#define AMNI_CORE_AIRFLOW_SCHEDULER_H
#include <stdint.h>
#define AMNI_AFS_MAX_DAGS 16u
typedef struct { uint32_t dag_id; uint32_t start; uint32_t end; } amni_afs_dag_t;
typedef struct { amni_afs_dag_t dags[AMNI_AFS_MAX_DAGS]; uint32_t n_dags; uint32_t now; uint32_t scheduled; uint32_t rejected_outside_schedule; } amni_afs_t;
void amni_afs_init(amni_afs_t*);
uint32_t amni_afs_register(amni_afs_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_afs_advance(amni_afs_t*, uint32_t);
uint32_t amni_afs_trigger(amni_afs_t*, uint32_t);
#endif
