#include <string.h>
#include "amni_core/audio_mixer.h"

void amni_mixer_init(amni_mixer_ctx_t* ctx, uint32_t sample_rate, uint8_t channels) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->output_sample_rate = sample_rate;
    ctx->output_channels = channels;
    ctx->master_volume = 255;
    ctx->next_stream_id = 1;
}

static amni_audio_stream_t* stream_find(amni_mixer_ctx_t* ctx, uint32_t id) {
    for (uint32_t i = 0; i < ctx->stream_count; i++)
        if (ctx->streams[i].id == id && ctx->streams[i].state != AMNI_STREAM_FREE)
            return &ctx->streams[i];
    return 0;
}

uint32_t amni_mixer_stream_create(amni_mixer_ctx_t* ctx, uint32_t sample_rate, uint8_t channels) {
    if (!ctx || ctx->stream_count >= AMNI_MIXER_MAX_STREAMS) return 0;
    amni_audio_stream_t* s = &ctx->streams[ctx->stream_count++];
    memset(s, 0, sizeof(*s));
    s->id = ctx->next_stream_id++;
    s->state = AMNI_STREAM_STOPPED;
    s->sample_rate = sample_rate;
    s->channels = channels;
    s->volume = 255;
    s->pan = 0;
    return s->id;
}

int amni_mixer_stream_destroy(amni_mixer_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    amni_audio_stream_t* s = stream_find(ctx, id);
    if (!s) return 0;
    s->state = AMNI_STREAM_FREE;
    return 1;
}

int amni_mixer_stream_play(amni_mixer_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    amni_audio_stream_t* s = stream_find(ctx, id);
    if (!s) return 0;
    s->state = AMNI_STREAM_PLAYING;
    return 1;
}

int amni_mixer_stream_pause(amni_mixer_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    amni_audio_stream_t* s = stream_find(ctx, id);
    if (!s || s->state != AMNI_STREAM_PLAYING) return 0;
    s->state = AMNI_STREAM_PAUSED;
    return 1;
}

int amni_mixer_stream_stop(amni_mixer_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    amni_audio_stream_t* s = stream_find(ctx, id);
    if (!s) return 0;
    s->state = AMNI_STREAM_STOPPED;
    s->buf_head = 0;
    s->buf_tail = 0;
    s->buf_count = 0;
    return 1;
}

int amni_mixer_stream_write(amni_mixer_ctx_t* ctx, uint32_t id,
                            const int16_t* samples, uint32_t count) {
    if (!ctx || !samples) return 0;
    amni_audio_stream_t* s = stream_find(ctx, id);
    if (!s) return 0;
    uint32_t written = 0;
    for (uint32_t i = 0; i < count; i++) {
        if (s->buf_count >= AMNI_MIXER_BUFFER_SIZE) break;
        s->buffer[s->buf_tail] = samples[i];
        s->buf_tail = (s->buf_tail + 1) % AMNI_MIXER_BUFFER_SIZE;
        s->buf_count++;
        written++;
    }
    return (int)written;
}

int amni_mixer_stream_set_volume(amni_mixer_ctx_t* ctx, uint32_t id, uint8_t vol) {
    if (!ctx) return 0;
    amni_audio_stream_t* s = stream_find(ctx, id);
    if (!s) return 0;
    s->volume = vol;
    return 1;
}

int amni_mixer_stream_set_pan(amni_mixer_ctx_t* ctx, uint32_t id, int8_t pan) {
    if (!ctx) return 0;
    amni_audio_stream_t* s = stream_find(ctx, id);
    if (!s) return 0;
    s->pan = pan;
    return 1;
}

int amni_mixer_stream_set_mute(amni_mixer_ctx_t* ctx, uint32_t id, uint8_t mute) {
    if (!ctx) return 0;
    amni_audio_stream_t* s = stream_find(ctx, id);
    if (!s) return 0;
    s->muted = mute;
    return 1;
}

amni_audio_stream_t* amni_mixer_stream_get(amni_mixer_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    return stream_find(ctx, id);
}

void amni_mixer_set_master_volume(amni_mixer_ctx_t* ctx, uint8_t vol) {
    if (ctx) ctx->master_volume = vol;
}

void amni_mixer_set_master_mute(amni_mixer_ctx_t* ctx, uint8_t mute) {
    if (ctx) ctx->master_mute = mute;
}

int amni_mixer_mix(amni_mixer_ctx_t* ctx, int16_t* output, uint32_t frame_count) {
    if (!ctx || !output) return 0;

    uint32_t total_samples = frame_count * ctx->output_channels;
    memset(output, 0, total_samples * sizeof(int16_t));

    if (ctx->master_mute) {
        ctx->mix_calls++;
        return (int)frame_count;
    }

    for (uint32_t i = 0; i < ctx->stream_count; i++) {
        amni_audio_stream_t* s = &ctx->streams[i];
        if (s->state != AMNI_STREAM_PLAYING || s->muted || s->buf_count == 0)
            continue;

        uint32_t samples_to_mix = frame_count * s->channels;
        if (samples_to_mix > s->buf_count) samples_to_mix = s->buf_count;

        for (uint32_t j = 0; j < samples_to_mix && j < total_samples; j++) {
            int32_t sample = (int32_t)s->buffer[s->buf_head];
            s->buf_head = (s->buf_head + 1) % AMNI_MIXER_BUFFER_SIZE;
            s->buf_count--;

            /* Apply stream volume */
            sample = sample * (int32_t)s->volume / 255;
            /* Apply master volume */
            sample = sample * (int32_t)ctx->master_volume / 255;

            /* Mix (additive) with clamp */
            int32_t mixed = (int32_t)output[j] + sample;
            if (mixed > 32767) mixed = 32767;
            if (mixed < -32768) mixed = -32768;
            output[j] = (int16_t)mixed;

            s->samples_played++;
        }
    }

    ctx->mix_calls++;
    return (int)frame_count;
}

uint32_t amni_mixer_active_streams(const amni_mixer_ctx_t* ctx) {
    if (!ctx) return 0;
    uint32_t count = 0;
    for (uint32_t i = 0; i < ctx->stream_count; i++)
        if (ctx->streams[i].state == AMNI_STREAM_PLAYING) count++;
    return count;
}
