#include <string.h>
#include "amni_core/avahi.h"
static int amni_avahi_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_avahi_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static uint32_t amni_avahi_strlen(const char* s){uint32_t n=0;while(s[n])n++;return n;}
void amni_avahi_init(amni_avahi_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_avahi_svc_t* amni_avahi_find(amni_avahi_ctx_t* ctx, const char* name, const char* type){
    if(!ctx||!name||!type)return 0;
    for(uint32_t i=0;i<AMNI_AVAHI_MAX;i++)if(ctx->svcs[i].in_use&&amni_avahi_streq(ctx->svcs[i].name,name)&&amni_avahi_streq(ctx->svcs[i].type,type))return &ctx->svcs[i];
    return 0;
}
int amni_avahi_publish(amni_avahi_ctx_t* ctx, const char* name, const char* type, uint32_t port, const char* txt){
    if(!ctx||!name||!type||!name[0]||!type[0])return 0;
    if(port==0u||port>65535u){ctx->rejected_bad_port++;return 0;}
    if(txt&&amni_avahi_strlen(txt)>=AMNI_AVAHI_TXT_MAX){ctx->rejected_txt_overflow++;return 0;}
    if(amni_avahi_find(ctx,name,type)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_AVAHI_MAX;i++){
        if(!ctx->svcs[i].in_use){
            amni_avahi_svc_t* s=&ctx->svcs[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->port=port;
            amni_avahi_strcpy(s->name,name,AMNI_AVAHI_NAME_MAX);
            amni_avahi_strcpy(s->type,type,AMNI_AVAHI_TYPE_MAX);
            if(txt)amni_avahi_strcpy(s->txt,txt,AMNI_AVAHI_TXT_MAX);
            ctx->publishes++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_avahi_withdraw(amni_avahi_ctx_t* ctx, const char* name, const char* type){
    amni_avahi_svc_t* s=amni_avahi_find(ctx,name,type);
    if(!s){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(s,0,sizeof(*s));
    ctx->withdraws++;
    return 1;
}
uint32_t amni_avahi_count(const amni_avahi_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_AVAHI_MAX;i++)if(ctx->svcs[i].in_use)n++;
    return n;
}
