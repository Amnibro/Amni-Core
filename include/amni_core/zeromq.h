#ifndef AMNI_CORE_ZEROMQ_H
#define AMNI_CORE_ZEROMQ_H
#include <stdint.h>
#define AMNI_ZMQ_PATTERN_REQ 1u
#define AMNI_ZMQ_PATTERN_REP 2u
#define AMNI_ZMQ_PATTERN_PUB 3u
#define AMNI_ZMQ_PATTERN_SUB 4u
#define AMNI_ZMQ_PATTERN_PUSH 5u
#define AMNI_ZMQ_PATTERN_PULL 6u
#define AMNI_ZMQ_MAX_SOCKETS 16u
typedef struct { uint32_t socket_id; uint32_t pattern; } amni_zmq_socket_t;
typedef struct { amni_zmq_socket_t sockets[AMNI_ZMQ_MAX_SOCKETS]; uint32_t n_sockets; uint32_t sent; uint32_t rejected_pattern_mismatch; } amni_zmq_t;
void amni_zmq_init(amni_zmq_t*);
uint32_t amni_zmq_open(amni_zmq_t*, uint32_t, uint32_t);
uint32_t amni_zmq_send(amni_zmq_t*, uint32_t, uint32_t);
#endif
