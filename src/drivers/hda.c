#include <string.h>
#include "amni_core/hda.h"

void amni_hda_init(amni_hda_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->next_stream_id = 1;
}

int amni_hda_add_codec(amni_hda_ctx_t* ctx, uint32_t vendor_id, uint32_t device_id) {
    if (!ctx || ctx->codec_count >= AMNI_HDA_MAX_CODECS) return 0;
    amni_hda_codec_t* c = &ctx->codecs[ctx->codec_count++];
    memset(c, 0, sizeof(*c));
    c->vendor_id = vendor_id;
    c->device_id = device_id;
    c->active = 1;
    return 1;
}

int amni_hda_add_widget(amni_hda_ctx_t* ctx, uint32_t codec_idx, uint8_t nid,
                        amni_hda_widget_type_t type) {
    if (!ctx || codec_idx >= ctx->codec_count) return 0;
    amni_hda_codec_t* c = &ctx->codecs[codec_idx];
    if (c->widget_count >= AMNI_HDA_MAX_WIDGETS) return 0;
    amni_hda_widget_t* w = &c->widgets[c->widget_count++];
    memset(w, 0, sizeof(*w));
    w->nid = nid;
    w->type = type;
    w->active = 1;
    w->amp_gain = 128;
    return 1;
}

int amni_hda_set_widget_gain(amni_hda_ctx_t* ctx, uint32_t codec_idx,
                             uint8_t nid, uint8_t gain) {
    if (!ctx || codec_idx >= ctx->codec_count) return 0;
    amni_hda_codec_t* c = &ctx->codecs[codec_idx];
    for (uint32_t i = 0; i < c->widget_count; i++) {
        if (c->widgets[i].nid == nid && c->widgets[i].active) {
            c->widgets[i].amp_gain = gain;
            return 1;
        }
    }
    return 0;
}

static amni_hda_stream_t* stream_find(amni_hda_ctx_t* ctx, uint32_t id) {
    for (uint32_t i = 0; i < ctx->stream_count; i++)
        if (ctx->streams[i].id == id) return &ctx->streams[i];
    return 0;
}

uint32_t amni_hda_stream_open(amni_hda_ctx_t* ctx, uint32_t sample_rate,
                              uint8_t channels, uint8_t bits) {
    if (!ctx || ctx->stream_count >= AMNI_HDA_MAX_STREAMS) return 0;
    amni_hda_stream_t* s = &ctx->streams[ctx->stream_count++];
    memset(s, 0, sizeof(*s));
    s->id = ctx->next_stream_id++;
    s->sample_rate = sample_rate;
    s->channels = channels;
    s->bits_per_sample = bits;
    s->dma_buf_size = AMNI_HDA_DMA_BUF_SIZE;
    /* Encode format: bits[15:14]=base rate, bits[13:11]=mult, bits[3:0]=channels-1 */
    s->format = ((uint32_t)bits << 16) | ((uint32_t)sample_rate) | ((uint32_t)(channels - 1));
    return s->id;
}

int amni_hda_stream_start(amni_hda_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    amni_hda_stream_t* s = stream_find(ctx, id);
    if (!s || s->running) return 0;
    s->running = 1;
    s->dma_pos = 0;
    return 1;
}

int amni_hda_stream_stop(amni_hda_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    amni_hda_stream_t* s = stream_find(ctx, id);
    if (!s || !s->running) return 0;
    s->running = 0;
    return 1;
}

int amni_hda_stream_write(amni_hda_ctx_t* ctx, uint32_t id, uint32_t bytes) {
    if (!ctx) return 0;
    amni_hda_stream_t* s = stream_find(ctx, id);
    if (!s || !s->running) return 0;
    s->dma_pos = (s->dma_pos + bytes) % s->dma_buf_size;
    s->bytes_transferred += bytes;
    return 1;
}

amni_hda_stream_t* amni_hda_stream_get(amni_hda_ctx_t* ctx, uint32_t id) {
    if (!ctx) return 0;
    return stream_find(ctx, id);
}

int amni_hda_start(amni_hda_ctx_t* ctx) {
    if (!ctx || ctx->running) return 0;
    ctx->running = 1;
    return 1;
}

int amni_hda_stop(amni_hda_ctx_t* ctx) {
    if (!ctx || !ctx->running) return 0;
    /* Stop all streams */
    for (uint32_t i = 0; i < ctx->stream_count; i++)
        ctx->streams[i].running = 0;
    ctx->running = 0;
    return 1;
}
