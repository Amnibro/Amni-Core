#include <string.h>
#include "amni_core/plymouth.h"
static void amni_plymouth_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_plymouth_init(amni_plymouth_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
int amni_plymouth_start(amni_plymouth_ctx_t* ctx, const char* theme, uint32_t state){
    if(!ctx||!theme)return 0;
    if(state!=AMNI_PLYMOUTH_STATE_BOOTING&&state!=AMNI_PLYMOUTH_STATE_SHUTDOWN){ctx->rejected_bad_state++;return 0;}
    ctx->state=state;
    ctx->progress=0u;
    amni_plymouth_strcpy(ctx->theme,theme,AMNI_PLYMOUTH_THEME_MAX);
    ctx->message[0]=0;
    return 1;
}
int amni_plymouth_set_progress(amni_plymouth_ctx_t* ctx, uint32_t pct){
    if(!ctx)return 0;
    if(pct>100u){ctx->rejected_progress_oob++;return 0;}
    ctx->progress=pct;
    ctx->progress_updates++;
    if(pct==100u)ctx->state=AMNI_PLYMOUTH_STATE_DONE;
    return 1;
}
int amni_plymouth_set_message(amni_plymouth_ctx_t* ctx, const char* msg){
    if(!ctx||!msg)return 0;
    if(!msg[0]){ctx->rejected_empty_message++;return 0;}
    amni_plymouth_strcpy(ctx->message,msg,AMNI_PLYMOUTH_MSG_MAX);
    ctx->message_updates++;
    return 1;
}
int amni_plymouth_quit(amni_plymouth_ctx_t* ctx){
    if(!ctx)return 0;
    ctx->state=AMNI_PLYMOUTH_STATE_OFF;
    ctx->quits++;
    return 1;
}
uint32_t amni_plymouth_state(const amni_plymouth_ctx_t* ctx){
    if(!ctx)return 0u;
    return ctx->state;
}
uint32_t amni_plymouth_progress(const amni_plymouth_ctx_t* ctx){
    if(!ctx)return 0u;
    return ctx->progress;
}
