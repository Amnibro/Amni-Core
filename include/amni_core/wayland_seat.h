#ifndef AMNI_CORE_WAYLAND_SEAT_H
#define AMNI_CORE_WAYLAND_SEAT_H
#include <stdint.h>
#define AMNI_WLSEAT_CLIENT_MAX 16u
#define AMNI_WLSEAT_CAP_POINTER  (1u<<0)
#define AMNI_WLSEAT_CAP_KEYBOARD (1u<<1)
#define AMNI_WLSEAT_CAP_TOUCH    (1u<<2)
typedef struct{
    uint32_t id;
    uint32_t in_use;
}amni_wlseat_client_t;
typedef struct{
    amni_wlseat_client_t clients[AMNI_WLSEAT_CLIENT_MAX];
    uint32_t capabilities;
    uint32_t kb_focus_id;
    uint32_t ptr_focus_id;
    uint32_t has_kb_focus;
    uint32_t has_ptr_focus;
    uint64_t binds;
    uint64_t unbinds;
    uint64_t focus_kb_sets;
    uint64_t focus_ptr_sets;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_no_cap;
}amni_wlseat_ctx_t;
void amni_wlseat_init(amni_wlseat_ctx_t* ctx, uint32_t capabilities);
int amni_wlseat_bind(amni_wlseat_ctx_t* ctx, uint32_t client_id);
int amni_wlseat_unbind(amni_wlseat_ctx_t* ctx, uint32_t client_id);
int amni_wlseat_set_keyboard_focus(amni_wlseat_ctx_t* ctx, uint32_t client_id);
int amni_wlseat_set_pointer_focus(amni_wlseat_ctx_t* ctx, uint32_t client_id);
int amni_wlseat_clear_keyboard_focus(amni_wlseat_ctx_t* ctx);
uint32_t amni_wlseat_client_count(const amni_wlseat_ctx_t* ctx);
#endif
