#ifndef AMNI_CORE_LINUXABI_H
#define AMNI_CORE_LINUXABI_H
#include <stdint.h>
#include "amni_core/exec.h"
typedef struct { uint64_t phdr, phent, phnum, entry, at_base; } amni_linux_auxv_t;
void amni_linux_set_api(amni_kernel_api_t* api);
int64_t amni_linux_dispatch(uint64_t nr, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5);
void amni_linux_auxv_from_elf(const uint8_t* elf, uint64_t load_base, uint64_t entry, amni_linux_auxv_t* out);
void amni_linux_parse_sockaddr(const uint8_t* sa, uint16_t* family, uint16_t* port, uint32_t* ip);
int amni_linux_build_stack(uint64_t* sp, int argc, const uint64_t* argv, int envc, const uint64_t* envp, const amni_linux_auxv_t* aux, const uint8_t* rnd);
int amni_linux_run(uint64_t entry, uint8_t* stack_base, uint32_t stack_size, const amni_linux_auxv_t* aux, int argc, char** argv);
void amni_linux_exec(uint64_t entry, uint8_t* stack_base, uint32_t stack_size, const amni_linux_auxv_t* aux, int argc, char** argv);
void amni_linux_set_execve(int(*fn)(const char*, char**, char**));
void amni_linux_pump_threads(void);
void amni_linux_set_win_cr3(uint64_t cr3);
int amni_linux_exited(void);
int amni_linux_exit_code(void);
uint64_t amni_linux_last_fsbase(void);
int amni_linux_enosys_count(void);
int amni_linux_enosys_get(int i);
void amni_linux_enosys_reset(void);
void amni_linux_set_trace(void(*p)(char), int on);
void amni_linux_set_self_path(const char* p);
void amni_linux_proc_reset(void);
int amni_linux_proc_alloc(int ppid, uint64_t cr3, uint64_t rip, uint64_t rsp);
int amni_linux_proc_find(int pid);
int amni_linux_proc_set_zombie(int pid, int status);
int amni_linux_proc_reap(int ppid, int* status);
int amni_linux_proc_state(int pid);
int amni_linux_proc_count(void);
void amni_linux_set_cowfork(int on, uint64_t child_phys);
void amni_linux_set_cowfork2(uint64_t prog_cp, uint64_t stack_cp);
void amni_linux_set_win_phys(uint64_t vbase, uint64_t phys);
void amni_linux_set_stack_win(uint64_t vbase, uint64_t phys);
uint64_t amni_linux_stack_vbase(void);
int amni_linux_cow_active(void);
uint64_t amni_linux_cow_child_phys(void);
uint64_t amni_linux_cow2_exec_phys(void);
void amni_linux_cow_exec_jump(uint64_t entry, uint8_t* stack_base, uint32_t stack_size, int argc, char** argv, char** xenv, const amni_linux_auxv_t* aux);
#endif
