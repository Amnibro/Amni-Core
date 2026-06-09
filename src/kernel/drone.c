#include <string.h>
#include "amni_core/drone.h"
static void amni_drone_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_drone_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_drone_init(amni_drone_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_drone_find_pipe_by_id(const amni_drone_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_DRONE_PIPE_MAX;i++)if(ctx->pipes[i].in_use&&ctx->pipes[i].id==id)return (int)i;
    return -1;
}
static int amni_drone_find_pipe_by_name(const amni_drone_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_DRONE_PIPE_MAX;i++)if(ctx->pipes[i].in_use&&amni_drone_eq(ctx->pipes[i].name,name))return (int)i;
    return -1;
}
uint32_t amni_drone_pipeline(amni_drone_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0u;
    if(amni_drone_find_pipe_by_name(ctx,name)>=0){ctx->rejected_dup_pipe++;return 0u;}
    for(uint32_t i=0;i<AMNI_DRONE_PIPE_MAX;i++){
        if(!ctx->pipes[i].in_use){
            amni_drone_pipe_t* p=&ctx->pipes[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->id=ctx->next_id++;p->next_step_seq=1u;
            amni_drone_cpy(p->name,name,AMNI_DRONE_NAME_MAX);
            ctx->pipe_creates++;
            return p->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_drone_add_step(amni_drone_ctx_t* ctx, uint32_t pipe_id, const char* step){
    if(!ctx||!step||!step[0])return 0;
    int pi=amni_drone_find_pipe_by_id(ctx,pipe_id);
    if(pi<0){ctx->rejected_no_pipe++;return 0;}
    for(uint32_t i=0;i<AMNI_DRONE_STEP_MAX;i++){
        if(!ctx->steps[i].in_use){
            amni_drone_step_t* s=&ctx->steps[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->pipe_idx=(uint32_t)pi;s->seq=ctx->pipes[pi].next_step_seq++;
            amni_drone_cpy(s->name,step,AMNI_DRONE_NAME_MAX);
            ctx->pipes[pi].step_count++;
            ctx->step_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_drone_run_step(amni_drone_ctx_t* ctx, uint32_t pipe_id, uint32_t seq){
    if(!ctx||seq==0u)return 0;
    int pi=amni_drone_find_pipe_by_id(ctx,pipe_id);
    if(pi<0){ctx->rejected_no_pipe++;return 0;}
    if(seq>1u){
        uint32_t prev_done=0u;
        for(uint32_t i=0;i<AMNI_DRONE_STEP_MAX;i++)if(ctx->steps[i].in_use&&ctx->steps[i].pipe_idx==(uint32_t)pi&&ctx->steps[i].seq==seq-1u&&ctx->steps[i].done){prev_done=1u;break;}
        if(!prev_done){ctx->rejected_out_of_order++;return 0;}
    }
    for(uint32_t i=0;i<AMNI_DRONE_STEP_MAX;i++){
        if(ctx->steps[i].in_use&&ctx->steps[i].pipe_idx==(uint32_t)pi&&ctx->steps[i].seq==seq){
            ctx->steps[i].done=1u;ctx->step_runs++;return 1;
        }
    }
    ctx->rejected_out_of_order++;
    return 0;
}
