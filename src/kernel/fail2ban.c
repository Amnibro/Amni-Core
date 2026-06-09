#include <string.h>
#include "amni_core/fail2ban.h"
static void amni_f2b_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_f2b_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_f2b_init(amni_f2b_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_f2b_add_jail(amni_f2b_ctx_t* ctx, const char* name, uint32_t max_retries, uint32_t bantime_s){
    if(!ctx||!name||!name[0])return 0;
    if(max_retries==0u){ctx->rejected_zero_retries++;return 0;}
    for(uint32_t i=0;i<AMNI_F2B_JAIL_MAX;i++)
        if(ctx->jails[i].in_use&&amni_f2b_eq(ctx->jails[i].name,name)){ctx->rejected_dup_jail++;return 0;}
    for(uint32_t i=0;i<AMNI_F2B_JAIL_MAX;i++){
        if(!ctx->jails[i].in_use){
            amni_f2b_jail_t* j=&ctx->jails[i];
            memset(j,0,sizeof(*j));
            j->in_use=1u;j->max_retries=max_retries;j->bantime_s=bantime_s;
            amni_f2b_cpy(j->name,name,AMNI_F2B_NAME_MAX);
            ctx->jail_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static int amni_f2b_find_jail(amni_f2b_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_F2B_JAIL_MAX;i++)if(ctx->jails[i].in_use&&amni_f2b_eq(ctx->jails[i].name,name))return (int)i;
    return -1;
}
int amni_f2b_report_fail(amni_f2b_ctx_t* ctx, const char* jail, uint32_t ip){
    if(!ctx||!jail)return 0;
    if(ip==0u){ctx->rejected_bad_ip++;return 0;}
    int ji=amni_f2b_find_jail(ctx,jail);
    if(ji<0){ctx->rejected_unknown_jail++;return 0;}
    amni_f2b_jail_t* j=&ctx->jails[ji];
    ctx->fails++;
    int32_t slot=-1;
    for(uint32_t i=0;i<AMNI_F2B_BAN_MAX;i++){
        if(j->fail_ips[i]==ip){j->fail_counts[i]++;slot=(int32_t)i;break;}
        if(slot<0&&j->fail_ips[i]==0u)slot=(int32_t)i;
    }
    if(slot<0)return 0;
    if(j->fail_ips[slot]==0u){j->fail_ips[slot]=ip;j->fail_counts[slot]=1u;}
    if(j->fail_counts[slot]>=j->max_retries){
        for(uint32_t i=0;i<AMNI_F2B_BAN_MAX;i++){
            if(!ctx->bans[i].in_use){
                ctx->bans[i].in_use=1u;ctx->bans[i].jail_idx=(uint32_t)ji;ctx->bans[i].ip=ip;
                ctx->bans[i].until_ts=ctx->now_ts+j->bantime_s;
                ctx->bans_issued++;
                j->fail_counts[slot]=0u;j->fail_ips[slot]=0u;
                return 1;
            }
        }
        ctx->rejected_full++;
    }
    return 1;
}
int amni_f2b_is_banned(amni_f2b_ctx_t* ctx, uint32_t ip){
    if(!ctx||ip==0u)return 0;
    for(uint32_t i=0;i<AMNI_F2B_BAN_MAX;i++)if(ctx->bans[i].in_use&&ctx->bans[i].ip==ip)return 1;
    return 0;
}
void amni_f2b_tick(amni_f2b_ctx_t* ctx, uint64_t now_ts){
    if(!ctx)return;
    ctx->now_ts=now_ts;
    for(uint32_t i=0;i<AMNI_F2B_BAN_MAX;i++){
        if(ctx->bans[i].in_use&&now_ts>=ctx->bans[i].until_ts){
            ctx->bans[i].in_use=0u;ctx->bans_expired++;
        }
    }
}
uint32_t amni_f2b_active_bans(const amni_f2b_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_F2B_BAN_MAX;i++)if(ctx->bans[i].in_use)n++;
    return n;
}
