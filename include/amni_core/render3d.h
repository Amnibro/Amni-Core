#ifndef AMNI_CORE_RENDER3D_H
#define AMNI_CORE_RENDER3D_H
#include <stdint.h>

#define AMNI_R3D_MAX_WIDTH   1920u
#define AMNI_R3D_MAX_HEIGHT  1080u

/* Vertex */
typedef struct {
    float x, y, z;    /* position */
    float u, v;        /* texture coords */
    float nx, ny, nz;  /* normal */
    uint32_t color;    /* RGBA packed */
} amni_vertex_t;

/* Triangle */
typedef struct {
    amni_vertex_t v[3];
} amni_triangle_t;

/* Render target */
typedef struct {
    uint32_t* color_buf;
    float*    depth_buf;
    uint32_t  width;
    uint32_t  height;
    uint32_t  pixel_count;
} amni_render_target_t;

/* 3D renderer context */
typedef struct {
    amni_render_target_t target;
    uint32_t triangles_rendered;
    uint32_t pixels_shaded;
    uint8_t  depth_test;
    uint8_t  backface_cull;
} amni_r3d_ctx_t;

void amni_r3d_init(amni_r3d_ctx_t* ctx, uint32_t* color_buf, float* depth_buf,
                   uint32_t width, uint32_t height);
void amni_r3d_clear(amni_r3d_ctx_t* ctx, uint32_t color, float depth);
int amni_r3d_draw_triangle(amni_r3d_ctx_t* ctx, const amni_triangle_t* tri);
void amni_r3d_set_depth_test(amni_r3d_ctx_t* ctx, uint8_t enable);
uint32_t amni_r3d_pixel_at(const amni_r3d_ctx_t* ctx, uint32_t x, uint32_t y);

#endif
