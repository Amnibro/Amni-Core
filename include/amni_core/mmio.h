#ifndef AMNI_CORE_MMIO_H
#define AMNI_CORE_MMIO_H
#include <stdint.h>
typedef struct {
    uint32_t regs[0x10000];
    uint8_t mapped;
    uint32_t phys_base;
} mmio_map_t;
int mmio_map(mmio_map_t* map, uint32_t phys_addr);
void mmio_write32(mmio_map_t* map, uint32_t reg, uint32_t value);
uint32_t mmio_read32(const mmio_map_t* map, uint32_t reg);
#endif
