#ifndef AMNI_CORE_BYTEWAX_H
#define AMNI_CORE_BYTEWAX_H
#include <stdint.h>
#define AMNI_BW_MAX 16u
typedef struct { uint32_t op_id; uint32_t last_ckpt; } amni_bw_op_t;
typedef struct { amni_bw_op_t o[AMNI_BW_MAX]; uint32_t n; uint32_t resumed; uint32_t rejected_checkpoint_regress; } amni_bw_t;
void amni_bw_init(amni_bw_t* b);
uint32_t amni_bw_register(amni_bw_t* b, uint32_t op_id);
uint32_t amni_bw_checkpoint(amni_bw_t* b, uint32_t op_id, uint32_t ckpt);
#endif
