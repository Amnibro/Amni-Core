#ifndef AMNI_CORE_NIFI_H
#define AMNI_CORE_NIFI_H
#include <stdint.h>
#define AMNI_NIFI_MAX_PROCS 16u
#define AMNI_NIFI_MAX_QUEUE 32u
typedef struct { char name[64]; uint32_t running; } amni_nifi_proc_t;
typedef struct { uint32_t proc; uint32_t size; } amni_nifi_flowfile_t;
typedef struct { amni_nifi_proc_t procs[AMNI_NIFI_MAX_PROCS]; uint32_t n_procs; amni_nifi_flowfile_t queue[AMNI_NIFI_MAX_QUEUE]; uint32_t q_head; uint32_t q_tail; uint32_t enqueued; uint32_t dequeued; uint32_t rejected_processor_stopped; } amni_nifi_t;
void amni_nifi_init(amni_nifi_t*);
uint32_t amni_nifi_add_proc(amni_nifi_t*, const char*);
uint32_t amni_nifi_start(amni_nifi_t*, uint32_t);
uint32_t amni_nifi_stop(amni_nifi_t*, uint32_t);
uint32_t amni_nifi_enqueue(amni_nifi_t*, uint32_t, uint32_t);
uint32_t amni_nifi_dequeue(amni_nifi_t*);
#endif
