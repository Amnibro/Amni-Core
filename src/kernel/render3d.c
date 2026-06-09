#include <string.h>
#include "amni_core/render3d.h"

void amni_r3d_init(amni_r3d_ctx_t* ctx, uint32_t* color_buf, float* depth_buf,
                   uint32_t width, uint32_t height) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->target.color_buf = color_buf;
    ctx->target.depth_buf = depth_buf;
    ctx->target.width = width;
    ctx->target.height = height;
    ctx->target.pixel_count = width * height;
    ctx->depth_test = 1;
    ctx->backface_cull = 1;
}

void amni_r3d_clear(amni_r3d_ctx_t* ctx, uint32_t color, float depth) {
    if (!ctx || !ctx->target.color_buf) return;
    for (uint32_t i = 0; i < ctx->target.pixel_count; i++) {
        ctx->target.color_buf[i] = color;
        if (ctx->target.depth_buf) ctx->target.depth_buf[i] = depth;
    }
}

void amni_r3d_set_depth_test(amni_r3d_ctx_t* ctx, uint8_t enable) {
    if (ctx) ctx->depth_test = enable;
}

uint32_t amni_r3d_pixel_at(const amni_r3d_ctx_t* ctx, uint32_t x, uint32_t y) {
    if (!ctx || !ctx->target.color_buf) return 0;
    if (x >= ctx->target.width || y >= ctx->target.height) return 0;
    return ctx->target.color_buf[y * ctx->target.width + x];
}

/* Fixed-point edge function for rasterization */
static float edge_fn(float ax, float ay, float bx, float by, float px, float py) {
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

static int min_i(int a, int b) { return a < b ? a : b; }
static int max_i(int a, int b) { return a > b ? a : b; }

int amni_r3d_draw_triangle(amni_r3d_ctx_t* ctx, const amni_triangle_t* tri) {
    if (!ctx || !tri || !ctx->target.color_buf) return 0;

    /* Convert NDC (-1..1) to screen coordinates */
    float w = (float)ctx->target.width;
    float h = (float)ctx->target.height;
    float sx[3], sy[3], sz[3];
    for (int i = 0; i < 3; i++) {
        sx[i] = (tri->v[i].x + 1.0f) * 0.5f * w;
        sy[i] = (1.0f - tri->v[i].y) * 0.5f * h; /* flip Y */
        sz[i] = tri->v[i].z;
    }

    /* Backface culling: Y-flip reverses winding, so CCW in NDC = negative area */
    float area = edge_fn(sx[0], sy[0], sx[1], sy[1], sx[2], sy[2]);
    if (ctx->backface_cull && area >= 0.0f) return 0;
    if (area > -1e-6f && area < 1e-6f) return 0; /* degenerate */

    /* Bounding box */
    int minx = max_i(0, min_i(min_i((int)sx[0], (int)sx[1]), (int)sx[2]));
    int miny = max_i(0, min_i(min_i((int)sy[0], (int)sy[1]), (int)sy[2]));
    int maxx = min_i((int)w - 1, max_i(max_i((int)sx[0], (int)sx[1]), (int)sx[2]));
    int maxy = min_i((int)h - 1, max_i(max_i((int)sy[0], (int)sy[1]), (int)sy[2]));

    float inv_area = 1.0f / area;
    uint32_t pixels = 0;

    for (int y = miny; y <= maxy; y++) {
        for (int x = minx; x <= maxx; x++) {
            float px = (float)x + 0.5f;
            float py = (float)y + 0.5f;

            float w0 = edge_fn(sx[1], sy[1], sx[2], sy[2], px, py);
            float w1 = edge_fn(sx[2], sy[2], sx[0], sy[0], px, py);
            float w2 = edge_fn(sx[0], sy[0], sx[1], sy[1], px, py);

            if (w0 <= 0 && w1 <= 0 && w2 <= 0) {
                /* Barycentric coordinates */
                float b0 = w0 * inv_area;
                float b1 = w1 * inv_area;
                float b2 = w2 * inv_area;

                /* Interpolate depth */
                float z = b0 * sz[0] + b1 * sz[1] + b2 * sz[2];
                uint32_t idx = (uint32_t)y * ctx->target.width + (uint32_t)x;

                /* Depth test */
                if (ctx->depth_test && ctx->target.depth_buf) {
                    if (z >= ctx->target.depth_buf[idx]) continue;
                    ctx->target.depth_buf[idx] = z;
                }

                /* Interpolate color (use vertex colors) */
                uint32_t r = (uint32_t)((float)((tri->v[0].color >> 16) & 0xFF) * b0 +
                             (float)((tri->v[1].color >> 16) & 0xFF) * b1 +
                             (float)((tri->v[2].color >> 16) & 0xFF) * b2);
                uint32_t g = (uint32_t)((float)((tri->v[0].color >> 8) & 0xFF) * b0 +
                             (float)((tri->v[1].color >> 8) & 0xFF) * b1 +
                             (float)((tri->v[2].color >> 8) & 0xFF) * b2);
                uint32_t bl = (uint32_t)((float)(tri->v[0].color & 0xFF) * b0 +
                              (float)(tri->v[1].color & 0xFF) * b1 +
                              (float)(tri->v[2].color & 0xFF) * b2);

                ctx->target.color_buf[idx] = (0xFF << 24) | (r << 16) | (g << 8) | bl;
                pixels++;
            }
        }
    }

    ctx->triangles_rendered++;
    ctx->pixels_shaded += pixels;
    return 1;
}
