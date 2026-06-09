#include "amni_core/dspy.h"
void amni_dspy_init(amni_dspy_t* d){ d->n_programs=0u; d->calls=0u; d->rejected_signature_mismatch=0u; }
uint32_t amni_dspy_define(amni_dspy_t* d, uint32_t n_inputs){
  if(d->n_programs>=AMNI_DSPY_MAX_PROGRAMS) return 0u;
  if(n_inputs>AMNI_DSPY_MAX_INPUTS) return 0u;
  amni_dspy_program_t* p=&d->programs[d->n_programs++]; p->n_inputs=n_inputs; return 1u;
}
uint32_t amni_dspy_call(amni_dspy_t* d, uint32_t pix, uint32_t n_inputs){
  if(pix>=d->n_programs) return 0u;
  if(n_inputs!=d->programs[pix].n_inputs){ ++d->rejected_signature_mismatch; return 0u; }
  ++d->calls; return 1u;
}
