#ifndef AMNI_CORE_NSQ_H
#define AMNI_CORE_NSQ_H
#include <stdint.h>
#define AMNI_NSQ_MAX_CHANNELS 16u
typedef struct { uint32_t channel_id; uint32_t open; } amni_nsq_channel_t;
typedef struct { amni_nsq_channel_t channels[AMNI_NSQ_MAX_CHANNELS]; uint32_t n_channels; uint32_t delivered; uint32_t rejected_channel_closed; } amni_nsq_t;
void amni_nsq_init(amni_nsq_t*);
uint32_t amni_nsq_open(amni_nsq_t*, uint32_t);
uint32_t amni_nsq_close(amni_nsq_t*, uint32_t);
uint32_t amni_nsq_deliver(amni_nsq_t*, uint32_t);
#endif
