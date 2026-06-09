#ifndef AMNI_LOAD_BALANCER_H
#define AMNI_LOAD_BALANCER_H
#include<stdint.h>
#define AMNI_MAX_SM 64
#define AMNI_MAX_TASKS_PER_SM 256
typedef struct{uint32_t id;uint32_t load;uint32_t tasks[AMNI_MAX_TASKS_PER_SM];}amni_sm_t;
void amni_lb_init(void);
int amni_lb_assign_task(uint32_t task_id);
int amni_lb_remove_task(uint32_t sm_id,uint32_t task_id);
int amni_lb_migrate_task(uint32_t task_id,uint32_t src_sm,uint32_t dst_sm);
uint32_t amni_lb_get_least_loaded_sm(void);
int amni_lb_cpu_gpu_migrate(uint32_t task_id,int to_gpu);
#endif