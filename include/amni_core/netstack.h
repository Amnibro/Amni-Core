#ifndef AMNI_CORE_NETSTACK_H
#define AMNI_CORE_NETSTACK_H
#include <stdint.h>
#define NETSTACK_MAX_SOCKETS 16u
#define NETSTACK_BUF_SIZE 1500u
#define NETSTACK_INVALID_SOCK ((uint32_t)0xFFFFFFFFu)
typedef enum {
    NETSTACK_PROTO_NONE = 0,
    NETSTACK_PROTO_UDP,
    NETSTACK_PROTO_TCP,
    NETSTACK_PROTO_RAW
} netstack_proto_t;
typedef enum {
    NETSTACK_SOCK_CLOSED = 0,
    NETSTACK_SOCK_OPEN,
    NETSTACK_SOCK_BOUND,
    NETSTACK_SOCK_LISTEN,
    NETSTACK_SOCK_CONNECTED,
    NETSTACK_SOCK_ERROR
} netstack_sock_state_t;
typedef struct {
    uint32_t addr;
    uint16_t port;
} netstack_endpoint_t;
typedef struct {
    uint8_t rx[NETSTACK_BUF_SIZE];
    uint8_t tx[NETSTACK_BUF_SIZE];
    uint32_t rx_len;
    uint32_t tx_len;
} netstack_ringbuf_t;
typedef struct {
    uint32_t id;
    netstack_proto_t proto;
    netstack_sock_state_t state;
    netstack_endpoint_t local;
    netstack_endpoint_t remote;
    netstack_ringbuf_t buf;
    uint64_t bytes_rx;
    uint64_t bytes_tx;
} netstack_socket_t;
typedef struct {
    netstack_socket_t sockets[NETSTACK_MAX_SOCKETS];
    uint32_t count;
    uint32_t next_id;
    uint32_t local_ip;
    uint8_t mac[6];
    uint8_t _pad[2];
} netstack_t;
void netstack_init(netstack_t* ns, uint32_t local_ip, const uint8_t mac[6]);
uint32_t netstack_socket(netstack_t* ns, netstack_proto_t proto);
int netstack_bind(netstack_t* ns, uint32_t sid, uint32_t addr, uint16_t port);
int netstack_connect(netstack_t* ns, uint32_t sid, uint32_t addr, uint16_t port);
int netstack_send(netstack_t* ns, uint32_t sid, const uint8_t* data, uint32_t len);
int netstack_recv(netstack_t* ns, uint32_t sid, uint8_t* buf, uint32_t len);
void netstack_close(netstack_t* ns, uint32_t sid);
netstack_socket_t* netstack_get_socket(netstack_t* ns, uint32_t sid);
uint32_t netstack_socket_count(const netstack_t* ns);
#endif
