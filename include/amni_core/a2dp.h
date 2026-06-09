#ifndef AMNI_CORE_A2DP_H
#define AMNI_CORE_A2DP_H
#include <stdint.h>
#include "amni_core/bluetooth.h"
#define AMNI_A2DP_STREAMS_MAX 4u
#define AMNI_A2DP_CODEC_SBC 0u
#define AMNI_A2DP_STATE_IDLE 0u
#define AMNI_A2DP_STATE_CONFIGURED 1u
#define AMNI_A2DP_STATE_STREAMING 2u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint8_t addr[AMNI_BT_ADDR_BYTES];
    uint32_t codec;
    uint32_t state;
    uint32_t volume;
    uint32_t sample_rate_hz;
    uint64_t frames_sent;
    uint64_t bytes_sent;
}amni_a2dp_stream_t;
typedef struct{
    amni_a2dp_stream_t streams[AMNI_A2DP_STREAMS_MAX];
    uint32_t next_id;
    uint64_t rejected_unpaired;
    uint64_t rejected_state;
    uint64_t rejected_codec;
    uint64_t rejected_volume;
}amni_a2dp_ctx_t;
void amni_a2dp_init(amni_a2dp_ctx_t* ctx);
uint32_t amni_a2dp_open(amni_a2dp_ctx_t* ctx, const amni_bt_ctx_t* bt, const uint8_t addr[6], uint32_t codec, uint32_t sample_rate_hz);
int amni_a2dp_start(amni_a2dp_ctx_t* ctx, uint32_t id);
int amni_a2dp_stop(amni_a2dp_ctx_t* ctx, uint32_t id);
int amni_a2dp_set_volume(amni_a2dp_ctx_t* ctx, uint32_t id, uint32_t volume);
int amni_a2dp_push(amni_a2dp_ctx_t* ctx, uint32_t id, uint32_t frames, uint32_t bytes);
int amni_a2dp_close(amni_a2dp_ctx_t* ctx, uint32_t id);
amni_a2dp_stream_t* amni_a2dp_find(amni_a2dp_ctx_t* ctx, uint32_t id);
#endif
