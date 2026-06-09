#ifndef AMNI_CORE_PIPEWIRE_PULSE_H
#define AMNI_CORE_PIPEWIRE_PULSE_H
#include <stdint.h>
#define AMNI_PWPULSE_MAX 8u
#define AMNI_PWPULSE_NAME_MAX 48u
#define AMNI_PWPULSE_FMT_S16 0u
#define AMNI_PWPULSE_FMT_S24 1u
#define AMNI_PWPULSE_FMT_S32 2u
#define AMNI_PWPULSE_FMT_F32 3u
typedef struct{
    uint32_t in_use;
    uint32_t format;
    uint32_t rate_hz;
    uint32_t channels;
    char name[AMNI_PWPULSE_NAME_MAX];
}amni_pwpulse_node_t;
typedef struct{
    amni_pwpulse_node_t sinks[AMNI_PWPULSE_MAX];
    amni_pwpulse_node_t sources[AMNI_PWPULSE_MAX];
    uint32_t default_sink_idx;
    uint32_t default_source_idx;
    uint32_t has_default_sink;
    uint32_t has_default_source;
    uint64_t sink_adds;
    uint64_t source_adds;
    uint64_t removes;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_format;
}amni_pwpulse_ctx_t;
void amni_pwpulse_init(amni_pwpulse_ctx_t* ctx);
int amni_pwpulse_add_sink(amni_pwpulse_ctx_t* ctx, const char* name, uint32_t format, uint32_t rate_hz, uint32_t channels);
int amni_pwpulse_add_source(amni_pwpulse_ctx_t* ctx, const char* name, uint32_t format, uint32_t rate_hz, uint32_t channels);
int amni_pwpulse_remove_sink(amni_pwpulse_ctx_t* ctx, const char* name);
int amni_pwpulse_set_default_sink(amni_pwpulse_ctx_t* ctx, const char* name);
int amni_pwpulse_set_default_source(amni_pwpulse_ctx_t* ctx, const char* name);
uint32_t amni_pwpulse_sink_count(const amni_pwpulse_ctx_t* ctx);
uint32_t amni_pwpulse_source_count(const amni_pwpulse_ctx_t* ctx);
#endif
