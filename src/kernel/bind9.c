#include <string.h>
#include "amni_core/bind9.h"
static void amni_bind9_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_bind9_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_bind9_init(amni_bind9_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_bind9_zone(amni_bind9_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    for(uint32_t i=0;i<AMNI_BIND9_ZONE_MAX;i++)
        if(ctx->zones[i].in_use&&amni_bind9_eq(ctx->zones[i].name,name)){ctx->rejected_dup_zone++;return 0;}
    for(uint32_t i=0;i<AMNI_BIND9_ZONE_MAX;i++){
        if(!ctx->zones[i].in_use){
            ctx->zones[i].in_use=1u;
            amni_bind9_cpy(ctx->zones[i].name,name,AMNI_BIND9_NAME_MAX);
            ctx->zone_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static int amni_bind9_find_zone(const amni_bind9_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_BIND9_ZONE_MAX;i++)if(ctx->zones[i].in_use&&amni_bind9_eq(ctx->zones[i].name,name))return (int)i;
    return -1;
}
int amni_bind9_record(amni_bind9_ctx_t* ctx, const char* zone, const char* name, uint32_t type, uint32_t ttl){
    if(!ctx||!zone||!name||!name[0])return 0;
    if(type<AMNI_BIND9_TYPE_A||type>AMNI_BIND9_TYPE_TXT){ctx->rejected_bad_type++;return 0;}
    int zi=amni_bind9_find_zone(ctx,zone);
    if(zi<0){ctx->rejected_no_zone++;return 0;}
    for(uint32_t i=0;i<AMNI_BIND9_REC_MAX;i++){
        if(!ctx->recs[i].in_use){
            amni_bind9_rec_t* r=&ctx->recs[i];
            memset(r,0,sizeof(*r));
            r->in_use=1u;r->zone_idx=(uint32_t)zi;r->type=type;r->ttl=ttl;
            amni_bind9_cpy(r->name,name,AMNI_BIND9_NAME_MAX);
            ctx->rec_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_bind9_query(amni_bind9_ctx_t* ctx, const char* name, uint32_t type){
    if(!ctx||!name)return 0;
    ctx->queries++;
    for(uint32_t i=0;i<AMNI_BIND9_REC_MAX;i++){
        amni_bind9_rec_t* r=&ctx->recs[i];
        if(r->in_use&&r->type==type&&amni_bind9_eq(r->name,name)){ctx->hits++;return 1;}
    }
    ctx->rejected_nxdomain++;
    return 0;
}
