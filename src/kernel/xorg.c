#include <string.h>
#include "amni_core/xorg.h"
static void amni_x_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_x_init(amni_x_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
int amni_x_add_screen(amni_x_ctx_t* ctx, uint32_t w, uint32_t h, uint32_t depth){
    if(!ctx||!w||!h||!depth)return 0;
    for(uint32_t i=0;i<AMNI_X_SCREEN_MAX;i++){
        if(!ctx->screens[i].in_use){
            amni_x_screen_t* s=&ctx->screens[i];
            s->in_use=1u;s->screen_idx=i;s->width=w;s->height=h;s->depth=depth;
            ctx->screen_adds++;
            return 1;
        }
    }
    ctx->rejected_screen_full++;
    return 0;
}
uint32_t amni_x_connect(amni_x_ctx_t* ctx, uint32_t screen_idx, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    if(screen_idx>=AMNI_X_SCREEN_MAX||!ctx->screens[screen_idx].in_use){ctx->rejected_unknown_screen++;return 0u;}
    for(uint32_t i=0;i<AMNI_X_CLIENT_MAX;i++){
        if(!ctx->clients[i].in_use){
            amni_x_client_t* c=&ctx->clients[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;c->id=ctx->next_id++;c->screen_idx=screen_idx;
            amni_x_cpy(c->name,name,AMNI_X_NAME_MAX);
            ctx->connects++;
            return c->id;
        }
    }
    ctx->rejected_client_full++;
    return 0u;
}
static amni_x_client_t* amni_x_find(amni_x_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_X_CLIENT_MAX;i++)if(ctx->clients[i].in_use&&ctx->clients[i].id==id)return &ctx->clients[i];
    return 0;
}
int amni_x_open_window(amni_x_ctx_t* ctx, uint32_t client_id){
    if(!ctx)return 0;
    amni_x_client_t* c=amni_x_find(ctx,client_id);
    if(!c){ctx->rejected_unknown_client++;return 0;}
    c->window_count++;ctx->window_opens++;return 1;
}
int amni_x_close_window(amni_x_ctx_t* ctx, uint32_t client_id){
    if(!ctx)return 0;
    amni_x_client_t* c=amni_x_find(ctx,client_id);
    if(!c||c->window_count==0u){if(c)ctx->rejected_unknown_client++;return 0;}
    c->window_count--;ctx->window_closes++;return 1;
}
int amni_x_disconnect(amni_x_ctx_t* ctx, uint32_t client_id){
    if(!ctx)return 0;
    amni_x_client_t* c=amni_x_find(ctx,client_id);
    if(!c){ctx->rejected_unknown_client++;return 0;}
    c->in_use=0u;ctx->disconnects++;return 1;
}
uint32_t amni_x_active_clients(const amni_x_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_X_CLIENT_MAX;i++)if(ctx->clients[i].in_use)n++;
    return n;
}
