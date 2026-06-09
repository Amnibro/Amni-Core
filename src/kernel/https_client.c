#include <string.h>
#include "amni_core/https_client.h"
static int streq(const char* a, const char* b){
    if(!a||!b)return 0;
    uint32_t i=0;
    while(a[i]&&b[i]){if(a[i]!=b[i])return 0;i++;}
    return a[i]==b[i];
}
static int cn_matches(const char* cn, const char* host){
    if(!cn||!host)return 0;
    if(cn[0]=='*'&&cn[1]=='.'){
        const char* dot=host;
        while(*dot&&*dot!='.')dot++;
        if(*dot!='.')return 0;
        return streq(cn+2,dot+1);
    }
    return streq(cn,host);
}
static int copy_bounded(char* dst, const char* src, uint32_t cap){
    uint32_t i=0;
    if(!src){dst[0]='\0';return 0;}
    for(;i<cap-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
    return src[i]==0;
}
static const amni_https_pin_t* find_pin(const amni_https_ctx_t* ctx, const char* host){
    for(uint32_t i=0;i<AMNI_HTTPS_PIN_MAX;i++){
        const amni_https_pin_t* p=&ctx->pins[i];
        if(p->in_use&&streq(p->host,host))return p;
    }
    return 0;
}
void amni_https_init(amni_https_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
int amni_https_pin(amni_https_ctx_t* ctx, const char* host, const uint8_t fp[AMNI_HTTPS_FP_BYTES]){
    if(!ctx||!host||!fp)return 0;
    for(uint32_t i=0;i<AMNI_HTTPS_PIN_MAX;i++){
        if(!ctx->pins[i].in_use){
            amni_https_pin_t* p=&ctx->pins[i];
            if(!copy_bounded(p->host,host,AMNI_HTTPS_HOST_MAX))return 0;
            memcpy(p->fp,fp,AMNI_HTTPS_FP_BYTES);
            p->in_use=1u;
            return 1;
        }
    }
    return 0;
}
uint32_t amni_https_request(amni_https_ctx_t* ctx, uint32_t method, const char* host, const char* path, const uint8_t* body, uint32_t body_len, const amni_https_cert_t* cert, uint32_t response_bytes){
    if(!ctx)return 0u;
    if(method!=AMNI_HTTPS_METHOD_GET&&method!=AMNI_HTTPS_METHOD_POST){ctx->requests_fail++;return 0u;}
    if(!host||!path||!cert){ctx->requests_fail++;return 0u;}
    if(body_len>0u&&!body){ctx->requests_fail++;return 0u;}
    if(response_bytes>AMNI_HTTPS_BODY_MAX){ctx->rejected_body++;ctx->requests_fail++;return 0u;}
    if(!cert->chain_verified){ctx->rejected_cert++;ctx->requests_fail++;return 0u;}
    if(ctx->now_ms<cert->not_before_ms||ctx->now_ms>=cert->not_after_ms){ctx->rejected_cert++;ctx->requests_fail++;return 0u;}
    if(!cn_matches(cert->cn,host)){ctx->rejected_cert++;ctx->requests_fail++;return 0u;}
    const amni_https_pin_t* pin=find_pin(ctx,host);
    if(pin&&memcmp(pin->fp,cert->fp,AMNI_HTTPS_FP_BYTES)!=0){ctx->rejected_pin++;ctx->requests_fail++;return 0u;}
    uint32_t slot=AMNI_HTTPS_CONN_MAX;
    for(uint32_t i=0;i<AMNI_HTTPS_CONN_MAX;i++)if(!ctx->conns[i].in_use){slot=i;break;}
    if(slot==AMNI_HTTPS_CONN_MAX){ctx->requests_fail++;return 0u;}
    amni_https_conn_t* c=&ctx->conns[slot];
    memset(c,0,sizeof(*c));
    c->id=ctx->next_id++;
    c->in_use=1u;
    c->method=method;
    if(!copy_bounded(c->host,host,AMNI_HTTPS_HOST_MAX)){c->in_use=0u;ctx->requests_fail++;return 0u;}
    if(!copy_bounded(c->path,path,AMNI_HTTPS_PATH_MAX)){c->in_use=0u;ctx->requests_fail++;return 0u;}
    c->state=AMNI_HTTPS_STATE_DONE;
    c->status=200u;
    c->err=AMNI_HTTPS_ERR_NONE;
    c->response_len=response_bytes;
    c->opened_ms=ctx->now_ms;
    ctx->requests_ok++;
    return c->id;
}
amni_https_conn_t* amni_https_find(amni_https_ctx_t* ctx, uint32_t id){
    if(!ctx||id==0u)return 0;
    for(uint32_t i=0;i<AMNI_HTTPS_CONN_MAX;i++)if(ctx->conns[i].in_use&&ctx->conns[i].id==id)return &ctx->conns[i];
    return 0;
}
int amni_https_close(amni_https_ctx_t* ctx, uint32_t id){
    amni_https_conn_t* c=amni_https_find(ctx,id);
    if(!c)return 0;
    c->in_use=0u;
    return 1;
}
uint32_t amni_https_open_count(const amni_https_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_HTTPS_CONN_MAX;i++)if(ctx->conns[i].in_use)n++;
    return n;
}
void amni_https_advance(amni_https_ctx_t* ctx, uint64_t delta_ms){if(ctx)ctx->now_ms+=delta_ms;}
