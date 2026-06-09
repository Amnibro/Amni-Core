#include <string.h>
#include "amni_core/go_rt.h"
static void amni_gort_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_gort_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_gort_init(amni_gort_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_gort_find_pkg(const amni_gort_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_GORT_PKG_MAX;i++)if(ctx->pkgs[i].in_use&&amni_gort_eq(ctx->pkgs[i].name,name))return (int)i;
    return -1;
}
int amni_gort_register_pkg(amni_gort_ctx_t* ctx, const char* pkg){
    if(!ctx||!pkg||!pkg[0])return 0;
    if(amni_gort_find_pkg(ctx,pkg)>=0){ctx->rejected_dup_pkg++;return 0;}
    for(uint32_t i=0;i<AMNI_GORT_PKG_MAX;i++){
        if(!ctx->pkgs[i].in_use){
            ctx->pkgs[i].in_use=1u;
            amni_gort_cpy(ctx->pkgs[i].name,pkg,AMNI_GORT_NAME_MAX);
            ctx->pkg_registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_gort_spawn(amni_gort_ctx_t* ctx, const char* pkg){
    if(!ctx||!pkg)return 0u;
    int pi=amni_gort_find_pkg(ctx,pkg);
    if(pi<0){ctx->rejected_no_pkg++;return 0u;}
    for(uint32_t i=0;i<AMNI_GORT_GR_MAX;i++){
        if(!ctx->goroutines[i].in_use){
            amni_gort_gr_t* g=&ctx->goroutines[i];
            memset(g,0,sizeof(*g));
            g->in_use=1u;g->running=1u;g->id=ctx->next_id++;g->pkg_idx=(uint32_t)pi;
            ctx->spawns++;
            return g->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_gort_done(amni_gort_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_GORT_GR_MAX;i++){
        if(ctx->goroutines[i].in_use&&ctx->goroutines[i].id==id){
            if(!ctx->goroutines[i].running){ctx->rejected_done++;return 0;}
            ctx->goroutines[i].running=0u;ctx->dones++;return 1;
        }
    }
    ctx->rejected_unknown++;
    return 0;
}
int amni_gort_gc(amni_gort_ctx_t* ctx){
    if(!ctx)return 0;
    uint32_t freed=0u;
    for(uint32_t i=0;i<AMNI_GORT_GR_MAX;i++){
        if(ctx->goroutines[i].in_use&&!ctx->goroutines[i].running){
            ctx->goroutines[i].in_use=0u;freed++;
        }
    }
    ctx->gc_cycles++;return (int)freed;
}
