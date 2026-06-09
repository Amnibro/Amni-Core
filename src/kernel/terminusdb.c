#include "amni_core/terminusdb.h"
void amni_tdb_init(amni_tdb_t* t){ t->last_commit=0u; t->commits=0u; t->rejected_commit_out_of_order=0u; }
uint32_t amni_tdb_commit(amni_tdb_t* t, uint32_t seq){
  return (seq>t->last_commit) ? (t->last_commit=seq, ++t->commits, 1u) : (++t->rejected_commit_out_of_order, 0u);
}
