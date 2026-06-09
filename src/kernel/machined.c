#include <string.h>
#include "amni_core/machined.h"
static int amni_machined_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_machined_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_machined_init(amni_machined_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_machined_entry_t* amni_machined_find(amni_machined_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_MACHINED_MAX;i++)if(ctx->machines[i].in_use&&amni_machined_streq(ctx->machines[i].name,name))return &ctx->machines[i];
    return 0;
}
int amni_machined_register(amni_machined_ctx_t* ctx, const char* name, uint32_t class, uint32_t leader_pid, const char* service){
    if(!ctx||!name||!service||!name[0])return 0;
    if(class>AMNI_MACHINED_CLASS_VM){ctx->rejected_bad_class++;return 0;}
    if(amni_machined_find(ctx,name)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_MACHINED_MAX;i++){
        if(!ctx->machines[i].in_use){
            amni_machined_entry_t* m=&ctx->machines[i];
            memset(m,0,sizeof(*m));
            m->in_use=1u;
            m->class=class;
            m->leader_pid=leader_pid;
            amni_machined_strcpy(m->name,name,AMNI_MACHINED_NAME_MAX);
            amni_machined_strcpy(m->service,service,AMNI_MACHINED_SERVICE_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_machined_terminate(amni_machined_ctx_t* ctx, const char* name){
    amni_machined_entry_t* m=amni_machined_find(ctx,name);
    if(!m){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(m,0,sizeof(*m));
    ctx->terminates++;
    return 1;
}
uint32_t amni_machined_count(const amni_machined_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_MACHINED_MAX;i++)if(ctx->machines[i].in_use)n++;
    return n;
}
uint32_t amni_machined_count_by_class(const amni_machined_ctx_t* ctx, uint32_t class){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_MACHINED_MAX;i++)if(ctx->machines[i].in_use&&ctx->machines[i].class==class)n++;
    return n;
}
