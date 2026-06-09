#ifndef AMNI_CORE_AUDIO_MIXER_H
#define AMNI_CORE_AUDIO_MIXER_H
#include <stdint.h>

#define AMNI_MIXER_MAX_STREAMS    16u
#define AMNI_MIXER_BUFFER_SIZE    2048u
#define AMNI_MIXER_MAX_SAMPLE_RATE 48000u

/* Stream state */
typedef enum {
    AMNI_STREAM_FREE = 0,
    AMNI_STREAM_PLAYING,
    AMNI_STREAM_PAUSED,
    AMNI_STREAM_STOPPED
} amni_stream_state_t;

/* Audio stream */
typedef struct {
    uint32_t id;
    amni_stream_state_t state;
    int16_t buffer[AMNI_MIXER_BUFFER_SIZE];
    uint32_t buf_head;
    uint32_t buf_tail;
    uint32_t buf_count;
    uint32_t sample_rate;
    uint8_t  channels;       /* 1=mono, 2=stereo */
    uint8_t  volume;         /* 0-255 */
    int8_t   pan;            /* -128=full left, 0=center, 127=full right */
    uint8_t  muted;
    uint32_t samples_played;
} amni_audio_stream_t;

/* Mixer context */
typedef struct {
    amni_audio_stream_t streams[AMNI_MIXER_MAX_STREAMS];
    uint32_t stream_count;
    uint32_t next_stream_id;
    uint32_t output_sample_rate;
    uint8_t  output_channels;
    uint8_t  master_volume;  /* 0-255 */
    uint8_t  master_mute;
    uint32_t mix_calls;
} amni_mixer_ctx_t;

void amni_mixer_init(amni_mixer_ctx_t* ctx, uint32_t sample_rate, uint8_t channels);

/* Stream management */
uint32_t amni_mixer_stream_create(amni_mixer_ctx_t* ctx, uint32_t sample_rate, uint8_t channels);
int amni_mixer_stream_destroy(amni_mixer_ctx_t* ctx, uint32_t id);
int amni_mixer_stream_play(amni_mixer_ctx_t* ctx, uint32_t id);
int amni_mixer_stream_pause(amni_mixer_ctx_t* ctx, uint32_t id);
int amni_mixer_stream_stop(amni_mixer_ctx_t* ctx, uint32_t id);
int amni_mixer_stream_write(amni_mixer_ctx_t* ctx, uint32_t id,
                            const int16_t* samples, uint32_t count);
int amni_mixer_stream_set_volume(amni_mixer_ctx_t* ctx, uint32_t id, uint8_t vol);
int amni_mixer_stream_set_pan(amni_mixer_ctx_t* ctx, uint32_t id, int8_t pan);
int amni_mixer_stream_set_mute(amni_mixer_ctx_t* ctx, uint32_t id, uint8_t mute);
amni_audio_stream_t* amni_mixer_stream_get(amni_mixer_ctx_t* ctx, uint32_t id);

/* Master controls */
void amni_mixer_set_master_volume(amni_mixer_ctx_t* ctx, uint8_t vol);
void amni_mixer_set_master_mute(amni_mixer_ctx_t* ctx, uint8_t mute);

/* Mix all playing streams into output buffer */
int amni_mixer_mix(amni_mixer_ctx_t* ctx, int16_t* output, uint32_t frame_count);

/* Query */
uint32_t amni_mixer_active_streams(const amni_mixer_ctx_t* ctx);

#endif
