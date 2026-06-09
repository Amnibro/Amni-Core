#ifndef AMNI_CORE_GPU_MEM_H
#define AMNI_CORE_GPU_MEM_H
#include <stdint.h>
#define AMNI_VRAM_POOL_BASE 0xF0000000u
#define AMNI_VRAM_POOL_SIZE 0x10000000u
#define AMNI_VRAM_MAX_ALLOCS 256u
#define AMNI_VRAM_INVALID 0xFFFFFFFFu
typedef struct {
    uint32_t offset;
    uint32_t size;
    uint8_t used;
    uint8_t _pad[3];
} amni_vram_block_t;
typedef struct {
    uint32_t base;
    uint32_t total;
    uint32_t used_bytes;
    uint32_t nblocks;
    amni_vram_block_t blocks[AMNI_VRAM_MAX_ALLOCS];
} amni_vram_pool_t;
void amni_vram_init(amni_vram_pool_t* pool, uint32_t base, uint32_t total);
uint32_t amni_vram_alloc(amni_vram_pool_t* pool, uint32_t size, uint32_t align);
int amni_vram_free(amni_vram_pool_t* pool, uint32_t addr);
int amni_vram_compact(amni_vram_pool_t* pool);
uint32_t amni_vram_used_bytes(const amni_vram_pool_t* pool);
uint32_t amni_vram_free_bytes(const amni_vram_pool_t* pool);
uint32_t amni_vram_block_count(const amni_vram_pool_t* pool);
#endif
