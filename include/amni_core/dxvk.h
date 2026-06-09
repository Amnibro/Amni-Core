#ifndef AMNI_CORE_DXVK_H
#define AMNI_CORE_DXVK_H
#include <stdint.h>
#include "amni_core/vulkan_icd.h"

/* D3D feature levels */
typedef enum {
    AMNI_D3D_9  = 0x0900u,
    AMNI_D3D_11 = 0x0B00u,
    AMNI_D3D_12 = 0x0C00u
} amni_d3d_level_t;

/* DXVK swap chain */
typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t format;        /* DXGI format simplified */
    uint32_t buffer_count;
    uint32_t current_buffer;
    uint32_t present_count;
} amni_dxvk_swapchain_t;

/* DXVK translation context */
typedef struct {
    amni_vk_ctx_t* vk;     /* underlying Vulkan context */
    amni_d3d_level_t level;
    amni_dxvk_swapchain_t swapchain;
    uint32_t active_pipeline;
    uint32_t draw_calls;
    uint32_t clear_calls;
} amni_dxvk_ctx_t;

void amni_dxvk_init(amni_dxvk_ctx_t* ctx, amni_vk_ctx_t* vk, amni_d3d_level_t level);
int amni_dxvk_create_swapchain(amni_dxvk_ctx_t* ctx, uint32_t width,
                               uint32_t height, uint32_t buffers);
int amni_dxvk_present(amni_dxvk_ctx_t* ctx);
int amni_dxvk_clear(amni_dxvk_ctx_t* ctx, uint32_t color);
int amni_dxvk_draw(amni_dxvk_ctx_t* ctx, uint32_t vertex_count, uint32_t start_vertex);
int amni_dxvk_draw_indexed(amni_dxvk_ctx_t* ctx, uint32_t index_count);

#endif
