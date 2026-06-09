#ifndef AMNI_CORE_AUDIO_DRIVER_H
#define AMNI_CORE_AUDIO_DRIVER_H
#include <stdint.h>
#define AMNI_AUDIO_MAX_OUTPUTS 8u
#define AMNI_AUDIO_BUFFER_CAPACITY 4096u
typedef enum {
    AMNI_AUDIO_IF_UNKNOWN = 0,
    AMNI_AUDIO_IF_HDMI,
    AMNI_AUDIO_IF_USB
} amni_audio_interface_t;
typedef struct {
    uint32_t device_id;
    amni_audio_interface_t iface;
    uint8_t active;
} amni_audio_output_t;
typedef struct {
    amni_audio_output_t outputs[AMNI_AUDIO_MAX_OUTPUTS];
    int16_t ring[AMNI_AUDIO_BUFFER_CAPACITY];
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t frames_per_buffer;
    uint32_t output_count;
    uint32_t head;
    uint32_t tail;
    uint32_t count;
} amni_audio_ctx_t;
void amni_audio_init(amni_audio_ctx_t* ctx, uint32_t sample_rate, uint32_t channels, uint32_t frames_per_buffer);
int amni_audio_register_output(amni_audio_ctx_t* ctx, uint32_t device_id, amni_audio_interface_t iface);
int amni_audio_enqueue(amni_audio_ctx_t* ctx, const int16_t* samples, uint32_t count);
int amni_audio_process(amni_audio_ctx_t* ctx, int16_t* out_samples, uint32_t out_count, uint32_t gain_percent);
uint32_t amni_audio_latency_us(const amni_audio_ctx_t* ctx);
#endif