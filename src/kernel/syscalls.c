#include"amni_core/syscalls.h"
#include<stddef.h>
static amni_sys_fn_t g_sys_tbl[AMNI_MAX_SYSCALLS];
void amni_sys_init(void){for(int i=0;i<AMNI_MAX_SYSCALLS;i++)g_sys_tbl[i]=NULL;}
int amni_sys_register(uint32_t sys_num,amni_sys_fn_t fn){return(sys_num>=AMNI_MAX_SYSCALLS)?-1:(g_sys_tbl[sys_num]=fn,0);}
uint64_t amni_sys_dispatch(uint32_t sys_num,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5,uint64_t a6){return(sys_num<AMNI_MAX_SYSCALLS&&g_sys_tbl[sys_num])?g_sys_tbl[sys_num](a1,a2,a3,a4,a5,a6):(uint64_t)-1;}