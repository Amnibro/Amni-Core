#include "amni_core/mls.h"
static void ammls_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_mls_init(amni_mls_t* m){ m->n_groups=0u; m->commits=0u; m->rejected_stale_epoch=0u; }
uint32_t amni_mls_create_group(amni_mls_t* m, const char* id){
  if(m->n_groups>=AMNI_MLS_MAX_GROUPS) return 0u;
  amni_mls_group_t* g=&m->groups[m->n_groups++]; ammls_cp(g->id,id,32u); g->epoch=0u; g->n_msgs=0u; return 1u;
}
uint32_t amni_mls_commit(amni_mls_t* m, uint32_t gix){
  if(gix>=m->n_groups) return 0u; ++m->groups[gix].epoch; ++m->commits; return 1u;
}
uint32_t amni_mls_send(amni_mls_t* m, uint32_t gix, uint32_t sender, uint32_t msg_epoch){
  if(gix>=m->n_groups) return 0u; amni_mls_group_t* g=&m->groups[gix];
  if(msg_epoch!=g->epoch){ ++m->rejected_stale_epoch; return 0u; }
  if(g->n_msgs>=AMNI_MLS_MAX_MSGS) return 0u;
  amni_mls_msg_t* msg=&g->msgs[g->n_msgs++]; msg->sender=sender; msg->epoch=msg_epoch; return 1u;
}
