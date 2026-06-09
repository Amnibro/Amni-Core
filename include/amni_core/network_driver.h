#ifndef AMNI_CORE_NETWORK_DRIVER_H
#define AMNI_CORE_NETWORK_DRIVER_H
#include <stdint.h>
#define AMNI_NETDRV_MAX_IFACES 8u
#define AMNI_NETDRV_PKT_CAPACITY 256u
typedef enum {
    AMNI_NET_IF_UNKNOWN = 0,
    AMNI_NET_IF_ETHERNET,
    AMNI_NET_IF_WIFI,
    AMNI_NET_IF_CELLULAR
} amni_net_iface_kind_t;
typedef struct {
    uint32_t iface_id;
    amni_net_iface_kind_t kind;
    uint8_t active;
    uint8_t rdma;
    uint8_t gpu_direct;
} amni_net_iface_t;
typedef struct {
    uint32_t len;
    uint8_t data[1500];
} amni_net_packet_t;
typedef struct {
    amni_net_iface_t ifaces[AMNI_NETDRV_MAX_IFACES];
    amni_net_packet_t ring[AMNI_NETDRV_PKT_CAPACITY];
    uint32_t iface_count;
    uint32_t head;
    uint32_t tail;
    uint32_t count;
} amni_netdrv_ctx_t;
void amni_netdrv_init(amni_netdrv_ctx_t* ctx);
int amni_netdrv_register_iface(amni_netdrv_ctx_t* ctx, uint32_t iface_id, amni_net_iface_kind_t kind, uint8_t rdma, uint8_t gpu_direct);
int amni_netdrv_enqueue(amni_netdrv_ctx_t* ctx, const uint8_t* data, uint32_t len);
int amni_netdrv_dequeue(amni_netdrv_ctx_t* ctx, amni_net_packet_t* out_pkt);
#endif