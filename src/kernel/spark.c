#include "amni_core/spark.h"
static void amsp_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_spark_init(amni_spark_t* s){ s->n_apps=0u; s->task_runs=0u; s->rejected_not_running=0u; }
uint32_t amni_spark_submit(amni_spark_t* s, const char* name){
  if(s->n_apps>=AMNI_SPARK_MAX_APPS) return 0u;
  amni_spark_app_t* a=&s->apps[s->n_apps++]; amsp_cp(a->name,name,64u); a->status=AMNI_SPARK_SUBMITTED; a->n_tasks=0u; return 1u;
}
uint32_t amni_spark_start(amni_spark_t* s, uint32_t app){
  if(app>=s->n_apps) return 0u; amni_spark_app_t* a=&s->apps[app];
  if(a->status!=AMNI_SPARK_SUBMITTED) return 0u; a->status=AMNI_SPARK_RUNNING; return 1u;
}
uint32_t amni_spark_add_task(amni_spark_t* s, uint32_t app){
  if(app>=s->n_apps) return 0u; amni_spark_app_t* a=&s->apps[app];
  if(a->n_tasks>=AMNI_SPARK_MAX_TASKS) return 0u;
  a->tasks[a->n_tasks++].done=0u; return 1u;
}
uint32_t amni_spark_run_task(amni_spark_t* s, uint32_t app, uint32_t tix){
  if(app>=s->n_apps) return 0u; amni_spark_app_t* a=&s->apps[app];
  if(a->status!=AMNI_SPARK_RUNNING){ ++s->rejected_not_running; return 0u; }
  if(tix>=a->n_tasks) return 0u;
  a->tasks[tix].done=1u; ++s->task_runs; return 1u;
}
uint32_t amni_spark_finish(amni_spark_t* s, uint32_t app){
  if(app>=s->n_apps) return 0u; amni_spark_app_t* a=&s->apps[app];
  if(a->status!=AMNI_SPARK_RUNNING) return 0u; a->status=AMNI_SPARK_FINISHED; return 1u;
}
