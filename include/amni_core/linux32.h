#ifndef AMNI_CORE_LINUX32_H
#define AMNI_CORE_LINUX32_H
#include <stdint.h>
void amni_linux32_set_write(uint64_t (*w)(int, const void*, uint64_t));
int amni_linux32_run(uint64_t entry32, uint64_t image_base, uint32_t image_size, uint64_t stack_base, uint32_t stack_size, uint8_t* low_stub_page, uint32_t low_stub_addr, const char* arg0);
int amni_linux32_last_fault(void);
#endif
