#include <string.h>
#include "amni_core/ntp.h"
static void wr_ts_be(uint8_t* p, uint64_t unix_ms){
    uint64_t ntp_secs=(unix_ms/1000ull)+AMNI_NTP_UNIX_EPOCH_DELTA;
    uint64_t frac=((unix_ms%1000ull)*0x100000000ull)/1000ull;
    p[0]=(uint8_t)(ntp_secs>>24);p[1]=(uint8_t)(ntp_secs>>16);p[2]=(uint8_t)(ntp_secs>>8);p[3]=(uint8_t)ntp_secs;
    p[4]=(uint8_t)(frac>>24);p[5]=(uint8_t)(frac>>16);p[6]=(uint8_t)(frac>>8);p[7]=(uint8_t)frac;
}
static uint64_t rd_ts_be(const uint8_t* p){
    uint64_t ntp_secs=((uint64_t)p[0]<<24)|((uint64_t)p[1]<<16)|((uint64_t)p[2]<<8)|(uint64_t)p[3];
    uint64_t frac=((uint64_t)p[4]<<24)|((uint64_t)p[5]<<16)|((uint64_t)p[6]<<8)|(uint64_t)p[7];
    if(ntp_secs<AMNI_NTP_UNIX_EPOCH_DELTA)return 0;
    uint64_t unix_secs=ntp_secs-AMNI_NTP_UNIX_EPOCH_DELTA;
    uint64_t ms=(frac*1000ull)>>32;
    return unix_secs*1000ull+ms;
}
static int streq(const char* a, const char* b){if(!a||!b)return 0;uint32_t i=0;while(a[i]&&b[i]){if(a[i]!=b[i])return 0;i++;}return a[i]==b[i];}
static amni_ntp_server_t* find_server(amni_ntp_ctx_t* ctx, const char* host){
    for(uint32_t i=0;i<AMNI_NTP_POOL_MAX;i++)if(ctx->pool[i].in_use&&streq(ctx->pool[i].host,host))return &ctx->pool[i];
    return 0;
}
void amni_ntp_init(amni_ntp_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_ntp_add_server(amni_ntp_ctx_t* ctx, const char* host){
    if(!ctx||!host||!host[0])return 0;
    if(find_server(ctx,host))return 1;
    for(uint32_t i=0;i<AMNI_NTP_POOL_MAX;i++){
        if(!ctx->pool[i].in_use){
            amni_ntp_server_t* s=&ctx->pool[i];
            memset(s,0,sizeof(*s));
            uint32_t j=0;
            for(;j<AMNI_NTP_HOST_MAX-1u&&host[j];j++)s->host[j]=host[j];
            s->host[j]='\0';
            s->in_use=1u;
            return 1;
        }
    }
    return 0;
}
int amni_ntp_build_request(uint8_t out[AMNI_NTP_PACKET_BYTES], uint64_t tx_unix_ms){
    if(!out)return 0;
    memset(out,0,AMNI_NTP_PACKET_BYTES);
    out[0]=(0u<<6)|(4u<<3)|3u;
    out[1]=0u;
    out[2]=6u;
    out[3]=(uint8_t)(uint32_t)-6;
    wr_ts_be(out+40,tx_unix_ms);
    return 1;
}
int amni_ntp_parse_response(const uint8_t p[AMNI_NTP_PACKET_BYTES], uint64_t* out_t2, uint64_t* out_t3, uint32_t* out_stratum, uint32_t* out_leap){
    if(!p)return 0;
    uint32_t leap=(p[0]>>6)&3u;
    uint32_t mode=p[0]&7u;
    uint32_t stratum=p[1];
    if(mode!=4u)return 0;
    if(out_leap)*out_leap=leap;
    if(out_stratum)*out_stratum=stratum;
    if(out_t2)*out_t2=rd_ts_be(p+32);
    if(out_t3)*out_t3=rd_ts_be(p+40);
    return 1;
}
int amni_ntp_compute_offset_ms(uint64_t t1, uint64_t t2, uint64_t t3, uint64_t t4, int64_t* out){
    if(!out)return 0;
    int64_t d1=(int64_t)t2-(int64_t)t1;
    int64_t d2=(int64_t)t3-(int64_t)t4;
    *out=(d1+d2)/2;
    return 1;
}
int amni_ntp_apply(amni_ntp_ctx_t* ctx, const char* host, uint64_t t1, uint64_t t2, uint64_t t3, uint64_t t4, uint32_t stratum, uint32_t leap){
    if(!ctx||!host){if(ctx)ctx->rejects_malformed++;return 0;}
    ctx->queries++;
    if(leap==AMNI_NTP_LEAP_UNSYNC){ctx->rejects_leap++;return 0;}
    if(stratum==0u||stratum>AMNI_NTP_MAX_STRATUM){ctx->rejects_stratum++;return 0;}
    int64_t off=0;
    if(!amni_ntp_compute_offset_ms(t1,t2,t3,t4,&off)){ctx->rejects_malformed++;return 0;}
    int64_t abs_off=off<0?-off:off;
    if(abs_off>AMNI_NTP_MAX_OFFSET_MS){ctx->rejects_jump++;return 0;}
    amni_ntp_server_t* s=find_server(ctx,host);
    if(s){s->last_offset_ms=off;s->last_stratum=stratum;s->last_queried_ms=ctx->now_ms;}
    ctx->drift_ms+=off;
    ctx->last_applied_offset_ms=off;
    ctx->applied++;
    return 1;
}
void amni_ntp_advance(amni_ntp_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
