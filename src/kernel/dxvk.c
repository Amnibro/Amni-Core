#include <string.h>
#include "amni_core/dxvk.h"

void amni_dxvk_init(amni_dxvk_ctx_t* ctx, amni_vk_ctx_t* vk, amni_d3d_level_t level) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->vk = vk;
    ctx->level = level;
}

int amni_dxvk_create_swapchain(amni_dxvk_ctx_t* ctx, uint32_t width,
                               uint32_t height, uint32_t buffers) {
    if (!ctx || !width || !height || !buffers) return 0;
    ctx->swapchain.width = width;
    ctx->swapchain.height = height;
    ctx->swapchain.buffer_count = buffers;
    ctx->swapchain.current_buffer = 0;
    ctx->swapchain.format = 28; /* DXGI_FORMAT_R8G8B8A8_UNORM */
    return 1;
}

int amni_dxvk_present(amni_dxvk_ctx_t* ctx) {
    if (!ctx || !ctx->swapchain.width) return 0;
    ctx->swapchain.current_buffer = (ctx->swapchain.current_buffer + 1) % ctx->swapchain.buffer_count;
    ctx->swapchain.present_count++;
    return 1;
}

int amni_dxvk_clear(amni_dxvk_ctx_t* ctx, uint32_t color) {
    if (!ctx || !ctx->vk) return 0;
    /* Translate D3D Clear → Vulkan cmd_clear */
    uint32_t cb = amni_vk_create_cmd_buffer(ctx->vk);
    if (!cb) return 0;
    amni_vk_begin_cmd_buffer(ctx->vk, cb);
    amni_vk_cmd_clear(ctx->vk, cb, color);
    amni_vk_end_cmd_buffer(ctx->vk, cb);
    amni_vk_queue_submit(ctx->vk, cb);
    ctx->clear_calls++;
    return 1;
}

int amni_dxvk_draw(amni_dxvk_ctx_t* ctx, uint32_t vertex_count, uint32_t start_vertex) {
    if (!ctx || !ctx->vk) return 0;
    uint32_t cb = amni_vk_create_cmd_buffer(ctx->vk);
    if (!cb) return 0;
    amni_vk_begin_cmd_buffer(ctx->vk, cb);
    amni_vk_cmd_draw(ctx->vk, cb, vertex_count, 1, start_vertex, 0);
    amni_vk_end_cmd_buffer(ctx->vk, cb);
    amni_vk_queue_submit(ctx->vk, cb);
    ctx->draw_calls++;
    return 1;
}

int amni_dxvk_draw_indexed(amni_dxvk_ctx_t* ctx, uint32_t index_count) {
    if (!ctx || !ctx->vk) return 0;
    uint32_t cb = amni_vk_create_cmd_buffer(ctx->vk);
    if (!cb) return 0;
    amni_vk_begin_cmd_buffer(ctx->vk, cb);
    amni_vk_cmd_draw_indexed(ctx->vk, cb, index_count, 1);
    amni_vk_end_cmd_buffer(ctx->vk, cb);
    amni_vk_queue_submit(ctx->vk, cb);
    ctx->draw_calls++;
    return 1;
}
