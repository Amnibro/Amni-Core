#include "amni_core/anim.h"
#include <string.h>

#define FP_ONE  AMNI_ANIM_FP_ONE
#define FP_SHIFT AMNI_ANIM_FP_SHIFT

int32_t amni_ease_apply(amni_ease_type_t ease, int32_t t, int32_t duration) {
    if (duration <= 0) return FP_ONE;
    if (t <= 0) return 0;
    if (t >= duration) return FP_ONE;

    int64_t d = (int64_t)duration;
    int64_t tt = (int64_t)t;
    int64_t inv, half, t2;

    switch (ease) {
    case AMNI_EASE_LINEAR:
        return (int32_t)(tt * FP_ONE / d);

    case AMNI_EASE_IN_QUAD:
        return (int32_t)(tt * tt * FP_ONE / (d * d));

    case AMNI_EASE_OUT_QUAD:
        inv = d - tt;
        return (int32_t)(FP_ONE - inv * inv * FP_ONE / (d * d));

    case AMNI_EASE_INOUT_QUAD:
        half = d / 2;
        if (half == 0) return FP_ONE;
        if (tt < half) {
            return (int32_t)(tt * tt * FP_ONE / (half * half) / 2);
        } else {
            inv = d - tt;
            return (int32_t)(FP_ONE - inv * inv * FP_ONE / (half * half) / 2);
        }

    case AMNI_EASE_IN_CUBIC:
        return (int32_t)(tt * tt / d * tt / d * FP_ONE / d);

    case AMNI_EASE_OUT_CUBIC:
        inv = d - tt;
        return (int32_t)(FP_ONE - inv * inv / d * inv / d * FP_ONE / d);

    case AMNI_EASE_INOUT_CUBIC:
        half = d / 2;
        if (half == 0) return FP_ONE;
        if (tt < half) {
            t2 = tt;
            return (int32_t)(t2 * t2 / half * t2 / half * FP_ONE / half / 2);
        } else {
            inv = d - tt;
            return (int32_t)(FP_ONE - inv * inv / half * inv / half * FP_ONE / half / 2);
        }

    case AMNI_EASE_OUT_ELASTIC: {
        int64_t peak = d * 7 / 10;
        if (peak == 0) return FP_ONE;
        if (tt < peak) {
            return (int32_t)(tt * (FP_ONE + FP_ONE / 8) / peak);
        } else {
            int64_t rem = d - peak;
            if (rem == 0) return FP_ONE;
            int64_t over = FP_ONE + FP_ONE / 8;
            return (int32_t)(over - (tt - peak) * (over - FP_ONE) / rem);
        }
    }

    case AMNI_EASE_OUT_BOUNCE: {
        int64_t b1 = d * 4 / 11;
        int64_t b2 = d * 8 / 11;
        int64_t b3 = d * 9 / 10;
        if (b1 == 0) return FP_ONE;
        if (tt < b1) {
            return (int32_t)(121 * tt * tt / (16 * d) * FP_ONE / d);
        } else if (tt < b2) {
            int64_t mid = (b1 + b2) / 2;
            int64_t off = tt - mid;
            int64_t span = (b2 - b1) / 2;
            if (span == 0) return FP_ONE;
            int64_t base = FP_ONE * 3 / 4;
            return (int32_t)(base + (FP_ONE - base) - off * off * (FP_ONE - base) / (span * span));
        } else if (tt < b3) {
            int64_t mid = (b2 + b3) / 2;
            int64_t off = tt - mid;
            int64_t span = (b3 - b2) / 2;
            if (span == 0) return FP_ONE;
            int64_t base = FP_ONE * 15 / 16;
            return (int32_t)(base + (FP_ONE - base) - off * off * (FP_ONE - base) / (span * span));
        } else {
            int64_t mid = (b3 + d) / 2;
            int64_t off = tt - mid;
            int64_t span = (d - b3) / 2;
            if (span == 0) return FP_ONE;
            int64_t base = FP_ONE * 63 / 64;
            return (int32_t)(base + (FP_ONE - base) - off * off * (FP_ONE - base) / (span * span));
        }
    }

    default:
        return (int32_t)(tt * FP_ONE / d);
    }
}

void amni_anim_init(amni_anim_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->next_tween_id = 1;
    ctx->next_timeline_id = 1;
}

uint32_t amni_anim_tween(amni_anim_ctx_t* ctx, int32_t start, int32_t end,
                          uint32_t duration, uint32_t delay, amni_ease_type_t ease, uint8_t loop) {
    uint32_t i;
    for (i = 0; i < AMNI_ANIM_MAX_TWEENS; i++) {
        if (ctx->tweens[i].state == AMNI_TWEEN_IDLE || ctx->tweens[i].state == AMNI_TWEEN_DONE) {
            amni_tween_t* tw = &ctx->tweens[i];
            tw->id = ctx->next_tween_id++;
            tw->state = AMNI_TWEEN_ACTIVE;
            tw->start_val = start;
            tw->end_val = end;
            tw->current = start;
            tw->duration = duration;
            tw->elapsed = 0;
            tw->delay = delay;
            tw->ease = ease;
            tw->loop = loop;
            if (i >= ctx->tween_count) ctx->tween_count = i + 1;
            return tw->id;
        }
    }
    return 0;
}

void amni_anim_tick(amni_anim_ctx_t* ctx) {
    uint32_t i, active = 0;

    for (i = 0; i < ctx->tween_count; i++) {
        amni_tween_t* tw = &ctx->tweens[i];
        if (tw->state != AMNI_TWEEN_ACTIVE) continue;

        if (tw->delay > 0) {
            tw->delay--;
            active++;
            continue;
        }

        tw->elapsed++;
        if (tw->elapsed >= tw->duration) {
            if (tw->loop) {
                tw->elapsed = 0;
                tw->current = tw->start_val;
                active++;
            } else {
                tw->state = AMNI_TWEEN_DONE;
                tw->current = tw->end_val;
            }
        } else {
            int32_t t_fp = amni_ease_apply(tw->ease, (int32_t)tw->elapsed, (int32_t)tw->duration);
            tw->current = tw->start_val +
                (int32_t)(((int64_t)(tw->end_val - tw->start_val) * t_fp) >> FP_SHIFT);
            active++;
        }
    }
    ctx->active_tweens = active;

    /* Tick timelines */
    for (i = 0; i < ctx->timeline_count; i++) {
        amni_timeline_t* tl = &ctx->timelines[i];
        if (!tl->active || tl->done) continue;

        if (tl->wait_frames > 0) {
            tl->wait_frames--;
            continue;
        }

        if (tl->current_step < tl->step_count) {
            amni_timeline_step_t* step = &tl->steps[tl->current_step];
            /* Check if the tween for this step is done */
            int tw_done = amni_anim_done(ctx, step->tween_id);
            if (tw_done) {
                tl->current_step++;
                if (tl->current_step < tl->step_count) {
                    tl->wait_frames = tl->steps[tl->current_step].delay;
                    /* Activate the next tween (find it and ensure it's active) */
                } else {
                    tl->done = 1;
                    tl->active = 0;
                }
            }
        } else {
            tl->done = 1;
            tl->active = 0;
        }
    }
}

int32_t amni_anim_get(const amni_anim_ctx_t* ctx, uint32_t id) {
    uint32_t i;
    for (i = 0; i < ctx->tween_count; i++) {
        if (ctx->tweens[i].id == id)
            return ctx->tweens[i].current;
    }
    return 0;
}

int amni_anim_done(const amni_anim_ctx_t* ctx, uint32_t id) {
    uint32_t i;
    for (i = 0; i < ctx->tween_count; i++) {
        if (ctx->tweens[i].id == id)
            return ctx->tweens[i].state == AMNI_TWEEN_DONE ? 1 : 0;
    }
    return 1; /* not found = done */
}

int amni_anim_cancel(amni_anim_ctx_t* ctx, uint32_t id) {
    uint32_t i;
    for (i = 0; i < ctx->tween_count; i++) {
        if (ctx->tweens[i].id == id) {
            ctx->tweens[i].state = AMNI_TWEEN_DONE;
            return 1;
        }
    }
    return 0;
}

uint32_t amni_timeline_create(amni_anim_ctx_t* ctx) {
    if (ctx->timeline_count >= AMNI_ANIM_MAX_TIMELINES) return 0;
    amni_timeline_t* tl = &ctx->timelines[ctx->timeline_count];
    memset(tl, 0, sizeof(*tl));
    tl->id = ctx->next_timeline_id++;
    ctx->timeline_count++;
    return tl->id;
}

int amni_timeline_add_step(amni_anim_ctx_t* ctx, uint32_t tl_id, uint32_t tween_id, uint32_t delay) {
    uint32_t i;
    for (i = 0; i < ctx->timeline_count; i++) {
        if (ctx->timelines[i].id == tl_id) {
            amni_timeline_t* tl = &ctx->timelines[i];
            if (tl->step_count >= AMNI_ANIM_MAX_STEPS) return 0;
            tl->steps[tl->step_count].tween_id = tween_id;
            tl->steps[tl->step_count].delay = delay;
            tl->step_count++;
            return 1;
        }
    }
    return 0;
}

int amni_timeline_start(amni_anim_ctx_t* ctx, uint32_t tl_id) {
    uint32_t i;
    for (i = 0; i < ctx->timeline_count; i++) {
        if (ctx->timelines[i].id == tl_id) {
            amni_timeline_t* tl = &ctx->timelines[i];
            tl->active = 1;
            tl->done = 0;
            tl->current_step = 0;
            if (tl->step_count > 0)
                tl->wait_frames = tl->steps[0].delay;
            return 1;
        }
    }
    return 0;
}

int amni_timeline_done(const amni_anim_ctx_t* ctx, uint32_t tl_id) {
    uint32_t i;
    for (i = 0; i < ctx->timeline_count; i++) {
        if (ctx->timelines[i].id == tl_id)
            return ctx->timelines[i].done ? 1 : 0;
    }
    return 1; /* not found = done */
}
