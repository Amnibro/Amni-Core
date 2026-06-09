#ifndef AMNI_CORE_PRESTO_H
#define AMNI_CORE_PRESTO_H
#include <stdint.h>
#define AMNI_PRESTO_MAX_QUERIES 16u
#define AMNI_PRESTO_SUBMITTED 0u
#define AMNI_PRESTO_EXECUTING 1u
#define AMNI_PRESTO_DONE 2u
typedef struct { char sql[128]; uint32_t status; } amni_presto_query_t;
typedef struct { amni_presto_query_t queries[AMNI_PRESTO_MAX_QUERIES]; uint32_t n_queries; uint32_t results_read; uint32_t rejected_not_done; } amni_presto_t;
void amni_presto_init(amni_presto_t*);
uint32_t amni_presto_submit(amni_presto_t*, const char*);
uint32_t amni_presto_execute(amni_presto_t*, uint32_t);
uint32_t amni_presto_finish(amni_presto_t*, uint32_t);
uint32_t amni_presto_fetch(amni_presto_t*, uint32_t);
#endif
