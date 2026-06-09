#include "amni_core/sealed_secrets.h"
void amni_ssg_init(amni_ssg_t* s, uint32_t ns_cap){ s->ns_cap=ns_cap; s->sealed=0u; s->rejected_ns_cap=0u; }
uint32_t amni_ssg_seal(amni_ssg_t* s, uint32_t ns_count){
  return (ns_count>0u && ns_count<=s->ns_cap) ? (++s->sealed, 1u) : (++s->rejected_ns_cap, 0u);
}
