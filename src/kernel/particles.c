#include <string.h>
#include "amni_core/particles.h"

/* ── PRNG (xorshift32, per-emitter) ──────────────────────────────── */

static uint32_t prng(uint32_t* state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/* ── Pixel helpers ───────────────────────────────────────────────── */

static inline uint8_t px_r(uint32_t p) { return (uint8_t)(p >> 16); }
static inline uint8_t px_g(uint32_t p) { return (uint8_t)(p >> 8); }
static inline uint8_t px_b(uint32_t p) { return (uint8_t)(p); }

/* ── Color interpolation ────────────────────────────────────────── */

static uint32_t color_lerp(uint32_t c1, uint32_t c2, uint8_t t)
{
    /* t in [0,255]: 0 = c1, 255 = c2 */
    uint8_t r = (uint8_t)(px_r(c1) + (((int)px_r(c2) - (int)px_r(c1)) * t / 255));
    uint8_t g = (uint8_t)(px_g(c1) + (((int)px_g(c2) - (int)px_g(c1)) * t / 255));
    uint8_t b = (uint8_t)(px_b(c1) + (((int)px_b(c2) - (int)px_b(c1)) * t / 255));
    return 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

/* ── Init ────────────────────────────────────────────────────────── */

void amni_particles_init(amni_particle_ctx_t* ctx)
{
    memset(ctx, 0, sizeof(*ctx));
    ctx->next_emitter_id = 1;
}

/* ── Spawn a single particle from an emitter ─────────────────────── */

static void spawn_particle(amni_particle_ctx_t* ctx, amni_emitter_t* em)
{
    uint32_t i;
    amni_particle_t* p = NULL;

    for (i = 0; i < AMNI_PARTICLE_MAX; i++) {
        if (!ctx->particles[i].active) {
            p = &ctx->particles[i];
            break;
        }
    }
    if (!p) return;

    /* Position: convert emitter pixel coords to 8.8 fixed-point */
    p->x = em->x << AMNI_PARTICLE_FP_SHIFT;
    p->y = em->y << AMNI_PARTICLE_FP_SHIFT;

    /* Velocity depends on emitter type */
    int32_t speed = em->vel_min;
    if (em->vel_max > em->vel_min)
        speed = (int32_t)(em->vel_min + prng(&em->seed) % (uint32_t)(em->vel_max - em->vel_min));

    switch (em->type) {
    case AMNI_EMIT_AMBIENT:
        p->vy = -speed; /* upward */
        p->vx = (int32_t)(prng(&em->seed) % 65u) - 32; /* small wobble */
        break;

    case AMNI_EMIT_BURST:
        p->vx = (int32_t)(prng(&em->seed) % (uint32_t)(em->vel_max * 2)) - em->vel_max;
        p->vy = (int32_t)(prng(&em->seed) % (uint32_t)(em->vel_max * 2)) - em->vel_max;
        break;

    case AMNI_EMIT_TRAIL:
        p->vy = -speed; /* mostly upward */
        p->vx = (int32_t)(prng(&em->seed) % 97u) - 48; /* moderate wobble */
        break;

    case AMNI_EMIT_RAIN:
        p->vy = speed; /* downward */
        p->vx = (int32_t)(prng(&em->seed) % 33u) - 16; /* slight horizontal drift */
        break;
    }

    /* Color: random interpolation between color1 and color2 */
    uint8_t t = (uint8_t)(prng(&em->seed) & 0xFF);
    p->color = color_lerp(em->color1, em->color2, t);

    /* Lifetime */
    if (em->life_max > em->life_min)
        p->lifetime = em->life_min + (uint16_t)(prng(&em->seed) % (uint32_t)(em->life_max - em->life_min + 1));
    else
        p->lifetime = em->life_min;
    p->max_life = p->lifetime;

    p->alpha = 255;
    p->active = 1;

    ctx->particle_count++;
    ctx->total_spawned++;
}

/* ── Emitter management ──────────────────────────────────────────── */

uint32_t amni_emitter_create(amni_particle_ctx_t* ctx, amni_emitter_type_t type,
                              int32_t x, int32_t y, uint8_t rate,
                              uint32_t color1, uint32_t color2,
                              uint16_t life_min, uint16_t life_max)
{
    amni_emitter_t* em = NULL;
    uint32_t i;

    for (i = 0; i < AMNI_EMITTER_MAX; i++) {
        if (!ctx->emitters[i].active) {
            em = &ctx->emitters[i];
            break;
        }
    }
    if (!em) return 0;

    memset(em, 0, sizeof(*em));
    em->id     = ctx->next_emitter_id++;
    em->type   = type;
    em->x      = x;
    em->y      = y;
    em->rate   = rate;
    em->color1 = color1;
    em->color2 = color2;
    em->life_min = life_min;
    em->life_max = life_max;
    em->active = 1;

    /* Type-specific velocity and spread defaults */
    switch (type) {
    case AMNI_EMIT_AMBIENT:
        em->vel_min = 32;
        em->vel_max = 96;
        em->spread  = 180;
        break;
    case AMNI_EMIT_BURST:
        em->vel_min = 128;
        em->vel_max = 384;
        em->spread  = 255;
        break;
    case AMNI_EMIT_TRAIL:
        em->vel_min = 16;
        em->vel_max = 64;
        em->spread  = 200;
        break;
    case AMNI_EMIT_RAIN:
        em->vel_min = 128;
        em->vel_max = 256;
        em->spread  = 20;
        break;
    }

    em->seed = em->id * 2654435761u;

    ctx->emitter_count++;
    return em->id;
}

int amni_emitter_set_pos(amni_particle_ctx_t* ctx, uint32_t id, int32_t x, int32_t y)
{
    uint32_t i;
    for (i = 0; i < AMNI_EMITTER_MAX; i++) {
        if (ctx->emitters[i].active && ctx->emitters[i].id == id) {
            ctx->emitters[i].x = x;
            ctx->emitters[i].y = y;
            return 1;
        }
    }
    return 0;
}

int amni_emitter_destroy(amni_particle_ctx_t* ctx, uint32_t id)
{
    uint32_t i;
    for (i = 0; i < AMNI_EMITTER_MAX; i++) {
        if (ctx->emitters[i].active && ctx->emitters[i].id == id) {
            ctx->emitters[i].active = 0;
            ctx->emitter_count--;
            return 1;
        }
    }
    return 0;
}

int amni_emitter_burst(amni_particle_ctx_t* ctx, uint32_t id, uint32_t count)
{
    uint32_t i;
    for (i = 0; i < AMNI_EMITTER_MAX; i++) {
        if (ctx->emitters[i].active && ctx->emitters[i].id == id) {
            uint32_t n;
            for (n = 0; n < count; n++)
                spawn_particle(ctx, &ctx->emitters[i]);
            return 1;
        }
    }
    return 0;
}

/* ── Simulation tick ─────────────────────────────────────────────── */

void amni_particles_tick(amni_particle_ctx_t* ctx, uint32_t screen_w, uint32_t screen_h)
{
    uint32_t i;
    int32_t sw = (int32_t)screen_w << AMNI_PARTICLE_FP_SHIFT;
    int32_t sh = (int32_t)screen_h << AMNI_PARTICLE_FP_SHIFT;

    /* Emit from active emitters */
    for (i = 0; i < AMNI_EMITTER_MAX; i++) {
        if (ctx->emitters[i].active && ctx->emitters[i].rate > 0) {
            uint8_t r;
            for (r = 0; r < ctx->emitters[i].rate; r++)
                spawn_particle(ctx, &ctx->emitters[i]);
        }
    }

    /* Update particles */
    uint32_t active = 0;
    for (i = 0; i < AMNI_PARTICLE_MAX; i++) {
        amni_particle_t* p = &ctx->particles[i];
        if (!p->active) continue;

        /* Integrate velocity */
        p->x += p->vx;
        p->y += p->vy;

        /* Gravity for non-ambient types: small downward pull */
        /* We need to know which emitter spawned this -- but we don't store it.
           Use a heuristic: if vy is negative (going up) and speed is slow, it's ambient.
           Simpler: apply gravity to all, but make it very small so ambient still floats. */
        /* Apply a tiny gravity to non-upward particles; ambient has strong negative vy */
        p->vy += 2;

        /* For particles with strong upward velocity (ambient-like), counteract gravity */
        /* Actually, let's just skip gravity for particles that have negative vy > threshold */
        if (p->vy < -16) {
            p->vy -= 2; /* undo gravity for fast-rising particles (ambient) */
            /* Add horizontal wobble for ambient */
            p->vx += (int32_t)((ctx->tick_count + i) % 3) - 1;
        }

        /* Decrement lifetime */
        if (p->lifetime > 0) {
            p->lifetime--;
            /* Fade alpha based on remaining life */
            p->alpha = (uint8_t)((uint32_t)255 * p->lifetime / p->max_life);
        }

        /* Deactivate if expired or off-screen */
        if (p->lifetime == 0 || p->x < 0 || p->x >= sw || p->y < 0 || p->y >= sh) {
            p->active = 0;
            ctx->total_expired++;
            continue;
        }

        active++;
    }

    ctx->active_particles = active;
    ctx->tick_count++;
}

/* ── Rendering ───────────────────────────────────────────────────── */

static inline void blend_pixel(uint32_t* dst, uint32_t color, uint8_t alpha)
{
    uint32_t bg = *dst;
    uint8_t br = px_r(bg), bg_g = px_g(bg), bb = px_b(bg);
    uint8_t fr = px_r(color), fg = px_g(color), fb = px_b(color);

    uint8_t or_ = (uint8_t)(br + ((fr - br) * alpha / 255));
    uint8_t og  = (uint8_t)(bg_g + ((fg - bg_g) * alpha / 255));
    uint8_t ob  = (uint8_t)(bb + ((fb - bb) * alpha / 255));

    *dst = 0xFF000000u | ((uint32_t)or_ << 16) | ((uint32_t)og << 8) | (uint32_t)ob;
}

void amni_particles_render(const amni_particle_ctx_t* ctx, uint32_t* buf,
                           uint32_t w, uint32_t h, uint32_t stride)
{
    uint32_t i;

    for (i = 0; i < AMNI_PARTICLE_MAX; i++) {
        const amni_particle_t* p = &ctx->particles[i];
        if (!p->active) continue;

        int32_t px = p->x >> AMNI_PARTICLE_FP_SHIFT;
        int32_t py = p->y >> AMNI_PARTICLE_FP_SHIFT;

        if (px < 0 || (uint32_t)px >= w || py < 0 || (uint32_t)py >= h)
            continue;

        /* Primary pixel at full alpha */
        blend_pixel(&buf[(uint32_t)py * stride + (uint32_t)px], p->color, p->alpha);

        /* 2x2 soft particle: adjacent pixels at half alpha */
        uint8_t half_a = p->alpha / 2;
        if ((uint32_t)(px + 1) < w)
            blend_pixel(&buf[(uint32_t)py * stride + (uint32_t)(px + 1)], p->color, half_a);
        if ((uint32_t)(py + 1) < h)
            blend_pixel(&buf[(uint32_t)(py + 1) * stride + (uint32_t)px], p->color, half_a);
        if ((uint32_t)(px + 1) < w && (uint32_t)(py + 1) < h)
            blend_pixel(&buf[(uint32_t)(py + 1) * stride + (uint32_t)(px + 1)], p->color, half_a);
    }
}

/* ── Query ───────────────────────────────────────────────────────── */

uint32_t amni_particles_active(const amni_particle_ctx_t* ctx)
{
    uint32_t i, count = 0;
    for (i = 0; i < AMNI_PARTICLE_MAX; i++) {
        if (ctx->particles[i].active)
            count++;
    }
    return count;
}
