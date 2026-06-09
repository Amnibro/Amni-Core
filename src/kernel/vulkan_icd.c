#include <string.h>
#include "amni_core/vulkan_icd.h"

void amni_vk_init(amni_vk_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->next_cmd_buf_id = 1;
    ctx->next_pipeline_id = 1;
}

static amni_vk_cmd_buffer_t* cb_get(amni_vk_ctx_t* ctx, uint32_t id) {
    for (uint32_t i = 0; i < ctx->cmd_buf_count; i++)
        if (ctx->cmd_buffers[i].id == id) return &ctx->cmd_buffers[i];
    return 0;
}

uint32_t amni_vk_create_cmd_buffer(amni_vk_ctx_t* ctx) {
    if (!ctx || ctx->cmd_buf_count >= AMNI_VK_MAX_CMD_BUFFERS) return 0;
    amni_vk_cmd_buffer_t* cb = &ctx->cmd_buffers[ctx->cmd_buf_count++];
    memset(cb, 0, sizeof(*cb));
    cb->id = ctx->next_cmd_buf_id++;
    return cb->id;
}

int amni_vk_begin_cmd_buffer(amni_vk_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    amni_vk_cmd_buffer_t* cb = cb_get(ctx, id);
    if (!cb || cb->recording) return 0;
    cb->recording = 1;
    cb->executable = 0;
    cb->cmd_count = 0;
    return 1;
}

int amni_vk_end_cmd_buffer(amni_vk_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    amni_vk_cmd_buffer_t* cb = cb_get(ctx, id);
    if (!cb || !cb->recording) return 0;
    cb->recording = 0;
    cb->executable = 1;
    return 1;
}

static int cmd_push(amni_vk_cmd_buffer_t* cb, amni_vk_cmd_type_t type,
                    uint32_t p1, uint32_t p2, uint32_t p3, uint32_t p4) {
    if (!cb || !cb->recording || cb->cmd_count >= AMNI_VK_MAX_COMMANDS) return 0;
    amni_vk_cmd_t* cmd = &cb->commands[cb->cmd_count++];
    cmd->type = type;
    cmd->param1 = p1; cmd->param2 = p2; cmd->param3 = p3; cmd->param4 = p4;
    return 1;
}

int amni_vk_cmd_draw(amni_vk_ctx_t* ctx, uint32_t cb_id,
                     uint32_t vertex_count, uint32_t instance_count,
                     uint32_t first_vertex, uint32_t first_instance) {
    if (!ctx) return 0;
    amni_vk_cmd_buffer_t* cb = cb_get(ctx, cb_id);
    return cmd_push(cb, AMNI_VK_CMD_DRAW, vertex_count, instance_count,
                    first_vertex, first_instance);
}

int amni_vk_cmd_draw_indexed(amni_vk_ctx_t* ctx, uint32_t cb_id,
                             uint32_t index_count, uint32_t instance_count) {
    if (!ctx) return 0;
    amni_vk_cmd_buffer_t* cb = cb_get(ctx, cb_id);
    return cmd_push(cb, AMNI_VK_CMD_DRAW_INDEXED, index_count, instance_count, 0, 0);
}

int amni_vk_cmd_clear(amni_vk_ctx_t* ctx, uint32_t cb_id, uint32_t color) {
    if (!ctx) return 0;
    amni_vk_cmd_buffer_t* cb = cb_get(ctx, cb_id);
    return cmd_push(cb, AMNI_VK_CMD_CLEAR, color, 0, 0, 0);
}

int amni_vk_cmd_bind_pipeline(amni_vk_ctx_t* ctx, uint32_t cb_id, uint32_t pipeline_id) {
    if (!ctx) return 0;
    amni_vk_cmd_buffer_t* cb = cb_get(ctx, cb_id);
    return cmd_push(cb, AMNI_VK_CMD_BIND_PIPELINE, pipeline_id, 0, 0, 0);
}

int amni_vk_cmd_dispatch(amni_vk_ctx_t* ctx, uint32_t cb_id,
                         uint32_t gx, uint32_t gy, uint32_t gz) {
    if (!ctx) return 0;
    amni_vk_cmd_buffer_t* cb = cb_get(ctx, cb_id);
    return cmd_push(cb, AMNI_VK_CMD_DISPATCH, gx, gy, gz, 0);
}

uint32_t amni_vk_create_pipeline(amni_vk_ctx_t* ctx, uint32_t vs, uint32_t fs,
                                 amni_vk_topology_t topo, uint8_t depth_test,
                                 uint8_t blend) {
    if (!ctx || ctx->pipeline_count >= AMNI_VK_MAX_PIPELINES) return 0;
    amni_vk_pipeline_t* p = &ctx->pipelines[ctx->pipeline_count++];
    memset(p, 0, sizeof(*p));
    p->id = ctx->next_pipeline_id++;
    p->vertex_shader = vs;
    p->fragment_shader = fs;
    p->topology = topo;
    p->depth_test = depth_test;
    p->depth_write = depth_test;
    p->blend_enable = blend;
    p->active = 1;
    return p->id;
}

int amni_vk_destroy_pipeline(amni_vk_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < ctx->pipeline_count; i++) {
        if (ctx->pipelines[i].id == id && ctx->pipelines[i].active) {
            ctx->pipelines[i].active = 0;
            return 1;
        }
    }
    return 0;
}

int amni_vk_queue_submit(amni_vk_ctx_t* ctx, uint32_t cb_id) {
    if (!ctx) return 0;
    amni_vk_cmd_buffer_t* cb = cb_get(ctx, cb_id);
    if (!cb || !cb->executable) return 0;

    /* Execute commands */
    for (uint32_t i = 0; i < cb->cmd_count; i++) {
        amni_vk_cmd_t* cmd = &cb->commands[i];
        switch (cmd->type) {
            case AMNI_VK_CMD_DRAW:
                ctx->draw_calls++;
                ctx->triangles_submitted += cmd->param1 / 3;
                break;
            case AMNI_VK_CMD_DRAW_INDEXED:
                ctx->draw_calls++;
                ctx->triangles_submitted += cmd->param1 / 3;
                break;
            case AMNI_VK_CMD_BIND_PIPELINE:
                ctx->bound_pipeline = cmd->param1;
                break;
            default:
                break;
        }
    }
    cb->executable = 0;
    return 1;
}
