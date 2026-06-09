#include "amni_core/postgres_xid.h"
void amni_pgx_init(amni_pgx_t* p, uint32_t start){ p->next_xid=start; p->issued=0u; p->rejected_xid_wraparound=0u; }
uint32_t amni_pgx_issue(amni_pgx_t* p){
  if(p->next_xid==AMNI_PGX_WRAP_LIMIT){ ++p->rejected_xid_wraparound; return 0u; }
  uint32_t xid=p->next_xid++; ++p->issued; return xid;
}
