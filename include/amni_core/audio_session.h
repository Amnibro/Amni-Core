#ifndef AMNI_CORE_AUDIO_SESSION_H
#define AMNI_CORE_AUDIO_SESSION_H
#include <stdint.h>
#define AMNI_AUSESS_STREAMS_MAX 8u
#define AMNI_AUSESS_SINKS_MAX 4u
#define AMNI_AUSESS_NAME_MAX 32u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char app[AMNI_AUSESS_NAME_MAX];
    uint32_t volume;
    uint32_t muted;
    uint32_t sink_id;
}amni_ausess_stream_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_AUSESS_NAME_MAX];
}amni_ausess_sink_t;
typedef struct{
    amni_ausess_stream_t streams[AMNI_AUSESS_STREAMS_MAX];
    amni_ausess_sink_t sinks[AMNI_AUSESS_SINKS_MAX];
    uint32_t default_sink_id;
    uint32_t next_id;
    uint64_t stream_creates;
    uint64_t sink_creates;
    uint64_t rejected_full;
    uint64_t rejected_bad_volume;
    uint64_t rejected_bad_sink;
}amni_ausess_ctx_t;
void amni_ausess_init(amni_ausess_ctx_t* ctx);
uint32_t amni_ausess_add_sink(amni_ausess_ctx_t* ctx, const char* name);
int amni_ausess_set_default_sink(amni_ausess_ctx_t* ctx, uint32_t sink_id);
uint32_t amni_ausess_open_stream(amni_ausess_ctx_t* ctx, const char* app, uint32_t sink_id);
amni_ausess_stream_t* amni_ausess_find_stream(amni_ausess_ctx_t* ctx, uint32_t id);
int amni_ausess_set_volume(amni_ausess_ctx_t* ctx, uint32_t stream_id, uint32_t volume);
int amni_ausess_set_mute(amni_ausess_ctx_t* ctx, uint32_t stream_id, int muted);
int amni_ausess_close_stream(amni_ausess_ctx_t* ctx, uint32_t stream_id);
#endif
