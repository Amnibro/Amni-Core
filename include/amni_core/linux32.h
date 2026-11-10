#ifndef AMNI_CORE_LINUX32_H
#define AMNI_CORE_LINUX32_H
#include <stdint.h>
typedef struct { uint32_t phdr, phent, phnum, entry, base; } amni_l32_aux_t;
typedef struct { uint64_t entry; amni_l32_aux_t aux; uint64_t img_base; uint32_t img_size; uint64_t interp_base; uint32_t interp_size; uint64_t stack_base; uint32_t stack_size; } amni_l32_exec_t;
void amni_linux32_set_execve(int (*f)(const char* path, char** argv, char** envp, amni_l32_exec_t* out));
int amni_linux32_run(uint64_t entry32, uint64_t image_base, uint32_t image_size, uint64_t stack_base, uint32_t stack_size, uint8_t* low_stub_page, uint32_t low_stub_addr, int argc, char** argv, const amni_l32_aux_t* aux);
int amni_linux32_last_fault(void);
uint64_t amni_linux32_last_cr2(void);
int amni_linux32_last_faultvec(void);
uint64_t amni_linux32_last_frame(int i);
void amni_linux32_set_log(void (*s)(char));
void amni_linux32_set_trace(int on);
void amni_linux32_set_lowalloc(uint64_t (*f)(uint64_t));
void amni_linux32_add_region(uint64_t v, uint64_t s);
void amni_linux32_reset_regions(void);
void amni_linux32_set_winhook(int64_t (*h)(uint32_t idx, uint32_t* esp), uint32_t teb32);
void amni_linux32_exit(int code);
int64_t amni_linux32_callback(uint32_t fn, const uint32_t* args, int n);
#endif
