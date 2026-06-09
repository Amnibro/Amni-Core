#include <string.h>
#include "amni_core/wifi.h"
static int sceq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i]&&a[i]==b[i];i++);
    return a[i]==b[i];
}
static uint32_t scopy(char* dst, const char* src, uint32_t cap){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return 0u;}
    for(;i<cap-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
    return i;
}
static int valid_ssid(const char* s, uint32_t* out_len){
    if(!s||!s[0])return 0;
    uint32_t i=0u;
    for(;s[i]&&i<AMNI_WIFI_SSID_MAX;i++)if((uint8_t)s[i]<0x20u)return 0;
    if(i==AMNI_WIFI_SSID_MAX&&s[i])return 0;
    if(out_len)*out_len=i;
    return 1;
}
static int valid_bssid(const uint8_t b[6]){return (b[0]&0x01u)==0u;}
static amni_wifi_fail_t* fail_slot(amni_wifi_ctx_t* ctx, const char* ssid){
    amni_wifi_fail_t* empty=0;
    for(uint32_t i=0;i<AMNI_WIFI_SAVED_MAX;i++){
        amni_wifi_fail_t* f=&ctx->fails[i];
        if(f->in_use&&sceq(f->ssid,ssid))return f;
        if(!f->in_use&&!empty)empty=f;
    }
    if(!empty)return 0;
    memset(empty,0,sizeof(*empty));
    scopy(empty->ssid,ssid,AMNI_WIFI_SSID_MAX);
    empty->in_use=1u;
    empty->window_start_ms=ctx->now_ms;
    return empty;
}
static int is_backed_off(amni_wifi_ctx_t* ctx, const char* ssid){
    amni_wifi_fail_t* f=fail_slot(ctx,ssid);
    if(!f)return 0;
    if(ctx->now_ms-f->window_start_ms>=AMNI_WIFI_BACKOFF_WINDOW_MS){f->fails=0u;f->window_start_ms=ctx->now_ms;}
    return f->fails>=AMNI_WIFI_BACKOFF_FAILS;
}
void amni_wifi_init(amni_wifi_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
void amni_wifi_scan_begin(amni_wifi_ctx_t* ctx){
    if(!ctx)return;
    ctx->state=AMNI_WIFI_STATE_SCANNING;
    ctx->last_scan_ms=ctx->now_ms;
    for(uint32_t i=0;i<AMNI_WIFI_SCAN_MAX;i++)ctx->scan[i].in_use=0u;
    ctx->scan_count=0u;
}
int amni_wifi_scan_result(amni_wifi_ctx_t* ctx, const char* ssid, const uint8_t bssid[6], int32_t rssi, uint32_t channel, uint32_t security, uint64_t probe_ms){
    if(!ctx||!bssid)return 0;
    uint32_t len=0u;
    if(!valid_ssid(ssid,&len)){ctx->rejected_ssid++;return 0;}
    if(!valid_bssid(bssid)){ctx->rejected_bssid++;return 0;}
    if(probe_ms<ctx->last_scan_ms){ctx->rejected_old_probe++;return 0;}
    uint32_t slot=AMNI_WIFI_SCAN_MAX;
    for(uint32_t i=0;i<AMNI_WIFI_SCAN_MAX;i++){
        if(ctx->scan[i].in_use&&memcmp(ctx->scan[i].bssid,bssid,6)==0){slot=i;break;}
        if(!ctx->scan[i].in_use&&slot==AMNI_WIFI_SCAN_MAX)slot=i;
    }
    if(slot==AMNI_WIFI_SCAN_MAX){
        uint32_t weakest=0u;
        for(uint32_t i=1;i<AMNI_WIFI_SCAN_MAX;i++)if(ctx->scan[i].rssi_dbm<ctx->scan[weakest].rssi_dbm)weakest=i;
        if(rssi<=ctx->scan[weakest].rssi_dbm)return 0;
        slot=weakest;
    }
    amni_wifi_scan_result_t* r=&ctx->scan[slot];
    if(!r->in_use){r->in_use=1u;ctx->scan_count++;}
    scopy(r->ssid,ssid,AMNI_WIFI_SSID_MAX);
    r->ssid_len=len;
    memcpy(r->bssid,bssid,6);
    r->rssi_dbm=rssi;
    r->channel=channel;
    r->security=security;
    r->last_seen_ms=probe_ms;
    return 1;
}
void amni_wifi_scan_end(amni_wifi_ctx_t* ctx){
    if(!ctx)return;
    ctx->state=AMNI_WIFI_STATE_IDLE;
    ctx->scans++;
}
int amni_wifi_save_network(amni_wifi_ctx_t* ctx, const char* ssid, const char* psk, uint32_t security, uint32_t auto_connect){
    if(!ctx)return 0;
    uint32_t len=0u;
    if(!valid_ssid(ssid,&len)){ctx->rejected_ssid++;return 0;}
    if(security==AMNI_WIFI_SEC_WPA2_PSK){if(!psk||!psk[0])return 0;uint32_t pl=0u;for(;psk[pl];pl++);if(pl>=AMNI_WIFI_PSK_MAX)return 0;}
    amni_wifi_saved_t* slot=0;
    for(uint32_t i=0;i<AMNI_WIFI_SAVED_MAX;i++){
        if(ctx->saved[i].in_use&&sceq(ctx->saved[i].ssid,ssid)){slot=&ctx->saved[i];break;}
        if(!ctx->saved[i].in_use&&!slot)slot=&ctx->saved[i];
    }
    if(!slot)return 0;
    memset(slot,0,sizeof(*slot));
    slot->in_use=1u;
    slot->security=security;
    slot->auto_connect=auto_connect?1u:0u;
    slot->ssid_len=scopy(slot->ssid,ssid,AMNI_WIFI_SSID_MAX);
    if(psk)slot->psk_len=scopy(slot->psk,psk,AMNI_WIFI_PSK_MAX);
    return 1;
}
int amni_wifi_associate(amni_wifi_ctx_t* ctx, const char* ssid){
    if(!ctx||!ssid||!ssid[0])return 0;
    if(is_backed_off(ctx,ssid)){ctx->backoff_blocks++;return 0;}
    uint32_t saved_idx=AMNI_WIFI_SAVED_MAX;
    for(uint32_t i=0;i<AMNI_WIFI_SAVED_MAX;i++)if(ctx->saved[i].in_use&&sceq(ctx->saved[i].ssid,ssid)){saved_idx=i;break;}
    if(saved_idx==AMNI_WIFI_SAVED_MAX)return 0;
    uint32_t scan_idx=AMNI_WIFI_SCAN_MAX;
    for(uint32_t i=0;i<AMNI_WIFI_SCAN_MAX;i++)if(ctx->scan[i].in_use&&sceq(ctx->scan[i].ssid,ssid)){scan_idx=i;break;}
    if(scan_idx==AMNI_WIFI_SCAN_MAX)return 0;
    ctx->state=AMNI_WIFI_STATE_ASSOCIATING;
    memcpy(ctx->active_bssid,ctx->scan[scan_idx].bssid,6);
    ctx->active_saved=saved_idx;
    ctx->state=AMNI_WIFI_STATE_ASSOCIATED;
    ctx->associates++;
    return 1;
}
int amni_wifi_auth_failed(amni_wifi_ctx_t* ctx, const char* ssid){
    if(!ctx||!ssid)return 0;
    amni_wifi_fail_t* f=fail_slot(ctx,ssid);
    if(!f)return 0;
    if(ctx->now_ms-f->window_start_ms>=AMNI_WIFI_BACKOFF_WINDOW_MS){f->fails=0u;f->window_start_ms=ctx->now_ms;}
    f->fails++;
    ctx->state=AMNI_WIFI_STATE_FAILED;
    return 1;
}
int amni_wifi_disassociate(amni_wifi_ctx_t* ctx){
    if(!ctx||ctx->state!=AMNI_WIFI_STATE_ASSOCIATED)return 0;
    ctx->state=AMNI_WIFI_STATE_IDLE;
    memset(ctx->active_bssid,0,6);
    ctx->active_saved=AMNI_WIFI_SAVED_MAX;
    ctx->disassociates++;
    return 1;
}
uint32_t amni_wifi_state(const amni_wifi_ctx_t* ctx){return ctx?ctx->state:AMNI_WIFI_STATE_IDLE;}
void amni_wifi_advance(amni_wifi_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
