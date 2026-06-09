#include "amni_core/ray.h"
static void amry_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_ray_init(amni_ray_t* r){ r->n_actors=0u; r->tasks_dispatched=0u; r->rejected_dead_actor=0u; }
uint32_t amni_ray_create(amni_ray_t* r, const char* name){
  if(r->n_actors>=AMNI_RAY_MAX_ACTORS) return 0u;
  amni_ray_actor_t* a=&r->actors[r->n_actors++]; amry_cp(a->name,name,64u); a->state=AMNI_RAY_DEAD; a->n_tasks=0u; return 1u;
}
uint32_t amni_ray_start(amni_ray_t* r, uint32_t aix){
  if(aix>=r->n_actors) return 0u; r->actors[aix].state=AMNI_RAY_ALIVE; return 1u;
}
uint32_t amni_ray_kill(amni_ray_t* r, uint32_t aix){
  if(aix>=r->n_actors) return 0u; r->actors[aix].state=AMNI_RAY_DEAD; return 1u;
}
uint32_t amni_ray_submit_task(amni_ray_t* r, uint32_t aix){
  if(aix>=r->n_actors) return 0u; amni_ray_actor_t* a=&r->actors[aix];
  if(a->state!=AMNI_RAY_ALIVE){ ++r->rejected_dead_actor; return 0u; }
  if(a->n_tasks>=AMNI_RAY_MAX_TASKS) return 0u;
  ++a->n_tasks; ++r->tasks_dispatched; return 1u;
}
