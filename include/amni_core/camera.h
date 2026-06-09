#ifndef AMNI_CORE_CAMERA_H
#define AMNI_CORE_CAMERA_H
#include <stdint.h>
#define AMNI_CAMERA_MAX 4u
#define AMNI_CAMERA_NAME_MAX 32u
#define AMNI_CAMERA_FRAME_QUEUE 8u
#define AMNI_CAMERA_FRAME_MAX_BYTES (4u*1024u*1024u)
#define AMNI_CAMERA_FMT_MJPEG 0u
#define AMNI_CAMERA_FMT_YUYV 1u
typedef struct{
    uint32_t in_use;
    uint32_t format;
    uint32_t width;
    uint32_t height;
    uint32_t len;
    uint64_t timestamp_ms;
}amni_camera_frame_meta_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_CAMERA_NAME_MAX];
    uint32_t formats_supported;
    uint32_t streaming;
    amni_camera_frame_meta_t queue[AMNI_CAMERA_FRAME_QUEUE];
    uint32_t head;
    uint32_t count;
    uint64_t frames_captured;
    uint64_t dropped_frames;
}amni_camera_t;
typedef struct{
    amni_camera_t cams[AMNI_CAMERA_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t rejected_format;
    uint64_t rejected_size;
}amni_camera_ctx_t;
void amni_camera_init(amni_camera_ctx_t* ctx);
uint32_t amni_camera_attach(amni_camera_ctx_t* ctx, const char* name, uint32_t formats_supported);
int amni_camera_start(amni_camera_ctx_t* ctx, uint32_t id);
int amni_camera_stop(amni_camera_ctx_t* ctx, uint32_t id);
int amni_camera_push_frame(amni_camera_ctx_t* ctx, uint32_t id, uint32_t format, uint32_t w, uint32_t h, uint32_t len);
uint32_t amni_camera_pending(amni_camera_ctx_t* ctx, uint32_t id);
amni_camera_t* amni_camera_find(amni_camera_ctx_t* ctx, uint32_t id);
void amni_camera_advance(amni_camera_ctx_t* ctx, uint64_t delta_ms);
#endif
