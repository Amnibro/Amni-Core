#ifndef AMNI_CORE_HAL_H
#define AMNI_CORE_HAL_H
#include <stdint.h>
#define AMNI_HAL_INVALID_ADDR 0u
typedef struct {
    uint32_t vendor_id;
    uint32_t device_id;
    uint32_t vram_total;
    uint32_t vram_used;
    uint32_t max_compute_queues;
    uint32_t display_width;
    uint32_t display_height;
    uint32_t next_ticket;
    uint8_t initialized;
} amni_hal_device_t;
typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t z;
} amni_hal_dim3_t;
void amni_hal_init(amni_hal_device_t* dev, uint32_t vendor_id, uint32_t device_id, uint32_t vram_total);
uint32_t amni_hal_mem_alloc(amni_hal_device_t* dev, uint32_t bytes, uint32_t alignment);
int amni_hal_mem_free(amni_hal_device_t* dev, uint32_t bytes);
int amni_hal_compute_submit(amni_hal_device_t* dev, uint32_t kernel_id, amni_hal_dim3_t grid, amni_hal_dim3_t block, uint32_t* out_ticket);
int amni_hal_graphics_present(amni_hal_device_t* dev, uint32_t framebuffer_addr, uint32_t width, uint32_t height, uint32_t flags);
#endif