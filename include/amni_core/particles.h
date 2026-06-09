#ifndef AMNI_CORE_PARTICLES_H
#define AMNI_CORE_PARTICLES_H
#include <stdint.h>

#define AMNI_PARTICLE_MAX       512u
#define AMNI_EMITTER_MAX        8u
#define AMNI_PARTICLE_FP_SHIFT  8    /* 8.8 fixed point for positions */

typedef enum {
    AMNI_EMIT_AMBIENT = 0,  /* slow upward float */
    AMNI_EMIT_BURST,        /* explosion from point */
    AMNI_EMIT_TRAIL,        /* follows a moving point */
    AMNI_EMIT_RAIN          /* falling from top */
} amni_emitter_type_t;

typedef struct {
    int32_t x, y;            /* 8.8 fixed-point position */
    int32_t vx, vy;          /* 8.8 fixed-point velocity */
    uint32_t color;          /* ARGB packed */
    uint16_t lifetime;       /* frames remaining */
    uint16_t max_life;       /* initial lifetime */
    uint8_t  alpha;          /* current alpha 0-255 */
    uint8_t  active;
} amni_particle_t;

typedef struct {
    uint32_t id;
    amni_emitter_type_t type;
    int32_t x, y;            /* emitter position (pixels, not fixed-point) */
    int32_t spread;          /* spread angle (0-255 maps to 0-360 degrees) */
    int32_t vel_min, vel_max; /* velocity range (8.8 fixed-point) */
    uint32_t color1, color2;  /* color range for random selection */
    uint16_t life_min, life_max; /* lifetime range in frames */
    uint8_t  rate;           /* particles per tick (0 = manual burst only) */
    uint8_t  active;
    uint32_t seed;           /* PRNG state for this emitter */
} amni_emitter_t;

typedef struct {
    amni_particle_t particles[AMNI_PARTICLE_MAX];
    amni_emitter_t emitters[AMNI_EMITTER_MAX];
    uint32_t particle_count;
    uint32_t emitter_count;
    uint32_t next_emitter_id;
    uint32_t active_particles;
    uint32_t total_spawned;
    uint32_t total_expired;
    uint32_t tick_count;
} amni_particle_ctx_t;

void amni_particles_init(amni_particle_ctx_t* ctx);

/* Emitter management */
uint32_t amni_emitter_create(amni_particle_ctx_t* ctx, amni_emitter_type_t type,
                              int32_t x, int32_t y, uint8_t rate,
                              uint32_t color1, uint32_t color2,
                              uint16_t life_min, uint16_t life_max);
int amni_emitter_set_pos(amni_particle_ctx_t* ctx, uint32_t id, int32_t x, int32_t y);
int amni_emitter_destroy(amni_particle_ctx_t* ctx, uint32_t id);
int amni_emitter_burst(amni_particle_ctx_t* ctx, uint32_t id, uint32_t count);

/* Simulation */
void amni_particles_tick(amni_particle_ctx_t* ctx, uint32_t screen_w, uint32_t screen_h);
void amni_particles_render(const amni_particle_ctx_t* ctx, uint32_t* buf,
                           uint32_t w, uint32_t h, uint32_t stride);

/* Query */
uint32_t amni_particles_active(const amni_particle_ctx_t* ctx);

#endif
