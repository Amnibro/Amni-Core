#include <string.h>
#include "amni_core/mmio.h"
int mmio_map(mmio_map_t* map, uint32_t phys_addr) {
    memset(map, 0, sizeof(*map));
    map->mapped = 1u;
    map->phys_base = phys_addr;
    return 1;
}
void mmio_write32(mmio_map_t* map, uint32_t reg, uint32_t value) {
    if (!map->mapped) return;
    map->regs[reg] = value;
}
uint32_t mmio_read32(const mmio_map_t* map, uint32_t reg) {
    if (!map->mapped) return 0u;
    return map->regs[reg];
}
