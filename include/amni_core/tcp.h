#ifndef AMNI_CORE_TCP_H
#define AMNI_CORE_TCP_H
#include <stdint.h>

#define AMNI_TCP_MAX_CONNECTIONS 64u
#define AMNI_TCP_BUF_SIZE        4096u
#define AMNI_TCP_MAX_RETRANSMIT  5u

/* TCP states (RFC 793) */
typedef enum {
    AMNI_TCP_CLOSED = 0,
    AMNI_TCP_LISTEN,
    AMNI_TCP_SYN_SENT,
    AMNI_TCP_SYN_RECEIVED,
    AMNI_TCP_ESTABLISHED,
    AMNI_TCP_FIN_WAIT_1,
    AMNI_TCP_FIN_WAIT_2,
    AMNI_TCP_CLOSE_WAIT,
    AMNI_TCP_CLOSING,
    AMNI_TCP_LAST_ACK,
    AMNI_TCP_TIME_WAIT
} amni_tcp_state_t;

/* TCP flags */
#define AMNI_TCP_FIN 0x01u
#define AMNI_TCP_SYN 0x02u
#define AMNI_TCP_RST 0x04u
#define AMNI_TCP_PSH 0x08u
#define AMNI_TCP_ACK 0x10u

/* TCP connection */
typedef struct {
    uint32_t id;
    amni_tcp_state_t state;
    uint32_t local_ip;
    uint32_t remote_ip;
    uint16_t local_port;
    uint16_t remote_port;
    uint32_t seq_num;
    uint32_t ack_num;
    uint16_t window;
    uint8_t  send_buf[AMNI_TCP_BUF_SIZE];
    uint32_t send_len;
    uint8_t  recv_buf[AMNI_TCP_BUF_SIZE];
    uint32_t recv_len;
    uint32_t retransmit_count;
    uint64_t last_activity;
    uint8_t  active;
} amni_tcp_conn_t;

/* TCP context */
typedef struct {
    amni_tcp_conn_t conns[AMNI_TCP_MAX_CONNECTIONS];
    uint32_t conn_count;
    uint32_t next_id;
} amni_tcp_ctx_t;

void amni_tcp_init(amni_tcp_ctx_t* ctx);
uint32_t amni_tcp_connect(amni_tcp_ctx_t* ctx, uint32_t local_ip, uint16_t local_port,
                          uint32_t remote_ip, uint16_t remote_port);
uint32_t amni_tcp_listen(amni_tcp_ctx_t* ctx, uint32_t local_ip, uint16_t local_port);
int amni_tcp_accept(amni_tcp_ctx_t* ctx, uint32_t listen_id, uint32_t remote_ip,
                    uint16_t remote_port);
int amni_tcp_send(amni_tcp_ctx_t* ctx, uint32_t conn_id, const uint8_t* data, uint32_t len);
int amni_tcp_recv(amni_tcp_ctx_t* ctx, uint32_t conn_id, uint8_t* buf, uint32_t len);
int amni_tcp_input(amni_tcp_ctx_t* ctx, uint32_t conn_id, uint8_t flags,
                   uint32_t seq, uint32_t ack, const uint8_t* data, uint32_t len);
int amni_tcp_close(amni_tcp_ctx_t* ctx, uint32_t conn_id);
amni_tcp_conn_t* amni_tcp_get(amni_tcp_ctx_t* ctx, uint32_t conn_id);

#endif
