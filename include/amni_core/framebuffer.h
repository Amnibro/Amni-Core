#ifndef AMNI_CORE_FRAMEBUFFER_H
#define AMNI_CORE_FRAMEBUFFER_H
#include <stdint.h>
#include "pci.h"
typedef struct {
    uint32_t width;
    uint32_t height;
    uint8_t* pixels;
} framebuffer_t;
int framebuffer_init(framebuffer_t* fb, uint32_t width, uint32_t height);
void framebuffer_free(framebuffer_t* fb);
void gpu_kernel_render(framebuffer_t* fb, const pci_device_t* gpu);
int framebuffer_write_ppm(const framebuffer_t* fb, const char* path);
#endif
