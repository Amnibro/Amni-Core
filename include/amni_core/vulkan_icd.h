#ifndef AMNI_CORE_VULKAN_ICD_H
#define AMNI_CORE_VULKAN_ICD_H
#include <stdint.h>

#define AMNI_VK_MAX_CMD_BUFFERS   16u
#define AMNI_VK_MAX_COMMANDS      1024u
#define AMNI_VK_MAX_PIPELINES     32u
#define AMNI_VK_MAX_DESCRIPTORS   64u

/* Command types */
typedef enum {
    AMNI_VK_CMD_NOP = 0,
    AMNI_VK_CMD_DRAW,
    AMNI_VK_CMD_DRAW_INDEXED,
    AMNI_VK_CMD_DISPATCH,
    AMNI_VK_CMD_CLEAR,
    AMNI_VK_CMD_COPY_BUFFER,
    AMNI_VK_CMD_BIND_PIPELINE,
    AMNI_VK_CMD_BIND_VERTEX_BUFFER,
    AMNI_VK_CMD_BIND_INDEX_BUFFER,
    AMNI_VK_CMD_SET_VIEWPORT,
    AMNI_VK_CMD_SET_SCISSOR,
    AMNI_VK_CMD_PUSH_CONSTANTS
} amni_vk_cmd_type_t;

/* Primitive topology */
typedef enum {
    AMNI_VK_TOPOLOGY_TRIANGLES = 0,
    AMNI_VK_TOPOLOGY_LINES,
    AMNI_VK_TOPOLOGY_POINTS,
    AMNI_VK_TOPOLOGY_TRIANGLE_STRIP
} amni_vk_topology_t;

/* Command entry */
typedef struct {
    amni_vk_cmd_type_t type;
    uint32_t param1;
    uint32_t param2;
    uint32_t param3;
    uint32_t param4;
} amni_vk_cmd_t;

/* Command buffer */
typedef struct {
    uint32_t id;
    amni_vk_cmd_t commands[AMNI_VK_MAX_COMMANDS];
    uint32_t cmd_count;
    uint8_t  recording;
    uint8_t  executable;
} amni_vk_cmd_buffer_t;

/* Pipeline state object */
typedef struct {
    uint32_t id;
    uint32_t vertex_shader;   /* shader VRAM offset */
    uint32_t fragment_shader;
    amni_vk_topology_t topology;
    uint8_t  depth_test;
    uint8_t  depth_write;
    uint8_t  blend_enable;
    uint8_t  active;
} amni_vk_pipeline_t;

/* Vulkan ICD context */
typedef struct {
    amni_vk_cmd_buffer_t cmd_buffers[AMNI_VK_MAX_CMD_BUFFERS];
    uint32_t cmd_buf_count;
    uint32_t next_cmd_buf_id;

    amni_vk_pipeline_t pipelines[AMNI_VK_MAX_PIPELINES];
    uint32_t pipeline_count;
    uint32_t next_pipeline_id;

    uint32_t bound_pipeline;
    uint32_t draw_calls;
    uint32_t triangles_submitted;
} amni_vk_ctx_t;

void amni_vk_init(amni_vk_ctx_t* ctx);

/* Command buffer management */
uint32_t amni_vk_create_cmd_buffer(amni_vk_ctx_t* ctx);
int amni_vk_begin_cmd_buffer(amni_vk_ctx_t* ctx, uint32_t id);
int amni_vk_end_cmd_buffer(amni_vk_ctx_t* ctx, uint32_t id);
int amni_vk_cmd_draw(amni_vk_ctx_t* ctx, uint32_t cb_id,
                     uint32_t vertex_count, uint32_t instance_count,
                     uint32_t first_vertex, uint32_t first_instance);
int amni_vk_cmd_draw_indexed(amni_vk_ctx_t* ctx, uint32_t cb_id,
                             uint32_t index_count, uint32_t instance_count);
int amni_vk_cmd_clear(amni_vk_ctx_t* ctx, uint32_t cb_id, uint32_t color);
int amni_vk_cmd_bind_pipeline(amni_vk_ctx_t* ctx, uint32_t cb_id, uint32_t pipeline_id);
int amni_vk_cmd_dispatch(amni_vk_ctx_t* ctx, uint32_t cb_id,
                         uint32_t gx, uint32_t gy, uint32_t gz);

/* Pipeline management */
uint32_t amni_vk_create_pipeline(amni_vk_ctx_t* ctx, uint32_t vs, uint32_t fs,
                                 amni_vk_topology_t topo, uint8_t depth_test,
                                 uint8_t blend);
int amni_vk_destroy_pipeline(amni_vk_ctx_t* ctx, uint32_t id);

/* Queue submission */
int amni_vk_queue_submit(amni_vk_ctx_t* ctx, uint32_t cb_id);

#endif
