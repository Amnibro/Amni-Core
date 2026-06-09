#include <string.h>
#include "amni_core/bluetooth.h"
static uint64_t splitmix(uint64_t* s){
    *s+=0x9E3779B97F4A7C15ull;
    uint64_t z=*s;
    z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;
    z=(z^(z>>27))*0x94D049BB133111EBull;
    return z^(z>>31);
}
static int addr_eq(const uint8_t a[6], const uint8_t b[6]){return memcmp(a,b,6)==0;}
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_BT_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_bt_init(amni_bt_ctx_t* ctx, uint64_t seed){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_handle=1u;
    ctx->rng_state=seed?seed:0xA3C59E17ull;
}
void amni_bt_scan_begin(amni_bt_ctx_t* ctx){if(ctx){ctx->scanning=1u;ctx->scans++;}}
int amni_bt_scan_result(amni_bt_ctx_t* ctx, const uint8_t addr[6], const char* name, int32_t rssi){
    if(!ctx||!addr||!ctx->scanning)return 0;
    for(uint32_t i=0;i<AMNI_BT_DISCOVERED_MAX;i++){
        amni_bt_device_t* d=&ctx->devices[i];
        if(d->in_use&&addr_eq(d->addr,addr)){d->rssi_dbm=rssi;d->last_seen_ms=ctx->now_ms;copy_name(d->name,name);return 1;}
    }
    uint32_t slot=AMNI_BT_DISCOVERED_MAX;
    for(uint32_t i=0;i<AMNI_BT_DISCOVERED_MAX;i++)if(!ctx->devices[i].in_use){slot=i;break;}
    if(slot==AMNI_BT_DISCOVERED_MAX){
        uint32_t victim=AMNI_BT_DISCOVERED_MAX;
        uint64_t oldest=0ull;
        for(uint32_t i=0;i<AMNI_BT_DISCOVERED_MAX;i++){
            amni_bt_device_t* d=&ctx->devices[i];
            if(d->paired)continue;
            if(victim==AMNI_BT_DISCOVERED_MAX||d->last_seen_ms<oldest){victim=i;oldest=d->last_seen_ms;}
        }
        if(victim==AMNI_BT_DISCOVERED_MAX){ctx->dropped_devices++;return 0;}
        slot=victim;
        ctx->dropped_devices++;
    }
    amni_bt_device_t* d=&ctx->devices[slot];
    memset(d,0,sizeof(*d));
    memcpy(d->addr,addr,6);
    copy_name(d->name,name);
    d->rssi_dbm=rssi;
    d->last_seen_ms=ctx->now_ms;
    d->in_use=1u;
    ctx->discovered++;
    return 1;
}
void amni_bt_scan_end(amni_bt_ctx_t* ctx){if(ctx)ctx->scanning=0u;}
static amni_bt_device_t* find_device(amni_bt_ctx_t* ctx, const uint8_t addr[6]){
    for(uint32_t i=0;i<AMNI_BT_DISCOVERED_MAX;i++)if(ctx->devices[i].in_use&&addr_eq(ctx->devices[i].addr,addr))return &ctx->devices[i];
    return 0;
}
int amni_bt_pair(amni_bt_ctx_t* ctx, const uint8_t addr[6], uint32_t method, uint32_t passkey){
    if(!ctx||!addr){if(ctx)ctx->pairings_fail++;return 0;}
    if(method!=AMNI_BT_PAIR_JUST_WORKS&&method!=AMNI_BT_PAIR_PASSKEY){ctx->pairings_fail++;return 0;}
    amni_bt_device_t* d=find_device(ctx,addr);
    if(!d){ctx->pairings_fail++;return 0;}
    for(uint32_t i=0;i<AMNI_BT_PAIRED_MAX;i++)if(ctx->bonds[i].in_use&&addr_eq(ctx->bonds[i].addr,addr))return 1;
    uint32_t slot=AMNI_BT_PAIRED_MAX;
    for(uint32_t i=0;i<AMNI_BT_PAIRED_MAX;i++)if(!ctx->bonds[i].in_use){slot=i;break;}
    if(slot==AMNI_BT_PAIRED_MAX){ctx->pairings_fail++;return 0;}
    amni_bt_bond_t* b=&ctx->bonds[slot];
    memset(b,0,sizeof(*b));
    memcpy(b->addr,addr,6);
    for(uint32_t i=0;i<AMNI_BT_KEY_BYTES;i+=8){
        uint64_t v=splitmix(&ctx->rng_state);
        if(method==AMNI_BT_PAIR_PASSKEY)v^=((uint64_t)passkey<<(i&63));
        for(uint32_t j=0;j<8&&i+j<AMNI_BT_KEY_BYTES;j++)b->key[i+j]=(uint8_t)(v>>(j*8));
    }
    b->method=method;
    b->paired_at_ms=ctx->now_ms;
    b->in_use=1u;
    d->paired=1u;
    ctx->pairings_ok++;
    return 1;
}
int amni_bt_unpair(amni_bt_ctx_t* ctx, const uint8_t addr[6]){
    if(!ctx||!addr)return 0;
    for(uint32_t i=0;i<AMNI_BT_PAIRED_MAX;i++){
        if(ctx->bonds[i].in_use&&addr_eq(ctx->bonds[i].addr,addr)){
            memset(&ctx->bonds[i],0,sizeof(ctx->bonds[i]));
            amni_bt_device_t* d=find_device(ctx,addr);
            if(d)d->paired=0u;
            ctx->unpairings++;
            return 1;
        }
    }
    return 0;
}
int amni_bt_is_paired(const amni_bt_ctx_t* ctx, const uint8_t addr[6]){
    if(!ctx||!addr)return 0;
    for(uint32_t i=0;i<AMNI_BT_PAIRED_MAX;i++)if(ctx->bonds[i].in_use&&addr_eq(ctx->bonds[i].addr,addr))return 1;
    return 0;
}
uint32_t amni_bt_attr_register(amni_bt_ctx_t* ctx, const uint8_t uuid[16], uint32_t properties, const uint8_t* initial, uint32_t len){
    if(!ctx||!uuid||len>AMNI_BT_ATTR_VALUE_MAX)return 0u;
    for(uint32_t i=0;i<AMNI_BT_HANDLES_MAX;i++){
        if(ctx->attrs[i].in_use)continue;
        amni_bt_attr_t* a=&ctx->attrs[i];
        memset(a,0,sizeof(*a));
        a->in_use=1u;
        a->handle=ctx->next_handle++;
        memcpy(a->uuid,uuid,16);
        a->properties=properties;
        if(initial&&len){memcpy(a->value,initial,len);a->value_len=len;}
        return a->handle;
    }
    return 0u;
}
static amni_bt_attr_t* find_attr(amni_bt_ctx_t* ctx, uint32_t handle){
    for(uint32_t i=0;i<AMNI_BT_HANDLES_MAX;i++)if(ctx->attrs[i].in_use&&ctx->attrs[i].handle==handle)return &ctx->attrs[i];
    return 0;
}
int amni_bt_attr_read(amni_bt_ctx_t* ctx, uint32_t handle, uint8_t* out, uint32_t cap, uint32_t* out_len){
    if(!ctx||!out)return 0;
    amni_bt_attr_t* a=find_attr(ctx,handle);
    if(!a){ctx->gatt_rejects++;return 0;}
    if((a->properties&AMNI_BT_PROP_READ)==0u){ctx->gatt_rejects++;return 0;}
    uint32_t n=a->value_len>cap?cap:a->value_len;
    memcpy(out,a->value,n);
    if(out_len)*out_len=n;
    ctx->gatt_reads++;
    return 1;
}
int amni_bt_attr_write(amni_bt_ctx_t* ctx, uint32_t handle, const uint8_t* data, uint32_t len){
    if(!ctx||!data||len>AMNI_BT_ATTR_VALUE_MAX){if(ctx)ctx->gatt_rejects++;return 0;}
    amni_bt_attr_t* a=find_attr(ctx,handle);
    if(!a){ctx->gatt_rejects++;return 0;}
    if((a->properties&AMNI_BT_PROP_WRITE)==0u){ctx->gatt_rejects++;return 0;}
    memcpy(a->value,data,len);
    a->value_len=len;
    ctx->gatt_writes++;
    return 1;
}
void amni_bt_advance(amni_bt_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
