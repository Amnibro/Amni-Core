#include <string.h>
#include "amni_core/vmem.h"

/* ---- Frame Allocator ---- */

void amni_frame_alloc_init(amni_frame_alloc_t* fa, uint32_t base, uint32_t total_bytes) {
    memset(fa, 0, sizeof(*fa));
    fa->frame_base = base;
    fa->frame_count = total_bytes / AMNI_PAGE_SIZE_4K;
    if (fa->frame_count > AMNI_VME_MAX_FRAMES)
        fa->frame_count = AMNI_VME_MAX_FRAMES;
}

uint32_t amni_frame_alloc(amni_frame_alloc_t* fa) {
    for (uint32_t i = 0; i < fa->frame_count; i++) {
        uint32_t idx = (fa->next_hint + i) % fa->frame_count;
        uint32_t byte = idx / 8;
        uint8_t bit = (uint8_t)(1u << (idx % 8));
        if (!(fa->bitmap[byte] & bit)) {
            fa->bitmap[byte] |= bit;
            fa->used_count++;
            fa->next_hint = (idx + 1) % fa->frame_count;
            return fa->frame_base + idx * AMNI_PAGE_SIZE_4K;
        }
    }
    return (uint32_t)0xFFFFFFFFu;
}

int amni_frame_free(amni_frame_alloc_t* fa, uint32_t frame_addr) {
    if (frame_addr < fa->frame_base) return 0;
    uint32_t idx = (frame_addr - fa->frame_base) / AMNI_PAGE_SIZE_4K;
    if (idx >= fa->frame_count) return 0;
    uint32_t byte = idx / 8;
    uint8_t bit = (uint8_t)(1u << (idx % 8));
    if (!(fa->bitmap[byte] & bit)) return 0;
    fa->bitmap[byte] &= ~bit;
    fa->used_count--;
    if (idx < fa->next_hint) fa->next_hint = idx;
    return 1;
}

uint32_t amni_frame_used_count(const amni_frame_alloc_t* fa) { return fa->used_count; }
uint32_t amni_frame_free_count(const amni_frame_alloc_t* fa) { return fa->frame_count - fa->used_count; }

/* ---- Address Space Pool ---- */

void amni_addr_space_pool_init(amni_addr_space_pool_t* pool) {
    memset(pool, 0, sizeof(*pool));
    pool->next_id = 1;
}

amni_addr_space_t* amni_addr_space_pool_alloc(amni_addr_space_pool_t* pool, uint32_t owner_pid) {
    for (uint32_t i = 0; i < AMNI_VME_MAX_ADDR_SPACES; i++) {
        if (!pool->spaces[i].active) {
            amni_addr_space_init(&pool->spaces[i], pool->next_id++, owner_pid);
            return &pool->spaces[i];
        }
    }
    return 0;
}

void amni_addr_space_pool_free(amni_addr_space_pool_t* pool, uint32_t space_id) {
    for (uint32_t i = 0; i < AMNI_VME_MAX_ADDR_SPACES; i++) {
        if (pool->spaces[i].id == space_id && pool->spaces[i].active) {
            pool->spaces[i].active = 0;
            return;
        }
    }
}

amni_page_table_t* amni_pt_pool_alloc(amni_addr_space_pool_t* pool) {
    uint32_t max_pt = AMNI_VME_MAX_ADDR_SPACES * 4;
    if (pool->pt_next >= max_pt) return 0;
    amni_page_table_t* pt = &pool->page_tables[pool->pt_next];
    memset(pt, 0, sizeof(*pt));
    pt->id = pool->pt_next;
    pool->pt_next++;
    return pt;
}

/* ---- Address Space Lifecycle ---- */

void amni_addr_space_init(amni_addr_space_t* as, uint32_t id, uint32_t owner_pid) {
    memset(as, 0, sizeof(*as));
    as->id = id;
    as->owner_pid = owner_pid;
    as->active = 1;
    as->base_vaddr = 0x10000ull; /* default user base: 64KB */
}

void amni_addr_space_destroy(amni_addr_space_t* as, amni_frame_alloc_t* fa) {
    if (!as || !as->active) return;
    /* Free all mapped frames */
    for (uint32_t t = 0; t < AMNI_VME_MAX_PT; t++) {
        amni_page_table_t* pt = as->page_dir.tables[t];
        if (!pt) continue;
        for (uint32_t e = 0; e < AMNI_VME_MAX_PTE; e++) {
            if (pt->entries[e].entry & AMNI_PTE_PRESENT) {
                uint32_t frame = (uint32_t)(pt->entries[e].entry >> AMNI_PAGE_SHIFT_4K) << AMNI_PAGE_SHIFT_4K;
                if (fa) amni_frame_free(fa, frame);
                pt->entries[e].entry = 0;
            }
        }
        pt->valid_count = 0;
    }
    as->mapped_page_count = 0;
    as->active = 0;
}

/* ---- Page Table Walk Helpers ---- */

/* Decompose virtual address: dir_index = bits[21..26], table_index = bits[12..20] */
static uint32_t vaddr_dir_index(uint64_t vaddr) {
    return (uint32_t)((vaddr >> 21) & (AMNI_VME_MAX_PT - 1));
}

static uint32_t vaddr_pt_index(uint64_t vaddr) {
    return (uint32_t)((vaddr >> AMNI_PAGE_SHIFT_4K) & (AMNI_VME_MAX_PTE - 1));
}

static uint32_t vaddr_offset(uint64_t vaddr) {
    return (uint32_t)(vaddr & AMNI_PAGE_MASK_4K);
}

/* ---- Mapping ---- */

int amni_vmem_map(amni_addr_space_t* as, amni_frame_alloc_t* fa,
                  uint64_t vaddr, uint32_t page_count, uint32_t flags) {
    if (!as || !fa || !as->active) return 0;
    if (vaddr & AMNI_PAGE_MASK_4K) return 0; /* must be page-aligned */

    for (uint32_t i = 0; i < page_count; i++) {
        uint64_t va = vaddr + (uint64_t)i * AMNI_PAGE_SIZE_4K;
        uint32_t di = vaddr_dir_index(va);
        uint32_t pi = vaddr_pt_index(va);

        /* Ensure page table exists at this directory slot */
        if (!as->page_dir.tables[di]) {
            /* Caller must have set up a page table pool externally;
               for now, we cannot allocate page tables from within.
               Return failure if no table is installed. */
            return 0;
        }
        amni_page_table_t* pt = as->page_dir.tables[di];

        /* If already mapped, skip */
        if (pt->entries[pi].entry & AMNI_PTE_PRESENT) continue;

        /* Allocate a physical frame */
        uint32_t frame = amni_frame_alloc(fa);
        if (frame == 0xFFFFFFFFu) return 0;

        /* Build PTE: frame address in upper bits, flags in lower */
        pt->entries[pi].entry = ((uint64_t)frame & ~(uint64_t)AMNI_PAGE_MASK_4K)
                                | (flags | AMNI_PTE_PRESENT);
        pt->valid_count++;
        as->mapped_page_count++;
    }
    return 1;
}

int amni_vmem_unmap(amni_addr_space_t* as, amni_frame_alloc_t* fa,
                    uint64_t vaddr, uint32_t page_count) {
    if (!as || !as->active) return 0;
    if (vaddr & AMNI_PAGE_MASK_4K) return 0;

    uint32_t freed = 0;
    for (uint32_t i = 0; i < page_count; i++) {
        uint64_t va = vaddr + (uint64_t)i * AMNI_PAGE_SIZE_4K;
        uint32_t di = vaddr_dir_index(va);
        uint32_t pi = vaddr_pt_index(va);

        amni_page_table_t* pt = as->page_dir.tables[di];
        if (!pt) continue;
        if (!(pt->entries[pi].entry & AMNI_PTE_PRESENT)) continue;

        /* Free the physical frame */
        uint32_t frame = (uint32_t)(pt->entries[pi].entry >> AMNI_PAGE_SHIFT_4K) << AMNI_PAGE_SHIFT_4K;
        if (fa) amni_frame_free(fa, frame);

        pt->entries[pi].entry = 0;
        pt->valid_count--;
        as->mapped_page_count--;
        freed++;
    }
    return freed > 0 ? 1 : 0;
}

/* ---- Translation ---- */

uint64_t amni_vmem_translate(const amni_addr_space_t* as, uint64_t vaddr) {
    if (!as || !as->active) return AMNI_VMEM_INVALID;

    uint32_t di = vaddr_dir_index(vaddr);
    uint32_t pi = vaddr_pt_index(vaddr);
    uint32_t off = vaddr_offset(vaddr);

    const amni_page_table_t* pt = as->page_dir.tables[di];
    if (!pt) return AMNI_VMEM_INVALID;
    if (!(pt->entries[pi].entry & AMNI_PTE_PRESENT)) return AMNI_VMEM_INVALID;

    uint64_t frame_addr = pt->entries[pi].entry & ~(uint64_t)AMNI_PAGE_MASK_4K;
    return frame_addr | off;
}

/* ---- PTE Lookup ---- */

amni_pte_t* amni_vmem_lookup_pte(const amni_addr_space_t* as, uint64_t vaddr) {
    if (!as || !as->active) return 0;
    uint32_t di = vaddr_dir_index(vaddr);
    uint32_t pi = vaddr_pt_index(vaddr);
    amni_page_table_t* pt = as->page_dir.tables[di];
    if (!pt) return 0;
    return &pt->entries[pi];
}

/* ---- Protection ---- */

int amni_vmem_protect(amni_addr_space_t* as, uint64_t vaddr,
                      uint32_t page_count, uint32_t new_flags) {
    if (!as || !as->active) return 0;

    uint32_t updated = 0;
    for (uint32_t i = 0; i < page_count; i++) {
        uint64_t va = vaddr + (uint64_t)i * AMNI_PAGE_SIZE_4K;
        amni_pte_t* pte = amni_vmem_lookup_pte(as, va);
        if (!pte || !(pte->entry & AMNI_PTE_PRESENT)) continue;

        /* Preserve frame address, replace flags */
        uint64_t frame_addr = pte->entry & ~(uint64_t)AMNI_PAGE_MASK_4K;
        pte->entry = frame_addr | (new_flags | AMNI_PTE_PRESENT);
        updated++;
    }
    return updated > 0 ? 1 : 0;
}

/* ---- Demand Paging Fault Handler ---- */

int amni_vmem_fault_handler(amni_addr_space_t* as, amni_frame_alloc_t* fa,
                            uint64_t fault_vaddr, uint32_t flags) {
    if (!as || !fa || !as->active) return 0;

    uint64_t page_vaddr = fault_vaddr & ~(uint64_t)AMNI_PAGE_MASK_4K;
    uint32_t di = vaddr_dir_index(page_vaddr);
    uint32_t pi = vaddr_pt_index(page_vaddr);

    amni_page_table_t* pt = as->page_dir.tables[di];
    if (!pt) return 0;

    /* If already present, not a real fault */
    if (pt->entries[pi].entry & AMNI_PTE_PRESENT) return 0;

    /* Allocate on demand */
    uint32_t frame = amni_frame_alloc(fa);
    if (frame == 0xFFFFFFFFu) return 0;

    pt->entries[pi].entry = ((uint64_t)frame & ~(uint64_t)AMNI_PAGE_MASK_4K)
                            | (flags | AMNI_PTE_PRESENT);
    pt->valid_count++;
    as->mapped_page_count++;
    as->fault_count++;
    return 1;
}
