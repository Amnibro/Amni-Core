#ifndef AMNI_CORE_MARKER_H
#define AMNI_CORE_MARKER_H
#include <stdint.h>
#define AMNI_MRK_MAX 16u
typedef struct { uint32_t doc_id; uint32_t expected_hash; } amni_mrk_doc_t;
typedef struct { amni_mrk_doc_t d[AMNI_MRK_MAX]; uint32_t n; uint32_t converted; uint32_t rejected_doc_hash; } amni_mrk_t;
void amni_mrk_init(amni_mrk_t* m);
uint32_t amni_mrk_register(amni_mrk_t* m, uint32_t doc_id, uint32_t expected_hash);
uint32_t amni_mrk_convert(amni_mrk_t* m, uint32_t doc_id, uint32_t observed_hash);
#endif
