#include <string.h>
#include "amni_core/pipewire_pulse.h"
static int amni_pwpulse_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_pwpulse_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_pwpulse_fmt_ok(uint32_t f){return f<=AMNI_PWPULSE_FMT_F32;}
void amni_pwpulse_init(amni_pwpulse_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static int amni_pwpulse_find_idx(amni_pwpulse_node_t* arr, const char* name){
    for(uint32_t i=0;i<AMNI_PWPULSE_MAX;i++)if(arr[i].in_use&&amni_pwpulse_streq(arr[i].name,name))return (int)i;
    return -1;
}
static int amni_pwpulse_add(amni_pwpulse_node_t* arr, amni_pwpulse_ctx_t* ctx, const char* name, uint32_t fmt, uint32_t rate, uint32_t ch){
    if(!amni_pwpulse_fmt_ok(fmt)){ctx->rejected_bad_format++;return -1;}
    if(amni_pwpulse_find_idx(arr,name)>=0){ctx->rejected_dup++;return -1;}
    for(uint32_t i=0;i<AMNI_PWPULSE_MAX;i++){
        if(!arr[i].in_use){
            amni_pwpulse_node_t* n=&arr[i];
            memset(n,0,sizeof(*n));
            n->in_use=1u;n->format=fmt;n->rate_hz=rate;n->channels=ch;
            amni_pwpulse_strcpy(n->name,name,AMNI_PWPULSE_NAME_MAX);
            return (int)i;
        }
    }
    ctx->rejected_full++;
    return -1;
}
int amni_pwpulse_add_sink(amni_pwpulse_ctx_t* ctx, const char* name, uint32_t format, uint32_t rate_hz, uint32_t channels){
    if(!ctx||!name||!name[0])return 0;
    int i=amni_pwpulse_add(ctx->sinks,ctx,name,format,rate_hz,channels);
    if(i<0)return 0;
    ctx->sink_adds++;
    if(!ctx->has_default_sink){ctx->default_sink_idx=(uint32_t)i;ctx->has_default_sink=1u;}
    return 1;
}
int amni_pwpulse_add_source(amni_pwpulse_ctx_t* ctx, const char* name, uint32_t format, uint32_t rate_hz, uint32_t channels){
    if(!ctx||!name||!name[0])return 0;
    int i=amni_pwpulse_add(ctx->sources,ctx,name,format,rate_hz,channels);
    if(i<0)return 0;
    ctx->source_adds++;
    if(!ctx->has_default_source){ctx->default_source_idx=(uint32_t)i;ctx->has_default_source=1u;}
    return 1;
}
int amni_pwpulse_remove_sink(amni_pwpulse_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    int i=amni_pwpulse_find_idx(ctx->sinks,name);
    if(i<0){ctx->rejected_unknown++;return 0;}
    memset(&ctx->sinks[i],0,sizeof(amni_pwpulse_node_t));
    if(ctx->has_default_sink&&ctx->default_sink_idx==(uint32_t)i)ctx->has_default_sink=0u;
    ctx->removes++;
    return 1;
}
int amni_pwpulse_set_default_sink(amni_pwpulse_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    int i=amni_pwpulse_find_idx(ctx->sinks,name);
    if(i<0){ctx->rejected_unknown++;return 0;}
    ctx->default_sink_idx=(uint32_t)i;ctx->has_default_sink=1u;return 1;
}
int amni_pwpulse_set_default_source(amni_pwpulse_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    int i=amni_pwpulse_find_idx(ctx->sources,name);
    if(i<0){ctx->rejected_unknown++;return 0;}
    ctx->default_source_idx=(uint32_t)i;ctx->has_default_source=1u;return 1;
}
uint32_t amni_pwpulse_sink_count(const amni_pwpulse_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;for(uint32_t i=0;i<AMNI_PWPULSE_MAX;i++)if(ctx->sinks[i].in_use)n++;return n;
}
uint32_t amni_pwpulse_source_count(const amni_pwpulse_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;for(uint32_t i=0;i<AMNI_PWPULSE_MAX;i++)if(ctx->sources[i].in_use)n++;return n;
}
