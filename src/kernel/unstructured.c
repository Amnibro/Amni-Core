#include "amni_core/unstructured.h"
void amni_uns_init(amni_uns_t* u){ u->ingested=0u; u->rejected_element_kind_invalid=0u; }
uint32_t amni_uns_ingest(amni_uns_t* u, uint32_t kind){
  return (kind>=AMNI_UNS_KIND_TITLE && kind<=AMNI_UNS_KIND_IMAGE) ? (++u->ingested, 1u) : (++u->rejected_element_kind_invalid, 0u);
}
