#include "amni_core/matrix.h"
static void ammx_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_matrix_init(amni_matrix_t* m){ m->n_rooms=0u; m->events_total=0u; m->rejected_not_member=0u; }
uint32_t amni_matrix_create_room(amni_matrix_t* m, const char* name){
  if(m->n_rooms>=AMNI_MATRIX_MAX_ROOMS) return 0u;
  amni_matrix_room_t* r=&m->rooms[m->n_rooms++]; ammx_cp(r->name,name,64u); r->n_members=0u; r->n_events=0u; return 1u;
}
uint32_t amni_matrix_join(amni_matrix_t* m, uint32_t room, uint32_t user){
  if(room>=m->n_rooms) return 0u; amni_matrix_room_t* r=&m->rooms[room];
  if(r->n_members>=AMNI_MATRIX_MAX_MEMBERS) return 0u;
  r->members[r->n_members++].user_id=user; return 1u;
}
uint32_t amni_matrix_send_event(amni_matrix_t* m, uint32_t room, uint32_t user, uint32_t type){
  if(room>=m->n_rooms) return 0u; amni_matrix_room_t* r=&m->rooms[room];
  uint32_t is_member=0u;
  for(uint32_t i=0u;i<r->n_members;++i) if(r->members[i].user_id==user){ is_member=1u; break; }
  if(!is_member){ ++m->rejected_not_member; return 0u; }
  if(r->n_events>=AMNI_MATRIX_MAX_EVENTS) return 0u;
  amni_matrix_event_t* e=&r->events[r->n_events++]; e->sender=user; e->type=type; ++m->events_total; return 1u;
}
