#ifndef AMNI_CORE_LINUX32_H
#define AMNI_CORE_LINUX32_H
#include <stdint.h>
typedef struct { uint32_t phdr, phent, phnum, entry, base; } amni_l32_aux_t;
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
#endif
