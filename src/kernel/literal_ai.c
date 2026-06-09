#include "amni_core/literal_ai.h"
void amni_lit_init(amni_lit_t* l){ l->attached=0u; l->rejected_thread_ts_future=0u; }
uint32_t amni_lit_attach(amni_lit_t* l, uint32_t thread_ts, uint32_t now_ts){
  return (thread_ts<=now_ts) ? (++l->attached, 1u) : (++l->rejected_thread_ts_future, 0u);
}
