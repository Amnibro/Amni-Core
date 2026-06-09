#include "amni_core/opensearch.h"
void amni_os_init(amni_os_t* o, uint32_t min_v, uint32_t max_v){ o->min_version=min_v; o->max_version=max_v; o->accepted=0u; o->rejected_version_incompat=0u; }
uint32_t amni_os_query(amni_os_t* o, uint32_t client_version){
  if(client_version<o->min_version || client_version>o->max_version){ ++o->rejected_version_incompat; return 0u; }
  ++o->accepted; return 1u;
}
