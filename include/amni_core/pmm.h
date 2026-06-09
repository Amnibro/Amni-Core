#ifndef AMNI_CORE_PMM_H
#define AMNI_CORE_PMM_H
#include <stdint.h>
#define AMNI_PMM_PAGE_SIZE 4096u
#define AMNI_PMM_REGION_USABLE   1u
#define AMNI_PMM_REGION_RESERVED 2u
#define AMNI_PMM_REGION_ACPI     3u
#define AMNI_PMM_REGION_NVS      4u
#define AMNI_PMM_REGION_MMIO     5u
typedef struct{
    uint64_t base;
    uint64_t length;
    uint32_t type;
}amni_pmm_region_t;
typedef struct{
    uint64_t base;
    uint64_t total_pages;
    uint64_t used_pages;
    uint8_t* bitmap;
    uint64_t bitmap_bytes;
    uint64_t allocs;
    uint64_t frees;
    uint64_t alloc_fails;
    uint64_t last_hint;
}amni_pmm_t;
int amni_pmm_init(amni_pmm_t* p, uint64_t base, uint64_t total_pages, uint8_t* bitmap, uint64_t bitmap_bytes);
int amni_pmm_mark_region(amni_pmm_t* p, uint64_t base, uint64_t length, uint32_t type);
uint64_t amni_pmm_alloc(amni_pmm_t* p);
int amni_pmm_alloc_at(amni_pmm_t* p, uint64_t phys);
uint64_t amni_pmm_alloc_contig(amni_pmm_t* p, uint64_t pages);
void amni_pmm_free(amni_pmm_t* p, uint64_t phys);
void amni_pmm_free_contig(amni_pmm_t* p, uint64_t phys, uint64_t pages);
uint64_t amni_pmm_free_pages(const amni_pmm_t* p);
uint64_t amni_pmm_largest_free_run(const amni_pmm_t* p);
int amni_pmm_is_allocated(const amni_pmm_t* p, uint64_t phys);
#endif
