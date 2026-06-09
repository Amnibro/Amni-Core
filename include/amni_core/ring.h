#ifndef AMNI_CORE_RING_H
#define AMNI_CORE_RING_H
#include <stdint.h>
typedef struct {
    uint32_t dwords[1024];
    uint32_t rptr;
    uint32_t wptr;
    uint32_t capacity;
} ring_buffer_t;
void ring_init(ring_buffer_t* ring);
int ring_push_dword(ring_buffer_t* ring, uint32_t value);
int ring_push_packet(ring_buffer_t* ring, const uint32_t* dwords, uint32_t count);
int ring_pop_dword(ring_buffer_t* ring, uint32_t* out_value);
uint32_t ring_available(const ring_buffer_t* ring);
uint32_t ring_free_space(const ring_buffer_t* ring);
#endif
