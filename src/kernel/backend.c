#include <stdlib.h>
#include <string.h>
#include "amni_core/backend.h"
int pci_find_amd_gpu(pci_device_t* out_gpu);
int mmio_map(mmio_map_t* map, uint32_t phys_addr);
void mmio_write32(mmio_map_t* map, uint32_t reg, uint32_t value);
uint32_t mmio_read32(const mmio_map_t* map, uint32_t reg);
int pci_find_amd_gpu_real(pci_device_t* out_gpu);
int mmio_map_real(mmio_map_t* map, uint32_t phys_addr);
void mmio_write32_real(mmio_map_t* map, uint32_t reg, uint32_t value);
uint32_t mmio_read32_real(const mmio_map_t* map, uint32_t reg);
amni_backend_kind_t amni_backend_selected(void) {
    const char* env = getenv("AMNI_BACKEND");
    return (env && strcmp(env, "real") == 0) ? AMNI_BACKEND_REAL : AMNI_BACKEND_SIM;
}
int amni_backend_find_amd_gpu(pci_device_t* out_gpu) {
    return (amni_backend_selected() == AMNI_BACKEND_REAL) ? pci_find_amd_gpu_real(out_gpu) : pci_find_amd_gpu(out_gpu);
}
int amni_backend_mmio_map(mmio_map_t* map, uint32_t phys_addr) {
    return (amni_backend_selected() == AMNI_BACKEND_REAL) ? mmio_map_real(map, phys_addr) : mmio_map(map, phys_addr);
}
void amni_backend_mmio_write32(mmio_map_t* map, uint32_t reg, uint32_t value) {
    (amni_backend_selected() == AMNI_BACKEND_REAL) ? mmio_write32_real(map, reg, value) : mmio_write32(map, reg, value);
}
uint32_t amni_backend_mmio_read32(const mmio_map_t* map, uint32_t reg) {
    return (amni_backend_selected() == AMNI_BACKEND_REAL) ? mmio_read32_real(map, reg) : mmio_read32(map, reg);
}
