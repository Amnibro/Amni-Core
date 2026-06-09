#ifndef AMNI_CORE_WM_H
#define AMNI_CORE_WM_H
#include <stdint.h>
#define AMNI_WM_MAX_WINDOWS 64u
#define AMNI_WM_TITLE_MAX 64u
#define AMNI_WM_FLAG_VISIBLE   0x1u
#define AMNI_WM_FLAG_FOCUSABLE 0x2u
#define AMNI_WM_FLAG_RESIZABLE 0x4u
#define AMNI_WM_FLAG_DECORATED 0x8u
#define AMNI_WM_FLAG_MINIMIZED 0x10u
#define AMNI_WM_FLAG_MAXIMIZED 0x20u
#define AMNI_WM_HIT_NONE     0u
#define AMNI_WM_HIT_CLIENT   1u
#define AMNI_WM_HIT_TITLE    2u
#define AMNI_WM_HIT_CLOSE    3u
#define AMNI_WM_HIT_RESIZE_BR 4u
#define AMNI_WM_EVENT_MOUSE_DOWN 1u
#define AMNI_WM_EVENT_MOUSE_UP   2u
#define AMNI_WM_EVENT_MOUSE_MOVE 3u
#define AMNI_WM_EVENT_KEY_DOWN   4u
#define AMNI_WM_EVENT_KEY_UP     5u
#define AMNI_WM_EVENT_FOCUS_IN   6u
#define AMNI_WM_EVENT_FOCUS_OUT  7u
#define AMNI_WM_EVENT_CLOSE      8u
#define AMNI_WM_EVENT_RESIZE     9u
typedef struct{int32_t x;int32_t y;int32_t w;int32_t h;}amni_rect_t;
typedef struct{
    uint32_t kind;
    uint32_t wid;
    int32_t x;
    int32_t y;
    uint32_t button;
    uint32_t key;
    int32_t dx;
    int32_t dy;
}amni_wm_event_t;
typedef struct{
    uint32_t wid;
    uint32_t in_use;
    uint32_t flags;
    uint32_t z;
    uint32_t owner_pid;
    amni_rect_t rect;
    amni_rect_t saved_rect;
    char title[AMNI_WM_TITLE_MAX];
    uint64_t event_count;
}amni_wm_window_t;
typedef struct{
    amni_wm_window_t windows[AMNI_WM_MAX_WINDOWS];
    uint32_t window_count;
    uint32_t next_wid;
    uint32_t next_z;
    uint32_t focused_wid;
    int32_t screen_w;
    int32_t screen_h;
    int32_t mouse_x;
    int32_t mouse_y;
    uint32_t dragging_wid;
    int32_t drag_offset_x;
    int32_t drag_offset_y;
    uint32_t resizing_wid;
    uint64_t events_dispatched;
}amni_wm_t;
void amni_wm_init(amni_wm_t* wm, int32_t screen_w, int32_t screen_h);
uint32_t amni_wm_create(amni_wm_t* wm, const char* title, amni_rect_t rect, uint32_t flags, uint32_t owner_pid);
int amni_wm_destroy(amni_wm_t* wm, uint32_t wid);
amni_wm_window_t* amni_wm_find(amni_wm_t* wm, uint32_t wid);
int amni_wm_raise(amni_wm_t* wm, uint32_t wid);
int amni_wm_focus(amni_wm_t* wm, uint32_t wid);
int amni_wm_move(amni_wm_t* wm, uint32_t wid, int32_t x, int32_t y);
int amni_wm_resize(amni_wm_t* wm, uint32_t wid, int32_t w, int32_t h);
int amni_wm_set_flag(amni_wm_t* wm, uint32_t wid, uint32_t flag, int on);
uint32_t amni_wm_hit_test(amni_wm_t* wm, int32_t x, int32_t y, uint32_t* out_part);
int amni_wm_dispatch(amni_wm_t* wm, const amni_wm_event_t* ev);
uint32_t amni_wm_top_visible(amni_wm_t* wm);
#endif
