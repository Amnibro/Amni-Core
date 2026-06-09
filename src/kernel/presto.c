#include "amni_core/presto.h"
static void amps_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_presto_init(amni_presto_t* p){ p->n_queries=0u; p->results_read=0u; p->rejected_not_done=0u; }
uint32_t amni_presto_submit(amni_presto_t* p, const char* sql){
  if(p->n_queries>=AMNI_PRESTO_MAX_QUERIES) return 0u;
  amni_presto_query_t* q=&p->queries[p->n_queries++]; amps_cp(q->sql,sql,128u); q->status=AMNI_PRESTO_SUBMITTED; return 1u;
}
uint32_t amni_presto_execute(amni_presto_t* p, uint32_t qix){
  if(qix>=p->n_queries) return 0u; amni_presto_query_t* q=&p->queries[qix];
  if(q->status!=AMNI_PRESTO_SUBMITTED) return 0u; q->status=AMNI_PRESTO_EXECUTING; return 1u;
}
uint32_t amni_presto_finish(amni_presto_t* p, uint32_t qix){
  if(qix>=p->n_queries) return 0u; amni_presto_query_t* q=&p->queries[qix];
  if(q->status!=AMNI_PRESTO_EXECUTING) return 0u; q->status=AMNI_PRESTO_DONE; return 1u;
}
uint32_t amni_presto_fetch(amni_presto_t* p, uint32_t qix){
  if(qix>=p->n_queries) return 0u; amni_presto_query_t* q=&p->queries[qix];
  if(q->status!=AMNI_PRESTO_DONE){ ++p->rejected_not_done; return 0u; }
  ++p->results_read; return 1u;
}
