#include <stdio.h>
#include <stdlib.h>
#include "amni_core/framebuffer.h"
static void px(framebuffer_t* fb, uint32_t x, uint32_t y, uint8_t r, uint8_t g, uint8_t b) {
    if (x >= fb->width || y >= fb->height) return;
    size_t idx = ((size_t)y * (size_t)fb->width + (size_t)x) * 3u;
    fb->pixels[idx + 0u] = r;
    fb->pixels[idx + 1u] = g;
    fb->pixels[idx + 2u] = b;
}
static void rect_fill(framebuffer_t* fb, uint32_t x0, uint32_t y0, uint32_t w, uint32_t h, uint8_t r, uint8_t g, uint8_t b) {
    uint32_t x1 = x0 + w;
    uint32_t y1 = y0 + h;
    if (x1 > fb->width) x1 = fb->width;
    if (y1 > fb->height) y1 = fb->height;
    for (uint32_t y = y0; y < y1; y++) for (uint32_t x = x0; x < x1; x++) px(fb, x, y, r, g, b);
}
static void rect_stroke(framebuffer_t* fb, uint32_t x0, uint32_t y0, uint32_t w, uint32_t h, uint8_t r, uint8_t g, uint8_t b) {
    if (!w || !h) return;
    for (uint32_t x = x0; x < x0 + w && x < fb->width; x++) {
        px(fb, x, y0, r, g, b);
        px(fb, x, y0 + h - 1u, r, g, b);
    }
    for (uint32_t y = y0; y < y0 + h && y < fb->height; y++) {
        px(fb, x0, y, r, g, b);
        px(fb, x0 + w - 1u, y, r, g, b);
    }
}
static void icon_tile(framebuffer_t* fb, uint32_t x, uint32_t y, uint8_t br, uint8_t bg, uint8_t bb, uint8_t ir, uint8_t ig, uint8_t ib) {
    rect_fill(fb, x, y, 58u, 58u, br, bg, bb);
    rect_stroke(fb, x, y, 58u, 58u, 210u, 220u, 235u);
    rect_fill(fb, x + 10u, y + 10u, 38u, 38u, ir, ig, ib);
    rect_stroke(fb, x + 10u, y + 10u, 38u, 38u, 245u, 248u, 252u);
}
int framebuffer_init(framebuffer_t* fb, uint32_t width, uint32_t height) {
    fb->width = width;
    fb->height = height;
    fb->pixels = (uint8_t*)malloc((size_t)width * (size_t)height * 3u);
    return fb->pixels != NULL;
}
void framebuffer_free(framebuffer_t* fb) {
    if (fb->pixels != NULL) free(fb->pixels);
    fb->pixels = NULL;
    fb->width = 0u;
    fb->height = 0u;
}
void gpu_kernel_render(framebuffer_t* fb, const pci_device_t* gpu) {
    for (uint32_t y = 0; y < fb->height; y++) {
        for (uint32_t x = 0; x < fb->width; x++) {
            uint8_t r = (uint8_t)(24u + ((x * 42u) / (fb->width ? fb->width : 1u)));
            uint8_t g = (uint8_t)(54u + ((y * 60u) / (fb->height ? fb->height : 1u)));
            uint8_t b = (uint8_t)(98u + (((x + y) * 50u) / ((fb->width + fb->height) ? (fb->width + fb->height) : 1u)));
            px(fb, x, y, r, g, b);
        }
    }
    uint32_t taskbar_h = 44u;
    uint32_t y_taskbar = fb->height > taskbar_h ? fb->height - taskbar_h : 0u;
    rect_fill(fb, 0u, y_taskbar, fb->width, taskbar_h, 20u, 24u, 32u);
    rect_stroke(fb, 0u, y_taskbar, fb->width, taskbar_h, 90u, 110u, 130u);
    rect_fill(fb, 8u, y_taskbar + 6u, 82u, 32u, 36u, 86u, 186u);
    rect_stroke(fb, 8u, y_taskbar + 6u, 82u, 32u, 215u, 230u, 246u);
    rect_fill(fb, 98u, y_taskbar + 8u, 34u, 28u, 42u, 52u, 70u);
    rect_fill(fb, 138u, y_taskbar + 8u, 34u, 28u, 42u, 52u, 70u);
    rect_fill(fb, 178u, y_taskbar + 8u, 34u, 28u, 42u, 52u, 70u);
    rect_fill(fb, fb->width > 148u ? fb->width - 140u : 0u, y_taskbar + 8u, 36u, 28u, 42u, 52u, 70u);
    rect_fill(fb, fb->width > 104u ? fb->width - 96u : 0u, y_taskbar + 8u, 36u, 28u, 42u, 52u, 70u);
    rect_fill(fb, fb->width > 60u ? fb->width - 52u : 0u, y_taskbar + 8u, 44u, 28u, 42u, 52u, 70u);
    uint32_t left_panel_w = fb->width > 260u ? 230u : (fb->width / 3u);
    uint32_t left_panel_h = fb->height > (taskbar_h + 40u) ? (fb->height - taskbar_h - 30u) : fb->height;
    rect_fill(fb, 14u, 14u, left_panel_w, left_panel_h, 246u, 248u, 252u);
    rect_stroke(fb, 14u, 14u, left_panel_w, left_panel_h, 168u, 184u, 203u);
    rect_fill(fb, 14u, 14u, left_panel_w, 42u, 224u, 232u, 246u);
    icon_tile(fb, 28u, 70u, 236u, 242u, 252u, 47u, 128u, 237u);
    icon_tile(fb, 96u, 70u, 236u, 242u, 252u, 88u, 204u, 90u);
    icon_tile(fb, 164u, 70u, 236u, 242u, 252u, 255u, 167u, 38u);
    icon_tile(fb, 28u, 138u, 236u, 242u, 252u, 171u, 71u, 188u);
    icon_tile(fb, 96u, 138u, 236u, 242u, 252u, 0u, 188u, 212u);
    icon_tile(fb, 164u, 138u, 236u, 242u, 252u, 121u, 85u, 72u);
    rect_fill(fb, 28u, left_panel_h > 210u ? left_panel_h - 132u : 210u, left_panel_w - 28u, 1u, 208u, 218u, 232u);
    rect_fill(fb, 28u, left_panel_h > 194u ? left_panel_h - 114u : 226u, left_panel_w - 44u, 18u, 235u, 239u, 247u);
    uint32_t right_panel_w = fb->width > 180u ? 160u : (fb->width / 4u);
    uint32_t right_x = fb->width > (right_panel_w + 14u) ? fb->width - right_panel_w - 14u : 0u;
    rect_fill(fb, right_x, 14u, right_panel_w, left_panel_h, 250u, 252u, 255u);
    rect_stroke(fb, right_x, 14u, right_panel_w, left_panel_h, 168u, 184u, 203u);
    rect_fill(fb, right_x + 12u, 64u, right_panel_w - 24u, 52u, 232u, 238u, 249u);
    rect_fill(fb, right_x + 12u, 128u, right_panel_w - 24u, 52u, 232u, 238u, 249u);
    rect_fill(fb, right_x + 12u, 192u, right_panel_w - 24u, 52u, 232u, 238u, 249u);
    rect_fill(fb, right_x + 12u, 256u, right_panel_w - 24u, 52u, 232u, 238u, 249u);
    uint32_t center_x = left_panel_w + 28u;
    uint32_t center_w = right_x > (center_x + 16u) ? (right_x - center_x - 14u) : (fb->width > 20u ? fb->width - 20u : fb->width);
    uint32_t center_h = left_panel_h > 20u ? left_panel_h - 16u : left_panel_h;
    rect_fill(fb, center_x, 14u, center_w, center_h, 252u, 253u, 255u);
    rect_stroke(fb, center_x, 14u, center_w, center_h, 160u, 176u, 198u);
    rect_fill(fb, center_x, 14u, center_w, 38u, 225u, 234u, 248u);
    rect_fill(fb, center_x + center_w - 104u, 20u, 26u, 24u, 210u, 224u, 242u);
    rect_fill(fb, center_x + center_w - 72u, 20u, 26u, 24u, 210u, 224u, 242u);
    rect_fill(fb, center_x + center_w - 40u, 20u, 26u, 24u, (uint8_t)((gpu->device_id >> 8) & 0xFFu), (uint8_t)(gpu->device_id & 0xFFu), 164u);
    uint32_t card_w = center_w > 44u ? (center_w - 40u) / 2u : center_w;
    rect_fill(fb, center_x + 16u, 70u, card_w, 120u, 237u, 242u, 250u);
    rect_fill(fb, center_x + 24u + card_w, 70u, card_w, 120u, 237u, 242u, 250u);
    rect_fill(fb, center_x + 16u, 206u, center_w - 32u, center_h > 222u ? center_h - 222u : 20u, 245u, 248u, 253u);
}
int framebuffer_write_ppm(const framebuffer_t* fb, const char* path) {
    FILE* f = fopen(path, "wb");
    if (f == NULL) return 0;
    if (fprintf(f, "P6\n%u %u\n255\n", fb->width, fb->height) <= 0) {
        fclose(f);
        return 0;
    }
    size_t total = (size_t)fb->width * (size_t)fb->height * 3u;
    size_t wrote = fwrite(fb->pixels, 1u, total, f);
    fclose(f);
    return wrote == total;
}
