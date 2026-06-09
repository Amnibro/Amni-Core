#ifndef AMNI_CORE_SPARK_H
#define AMNI_CORE_SPARK_H
#include <stdint.h>
#define AMNI_SPARK_MAX_APPS 16u
#define AMNI_SPARK_MAX_TASKS 32u
#define AMNI_SPARK_SUBMITTED 0u
#define AMNI_SPARK_RUNNING 1u
#define AMNI_SPARK_FINISHED 2u
typedef struct { uint32_t done; } amni_spark_task_t;
typedef struct { char name[64]; uint32_t status; amni_spark_task_t tasks[AMNI_SPARK_MAX_TASKS]; uint32_t n_tasks; } amni_spark_app_t;
typedef struct { amni_spark_app_t apps[AMNI_SPARK_MAX_APPS]; uint32_t n_apps; uint32_t task_runs; uint32_t rejected_not_running; } amni_spark_t;
void amni_spark_init(amni_spark_t*);
uint32_t amni_spark_submit(amni_spark_t*, const char*);
uint32_t amni_spark_start(amni_spark_t*, uint32_t);
uint32_t amni_spark_add_task(amni_spark_t*, uint32_t);
uint32_t amni_spark_run_task(amni_spark_t*, uint32_t, uint32_t);
uint32_t amni_spark_finish(amni_spark_t*, uint32_t);
#endif
