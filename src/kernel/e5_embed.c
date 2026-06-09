#include "amni_core/e5_embed.h"
void amni_e5e_init(amni_e5e_t* e){ e->embedded=0u; e->rejected_role_invalid=0u; }
uint32_t amni_e5e_embed(amni_e5e_t* e, uint32_t role){
  return (role>=AMNI_E5E_ROLE_QUERY && role<=AMNI_E5E_ROLE_INSTRUCTION) ? (++e->embedded, 1u) : (++e->rejected_role_invalid, 0u);
}
