#include <string.h>
#include "amni_core/gpu_mem.h"
void amni_vram_init(amni_vram_pool_t* p, uint32_t base, uint32_t total) {
    memset(p, 0, sizeof(*p));
    p->base = base;
    p->total = total;
}
uint32_t amni_vram_alloc(amni_vram_pool_t* p, uint32_t size, uint32_t align) {
    if (!size || p->nblocks >= AMNI_VRAM_MAX_ALLOCS) return AMNI_VRAM_INVALID;
    uint32_t cursor = 0u;
    for (uint32_t i = 0; i < p->nblocks; i++) {
        amni_vram_block_t* b = &p->blocks[i];
        cursor = b->used ? b->offset + b->size : cursor;
    }
    uint32_t mask = align > 1u ? align - 1u : 0u;
    cursor = (cursor + mask) & ~mask;
    if (cursor + size > p->total) return AMNI_VRAM_INVALID;
    amni_vram_block_t* nb = &p->blocks[p->nblocks++];
    nb->offset = cursor;
    nb->size = size;
    nb->used = 1;
    p->used_bytes += size;
    return p->base + cursor;
}
int amni_vram_free(amni_vram_pool_t* p, uint32_t addr) {
    uint32_t offset = addr - p->base;
    for (uint32_t i = 0; i < p->nblocks; i++) {
        amni_vram_block_t* b = &p->blocks[i];
        if (!b->used || b->offset != offset) continue;
        p->used_bytes -= b->size;
        b->used = 0;
        return 1;
    }
    return 0;
}
int amni_vram_compact(amni_vram_pool_t* p) {
    uint32_t wi = 0;
    uint32_t cursor = 0;
    for (uint32_t i = 0; i < p->nblocks; i++) {
        if (!p->blocks[i].used) continue;
        p->blocks[wi] = p->blocks[i];
        p->blocks[wi].offset = cursor;
        cursor += p->blocks[wi].size;
        wi++;
    }
    uint32_t removed = p->nblocks - wi;
    p->nblocks = wi;
    return (int)removed;
}
uint32_t amni_vram_used_bytes(const amni_vram_pool_t* p) { return p->used_bytes; }
uint32_t amni_vram_free_bytes(const amni_vram_pool_t* p) { return p->total - p->used_bytes; }
uint32_t amni_vram_block_count(const amni_vram_pool_t* p) { return p->nblocks; }
