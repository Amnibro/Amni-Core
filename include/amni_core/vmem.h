#ifndef AMNI_CORE_VMEM_H
#define AMNI_CORE_VMEM_H
#include <stdint.h>

/* Page sizes */
#define AMNI_PAGE_SIZE_4K       0x1000u
#define AMNI_PAGE_SIZE_2M       0x200000u
#define AMNI_PAGE_SIZE_1G       0x40000000u
#define AMNI_PAGE_SHIFT_4K      12u
#define AMNI_PAGE_MASK_4K       0xFFFu

/* Limits */
#define AMNI_VME_MAX_PTE        512u
#define AMNI_VME_MAX_PT         64u
#define AMNI_VME_MAX_ADDR_SPACES 64u
#define AMNI_VME_MAX_FRAMES     4096u

/* PTE flags (low 12 bits of entry) */
#define AMNI_PTE_PRESENT        (1u << 0)
#define AMNI_PTE_WRITABLE       (1u << 1)
#define AMNI_PTE_USER           (1u << 2)
#define AMNI_PTE_GPU_EXEC       (1u << 3)
#define AMNI_PTE_WRITE_THROUGH  (1u << 4)
#define AMNI_PTE_ACCESSED       (1u << 5)
#define AMNI_PTE_DIRTY          (1u << 6)
#define AMNI_PTE_NO_CACHE       (1u << 7)

/* Sentinel for invalid translations */
#define AMNI_VMEM_INVALID       0xFFFFFFFFFFFFFFFFull

/* Page table entry: upper bits = frame address, lower 12 = flags */
typedef struct {
    uint64_t entry;
} amni_pte_t;

/* Single page table (second-level): maps 512 * 4K = 2MB range */
typedef struct {
    amni_pte_t entries[AMNI_VME_MAX_PTE];
    uint32_t valid_count;
    uint32_t id;
} amni_page_table_t;

/* Page directory (first-level): indexes page tables */
typedef struct {
    amni_page_table_t* tables[AMNI_VME_MAX_PT];
    uint32_t table_count;
} amni_page_dir_t;

/* Per-process virtual address space */
typedef struct amni_addr_space {
    uint32_t id;
    uint32_t owner_pid;
    amni_page_dir_t page_dir;
    uint32_t mapped_page_count;
    uint64_t fault_count;
    uint64_t base_vaddr;
    uint8_t active;
} amni_addr_space_t;

/* Physical frame allocator — bitmap-based */
typedef struct {
    uint32_t frame_base;
    uint32_t frame_count;
    uint32_t used_count;
    uint32_t next_hint;
    uint8_t bitmap[AMNI_VME_MAX_FRAMES / 8];
} amni_frame_alloc_t;

/* Frame allocator */
void amni_frame_alloc_init(amni_frame_alloc_t* fa, uint32_t base, uint32_t total_bytes);
uint32_t amni_frame_alloc(amni_frame_alloc_t* fa);
int amni_frame_free(amni_frame_alloc_t* fa, uint32_t frame_addr);
uint32_t amni_frame_used_count(const amni_frame_alloc_t* fa);
uint32_t amni_frame_free_count(const amni_frame_alloc_t* fa);

/* Address space lifecycle */
void amni_addr_space_init(amni_addr_space_t* as, uint32_t id, uint32_t owner_pid);
void amni_addr_space_destroy(amni_addr_space_t* as, amni_frame_alloc_t* fa);

/* Page table management */
int amni_vmem_map(amni_addr_space_t* as, amni_frame_alloc_t* fa,
                  uint64_t vaddr, uint32_t page_count, uint32_t flags);
int amni_vmem_unmap(amni_addr_space_t* as, amni_frame_alloc_t* fa,
                    uint64_t vaddr, uint32_t page_count);
uint64_t amni_vmem_translate(const amni_addr_space_t* as, uint64_t vaddr);
int amni_vmem_protect(amni_addr_space_t* as, uint64_t vaddr,
                      uint32_t page_count, uint32_t new_flags);
amni_pte_t* amni_vmem_lookup_pte(const amni_addr_space_t* as, uint64_t vaddr);

/* Demand paging: allocate frame on fault */
int amni_vmem_fault_handler(amni_addr_space_t* as, amni_frame_alloc_t* fa,
                            uint64_t fault_vaddr, uint32_t flags);

/* Address space pool (used by process module) */
typedef struct {
    amni_addr_space_t spaces[AMNI_VME_MAX_ADDR_SPACES];
    amni_page_table_t page_tables[AMNI_VME_MAX_ADDR_SPACES * 4];
    uint32_t next_id;
    uint32_t pt_next;
} amni_addr_space_pool_t;

void amni_addr_space_pool_init(amni_addr_space_pool_t* pool);
amni_addr_space_t* amni_addr_space_pool_alloc(amni_addr_space_pool_t* pool, uint32_t owner_pid);
void amni_addr_space_pool_free(amni_addr_space_pool_t* pool, uint32_t space_id);
amni_page_table_t* amni_pt_pool_alloc(amni_addr_space_pool_t* pool);

#endif
