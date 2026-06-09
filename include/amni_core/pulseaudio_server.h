#ifndef AMNI_CORE_PULSEAUDIO_SERVER_H
#define AMNI_CORE_PULSEAUDIO_SERVER_H
#include <stdint.h>
#define AMNI_PAS_SINK_MAX 4
#define AMNI_PAS_STREAM_MAX 8
#define AMNI_PAS_NAME_MAX 32
#define AMNI_PAS_FMT_S16 0u
#define AMNI_PAS_FMT_S24 1u
#define AMNI_PAS_FMT_S32 2u
#define AMNI_PAS_FMT_F32 3u
typedef struct{
    uint32_t in_use;
    char name[AMNI_PAS_NAME_MAX];
    uint32_t format;
    uint32_t rate_hz;
}amni_pas_sink_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t sink_idx;
    char client[AMNI_PAS_NAME_MAX];
    uint64_t bytes_written;
}amni_pas_stream_t;
typedef struct{
    amni_pas_sink_t sinks[AMNI_PAS_SINK_MAX];
    amni_pas_stream_t streams[AMNI_PAS_STREAM_MAX];
    uint32_t next_id;
    uint64_t sink_adds;
    uint64_t stream_opens;
    uint64_t stream_closes;
    uint64_t writes;
    uint64_t rejected_bad_format;
    uint64_t rejected_no_sink;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_pas_ctx_t;
void amni_pas_init(amni_pas_ctx_t* ctx);
int amni_pas_add_sink(amni_pas_ctx_t* ctx, const char* name, uint32_t format, uint32_t rate_hz);
uint32_t amni_pas_open(amni_pas_ctx_t* ctx, uint32_t sink_idx, const char* client);
int amni_pas_write(amni_pas_ctx_t* ctx, uint32_t id, uint64_t bytes);
int amni_pas_close(amni_pas_ctx_t* ctx, uint32_t id);
#endif
