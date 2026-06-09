#include <string.h>
#include "amni_core/iwd.h"
static int amni_iwd_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_iwd_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static uint32_t amni_iwd_strlen(const char* s){uint32_t n=0;while(s[n])n++;return n;}
void amni_iwd_init(amni_iwd_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_iwd_ap_t* amni_iwd_find(amni_iwd_ctx_t* ctx, const char* ssid){
    if(!ctx||!ssid)return 0;
    for(uint32_t i=0;i<AMNI_IWD_AP_MAX;i++)if(ctx->aps[i].in_use&&amni_iwd_streq(ctx->aps[i].ssid,ssid))return &ctx->aps[i];
    return 0;
}
uint32_t amni_iwd_scan(amni_iwd_ctx_t* ctx){
    if(!ctx)return 0u;
    ctx->scanned=1u;ctx->scans++;
    return amni_iwd_ap_count(ctx);
}
int amni_iwd_add_ap(amni_iwd_ctx_t* ctx, const char* ssid, uint32_t security, int32_t dbm){
    if(!ctx||!ssid||!ssid[0])return 0;
    if(security>AMNI_IWD_SEC_EAP){ctx->rejected_bad_security++;return 0;}
    if(amni_iwd_find(ctx,ssid)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_IWD_AP_MAX;i++){
        if(!ctx->aps[i].in_use){
            amni_iwd_ap_t* a=&ctx->aps[i];
            memset(a,0,sizeof(*a));
            a->in_use=1u;a->security=security;a->signal_dbm=dbm;
            amni_iwd_strcpy(a->ssid,ssid,AMNI_IWD_SSID_MAX);
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_iwd_connect(amni_iwd_ctx_t* ctx, const char* ssid, const char* psk){
    if(!ctx||!ssid)return 0;
    if(!ctx->scanned){ctx->rejected_not_scanned++;return 0;}
    amni_iwd_ap_t* a=amni_iwd_find(ctx,ssid);
    if(!a){ctx->rejected_unknown++;return 0;}
    if(a->security==AMNI_IWD_SEC_PSK){
        if(!psk||!psk[0]){ctx->rejected_bad_psk++;return 0;}
        uint32_t pl=amni_iwd_strlen(psk);
        if(pl<8u||pl>=AMNI_IWD_PSK_MAX){ctx->rejected_bad_psk++;return 0;}
    }
    ctx->connected=1u;a->known=1u;
    amni_iwd_strcpy(ctx->connected_ssid,ssid,AMNI_IWD_SSID_MAX);
    ctx->connects++;return 1;
}
int amni_iwd_disconnect(amni_iwd_ctx_t* ctx){
    if(!ctx||!ctx->connected)return 0;
    ctx->connected=0u;ctx->connected_ssid[0]=0;ctx->disconnects++;return 1;
}
uint32_t amni_iwd_ap_count(const amni_iwd_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_IWD_AP_MAX;i++)if(ctx->aps[i].in_use)n++;
    return n;
}
