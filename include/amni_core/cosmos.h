#ifndef AMNI_CORE_COSMOS_H
#define AMNI_CORE_COSMOS_H
#include <stdint.h>
#define AMNI_COSMOS_MAX_CHANNELS 16u
#define AMNI_COSMOS_MAX_PACKETS 32u
typedef struct { uint32_t src_chain; uint32_t dst_chain; uint32_t open; uint32_t n_packets; } amni_cosmos_chan_t;
typedef struct { amni_cosmos_chan_t channels[AMNI_COSMOS_MAX_CHANNELS]; uint32_t n_channels; uint32_t packets_total; uint32_t rejected_no_channel; } amni_cosmos_t;
void amni_cosmos_init(amni_cosmos_t*);
uint32_t amni_cosmos_open_channel(amni_cosmos_t*, uint32_t, uint32_t);
uint32_t amni_cosmos_close_channel(amni_cosmos_t*, uint32_t);
uint32_t amni_cosmos_send_packet(amni_cosmos_t*, uint32_t);
#endif
