#ifndef AMNI_CORE_PHOENIX_H
#define AMNI_CORE_PHOENIX_H
#include <stdint.h>
#define AMNI_PHX_KIND_INTERNAL 1u
#define AMNI_PHX_KIND_SERVER   2u
#define AMNI_PHX_KIND_CLIENT   3u
#define AMNI_PHX_KIND_PRODUCER 4u
#define AMNI_PHX_KIND_CONSUMER 5u
typedef struct { uint32_t recorded; uint32_t rejected_span_kind_invalid; } amni_phx_t;
void amni_phx_init(amni_phx_t* p);
uint32_t amni_phx_record(amni_phx_t* p, uint32_t span_kind);
#endif
