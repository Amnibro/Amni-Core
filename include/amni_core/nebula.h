#ifndef AMNI_CORE_NEBULA_H
#define AMNI_CORE_NEBULA_H
#include <stdint.h>
#define AMNI_NEB_MAX 16u
typedef struct { uint32_t part_id; uint32_t replicas_total; uint32_t replicas_alive; uint32_t quorum; } amni_neb_part_t;
typedef struct { amni_neb_part_t p[AMNI_NEB_MAX]; uint32_t n; uint32_t committed; uint32_t rejected_quorum_lost; } amni_neb_t;
void amni_neb_init(amni_neb_t* n);
uint32_t amni_neb_add(amni_neb_t* n, uint32_t part_id, uint32_t replicas_total, uint32_t replicas_alive, uint32_t quorum);
uint32_t amni_neb_commit(amni_neb_t* n, uint32_t part_id);
#endif
