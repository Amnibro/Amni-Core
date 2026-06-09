#ifndef AMNI_CORE_HDA_H
#define AMNI_CORE_HDA_H
#include <stdint.h>

#define AMNI_HDA_MAX_CODECS       4u
#define AMNI_HDA_MAX_WIDGETS     16u
#define AMNI_HDA_MAX_STREAMS      8u
#define AMNI_HDA_DMA_BUF_SIZE  4096u

/* Widget types (simplified HDA spec) */
typedef enum {
    AMNI_HDA_WIDGET_OUTPUT = 0,
    AMNI_HDA_WIDGET_INPUT,
    AMNI_HDA_WIDGET_MIXER,
    AMNI_HDA_WIDGET_PIN
} amni_hda_widget_type_t;

/* HDA widget */
typedef struct {
    uint8_t  nid;       /* node ID */
    amni_hda_widget_type_t type;
    uint8_t  active;
    uint8_t  amp_gain;  /* 0-255 */
    uint8_t  mute;
    uint32_t format;    /* sample rate/bits/channels packed */
} amni_hda_widget_t;

/* HDA codec */
typedef struct {
    uint32_t vendor_id;
    uint32_t device_id;
    amni_hda_widget_t widgets[AMNI_HDA_MAX_WIDGETS];
    uint32_t widget_count;
    uint8_t  active;
} amni_hda_codec_t;

/* HDA stream descriptor */
typedef struct {
    uint32_t id;
    uint32_t format;         /* sample format */
    uint32_t sample_rate;
    uint8_t  channels;
    uint8_t  bits_per_sample;
    uint8_t  running;
    uint32_t dma_pos;        /* position in DMA buffer */
    uint32_t dma_buf_size;
    uint32_t bytes_transferred;
} amni_hda_stream_t;

/* HDA controller context */
typedef struct {
    amni_hda_codec_t codecs[AMNI_HDA_MAX_CODECS];
    uint32_t codec_count;
    amni_hda_stream_t streams[AMNI_HDA_MAX_STREAMS];
    uint32_t stream_count;
    uint32_t next_stream_id;
    uint32_t corb_rp;   /* command output ring buffer read ptr */
    uint32_t corb_wp;   /* write ptr */
    uint32_t rirb_rp;   /* response input ring buffer read ptr */
    uint32_t rirb_wp;
    uint8_t  running;
} amni_hda_ctx_t;

void amni_hda_init(amni_hda_ctx_t* ctx);

/* Codec management */
int amni_hda_add_codec(amni_hda_ctx_t* ctx, uint32_t vendor_id, uint32_t device_id);
int amni_hda_add_widget(amni_hda_ctx_t* ctx, uint32_t codec_idx, uint8_t nid,
                        amni_hda_widget_type_t type);
int amni_hda_set_widget_gain(amni_hda_ctx_t* ctx, uint32_t codec_idx,
                             uint8_t nid, uint8_t gain);

/* Stream management */
uint32_t amni_hda_stream_open(amni_hda_ctx_t* ctx, uint32_t sample_rate,
                              uint8_t channels, uint8_t bits);
int amni_hda_stream_start(amni_hda_ctx_t* ctx, uint32_t id);
int amni_hda_stream_stop(amni_hda_ctx_t* ctx, uint32_t id);
int amni_hda_stream_write(amni_hda_ctx_t* ctx, uint32_t id, uint32_t bytes);
amni_hda_stream_t* amni_hda_stream_get(amni_hda_ctx_t* ctx, uint32_t id);

/* Controller */
int amni_hda_start(amni_hda_ctx_t* ctx);
int amni_hda_stop(amni_hda_ctx_t* ctx);

#endif
