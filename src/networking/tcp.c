#include <string.h>
#include "amni_core/tcp.h"

void amni_tcp_init(amni_tcp_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->next_id = 1;
}

static amni_tcp_conn_t* tcp_alloc(amni_tcp_ctx_t* ctx) {
    if (ctx->conn_count >= AMNI_TCP_MAX_CONNECTIONS) return 0;
    for (uint32_t i = 0; i < AMNI_TCP_MAX_CONNECTIONS; i++) {
        if (!ctx->conns[i].active) {
            amni_tcp_conn_t* c = &ctx->conns[i];
            memset(c, 0, sizeof(*c));
            c->id = ctx->next_id++;
            c->active = 1;
            c->window = 65535;
            c->seq_num = 1000; /* ISN */
            ctx->conn_count++;
            return c;
        }
    }
    return 0;
}

uint32_t amni_tcp_connect(amni_tcp_ctx_t* ctx, uint32_t local_ip, uint16_t local_port,
                          uint32_t remote_ip, uint16_t remote_port) {
    if (!ctx) return 0;
    amni_tcp_conn_t* c = tcp_alloc(ctx);
    if (!c) return 0;
    c->local_ip = local_ip;
    c->local_port = local_port;
    c->remote_ip = remote_ip;
    c->remote_port = remote_port;
    c->state = AMNI_TCP_SYN_SENT;
    return c->id;
}

uint32_t amni_tcp_listen(amni_tcp_ctx_t* ctx, uint32_t local_ip, uint16_t local_port) {
    if (!ctx) return 0;
    amni_tcp_conn_t* c = tcp_alloc(ctx);
    if (!c) return 0;
    c->local_ip = local_ip;
    c->local_port = local_port;
    c->state = AMNI_TCP_LISTEN;
    return c->id;
}

int amni_tcp_accept(amni_tcp_ctx_t* ctx, uint32_t listen_id, uint32_t remote_ip,
                    uint16_t remote_port) {
    if (!ctx) return 0;
    amni_tcp_conn_t* l = amni_tcp_get(ctx, listen_id);
    if (!l || l->state != AMNI_TCP_LISTEN) return 0;

    amni_tcp_conn_t* c = tcp_alloc(ctx);
    if (!c) return 0;
    c->local_ip = l->local_ip;
    c->local_port = l->local_port;
    c->remote_ip = remote_ip;
    c->remote_port = remote_port;
    c->state = AMNI_TCP_SYN_RECEIVED;
    return (int)c->id;
}

int amni_tcp_send(amni_tcp_ctx_t* ctx, uint32_t conn_id, const uint8_t* data, uint32_t len) {
    if (!ctx || !data) return 0;
    amni_tcp_conn_t* c = amni_tcp_get(ctx, conn_id);
    if (!c || c->state != AMNI_TCP_ESTABLISHED) return 0;
    uint32_t space = AMNI_TCP_BUF_SIZE - c->send_len;
    if (len > space) len = space;
    memcpy(c->send_buf + c->send_len, data, len);
    c->send_len += len;
    c->seq_num += len;
    return (int)len;
}

int amni_tcp_recv(amni_tcp_ctx_t* ctx, uint32_t conn_id, uint8_t* buf, uint32_t len) {
    if (!ctx || !buf) return 0;
    amni_tcp_conn_t* c = amni_tcp_get(ctx, conn_id);
    if (!c) return 0;
    if (c->recv_len == 0) return 0;
    if (len > c->recv_len) len = c->recv_len;
    memcpy(buf, c->recv_buf, len);
    /* Shift remaining data */
    c->recv_len -= len;
    if (c->recv_len > 0)
        memmove(c->recv_buf, c->recv_buf + len, c->recv_len);
    return (int)len;
}

int amni_tcp_input(amni_tcp_ctx_t* ctx, uint32_t conn_id, uint8_t flags,
                   uint32_t seq, uint32_t ack, const uint8_t* data, uint32_t len) {
    if (!ctx) return 0;
    amni_tcp_conn_t* c = amni_tcp_get(ctx, conn_id);
    if (!c) return 0;

    switch (c->state) {
        case AMNI_TCP_SYN_SENT:
            if ((flags & (AMNI_TCP_SYN | AMNI_TCP_ACK)) == (AMNI_TCP_SYN | AMNI_TCP_ACK)) {
                c->ack_num = seq + 1;
                c->state = AMNI_TCP_ESTABLISHED;
                return 1;
            }
            break;
        case AMNI_TCP_SYN_RECEIVED:
            if (flags & AMNI_TCP_ACK) {
                c->state = AMNI_TCP_ESTABLISHED;
                return 1;
            }
            break;
        case AMNI_TCP_ESTABLISHED:
            if (flags & AMNI_TCP_FIN) {
                c->ack_num = seq + 1;
                c->state = AMNI_TCP_CLOSE_WAIT;
                return 1;
            }
            if (data && len > 0) {
                uint32_t space = AMNI_TCP_BUF_SIZE - c->recv_len;
                if (len > space) len = space;
                memcpy(c->recv_buf + c->recv_len, data, len);
                c->recv_len += len;
                c->ack_num = seq + len;
                (void)ack;
                return (int)len;
            }
            break;
        case AMNI_TCP_FIN_WAIT_1:
            if ((flags & (AMNI_TCP_FIN | AMNI_TCP_ACK)) == (AMNI_TCP_FIN | AMNI_TCP_ACK)) {
                c->ack_num = seq + 1;
                c->state = AMNI_TCP_TIME_WAIT;
                return 1;
            }
            if (flags & AMNI_TCP_FIN) {
                c->ack_num = seq + 1;
                c->state = AMNI_TCP_CLOSING;
                return 1;
            }
            if (flags & AMNI_TCP_ACK) {
                c->state = AMNI_TCP_FIN_WAIT_2;
                return 1;
            }
            break;
        case AMNI_TCP_FIN_WAIT_2:
            if (flags & AMNI_TCP_FIN) {
                c->ack_num = seq + 1;
                c->state = AMNI_TCP_TIME_WAIT;
                return 1;
            }
            break;
        case AMNI_TCP_CLOSING:
            if (flags & AMNI_TCP_ACK) {
                c->state = AMNI_TCP_TIME_WAIT;
                return 1;
            }
            break;
        case AMNI_TCP_LAST_ACK:
            if (flags & AMNI_TCP_ACK) {
                c->state = AMNI_TCP_CLOSED;
                c->active = 0;
                ctx->conn_count--;
                return 1;
            }
            break;
        default:
            break;
    }
    return 0;
}

int amni_tcp_close(amni_tcp_ctx_t* ctx, uint32_t conn_id) {
    if (!ctx) return 0;
    amni_tcp_conn_t* c = amni_tcp_get(ctx, conn_id);
    if (!c) return 0;
    if (c->state == AMNI_TCP_ESTABLISHED) {
        c->state = AMNI_TCP_FIN_WAIT_1;
    } else if (c->state == AMNI_TCP_CLOSE_WAIT) {
        c->state = AMNI_TCP_LAST_ACK;
    } else {
        c->state = AMNI_TCP_CLOSED;
        c->active = 0;
        ctx->conn_count--;
    }
    return 1;
}

amni_tcp_conn_t* amni_tcp_get(amni_tcp_ctx_t* ctx, uint32_t conn_id) {
    if (!ctx) return 0;
    for (uint32_t i = 0; i < AMNI_TCP_MAX_CONNECTIONS; i++) {
        if (ctx->conns[i].id == conn_id && ctx->conns[i].active)
            return &ctx->conns[i];
    }
    return 0;
}
