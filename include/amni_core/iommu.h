#ifndef AMNI_CORE_IOMMU_H
#define AMNI_CORE_IOMMU_H
#include <stdint.h>
#include "amni_core/vmem.h"

#define AMNI_IOMMU_MAX_ENTRIES 64u
#define AMNI_IOMMU_INVALID_DOMAIN 0xFFFFFFFFu

typedef struct {
    uint32_t device_id;         /* PCI BDF encoding */
    uint32_t domain_id;         /* isolation domain */
    amni_addr_space_t* addr_space;
    uint8_t enabled;
    uint8_t bypass;             /* 1 = DMA bypass (trusted device) */
} amni_iommu_entry_t;

typedef struct {
    amni_iommu_entry_t entries[AMNI_IOMMU_MAX_ENTRIES];
    uint32_t count;
    uint32_t next_domain;
} amni_iommu_t;

void amni_iommu_init(amni_iommu_t* iommu);
int amni_iommu_map_device(amni_iommu_t* iommu, uint32_t device_id,
                          amni_addr_space_t* addr_space);
int amni_iommu_unmap_device(amni_iommu_t* iommu, uint32_t device_id);
amni_iommu_entry_t* amni_iommu_lookup(amni_iommu_t* iommu, uint32_t device_id);
int amni_iommu_set_bypass(amni_iommu_t* iommu, uint32_t device_id, uint8_t bypass);
uint64_t amni_iommu_translate(amni_iommu_t* iommu, uint32_t device_id, uint64_t dma_addr);
uint32_t amni_iommu_device_count(const amni_iommu_t* iommu);

#endif
