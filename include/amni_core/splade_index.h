#ifndef AMNI_CORE_SPLADE_INDEX_H
#define AMNI_CORE_SPLADE_INDEX_H
#include <stdint.h>
typedef struct { uint32_t nnz_cap; uint32_t indexed; uint32_t rejected_nnz_exceeded; } amni_spl_t;
void amni_spl_init(amni_spl_t* s, uint32_t nnz_cap);
uint32_t amni_spl_index(amni_spl_t* s, uint32_t observed_nnz);
#endif
