#ifndef AMNI_CORE_DISPLAY_MGR_H
#define AMNI_CORE_DISPLAY_MGR_H
#include <stdint.h>
#define AMNI_DISPLAY_MAX 4u
#define AMNI_DISPLAY_NAME_MAX 24u
#define AMNI_DISPLAY_EDID_HEADER_BYTES 8u
#define AMNI_DISPLAY_LAYOUT_STANDALONE 0u
#define AMNI_DISPLAY_LAYOUT_LEFT_OF    1u
#define AMNI_DISPLAY_LAYOUT_RIGHT_OF   2u
#define AMNI_DISPLAY_LAYOUT_ABOVE      3u
#define AMNI_DISPLAY_LAYOUT_BELOW      4u
#define AMNI_DISPLAY_LAYOUT_MIRROR     5u
#define AMNI_DISPLAY_W_MAX 16384u
#define AMNI_DISPLAY_H_MAX 16384u
#define AMNI_DISPLAY_HZ_MIN 20u
#define AMNI_DISPLAY_HZ_MAX 480u
typedef struct{
    char name[AMNI_DISPLAY_NAME_MAX];
    uint32_t id;
    uint32_t in_use;
    uint32_t width;
    uint32_t height;
    uint32_t refresh_hz;
    uint32_t dpi;
    int32_t x;
    int32_t y;
    uint32_t primary;
    uint32_t connected;
    uint32_t layout;
    uint32_t anchor_id;
}amni_display_t;
typedef struct{
    amni_display_t displays[AMNI_DISPLAY_MAX];
    uint32_t display_count;
    uint32_t next_id;
    uint64_t attach_count;
    uint64_t detach_count;
    uint64_t layout_changes;
    uint64_t rejected_edid;
    uint64_t rejected_layout;
    uint64_t primary_changes;
}amni_display_ctx_t;
void amni_display_mgr_init(amni_display_ctx_t* ctx);
int amni_display_edid_valid(const uint8_t* edid_header_8);
uint32_t amni_display_attach(amni_display_ctx_t* ctx, const char* name, uint32_t w, uint32_t h, uint32_t hz, uint32_t dpi, const uint8_t* edid_header_8);
int amni_display_detach(amni_display_ctx_t* ctx, uint32_t id);
int amni_display_set_primary(amni_display_ctx_t* ctx, uint32_t id);
int amni_display_arrange(amni_display_ctx_t* ctx, uint32_t id, uint32_t layout, uint32_t anchor_id);
amni_display_t* amni_display_find(amni_display_ctx_t* ctx, uint32_t id);
uint32_t amni_display_primary_id(const amni_display_ctx_t* ctx);
uint32_t amni_display_count(const amni_display_ctx_t* ctx);
#endif
