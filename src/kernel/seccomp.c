#include <string.h>
#include "amni_core/seccomp.h"
void amni_seccomp_init(amni_seccomp_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_seccomp_filter_t* amni_seccomp_find(amni_seccomp_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_SECCOMP_FILTERS_MAX;i++)if(ctx->filters[i].in_use&&ctx->filters[i].id==id)return &ctx->filters[i];
    return 0;
}
uint32_t amni_seccomp_create(amni_seccomp_ctx_t* ctx, uint32_t pid, uint32_t default_action){
    if(!ctx)return 0u;
    if(default_action>AMNI_SECCOMP_ACT_KILL)return 0u;
    for(uint32_t i=0;i<AMNI_SECCOMP_FILTERS_MAX;i++){
        if(!ctx->filters[i].in_use){
            amni_seccomp_filter_t* f=&ctx->filters[i];
            memset(f,0,sizeof(*f));
            f->in_use=1u;
            f->id=ctx->next_id++;
            f->pid=pid;
            f->default_action=default_action;
            return f->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_seccomp_add_rule(amni_seccomp_ctx_t* ctx, uint32_t id, uint32_t syscall_nr, uint32_t action){
    amni_seccomp_filter_t* f=amni_seccomp_find(ctx,id);
    if(!f)return 0;
    if(action>AMNI_SECCOMP_ACT_KILL)return 0;
    if(f->locked){
        for(uint32_t i=0;i<f->rule_count;i++){
            if(f->rules[i].syscall_nr==syscall_nr){
                if(action<f->rules[i].action){ctx->rejected_relax++;return 0;}
                f->rules[i].action=action;
                return 1;
            }
        }
        if(action<f->default_action){ctx->rejected_relax++;return 0;}
        if(f->rule_count>=AMNI_SECCOMP_RULES_MAX)return 0;
        f->rules[f->rule_count].syscall_nr=syscall_nr;
        f->rules[f->rule_count].action=action;
        f->rule_count++;
        return 1;
    }
    for(uint32_t i=0;i<f->rule_count;i++){
        if(f->rules[i].syscall_nr==syscall_nr){f->rules[i].action=action;return 1;}
    }
    if(f->rule_count>=AMNI_SECCOMP_RULES_MAX)return 0;
    f->rules[f->rule_count].syscall_nr=syscall_nr;
    f->rules[f->rule_count].action=action;
    f->rule_count++;
    return 1;
}
int amni_seccomp_lock(amni_seccomp_ctx_t* ctx, uint32_t id){
    amni_seccomp_filter_t* f=amni_seccomp_find(ctx,id);
    if(!f)return 0;
    f->locked=1u;
    return 1;
}
uint32_t amni_seccomp_check(amni_seccomp_ctx_t* ctx, uint32_t id, uint32_t syscall_nr){
    amni_seccomp_filter_t* f=amni_seccomp_find(ctx,id);
    if(!f)return AMNI_SECCOMP_ACT_DENY;
    uint32_t act=f->default_action;
    for(uint32_t i=0;i<f->rule_count;i++)if(f->rules[i].syscall_nr==syscall_nr){act=f->rules[i].action;break;}
    if(act==AMNI_SECCOMP_ACT_ALLOW)f->allowed++;
    else if(act==AMNI_SECCOMP_ACT_DENY)f->denied++;
    else f->killed++;
    return act;
}
