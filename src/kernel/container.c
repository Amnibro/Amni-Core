#include <string.h>
#include "amni_core/container.h"
void amni_container_init(amni_container_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
amni_container_t* amni_container_find(amni_container_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_CONTAINER_MAX;i++)if(ctx->cs[i].in_use&&ctx->cs[i].id==id)return &ctx->cs[i];
    return 0;
}
uint32_t amni_container_create(amni_container_ctx_t* ctx, const char* name){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_CONTAINER_MAX;i++){
        if(!ctx->cs[i].in_use){
            amni_container_t* c=&ctx->cs[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;
            c->id=ctx->next_id++;
            c->state=AMNI_CONTAINER_STATE_NEW;
            if(name){uint32_t n=0;while(n<AMNI_CONTAINER_NAME_MAX-1u&&name[n]){c->name[n]=name[n];n++;}c->name[n]=0;}
            return c->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_container_set_rootfs(amni_container_ctx_t* ctx, uint32_t id, const char* path){
    amni_container_t* c=amni_container_find(ctx,id);
    if(!c||!path||!path[0])return 0;
    if(c->state!=AMNI_CONTAINER_STATE_NEW){ctx->rejected_bad_state++;return 0;}
    uint32_t n=0;while(n<AMNI_CONTAINER_PATH_MAX-1u&&path[n]){c->rootfs[n]=path[n];n++;}c->rootfs[n]=0;
    return 1;
}
int amni_container_set_namespaces(amni_container_ctx_t* ctx, uint32_t id, uint32_t pid_ns, uint32_t mnt_ns, uint32_t net_ns, uint32_t share_pid_with_init){
    amni_container_t* c=amni_container_find(ctx,id);
    if(!c)return 0;
    if(c->state!=AMNI_CONTAINER_STATE_NEW){ctx->rejected_bad_state++;return 0;}
    c->pid_ns=pid_ns;c->mnt_ns=mnt_ns;c->net_ns=net_ns;c->share_pid_ns_with_init=share_pid_with_init?1u:0u;
    return 1;
}
int amni_container_set_cgroup(amni_container_ctx_t* ctx, uint32_t id, uint32_t cgroup_id){
    amni_container_t* c=amni_container_find(ctx,id);
    if(!c)return 0;
    if(c->state!=AMNI_CONTAINER_STATE_NEW){ctx->rejected_bad_state++;return 0;}
    c->cgroup_id=cgroup_id;
    return 1;
}
int amni_container_set_seccomp(amni_container_ctx_t* ctx, uint32_t id, uint32_t seccomp_id){
    amni_container_t* c=amni_container_find(ctx,id);
    if(!c)return 0;
    if(c->state!=AMNI_CONTAINER_STATE_NEW){ctx->rejected_bad_state++;return 0;}
    c->seccomp_id=seccomp_id;
    return 1;
}
int amni_container_set_caps(amni_container_ctx_t* ctx, uint32_t id, uint64_t bounding){
    amni_container_t* c=amni_container_find(ctx,id);
    if(!c)return 0;
    if(c->state!=AMNI_CONTAINER_STATE_NEW){ctx->rejected_bad_state++;return 0;}
    c->cap_bounding=bounding;
    return 1;
}
int amni_container_start(amni_container_ctx_t* ctx, uint32_t id, uint32_t init_pid){
    amni_container_t* c=amni_container_find(ctx,id);
    if(!c||init_pid==0u)return 0;
    if(c->state!=AMNI_CONTAINER_STATE_NEW){ctx->rejected_bad_state++;return 0;}
    if(!c->rootfs[0]){ctx->rejected_no_rootfs++;return 0;}
    if(c->share_pid_ns_with_init&&(c->cap_bounding&AMNI_CAP_SYS_ADMIN)){ctx->rejected_escape_pattern++;return 0;}
    c->init_pid=init_pid;
    c->state=AMNI_CONTAINER_STATE_RUNNING;
    ctx->starts++;
    return 1;
}
int amni_container_stop(amni_container_ctx_t* ctx, uint32_t id){
    amni_container_t* c=amni_container_find(ctx,id);
    if(!c)return 0;
    if(c->state!=AMNI_CONTAINER_STATE_RUNNING){ctx->rejected_bad_state++;return 0;}
    c->state=AMNI_CONTAINER_STATE_STOPPED;
    return 1;
}
