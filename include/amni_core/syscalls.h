#ifndef AMNI_SYSCALLS_H
#define AMNI_SYSCALLS_H
#include<stdint.h>
#define AMNI_MAX_SYSCALLS 512
typedef uint64_t(*amni_sys_fn_t)(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
void amni_sys_init(void);
int amni_sys_register(uint32_t sys_num,amni_sys_fn_t fn);
uint64_t amni_sys_dispatch(uint32_t sys_num,uint64_t a1,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5,uint64_t a6);

/* Defined in syscall_handlers.c — registers all native syscall handlers */
void amni_syscall_register_all(void);
#endif