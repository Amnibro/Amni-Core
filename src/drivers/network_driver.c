#include <string.h>
#include "amni_core/network_driver.h"
void amni_netdrv_init(amni_netdrv_ctx_t* ctx) {
    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));
}
int amni_netdrv_register_iface(amni_netdrv_ctx_t* ctx, uint32_t iface_id, amni_net_iface_kind_t kind, uint8_t rdma, uint8_t gpu_direct) {
    amni_net_iface_t* iface;
    if (!ctx || ctx->iface_count >= AMNI_NETDRV_MAX_IFACES || kind == AMNI_NET_IF_UNKNOWN) return 0;
    iface = &ctx->ifaces[ctx->iface_count++];
    iface->iface_id = iface_id;
    iface->kind = kind;
    iface->active = 1u;
    iface->rdma = rdma ? 1u : 0u;
    iface->gpu_direct = gpu_direct ? 1u : 0u;
    return 1;
}
int amni_netdrv_enqueue(amni_netdrv_ctx_t* ctx, const uint8_t* data, uint32_t len) {
    amni_net_packet_t* pkt;
    if (!ctx || !data || len == 0u || len > 1500u || ctx->count >= AMNI_NETDRV_PKT_CAPACITY) return 0;
    pkt = &ctx->ring[ctx->tail];
    pkt->len = len;
    memcpy(pkt->data, data, len);
    ctx->tail = (ctx->tail + 1u) % AMNI_NETDRV_PKT_CAPACITY;
    ctx->count++;
    return 1;
}
int amni_netdrv_dequeue(amni_netdrv_ctx_t* ctx, amni_net_packet_t* out_pkt) {
    if (!ctx || !out_pkt || ctx->count == 0u) return 0;
    *out_pkt = ctx->ring[ctx->head];
    ctx->head = (ctx->head + 1u) % AMNI_NETDRV_PKT_CAPACITY;
    ctx->count--;
    return 1;
}