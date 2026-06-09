#ifndef AMNI_CORE_USBREDIR_H
#define AMNI_CORE_USBREDIR_H
#include <stdint.h>
#define AMNI_UR_MAX 8
#define AMNI_UR_HOST_MAX 32
typedef struct{
    uint32_t in_use;
    char host[AMNI_UR_HOST_MAX];
    uint32_t port;
    uint32_t connected;
    uint16_t vid;
    uint16_t pid;
    uint64_t bytes_tx;
    uint64_t bytes_rx;
}amni_ur_chan_t;
typedef struct{
    amni_ur_chan_t chans[AMNI_UR_MAX];
    uint64_t adds;
    uint64_t connects;
    uint64_t disconnects;
    uint64_t tx_events;
    uint64_t rx_events;
    uint64_t rejected_dup_port;
    uint64_t rejected_not_connected;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_ur_ctx_t;
void amni_ur_init(amni_ur_ctx_t* ctx);
int amni_ur_add(amni_ur_ctx_t* ctx, const char* host, uint32_t port, uint16_t vid, uint16_t pid);
int amni_ur_connect(amni_ur_ctx_t* ctx, uint32_t port);
int amni_ur_disconnect(amni_ur_ctx_t* ctx, uint32_t port);
int amni_ur_tx(amni_ur_ctx_t* ctx, uint32_t port, uint64_t bytes);
int amni_ur_rx(amni_ur_ctx_t* ctx, uint32_t port, uint64_t bytes);
uint32_t amni_ur_count(const amni_ur_ctx_t* ctx);
#endif
