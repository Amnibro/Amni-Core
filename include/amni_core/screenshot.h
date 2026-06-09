#ifndef AMNI_CORE_SCREENSHOT_H
#define AMNI_CORE_SCREENSHOT_H
#include <stdint.h>
#define AMNI_SCREENSHOT_W_MAX 16384u
#define AMNI_SCREENSHOT_H_MAX 16384u
#define AMNI_SCREENSHOT_FMT_RGBA 0u
#define AMNI_SCREENSHOT_FMT_PPM 1u
typedef struct{
    uint64_t captures;
    uint64_t rejected_dims;
    uint64_t rejected_region;
    uint64_t bytes_written;
}amni_screenshot_ctx_t;
void amni_screenshot_init(amni_screenshot_ctx_t* ctx);
int amni_screenshot_capture(amni_screenshot_ctx_t* ctx, const uint8_t* fb, uint32_t fb_w, uint32_t fb_h, uint32_t region_x, uint32_t region_y, uint32_t region_w, uint32_t region_h, uint32_t format, uint8_t* out, uint32_t out_cap, uint32_t* out_len);
uint32_t amni_screenshot_ppm_header_bytes(uint32_t w, uint32_t h);
#endif
