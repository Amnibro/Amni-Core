#ifndef AMNI_CORE_BACKEND_H
#define AMNI_CORE_BACKEND_H
#include <stdint.h>
#include "pci.h"
#include "mmio.h"
typedef enum {
    AMNI_BACKEND_SIM = 0,
    AMNI_BACKEND_REAL = 1
} amni_backend_kind_t;
amni_backend_kind_t amni_backend_selected(void);
int amni_backend_find_amd_gpu(pci_device_t* out_gpu);
int amni_backend_mmio_map(mmio_map_t* map, uint32_t phys_addr);
void amni_backend_mmio_write32(mmio_map_t* map, uint32_t reg, uint32_t value);
uint32_t amni_backend_mmio_read32(const mmio_map_t* map, uint32_t reg);
#endif
