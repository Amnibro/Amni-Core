#ifndef AMNI_CORE_XORG_H
#define AMNI_CORE_XORG_H
#include <stdint.h>
#define AMNI_X_SCREEN_MAX 4
#define AMNI_X_CLIENT_MAX 16
#define AMNI_X_NAME_MAX 32
typedef struct{
    uint32_t in_use;
    uint32_t screen_idx;
    uint32_t width;
    uint32_t height;
    uint32_t depth;
}amni_x_screen_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t screen_idx;
    char name[AMNI_X_NAME_MAX];
    uint32_t window_count;
}amni_x_client_t;
typedef struct{
    amni_x_screen_t screens[AMNI_X_SCREEN_MAX];
    amni_x_client_t clients[AMNI_X_CLIENT_MAX];
    uint32_t next_id;
    uint64_t screen_adds;
    uint64_t connects;
    uint64_t disconnects;
    uint64_t window_opens;
    uint64_t window_closes;
    uint64_t rejected_screen_full;
    uint64_t rejected_client_full;
    uint64_t rejected_unknown_screen;
    uint64_t rejected_unknown_client;
}amni_x_ctx_t;
void amni_x_init(amni_x_ctx_t* ctx);
int amni_x_add_screen(amni_x_ctx_t* ctx, uint32_t w, uint32_t h, uint32_t depth);
uint32_t amni_x_connect(amni_x_ctx_t* ctx, uint32_t screen_idx, const char* name);
int amni_x_open_window(amni_x_ctx_t* ctx, uint32_t client_id);
int amni_x_close_window(amni_x_ctx_t* ctx, uint32_t client_id);
int amni_x_disconnect(amni_x_ctx_t* ctx, uint32_t client_id);
uint32_t amni_x_active_clients(const amni_x_ctx_t* ctx);
#endif
