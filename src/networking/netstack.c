#include <string.h>
#include "amni_core/netstack.h"
void netstack_init(netstack_t* ns, uint32_t local_ip, const uint8_t mac[6]) {
    memset(ns, 0, sizeof(*ns));
    ns->local_ip = local_ip;
    memcpy(ns->mac, mac, 6);
    ns->next_id = 1u;
}
uint32_t netstack_socket(netstack_t* ns, netstack_proto_t proto) {
    if (ns->count >= NETSTACK_MAX_SOCKETS) return NETSTACK_INVALID_SOCK;
    for (uint32_t i = 0; i < NETSTACK_MAX_SOCKETS; i++) {
        netstack_socket_t* s = &ns->sockets[i];
        if (s->state != NETSTACK_SOCK_CLOSED) continue;
        s->id = ns->next_id++;
        s->proto = proto;
        s->state = NETSTACK_SOCK_OPEN;
        s->bytes_rx = 0;
        s->bytes_tx = 0;
        s->buf.rx_len = 0;
        s->buf.tx_len = 0;
        ns->count++;
        return s->id;
    }
    return NETSTACK_INVALID_SOCK;
}
static netstack_socket_t* sock_by_id(netstack_t* ns, uint32_t sid) {
    for (uint32_t i = 0; i < NETSTACK_MAX_SOCKETS; i++) {
        if (ns->sockets[i].id == sid && ns->sockets[i].state != NETSTACK_SOCK_CLOSED) return &ns->sockets[i];
    }
    return 0;
}
int netstack_bind(netstack_t* ns, uint32_t sid, uint32_t addr, uint16_t port) {
    netstack_socket_t* s = sock_by_id(ns, sid);
    if (!s) return 0;
    s->local.addr = addr ? addr : ns->local_ip;
    s->local.port = port;
    s->state = NETSTACK_SOCK_BOUND;
    return 1;
}
int netstack_connect(netstack_t* ns, uint32_t sid, uint32_t addr, uint16_t port) {
    netstack_socket_t* s = sock_by_id(ns, sid);
    if (!s) return 0;
    s->remote.addr = addr;
    s->remote.port = port;
    s->state = NETSTACK_SOCK_CONNECTED;
    return 1;
}
int netstack_send(netstack_t* ns, uint32_t sid, const uint8_t* data, uint32_t len) {
    netstack_socket_t* s = sock_by_id(ns, sid);
    if (!s || s->state != NETSTACK_SOCK_CONNECTED) return 0;
    uint32_t take = len < NETSTACK_BUF_SIZE ? len : NETSTACK_BUF_SIZE;
    memcpy(s->buf.tx, data, take);
    s->buf.tx_len = take;
    s->bytes_tx += take;
    return (int)take;
}
int netstack_recv(netstack_t* ns, uint32_t sid, uint8_t* buf, uint32_t len) {
    netstack_socket_t* s = sock_by_id(ns, sid);
    if (!s || !s->buf.rx_len) return 0;
    uint32_t take = len < s->buf.rx_len ? len : s->buf.rx_len;
    memcpy(buf, s->buf.rx, take);
    s->buf.rx_len -= take;
    s->bytes_rx += take;
    return (int)take;
}
void netstack_close(netstack_t* ns, uint32_t sid) {
    netstack_socket_t* s = sock_by_id(ns, sid);
    if (!s) return;
    s->state = NETSTACK_SOCK_CLOSED;
    s->id = 0;
    ns->count = ns->count > 0 ? ns->count - 1 : 0;
}
netstack_socket_t* netstack_get_socket(netstack_t* ns, uint32_t sid) { return sock_by_id(ns, sid); }
uint32_t netstack_socket_count(const netstack_t* ns) { return ns->count; }
