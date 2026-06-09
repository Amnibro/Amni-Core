#ifndef AMNI_CORE_ANIM_H
#define AMNI_CORE_ANIM_H
#include <stdint.h>

#define AMNI_ANIM_MAX_TWEENS    64u
#define AMNI_ANIM_MAX_TIMELINES 8u
#define AMNI_ANIM_MAX_STEPS     16u
#define AMNI_ANIM_FP_SHIFT      16   /* 16.16 fixed-point */
#define AMNI_ANIM_FP_ONE        (1 << AMNI_ANIM_FP_SHIFT)

typedef enum {
    AMNI_EASE_LINEAR = 0,
    AMNI_EASE_IN_QUAD,
    AMNI_EASE_OUT_QUAD,
    AMNI_EASE_INOUT_QUAD,
    AMNI_EASE_IN_CUBIC,
    AMNI_EASE_OUT_CUBIC,
    AMNI_EASE_INOUT_CUBIC,
    AMNI_EASE_OUT_ELASTIC,
    AMNI_EASE_OUT_BOUNCE,
    AMNI_EASE_COUNT
} amni_ease_type_t;

typedef enum {
    AMNI_TWEEN_IDLE = 0,
    AMNI_TWEEN_ACTIVE,
    AMNI_TWEEN_DONE
} amni_tween_state_t;

typedef struct {
    uint32_t id;
    amni_tween_state_t state;
    int32_t start_val;    /* start value (16.16 fixed-point) */
    int32_t end_val;      /* end value (16.16 fixed-point) */
    int32_t current;      /* current interpolated value */
    uint32_t duration;    /* frames */
    uint32_t elapsed;     /* frames elapsed */
    uint32_t delay;       /* delay before start (frames) */
    amni_ease_type_t ease;
    uint8_t loop;         /* 1=loop forever, 0=one-shot */
} amni_tween_t;

typedef struct {
    uint32_t tween_id;
    uint32_t delay;       /* frames to wait before this step */
} amni_timeline_step_t;

typedef struct {
    uint32_t id;
    amni_timeline_step_t steps[AMNI_ANIM_MAX_STEPS];
    uint32_t step_count;
    uint32_t current_step;
    uint32_t wait_frames;
    uint8_t  active;
    uint8_t  done;
} amni_timeline_t;

typedef struct {
    amni_tween_t tweens[AMNI_ANIM_MAX_TWEENS];
    uint32_t tween_count;
    uint32_t next_tween_id;
    amni_timeline_t timelines[AMNI_ANIM_MAX_TIMELINES];
    uint32_t timeline_count;
    uint32_t next_timeline_id;
    uint32_t active_tweens;
} amni_anim_ctx_t;

void amni_anim_init(amni_anim_ctx_t* ctx);
uint32_t amni_anim_tween(amni_anim_ctx_t* ctx, int32_t start, int32_t end,
                          uint32_t duration, uint32_t delay, amni_ease_type_t ease, uint8_t loop);
void amni_anim_tick(amni_anim_ctx_t* ctx);
int32_t amni_anim_get(const amni_anim_ctx_t* ctx, uint32_t id);
int amni_anim_done(const amni_anim_ctx_t* ctx, uint32_t id);
int amni_anim_cancel(amni_anim_ctx_t* ctx, uint32_t id);
int32_t amni_ease_apply(amni_ease_type_t ease, int32_t t, int32_t duration);

/* Timeline API */
uint32_t amni_timeline_create(amni_anim_ctx_t* ctx);
int amni_timeline_add_step(amni_anim_ctx_t* ctx, uint32_t tl_id, uint32_t tween_id, uint32_t delay);
int amni_timeline_start(amni_anim_ctx_t* ctx, uint32_t tl_id);
int amni_timeline_done(const amni_anim_ctx_t* ctx, uint32_t tl_id);

#endif
