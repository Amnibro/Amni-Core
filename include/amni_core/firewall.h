#ifndef AMNI_CORE_FIREWALL_H
#define AMNI_CORE_FIREWALL_H
#include <stdint.h>
#define AMNI_FW_RULES_MAX 64u
#define AMNI_FW_ANY 0u
#define AMNI_FW_DIR_IN 0u
#define AMNI_FW_DIR_OUT 1u
#define AMNI_FW_VERDICT_ACCEPT 0u
#define AMNI_FW_VERDICT_DROP 1u
#define AMNI_FW_VERDICT_REJECT 2u
#define AMNI_FW_PROTO_TCP 6u
#define AMNI_FW_PROTO_UDP 17u
#define AMNI_FW_PROTO_ICMP 1u
typedef struct{
    uint32_t in_use;
    uint32_t priority;
    uint32_t direction;
    uint32_t src_ip;
    uint32_t dst_ip;
    uint16_t src_port;
    uint16_t dst_port;
    uint8_t proto;
    uint32_t verdict;
    uint64_t hits;
}amni_fw_rule_t;
typedef struct{
    uint32_t direction;
    uint32_t src_ip;
    uint32_t dst_ip;
    uint16_t src_port;
    uint16_t dst_port;
    uint8_t proto;
}amni_fw_pkt_t;
typedef struct{
    amni_fw_rule_t rules[AMNI_FW_RULES_MAX];
    uint32_t default_verdict;
    uint32_t rule_count;
    uint64_t packets_seen;
    uint64_t packets_accepted;
    uint64_t packets_dropped;
    uint64_t packets_rejected;
    uint64_t default_hits;
}amni_fw_ctx_t;
void amni_fw_init(amni_fw_ctx_t* ctx);
int amni_fw_add_rule(amni_fw_ctx_t* ctx, uint32_t priority, uint32_t direction, uint32_t src_ip, uint32_t dst_ip, uint16_t src_port, uint16_t dst_port, uint8_t proto, uint32_t verdict);
int amni_fw_flush(amni_fw_ctx_t* ctx);
uint32_t amni_fw_evaluate(amni_fw_ctx_t* ctx, const amni_fw_pkt_t* pkt);
uint32_t amni_fw_rule_count(const amni_fw_ctx_t* ctx);
#endif
