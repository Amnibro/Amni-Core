#include"amni_core/load_balancer.h"
#include<stddef.h>
static amni_sm_t g_sms[AMNI_MAX_SM];
void amni_lb_init(void){for(int i=0;i<AMNI_MAX_SM;i++){g_sms[i].id=i;g_sms[i].load=0;for(int j=0;j<AMNI_MAX_TASKS_PER_SM;j++)g_sms[i].tasks[j]=0;}}
uint32_t amni_lb_get_least_loaded_sm(void){uint32_t min_l=0xFFFFFFFF,min_id=0;for(int i=0;i<AMNI_MAX_SM;i++){if(g_sms[i].load<min_l){min_l=g_sms[i].load;min_id=i;}}return min_id;}
int amni_lb_assign_task(uint32_t task_id){uint32_t sm=amni_lb_get_least_loaded_sm();return(g_sms[sm].load>=AMNI_MAX_TASKS_PER_SM)?-1:(g_sms[sm].tasks[g_sms[sm].load++]=task_id,sm);}
int amni_lb_remove_task(uint32_t sm_id,uint32_t task_id){if(sm_id>=AMNI_MAX_SM)return-1;for(uint32_t i=0;i<g_sms[sm_id].load;i++){if(g_sms[sm_id].tasks[i]==task_id){g_sms[sm_id].tasks[i]=g_sms[sm_id].tasks[--g_sms[sm_id].load];return 0;}}return-1;}
int amni_lb_migrate_task(uint32_t task_id,uint32_t src_sm,uint32_t dst_sm){return(amni_lb_remove_task(src_sm,task_id)==0)?((g_sms[dst_sm].load<AMNI_MAX_TASKS_PER_SM)?(g_sms[dst_sm].tasks[g_sms[dst_sm].load++]=task_id,0):-1):-1;}
int amni_lb_cpu_gpu_migrate(uint32_t task_id,int to_gpu){return to_gpu?amni_lb_assign_task(task_id):0;}