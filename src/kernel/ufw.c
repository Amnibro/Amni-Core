#include <string.h>
#include "amni_core/ufw.h"
void amni_ufw_init(amni_ufw_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
void amni_ufw_enable(amni_ufw_ctx_t* ctx){if(ctx)ctx->enabled=1u;}
void amni_ufw_disable(amni_ufw_ctx_t* ctx){if(ctx)ctx->enabled=0u;}
int amni_ufw_add(amni_ufw_ctx_t* ctx, uint32_t direction, uint32_t action, uint32_t port, uint32_t proto){
    if(!ctx)return 0;
    if(direction>AMNI_UFW_DIR_OUT){ctx->rejected_bad_direction++;return 0;}
    if(action>AMNI_UFW_ACT_DENY){ctx->rejected_bad_action++;return 0;}
    if(proto>AMNI_UFW_PROTO_UDP){ctx->rejected_bad_proto++;return 0;}
    if(port==0u||port>65535u){ctx->rejected_bad_port++;return 0;}
    for(uint32_t i=0;i<AMNI_UFW_MAX;i++){
        if(!ctx->rules[i].in_use){
            amni_ufw_rule_t* r=&ctx->rules[i];
            r->in_use=1u;r->direction=direction;r->action=action;r->port=port;r->proto=proto;
            ctx->adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_ufw_check(amni_ufw_ctx_t* ctx, uint32_t direction, uint32_t port, uint32_t proto){
    if(!ctx)return 0;
    if(!ctx->enabled){ctx->default_allows++;return 1;}
    for(uint32_t i=0;i<AMNI_UFW_MAX;i++){
        amni_ufw_rule_t* r=&ctx->rules[i];
        if(!r->in_use)continue;
        if(r->direction!=direction||r->port!=port||r->proto!=proto)continue;
        if(r->action==AMNI_UFW_ACT_ALLOW){ctx->allows++;return 1;}
        ctx->denies++;return 0;
    }
    ctx->default_allows++;return 1;
}
uint32_t amni_ufw_count(const amni_ufw_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_UFW_MAX;i++)if(ctx->rules[i].in_use)n++;
    return n;
}
