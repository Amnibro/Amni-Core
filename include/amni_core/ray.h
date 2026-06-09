#ifndef AMNI_CORE_RAY_H
#define AMNI_CORE_RAY_H
#include <stdint.h>
#define AMNI_RAY_MAX_ACTORS 16u
#define AMNI_RAY_MAX_TASKS 32u
#define AMNI_RAY_DEAD 0u
#define AMNI_RAY_ALIVE 1u
typedef struct { char name[64]; uint32_t state; uint32_t n_tasks; } amni_ray_actor_t;
typedef struct { amni_ray_actor_t actors[AMNI_RAY_MAX_ACTORS]; uint32_t n_actors; uint32_t tasks_dispatched; uint32_t rejected_dead_actor; } amni_ray_t;
void amni_ray_init(amni_ray_t*);
uint32_t amni_ray_create(amni_ray_t*, const char*);
uint32_t amni_ray_start(amni_ray_t*, uint32_t);
uint32_t amni_ray_kill(amni_ray_t*, uint32_t);
uint32_t amni_ray_submit_task(amni_ray_t*, uint32_t);
#endif
