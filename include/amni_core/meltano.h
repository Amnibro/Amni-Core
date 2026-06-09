#ifndef AMNI_CORE_MELTANO_H
#define AMNI_CORE_MELTANO_H
#include <stdint.h>
#define AMNI_MLT_MAX 16u
typedef struct { uint32_t tap_id; uint32_t target_id; uint32_t manifest_hash; } amni_mlt_pipe_t;
typedef struct { amni_mlt_pipe_t p[AMNI_MLT_MAX]; uint32_t n; uint32_t extracted; uint32_t rejected_manifest_drift; } amni_mlt_t;
void amni_mlt_init(amni_mlt_t* m);
uint32_t amni_mlt_link(amni_mlt_t* m, uint32_t tap_id, uint32_t target_id, uint32_t manifest_hash);
uint32_t amni_mlt_extract(amni_mlt_t* m, uint32_t tap_id, uint32_t target_id, uint32_t observed_hash);
#endif
