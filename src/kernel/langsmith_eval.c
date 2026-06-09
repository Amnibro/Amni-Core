#include "amni_core/langsmith_eval.h"
void amni_lse_init(amni_lse_t* e){ e->last_run_id=0u; e->recorded=0u; e->rejected_run_id_regress=0u; }
uint32_t amni_lse_record(amni_lse_t* e, uint32_t run_id){
  return (run_id>e->last_run_id) ? (e->last_run_id=run_id, ++e->recorded, 1u) : (++e->rejected_run_id_regress, 0u);
}
