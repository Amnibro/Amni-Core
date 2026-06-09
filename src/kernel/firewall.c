#include <string.h>
#include "amni_core/firewall.h"
static int field_match_u32(uint32_t rule, uint32_t pkt){return rule==AMNI_FW_ANY||rule==pkt;}
static int field_match_u16(uint16_t rule, uint16_t pkt){return rule==0u||rule==pkt;}
static int field_match_u8(uint8_t rule, uint8_t pkt){return rule==0u||rule==pkt;}
static int rule_matches(const amni_fw_rule_t* r, const amni_fw_pkt_t* p){
    return r->direction==p->direction
        &&field_match_u32(r->src_ip,p->src_ip)
        &&field_match_u32(r->dst_ip,p->dst_ip)
        &&field_match_u16(r->src_port,p->src_port)
        &&field_match_u16(r->dst_port,p->dst_port)
        &&field_match_u8(r->proto,p->proto);
}
void amni_fw_init(amni_fw_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->default_verdict=AMNI_FW_VERDICT_DROP;
}
int amni_fw_add_rule(amni_fw_ctx_t* ctx, uint32_t priority, uint32_t direction, uint32_t src_ip, uint32_t dst_ip, uint16_t src_port, uint16_t dst_port, uint8_t proto, uint32_t verdict){
    if(!ctx)return 0;
    if(direction>AMNI_FW_DIR_OUT)return 0;
    if(verdict>AMNI_FW_VERDICT_REJECT)return 0;
    if(ctx->rule_count>=AMNI_FW_RULES_MAX)return 0;
    uint32_t slot=AMNI_FW_RULES_MAX;
    for(uint32_t i=0;i<AMNI_FW_RULES_MAX;i++)if(!ctx->rules[i].in_use){slot=i;break;}
    if(slot==AMNI_FW_RULES_MAX)return 0;
    amni_fw_rule_t* r=&ctx->rules[slot];
    r->in_use=1u;
    r->priority=priority;
    r->direction=direction;
    r->src_ip=src_ip;
    r->dst_ip=dst_ip;
    r->src_port=src_port;
    r->dst_port=dst_port;
    r->proto=proto;
    r->verdict=verdict;
    r->hits=0u;
    ctx->rule_count++;
    return 1;
}
int amni_fw_flush(amni_fw_ctx_t* ctx){
    if(!ctx)return 0;
    memset(ctx->rules,0,sizeof(ctx->rules));
    ctx->rule_count=0u;
    return 1;
}
uint32_t amni_fw_evaluate(amni_fw_ctx_t* ctx, const amni_fw_pkt_t* pkt){
    if(!ctx||!pkt)return AMNI_FW_VERDICT_DROP;
    ctx->packets_seen++;
    uint32_t best_prio=0u;
    amni_fw_rule_t* winner=0;
    for(uint32_t i=0;i<AMNI_FW_RULES_MAX;i++){
        amni_fw_rule_t* r=&ctx->rules[i];
        if(!r->in_use)continue;
        if(!rule_matches(r,pkt))continue;
        if(!winner||r->priority>best_prio){winner=r;best_prio=r->priority;}
    }
    uint32_t v;
    if(winner){v=winner->verdict;winner->hits++;}
    else{v=ctx->default_verdict;ctx->default_hits++;}
    if(v==AMNI_FW_VERDICT_ACCEPT)ctx->packets_accepted++;
    else if(v==AMNI_FW_VERDICT_DROP)ctx->packets_dropped++;
    else ctx->packets_rejected++;
    return v;
}
uint32_t amni_fw_rule_count(const amni_fw_ctx_t* ctx){return ctx?ctx->rule_count:0u;}
