#include <string.h>
#include "amni_core/ring.h"
#include "amni_core/constants.h"
void ring_init(ring_buffer_t* ring) {
    memset(ring, 0, sizeof(*ring));
    ring->capacity = RING_DWORDS;
}
int ring_push_dword(ring_buffer_t* ring, uint32_t value) {
    uint32_t next = (ring->wptr + 1u) % ring->capacity;
    if (next == ring->rptr) return 0;
    ring->dwords[ring->wptr] = value;
    ring->wptr = next;
    return 1;
}
int ring_push_packet(ring_buffer_t* ring, const uint32_t* dwords, uint32_t count) {
    if (ring_free_space(ring) < count) return 0;
    for (uint32_t i = 0; i < count; i++) {
        if (!ring_push_dword(ring, dwords[i])) return 0;
    }
    return 1;
}
int ring_pop_dword(ring_buffer_t* ring, uint32_t* out_value) {
    if (ring->rptr == ring->wptr) return 0;
    *out_value = ring->dwords[ring->rptr];
    ring->rptr = (ring->rptr + 1u) % ring->capacity;
    return 1;
}
uint32_t ring_available(const ring_buffer_t* ring) {
    return (ring->wptr >= ring->rptr) ? (ring->wptr - ring->rptr) : (ring->capacity - ring->rptr + ring->wptr);
}
uint32_t ring_free_space(const ring_buffer_t* ring) {
    return ring->capacity - 1u - ring_available(ring);
}
