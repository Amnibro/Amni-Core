#ifndef AMNI_CORE_MINIO_H
#define AMNI_CORE_MINIO_H
#include <stdint.h>
#define AMNI_MIO_MAX 16u
typedef struct { uint32_t bucket_id; uint32_t policy_mask; } amni_mio_bucket_t;
typedef struct { amni_mio_bucket_t b[AMNI_MIO_MAX]; uint32_t n; uint32_t checked; uint32_t rejected_policy_deny; } amni_mio_t;
void amni_mio_init(amni_mio_t* m);
uint32_t amni_mio_bind(amni_mio_t* m, uint32_t bucket_id, uint32_t policy_mask);
uint32_t amni_mio_check(amni_mio_t* m, uint32_t bucket_id, uint32_t required);
#endif
