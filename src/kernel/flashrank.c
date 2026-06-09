#include "amni_core/flashrank.h"
void amni_flr_init(amni_flr_t* f, uint32_t budget_ms){ f->budget_ms=budget_ms; f->served=0u; f->rejected_budget_exceeded=0u; }
uint32_t amni_flr_serve(amni_flr_t* f, uint32_t elapsed_ms){
  return (elapsed_ms<=f->budget_ms) ? (++f->served, 1u) : (++f->rejected_budget_exceeded, 0u);
}
