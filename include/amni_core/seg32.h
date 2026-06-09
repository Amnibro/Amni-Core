#ifndef AMNI_CORE_SEG32_H
#define AMNI_CORE_SEG32_H
#include <stdint.h>
void seg32_make_desc(uint8_t* d, uint32_t base, uint32_t limit, uint8_t access, uint8_t flags);
int seg32_encode_stub(uint8_t* b, uint32_t sentinel, uint32_t backptr_abs);
#define SEG32_ACCESS_CODE 0x9Au
#define SEG32_ACCESS_DATA 0x92u
#define SEG32_FLAGS_32 0xC0u
uint64_t seg32_read_cs(void);
void seg32_read_gdtr(uint16_t* limit, uint64_t* base);
int seg32_probe(uint8_t* sentbuf, const void* fwd6, uint8_t* backptr6, const void* oldgdtr10, const void* newgdtr10);
void seg32_emit_tramp(uint8_t* page, uint32_t base32, uint16_t sel32c, uint16_t cs64);
int seg32_run_tramp_probe(uint8_t* page, uint32_t base32, uint16_t glim, uint64_t gbase, uint16_t cs64);
#endif
