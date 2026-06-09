#include <string.h>
#include "amni_core/mdns.h"
static int ends_local(const char* n){
    uint32_t l=0u;
    for(;n[l];l++){}
    if(l<6u)return 0;
    return n[l-6]=='.'&&n[l-5]=='l'&&n[l-4]=='o'&&n[l-3]=='c'&&n[l-2]=='a'&&n[l-1]=='l';
}
static int name_eq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i];i++)if(a[i]!=b[i])return 0;
    return a[i]==b[i];
}
void amni_mdns_init(amni_mdns_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_mdns_publish(amni_mdns_ctx_t* ctx, const char* name, uint32_t type, uint32_t ttl_sec, const uint8_t* rdata, uint32_t rdata_len){
    if(!ctx||!name||!rdata)return 0;
    if(!ends_local(name)){ctx->rejected_not_local++;return 0;}
    if(ttl_sec<AMNI_MDNS_TTL_MIN){ctx->rejected_ttl++;return 0;}
    if(rdata_len>AMNI_MDNS_TXT_MAX)return 0;
    for(uint32_t i=0;i<AMNI_MDNS_RECORDS_MAX;i++){
        if(!ctx->records[i].in_use){
            amni_mdns_record_t* r=&ctx->records[i];
            memset(r,0,sizeof(*r));
            r->in_use=1u;
            uint32_t j=0u;
            for(;j<AMNI_MDNS_NAME_MAX-1u&&name[j];j++)r->name[j]=name[j];
            r->name[j]='\0';
            r->type=type;
            r->ttl_sec=ttl_sec;
            memcpy(r->rdata,rdata,rdata_len);
            r->rdata_len=rdata_len;
            r->registered_at_ms=ctx->now_ms;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_mdns_query(amni_mdns_ctx_t* ctx, const char* name, uint32_t type, uint8_t* out, uint32_t cap, uint32_t* out_len){
    if(!ctx||!name||!out)return 0;
    if(!ends_local(name)){ctx->rejected_not_local++;return 0;}
    for(uint32_t i=0;i<AMNI_MDNS_RECORDS_MAX;i++){
        amni_mdns_record_t* r=&ctx->records[i];
        if(r->in_use&&r->type==type&&name_eq(r->name,name)){
            if(r->rdata_len>cap)return 0;
            memcpy(out,r->rdata,r->rdata_len);
            if(out_len)*out_len=r->rdata_len;
            ctx->queries_answered++;
            return 1;
        }
    }
    return 0;
}
int amni_mdns_withdraw(amni_mdns_ctx_t* ctx, const char* name, uint32_t type){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_MDNS_RECORDS_MAX;i++){
        amni_mdns_record_t* r=&ctx->records[i];
        if(r->in_use&&r->type==type&&name_eq(r->name,name)){memset(r,0,sizeof(*r));return 1;}
    }
    return 0;
}
uint32_t amni_mdns_record_count(const amni_mdns_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_MDNS_RECORDS_MAX;i++)if(ctx->records[i].in_use)n++;
    return n;
}
void amni_mdns_advance(amni_mdns_ctx_t* ctx, uint64_t delta_ms){
    if(!ctx)return;
    ctx->now_ms+=delta_ms;
    uint64_t delta_sec=delta_ms/1000ull;
    if(delta_sec==0ull)return;
    for(uint32_t i=0;i<AMNI_MDNS_RECORDS_MAX;i++){
        amni_mdns_record_t* r=&ctx->records[i];
        if(!r->in_use)continue;
        if(r->ttl_sec<=(uint32_t)delta_sec){memset(r,0,sizeof(*r));continue;}
        r->ttl_sec-=(uint32_t)delta_sec;
    }
}
