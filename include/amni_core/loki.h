#ifndef AMNI_CORE_LOKI_H
#define AMNI_CORE_LOKI_H
#include <stdint.h>
#define AMNI_LOKI_MAX_LABELS 16u
#define AMNI_LOKI_MAX_ENTRIES 32u
typedef struct { uint32_t label; uint32_t n_entries; } amni_loki_stream_t;
typedef struct { amni_loki_stream_t streams[AMNI_LOKI_MAX_LABELS]; uint32_t n_streams; uint32_t pushed; uint32_t rejected_label_unknown; } amni_loki_t;
void amni_loki_init(amni_loki_t*);
uint32_t amni_loki_register_label(amni_loki_t*, uint32_t);
uint32_t amni_loki_push(amni_loki_t*, uint32_t);
#endif
