#ifndef AMNI_CORE_NGINX_H
#define AMNI_CORE_NGINX_H
#include <stdint.h>
#define AMNI_NGINX_BACKEND_MAX 8
#define AMNI_NGINX_ROUTE_MAX 16
#define AMNI_NGINX_HOST_MAX 48
typedef struct{
    uint32_t in_use;
    char host[AMNI_NGINX_HOST_MAX];
    uint16_t port;
    uint32_t up;
    uint64_t req_count;
}amni_nginx_backend_t;
typedef struct{
    uint32_t in_use;
    char path[AMNI_NGINX_HOST_MAX];
    uint32_t backend_idx;
}amni_nginx_route_t;
typedef struct{
    amni_nginx_backend_t backends[AMNI_NGINX_BACKEND_MAX];
    amni_nginx_route_t routes[AMNI_NGINX_ROUTE_MAX];
    uint64_t backend_adds;
    uint64_t route_adds;
    uint64_t requests;
    uint64_t rejected_dup_backend;
    uint64_t rejected_no_backend;
    uint64_t rejected_no_route;
    uint64_t rejected_backend_down;
    uint64_t rejected_full;
}amni_nginx_ctx_t;
void amni_nginx_init(amni_nginx_ctx_t* ctx);
int amni_nginx_backend(amni_nginx_ctx_t* ctx, const char* host, uint16_t port);
int amni_nginx_route(amni_nginx_ctx_t* ctx, const char* path, const char* host);
int amni_nginx_set_up(amni_nginx_ctx_t* ctx, const char* host, uint32_t up);
int amni_nginx_request(amni_nginx_ctx_t* ctx, const char* path);
#endif
