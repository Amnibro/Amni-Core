#ifndef AMNI_CORE_YB_H
#define AMNI_CORE_YB_H
#include <stdint.h>
#define AMNI_YB_MAX_TABLETS 16u
typedef struct { uint32_t tablet_id; uint32_t shard_key; } amni_yb_tablet_t;
typedef struct { amni_yb_tablet_t tablets[AMNI_YB_MAX_TABLETS]; uint32_t n_tablets; uint32_t served; uint32_t rejected_shard_mismatch; } amni_yb_t;
void amni_yb_init(amni_yb_t*);
uint32_t amni_yb_create_tablet(amni_yb_t*, uint32_t, uint32_t);
uint32_t amni_yb_route(amni_yb_t*, uint32_t, uint32_t);
#endif
