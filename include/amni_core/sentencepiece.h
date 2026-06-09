#ifndef AMNI_CORE_SENTENCEPIECE_H
#define AMNI_CORE_SENTENCEPIECE_H
#include <stdint.h>
#define AMNI_SP_VOCAB 256u
#define AMNI_SP_MAX_PIECES 32u
typedef struct { uint32_t pieces[AMNI_SP_MAX_PIECES]; uint32_t n_pieces; uint32_t encoded; uint32_t rejected_oov; } amni_sp_t;
void amni_sp_init(amni_sp_t*);
uint32_t amni_sp_encode_piece(amni_sp_t*, uint32_t);
uint32_t amni_sp_id_to_piece(amni_sp_t*, uint32_t, uint32_t*);
#endif
