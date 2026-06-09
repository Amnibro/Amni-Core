#ifndef AMNI_CORE_WIDGET_H
#define AMNI_CORE_WIDGET_H
#include <stdint.h>
#include "amni_core/wm.h"
#define AMNI_WIDGET_MAX 256u
#define AMNI_WIDGET_TEXT_MAX 128u
#define AMNI_WIDGET_KIND_LABEL    1u
#define AMNI_WIDGET_KIND_BUTTON   2u
#define AMNI_WIDGET_KIND_TEXTFIELD 3u
#define AMNI_WIDGET_KIND_CHECKBOX 4u
#define AMNI_WIDGET_KIND_MENU     5u
#define AMNI_WIDGET_FLAG_VISIBLE  0x1u
#define AMNI_WIDGET_FLAG_ENABLED  0x2u
#define AMNI_WIDGET_FLAG_FOCUSABLE 0x4u
#define AMNI_WIDGET_FLAG_HOVER    0x8u
#define AMNI_WIDGET_FLAG_PRESSED  0x10u
#define AMNI_WIDGET_FLAG_CHECKED  0x20u
#define AMNI_WIDGET_EVENT_NONE    0u
#define AMNI_WIDGET_EVENT_CLICK   1u
#define AMNI_WIDGET_EVENT_CHANGE  2u
#define AMNI_WIDGET_EVENT_FOCUS   3u
#define AMNI_WIDGET_EVENT_BLUR    4u
typedef struct{
    uint32_t id;
    uint32_t in_use;
    uint32_t kind;
    uint32_t flags;
    uint32_t parent_wid;
    amni_rect_t rect;
    char text[AMNI_WIDGET_TEXT_MAX];
    uint32_t cursor;
    uint32_t value;
    uint64_t event_count;
}amni_widget_t;
typedef struct{
    amni_widget_t widgets[AMNI_WIDGET_MAX];
    uint32_t widget_count;
    uint32_t next_id;
    uint32_t focused_id;
    uint32_t hover_id;
    uint64_t clicks;
    uint64_t changes;
}amni_widget_ctx_t;
void amni_widget_ctx_init(amni_widget_ctx_t* ctx);
uint32_t amni_widget_create(amni_widget_ctx_t* ctx, uint32_t parent_wid, uint32_t kind, amni_rect_t rect, const char* text);
amni_widget_t* amni_widget_find(amni_widget_ctx_t* ctx, uint32_t id);
int amni_widget_destroy(amni_widget_ctx_t* ctx, uint32_t id);
int amni_widget_set_text(amni_widget_ctx_t* ctx, uint32_t id, const char* text);
int amni_widget_set_flag(amni_widget_ctx_t* ctx, uint32_t id, uint32_t flag, int on);
int amni_widget_focus(amni_widget_ctx_t* ctx, uint32_t id);
uint32_t amni_widget_focus_next(amni_widget_ctx_t* ctx);
uint32_t amni_widget_hit_test(amni_widget_ctx_t* ctx, uint32_t parent_wid, int32_t x, int32_t y);
uint32_t amni_widget_handle_mouse(amni_widget_ctx_t* ctx, uint32_t parent_wid, int32_t x, int32_t y, int down);
uint32_t amni_widget_handle_key(amni_widget_ctx_t* ctx, uint32_t key, uint32_t codepoint);
#endif
