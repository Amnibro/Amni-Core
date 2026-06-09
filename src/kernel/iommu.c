#include <string.h>
#include "amni_core/iommu.h"

void amni_iommu_init(amni_iommu_t* iommu) {
    memset(iommu, 0, sizeof(*iommu));
    iommu->next_domain = 1;
}

int amni_iommu_map_device(amni_iommu_t* iommu, uint32_t device_id,
                          amni_addr_space_t* addr_space) {
    if (!iommu || !addr_space) return 0;
    /* Check for duplicate */
    for (uint32_t i = 0; i < iommu->count; i++) {
        if (iommu->entries[i].device_id == device_id && iommu->entries[i].enabled)
            return 0;
    }
    if (iommu->count >= AMNI_IOMMU_MAX_ENTRIES) return 0;
    amni_iommu_entry_t* e = &iommu->entries[iommu->count++];
    e->device_id = device_id;
    e->domain_id = iommu->next_domain++;
    e->addr_space = addr_space;
    e->enabled = 1;
    e->bypass = 0;
    return 1;
}

int amni_iommu_unmap_device(amni_iommu_t* iommu, uint32_t device_id) {
    if (!iommu) return 0;
    for (uint32_t i = 0; i < iommu->count; i++) {
        amni_iommu_entry_t* e = &iommu->entries[i];
        if (e->device_id == device_id && e->enabled) {
            e->enabled = 0;
            e->addr_space = 0;
            return 1;
        }
    }
    return 0;
}

amni_iommu_entry_t* amni_iommu_lookup(amni_iommu_t* iommu, uint32_t device_id) {
    if (!iommu) return 0;
    for (uint32_t i = 0; i < iommu->count; i++) {
        if (iommu->entries[i].device_id == device_id && iommu->entries[i].enabled)
            return &iommu->entries[i];
    }
    return 0;
}

int amni_iommu_set_bypass(amni_iommu_t* iommu, uint32_t device_id, uint8_t bypass) {
    amni_iommu_entry_t* e = amni_iommu_lookup(iommu, device_id);
    if (!e) return 0;
    e->bypass = bypass;
    return 1;
}

uint64_t amni_iommu_translate(amni_iommu_t* iommu, uint32_t device_id, uint64_t dma_addr) {
    amni_iommu_entry_t* e = amni_iommu_lookup(iommu, device_id);
    if (!e) return AMNI_VMEM_INVALID;
    if (e->bypass) return dma_addr; /* passthrough */
    if (!e->addr_space) return AMNI_VMEM_INVALID;
    return amni_vmem_translate(e->addr_space, dma_addr);
}

uint32_t amni_iommu_device_count(const amni_iommu_t* iommu) {
    if (!iommu) return 0;
    uint32_t n = 0;
    for (uint32_t i = 0; i < iommu->count; i++)
        if (iommu->entries[i].enabled) n++;
    return n;
}
