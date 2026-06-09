#ifndef AMNI_CORE_HEAP_H
#define AMNI_CORE_HEAP_H
#include <stdint.h>
#define AMNI_HEAP_MAGIC_ALLOC 0xA11CA7EDu
#define AMNI_HEAP_MAGIC_FREE  0xF12EED00u
#define AMNI_HEAP_ALIGN 16u
typedef struct amni_heap_block{
    uint32_t magic;
    uint32_t size;
    struct amni_heap_block* next;
    struct amni_heap_block* prev;
    uint8_t free;
    uint8_t pad[7];
}amni_heap_block_t;
typedef struct{
    uint8_t* arena;
    uint32_t arena_size;
    amni_heap_block_t* head;
    uint64_t allocs;
    uint64_t frees;
    uint64_t bytes_in_use;
    uint64_t double_free_detected;
    uint64_t corruption_detected;
}amni_heap_t;
int amni_heap_init(amni_heap_t* h, void* arena, uint32_t arena_size);
void* amni_kmalloc(amni_heap_t* h, uint32_t size);
void amni_kfree(amni_heap_t* h, void* ptr);
void* amni_krealloc(amni_heap_t* h, void* ptr, uint32_t new_size);
uint32_t amni_heap_bytes_used(const amni_heap_t* h);
int amni_heap_integrity(const amni_heap_t* h);
#endif
