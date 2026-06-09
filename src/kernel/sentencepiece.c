#include "amni_core/sentencepiece.h"
void amni_sp_init(amni_sp_t* s){ s->n_pieces=0u; s->encoded=0u; s->rejected_oov=0u; }
uint32_t amni_sp_encode_piece(amni_sp_t* s, uint32_t piece_id){
  if(piece_id>=AMNI_SP_VOCAB){ ++s->rejected_oov; return 0u; }
  if(s->n_pieces>=AMNI_SP_MAX_PIECES) return 0u;
  s->pieces[s->n_pieces++]=piece_id; ++s->encoded; return 1u;
}
uint32_t amni_sp_id_to_piece(amni_sp_t* s, uint32_t id, uint32_t* out){
  if(id>=AMNI_SP_VOCAB){ ++s->rejected_oov; return 0u; }
  *out=id; return 1u;
}
