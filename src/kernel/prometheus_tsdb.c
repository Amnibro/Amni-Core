#include "amni_core/prometheus_tsdb.h"
void amni_ptsdb_init(amni_ptsdb_t* p){ p->n=0u; p->scraped=0u; p->rejected_scrape_early=0u; }
uint32_t amni_ptsdb_register(amni_ptsdb_t* p, uint32_t target_id, uint32_t interval){
  if(p->n>=AMNI_PTSDB_MAX) return 0u;
  p->t[p->n].target_id=target_id; p->t[p->n].interval=interval; p->t[p->n].last_scrape=0u; ++p->n; return 1u;
}
uint32_t amni_ptsdb_scrape(amni_ptsdb_t* p, uint32_t target_id, uint32_t now){
  for(uint32_t k=0u;k<p->n;++k){
    if(p->t[k].target_id==target_id){
      if(p->t[k].last_scrape!=0u && (now - p->t[k].last_scrape) < p->t[k].interval){ ++p->rejected_scrape_early; return 0u; }
      p->t[k].last_scrape=now; ++p->scraped; return 1u;
    }
  }
  ++p->rejected_scrape_early; return 0u;
}
