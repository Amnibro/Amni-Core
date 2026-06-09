#include <string.h>
#include "amni_core/modem_manager.h"
static int amni_mm_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_mm_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_mm_init(amni_mm_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_mm_modem_t* amni_mm_find(amni_mm_ctx_t* ctx, const char* id){
    if(!ctx||!id)return 0;
    for(uint32_t i=0;i<AMNI_MM_MAX;i++)if(ctx->modems[i].in_use&&amni_mm_streq(ctx->modems[i].device_id,id))return &ctx->modems[i];
    return 0;
}
int amni_mm_register(amni_mm_ctx_t* ctx, const char* device_id, const char* imei, uint32_t technology, uint32_t sim_locked){
    if(!ctx||!device_id||!imei||!device_id[0])return 0;
    if(technology>AMNI_MM_TECH_5G){ctx->rejected_bad_tech++;return 0;}
    if(amni_mm_find(ctx,device_id)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_MM_MAX;i++){
        if(!ctx->modems[i].in_use){
            amni_mm_modem_t* m=&ctx->modems[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;m->technology=technology;m->sim_locked=sim_locked?1u:0u;m->signal_dbm=-120;
            amni_mm_strcpy(m->device_id,device_id,AMNI_MM_ID_MAX);
            amni_mm_strcpy(m->imei,imei,AMNI_MM_IMEI_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_mm_unlock(amni_mm_ctx_t* ctx, const char* device_id, uint32_t pin){
    amni_mm_modem_t* m=amni_mm_find(ctx,device_id);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!m->sim_locked)return 1;
    if(pin<1000u||pin>9999u){ctx->rejected_bad_pin++;return 0;}
    m->sim_locked=0u;ctx->unlocks++;return 1;
}
int amni_mm_set_signal(amni_mm_ctx_t* ctx, const char* device_id, int32_t dbm){
    amni_mm_modem_t* m=amni_mm_find(ctx,device_id);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    if(m->sim_locked){ctx->rejected_sim_locked++;return 0;}
    m->signal_dbm=dbm;ctx->signal_updates++;return 1;
}
int amni_mm_register_operator(amni_mm_ctx_t* ctx, const char* device_id, const char* op){
    amni_mm_modem_t* m=amni_mm_find(ctx,device_id);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    if(m->sim_locked){ctx->rejected_sim_locked++;return 0;}
    amni_mm_strcpy(m->operator,op,AMNI_MM_OP_MAX);
    return 1;
}
uint32_t amni_mm_count(const amni_mm_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_MM_MAX;i++)if(ctx->modems[i].in_use)n++;
    return n;
}
