#include "amni_core/nemo_guardrails.h"
void amni_ngd_init(amni_ngd_t* n, uint32_t allowed_rails_bitmap){ n->allowed_rails=allowed_rails_bitmap; n->passed=0u; n->rejected_rail_denied=0u; }
uint32_t amni_ngd_check(amni_ngd_t* n, uint32_t rail_bit){
  return (n->allowed_rails & rail_bit) ? (++n->passed, 1u) : (++n->rejected_rail_denied, 0u);
}
