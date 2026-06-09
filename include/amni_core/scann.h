#ifndef AMNI_CORE_SCANN_H
#define AMNI_CORE_SCANN_H
#include <stdint.h>
#define AMNI_SCN_MAX 16u
typedef struct { uint32_t index_id; uint32_t codebook_size; } amni_scn_idx_t;
typedef struct { amni_scn_idx_t x[AMNI_SCN_MAX]; uint32_t n; uint32_t quantized; uint32_t rejected_codebook_size; } amni_scn_t;
void amni_scn_init(amni_scn_t* s);
uint32_t amni_scn_build(amni_scn_t* s, uint32_t index_id, uint32_t codebook_size);
uint32_t amni_scn_quantize(amni_scn_t* s, uint32_t index_id, uint32_t requested_size);
#endif
