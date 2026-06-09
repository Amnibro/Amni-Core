#ifndef AMNI_CORE_BEANSTALKD_H
#define AMNI_CORE_BEANSTALKD_H
#include <stdint.h>
#define AMNI_BNS_MAX_JOBS 32u
#define AMNI_BNS_STATE_READY 0u
#define AMNI_BNS_STATE_RESERVED 1u
#define AMNI_BNS_STATE_BURIED 2u
typedef struct { uint32_t job_id; uint32_t state; } amni_bns_job_t;
typedef struct { amni_bns_job_t jobs[AMNI_BNS_MAX_JOBS]; uint32_t n_jobs; uint32_t reserved_count; uint32_t rejected_job_reserved; } amni_bns_t;
void amni_bns_init(amni_bns_t*);
uint32_t amni_bns_put(amni_bns_t*, uint32_t);
uint32_t amni_bns_reserve(amni_bns_t*, uint32_t);
uint32_t amni_bns_release(amni_bns_t*, uint32_t);
#endif
