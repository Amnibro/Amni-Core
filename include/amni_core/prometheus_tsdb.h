#ifndef AMNI_CORE_PROMETHEUS_TSDB_H
#define AMNI_CORE_PROMETHEUS_TSDB_H
#include <stdint.h>
#define AMNI_PTSDB_MAX 16u
typedef struct { uint32_t target_id; uint32_t interval; uint32_t last_scrape; } amni_ptsdb_tgt_t;
typedef struct { amni_ptsdb_tgt_t t[AMNI_PTSDB_MAX]; uint32_t n; uint32_t scraped; uint32_t rejected_scrape_early; } amni_ptsdb_t;
void amni_ptsdb_init(amni_ptsdb_t* p);
uint32_t amni_ptsdb_register(amni_ptsdb_t* p, uint32_t target_id, uint32_t interval);
uint32_t amni_ptsdb_scrape(amni_ptsdb_t* p, uint32_t target_id, uint32_t now);
#endif
