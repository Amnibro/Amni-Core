#include <string.h>
#include "amni_core/nginx.h"
static void amni_nginx_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_nginx_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_nginx_init(amni_nginx_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_nginx_backend(amni_nginx_ctx_t* ctx, const char* host, uint16_t port){
    if(!ctx||!host||!host[0]||port==0u)return 0;
    for(uint32_t i=0;i<AMNI_NGINX_BACKEND_MAX;i++)
        if(ctx->backends[i].in_use&&amni_nginx_eq(ctx->backends[i].host,host)&&ctx->backends[i].port==port){ctx->rejected_dup_backend++;return 0;}
    for(uint32_t i=0;i<AMNI_NGINX_BACKEND_MAX;i++){
        if(!ctx->backends[i].in_use){
            amni_nginx_backend_t* b=&ctx->backends[i];
            memset(b,0,sizeof(*b));
            b->in_use=1u;b->port=port;b->up=1u;
            amni_nginx_cpy(b->host,host,AMNI_NGINX_HOST_MAX);
            ctx->backend_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static int amni_nginx_find_backend(const amni_nginx_ctx_t* ctx, const char* host){
    for(uint32_t i=0;i<AMNI_NGINX_BACKEND_MAX;i++)if(ctx->backends[i].in_use&&amni_nginx_eq(ctx->backends[i].host,host))return (int)i;
    return -1;
}
int amni_nginx_route(amni_nginx_ctx_t* ctx, const char* path, const char* host){
    if(!ctx||!path||!host||!path[0])return 0;
    int bi=amni_nginx_find_backend(ctx,host);
    if(bi<0){ctx->rejected_no_backend++;return 0;}
    for(uint32_t i=0;i<AMNI_NGINX_ROUTE_MAX;i++){
        if(!ctx->routes[i].in_use){
            amni_nginx_route_t* r=&ctx->routes[i];
            memset(r,0,sizeof(*r));
            r->in_use=1u;r->backend_idx=(uint32_t)bi;
            amni_nginx_cpy(r->path,path,AMNI_NGINX_HOST_MAX);
            ctx->route_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_nginx_set_up(amni_nginx_ctx_t* ctx, const char* host, uint32_t up){
    if(!ctx||!host)return 0;
    int bi=amni_nginx_find_backend(ctx,host);
    if(bi<0){ctx->rejected_no_backend++;return 0;}
    ctx->backends[bi].up=up?1u:0u;return 1;
}
int amni_nginx_request(amni_nginx_ctx_t* ctx, const char* path){
    if(!ctx||!path)return 0;
    for(uint32_t i=0;i<AMNI_NGINX_ROUTE_MAX;i++){
        if(ctx->routes[i].in_use&&amni_nginx_eq(ctx->routes[i].path,path)){
            amni_nginx_backend_t* b=&ctx->backends[ctx->routes[i].backend_idx];
            if(!b->up){ctx->rejected_backend_down++;return 0;}
            b->req_count++;ctx->requests++;return 1;
        }
    }
    ctx->rejected_no_route++;
    return 0;
}
