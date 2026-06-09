#ifndef AMNI_CORE_ELASTICSEARCH_MAPPING_H
#define AMNI_CORE_ELASTICSEARCH_MAPPING_H
#include <stdint.h>
#define AMNI_ESM_MAX_FIELDS 16u
typedef struct { uint32_t field_id; uint32_t type_tag; } amni_esm_field_t;
typedef struct { amni_esm_field_t fields[AMNI_ESM_MAX_FIELDS]; uint32_t n_fields; uint32_t indexed; uint32_t rejected_type_mismatch; } amni_esm_t;
void amni_esm_init(amni_esm_t*);
uint32_t amni_esm_map(amni_esm_t*, uint32_t, uint32_t);
uint32_t amni_esm_index(amni_esm_t*, uint32_t, uint32_t);
#endif
