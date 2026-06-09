#ifndef AMNI_CORE_SOLR_H
#define AMNI_CORE_SOLR_H
#include <stdint.h>
#define AMNI_SR_MAX_FIELDS 16u
#define AMNI_SR_TYPE_STRING 1u
#define AMNI_SR_TYPE_INT 2u
#define AMNI_SR_TYPE_FLOAT 3u
typedef struct { uint32_t field_id; uint32_t type; } amni_sr_field_t;
typedef struct { amni_sr_field_t fields[AMNI_SR_MAX_FIELDS]; uint32_t n_fields; uint32_t indexed; uint32_t rejected_field_type; } amni_sr_t;
void amni_sr_init(amni_sr_t*);
uint32_t amni_sr_declare(amni_sr_t*, uint32_t, uint32_t);
uint32_t amni_sr_index(amni_sr_t*, uint32_t, uint32_t);
#endif
