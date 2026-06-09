#include "amni_core/zeromq.h"
static amni_zmq_socket_t* amzmq_find(amni_zmq_t* z, uint32_t sid){ for(uint32_t i=0u;i<z->n_sockets;++i) if(z->sockets[i].socket_id==sid) return &z->sockets[i]; return 0; }
static uint32_t amzmq_peer(uint32_t p){ return (p==AMNI_ZMQ_PATTERN_REQ)?AMNI_ZMQ_PATTERN_REP:(p==AMNI_ZMQ_PATTERN_REP)?AMNI_ZMQ_PATTERN_REQ:(p==AMNI_ZMQ_PATTERN_PUB)?AMNI_ZMQ_PATTERN_SUB:(p==AMNI_ZMQ_PATTERN_SUB)?AMNI_ZMQ_PATTERN_PUB:(p==AMNI_ZMQ_PATTERN_PUSH)?AMNI_ZMQ_PATTERN_PULL:(p==AMNI_ZMQ_PATTERN_PULL)?AMNI_ZMQ_PATTERN_PUSH:0u; }
void amni_zmq_init(amni_zmq_t* z){ z->n_sockets=0u; z->sent=0u; z->rejected_pattern_mismatch=0u; }
uint32_t amni_zmq_open(amni_zmq_t* z, uint32_t sid, uint32_t pattern){
  if(z->n_sockets>=AMNI_ZMQ_MAX_SOCKETS) return 0u;
  z->sockets[z->n_sockets].socket_id=sid; z->sockets[z->n_sockets].pattern=pattern; ++z->n_sockets; return 1u;
}
uint32_t amni_zmq_send(amni_zmq_t* z, uint32_t from_sid, uint32_t to_sid){
  amni_zmq_socket_t* a=amzmq_find(z,from_sid); amni_zmq_socket_t* b=amzmq_find(z,to_sid); if(!a||!b) return 0u;
  if(amzmq_peer(a->pattern)!=b->pattern){ ++z->rejected_pattern_mismatch; return 0u; }
  ++z->sent; return 1u;
}
