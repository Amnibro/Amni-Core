#include <string.h>
#include "amni_core/sudo.h"
static void amni_sudo_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_sudo_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_sudo_init(amni_sudo_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_sudo_add(amni_sudo_ctx_t* ctx, const char* user, const char* cmd, uint32_t nopasswd){
    if(!ctx||!user||!cmd)return 0;
    if(!cmd[0]){ctx->rejected_empty_cmd++;return 0;}
    for(uint32_t i=0;i<AMNI_SUDO_MAX;i++)
        if(ctx->rules[i].in_use&&amni_sudo_eq(ctx->rules[i].user,user)&&amni_sudo_eq(ctx->rules[i].cmd,cmd)){ctx->rejected_dup_rule++;return 0;}
    for(uint32_t i=0;i<AMNI_SUDO_MAX;i++){
        if(!ctx->rules[i].in_use){
            amni_sudo_rule_t* r=&ctx->rules[i];
            memset(r,0,sizeof(*r));
            r->in_use=1u;r->nopasswd=nopasswd?1u:0u;
            amni_sudo_cpy(r->user,user,AMNI_SUDO_USER_MAX);
            amni_sudo_cpy(r->cmd,cmd,AMNI_SUDO_CMD_MAX);
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_sudo_check(amni_sudo_ctx_t* ctx, const char* user, const char* cmd, uint32_t authed){
    if(!ctx||!user||!cmd)return 0;
    for(uint32_t i=0;i<AMNI_SUDO_MAX;i++){
        amni_sudo_rule_t* r=&ctx->rules[i];
        if(!r->in_use)continue;
        if(!amni_sudo_eq(r->user,user))continue;
        if(!amni_sudo_eq(r->cmd,cmd))continue;
        if(!r->nopasswd&&!authed){ctx->rejected_not_authed++;return 0;}
        ctx->allows++;return 1;
    }
    ctx->denies++;return 0;
}
uint32_t amni_sudo_count(const amni_sudo_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_SUDO_MAX;i++)if(ctx->rules[i].in_use)n++;
    return n;
}
