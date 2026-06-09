#include <string.h>
#include "amni_core/php_fpm.h"
static void amni_php_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_php_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_php_init(amni_php_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
static int amni_php_find_pool(const amni_php_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_PHP_POOL_MAX;i++)if(ctx->pools[i].in_use&&amni_php_eq(ctx->pools[i].name,name))return (int)i;
    return -1;
}
int amni_php_pool_open(amni_php_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_php_find_pool(ctx,name)>=0){ctx->rejected_dup_pool++;return 0;}
    for(uint32_t i=0;i<AMNI_PHP_POOL_MAX;i++){
        if(!ctx->pools[i].in_use){
            amni_php_pool_t* p=&ctx->pools[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->open=1u;
            amni_php_cpy(p->name,name,AMNI_PHP_NAME_MAX);
            ctx->pool_opens++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_php_spawn(amni_php_ctx_t* ctx, const char* pool){
    if(!ctx||!pool)return 0u;
    int pi=amni_php_find_pool(ctx,pool);
    if(pi<0){ctx->rejected_no_pool++;return 0u;}
    if(!ctx->pools[pi].open){ctx->rejected_pool_closed++;return 0u;}
    for(uint32_t i=0;i<AMNI_PHP_WORKER_MAX;i++){
        if(!ctx->workers[i].in_use){
            amni_php_worker_t* w=&ctx->workers[i];
            memset(w,0,sizeof(*w));
            w->in_use=1u;w->id=ctx->next_id++;w->pool_idx=(uint32_t)pi;
            ctx->pools[pi].worker_count++;
            ctx->spawns++;
            return w->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_php_request(amni_php_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_PHP_WORKER_MAX;i++){
        if(ctx->workers[i].in_use&&ctx->workers[i].id==id){
            ctx->workers[i].requests++;ctx->requests++;return 1;
        }
    }
    ctx->rejected_unknown++;
    return 0;
}
int amni_php_pool_close(amni_php_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    int pi=amni_php_find_pool(ctx,name);
    if(pi<0){ctx->rejected_no_pool++;return 0;}
    ctx->pools[pi].open=0u;ctx->pool_closes++;return 1;
}
