#include "amni_core/hal.h"
static uint32_t amni_align_up(uint32_t value, uint32_t alignment) {
    uint32_t align = alignment ? alignment : 1u;
    return (value + (align - 1u)) & ~(align - 1u);
}
void amni_hal_init(amni_hal_device_t* dev, uint32_t vendor_id, uint32_t device_id, uint32_t vram_total) {
    if (!dev) return;
    dev->vendor_id = vendor_id;
    dev->device_id = device_id;
    dev->vram_total = vram_total;
    dev->vram_used = (vram_total > 4096u) ? 4096u : vram_total;
    dev->max_compute_queues = 8u;
    dev->display_width = 1920u;
    dev->display_height = 1080u;
    dev->next_ticket = 1u;
    dev->initialized = 1u;
}
uint32_t amni_hal_mem_alloc(amni_hal_device_t* dev, uint32_t bytes, uint32_t alignment) {
    uint32_t aligned_start;
    if (!dev || !dev->initialized || bytes == 0u) return AMNI_HAL_INVALID_ADDR;
    aligned_start = amni_align_up(dev->vram_used, alignment ? alignment : 1u);
    if (aligned_start + bytes > dev->vram_total) return AMNI_HAL_INVALID_ADDR;
    dev->vram_used = aligned_start + bytes;
    return aligned_start;
}
int amni_hal_mem_free(amni_hal_device_t* dev, uint32_t bytes) {
    if (!dev || !dev->initialized || bytes > dev->vram_used) return 0;
    dev->vram_used -= bytes;
    return 1;
}
int amni_hal_compute_submit(amni_hal_device_t* dev, uint32_t kernel_id, amni_hal_dim3_t grid, amni_hal_dim3_t block, uint32_t* out_ticket) {
    (void)kernel_id;
    if (!dev || !dev->initialized || !out_ticket) return 0;
    if (!grid.x || !grid.y || !grid.z || !block.x || !block.y || !block.z) return 0;
    *out_ticket = dev->next_ticket++;
    return 1;
}
int amni_hal_graphics_present(amni_hal_device_t* dev, uint32_t framebuffer_addr, uint32_t width, uint32_t height, uint32_t flags) {
    (void)flags;
    if (!dev || !dev->initialized || framebuffer_addr == AMNI_HAL_INVALID_ADDR) return 0;
    if (width == 0u || height == 0u) return 0;
    if (width > dev->display_width || height > dev->display_height) return 0;
    return 1;
}