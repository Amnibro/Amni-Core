#include <stdio.h>
#include "amni_core/mmio.h"
int mmio_map_real(mmio_map_t* map, uint32_t phys_addr) {
    (void)map;
    (void)phys_addr;
    fprintf(stderr, "[REAL][MMIO] Not implemented yet. Set AMNI_BACKEND=sim for host validation.\n");
    return 0;
}
void mmio_write32_real(mmio_map_t* map, uint32_t reg, uint32_t value) {
    (void)map;
    (void)reg;
    (void)value;
}
uint32_t mmio_read32_real(const mmio_map_t* map, uint32_t reg) {
    (void)map;
    (void)reg;
    return 0u;
}
