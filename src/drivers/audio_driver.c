#include "amni_core/audio_driver.h"
void amni_audio_init(amni_audio_ctx_t* ctx, uint32_t sample_rate, uint32_t channels, uint32_t frames_per_buffer) {
    if (!ctx) return;
    ctx->sample_rate = sample_rate;
    ctx->channels = channels;
    ctx->frames_per_buffer = frames_per_buffer;
    ctx->output_count = 0u;
    ctx->head = 0u;
    ctx->tail = 0u;
    ctx->count = 0u;
    for (uint32_t i = 0; i < AMNI_AUDIO_MAX_OUTPUTS; i++) {
        ctx->outputs[i].device_id = 0u;
        ctx->outputs[i].iface = AMNI_AUDIO_IF_UNKNOWN;
        ctx->outputs[i].active = 0u;
    }
}
int amni_audio_register_output(amni_audio_ctx_t* ctx, uint32_t device_id, amni_audio_interface_t iface) {
    amni_audio_output_t* out;
    if (!ctx || ctx->output_count >= AMNI_AUDIO_MAX_OUTPUTS || iface == AMNI_AUDIO_IF_UNKNOWN) return 0;
    out = &ctx->outputs[ctx->output_count++];
    out->device_id = device_id;
    out->iface = iface;
    out->active = 1u;
    return 1;
}
int amni_audio_enqueue(amni_audio_ctx_t* ctx, const int16_t* samples, uint32_t count) {
    if (!ctx || !samples) return 0;
    for (uint32_t i = 0; i < count; i++) {
        if (ctx->count >= AMNI_AUDIO_BUFFER_CAPACITY) return (int)i;
        ctx->ring[ctx->tail] = samples[i];
        ctx->tail = (ctx->tail + 1u) % AMNI_AUDIO_BUFFER_CAPACITY;
        ctx->count++;
    }
    return (int)count;
}
int amni_audio_process(amni_audio_ctx_t* ctx, int16_t* out_samples, uint32_t out_count, uint32_t gain_percent) {
    uint32_t produced = 0u;
    if (!ctx || !out_samples) return 0;
    while (produced < out_count && ctx->count > 0u) {
        int32_t mixed = (int32_t)ctx->ring[ctx->head] * (int32_t)gain_percent / 100;
        if (mixed > 32767) mixed = 32767;
        if (mixed < -32768) mixed = -32768;
        out_samples[produced++] = (int16_t)mixed;
        ctx->head = (ctx->head + 1u) % AMNI_AUDIO_BUFFER_CAPACITY;
        ctx->count--;
    }
    return (int)produced;
}
uint32_t amni_audio_latency_us(const amni_audio_ctx_t* ctx) {
    uint64_t samples_per_second;
    uint64_t queued_samples;
    if (!ctx || ctx->sample_rate == 0u || ctx->channels == 0u) return 0u;
    samples_per_second = (uint64_t)ctx->sample_rate * (uint64_t)ctx->channels;
    queued_samples = (uint64_t)ctx->count;
    return (uint32_t)((queued_samples * 1000000ull) / samples_per_second);
}