#ifndef AMNI_CORE_UNSTRUCTURED_H
#define AMNI_CORE_UNSTRUCTURED_H
#include <stdint.h>
#define AMNI_UNS_KIND_TITLE     1u
#define AMNI_UNS_KIND_NARRATIVE 2u
#define AMNI_UNS_KIND_LIST      3u
#define AMNI_UNS_KIND_TABLE     4u
#define AMNI_UNS_KIND_IMAGE     5u
typedef struct { uint32_t ingested; uint32_t rejected_element_kind_invalid; } amni_uns_t;
void amni_uns_init(amni_uns_t* u);
uint32_t amni_uns_ingest(amni_uns_t* u, uint32_t kind);
#endif
