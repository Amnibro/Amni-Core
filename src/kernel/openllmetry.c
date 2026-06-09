#include "amni_core/openllmetry.h"
uint32_t amni_oll_export(amni_oll_t* o, uint32_t status){
  return (status==AMNI_OLL_STATUS_OK) ? (++o->exported, 1u) : (++o->rejected_status_invalid, 0u);
}
void amni_oll_init(amni_oll_t* o){ o->exported=0u; o->rejected_status_invalid=0u; }
