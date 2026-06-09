#ifndef AMNI_CORE_TGI_H
#define AMNI_CORE_TGI_H
#include <stdint.h>
#define AMNI_TGI_MAX_QUEUE 32u
typedef struct { uint32_t req_id; uint32_t status; } amni_tgi_req_t;
typedef struct { amni_tgi_req_t queue[AMNI_TGI_MAX_QUEUE]; uint32_t head; uint32_t tail; uint32_t depth; uint32_t served; uint32_t rejected_queue_full; } amni_tgi_t;
void amni_tgi_init(amni_tgi_t*);
uint32_t amni_tgi_enqueue(amni_tgi_t*, uint32_t);
uint32_t amni_tgi_serve(amni_tgi_t*);
#endif
