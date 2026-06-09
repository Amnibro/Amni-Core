#include "amni_core/opcua.h"
static void amoa_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_opcua_init(amni_opcua_t* o){ o->n_sessions=0u; o->publishes=0u; o->rejected_no_session=0u; }
uint32_t amni_opcua_open(amni_opcua_t* o, const char* client){
  if(o->n_sessions>=AMNI_OPCUA_MAX_SESSIONS) return 0u;
  amni_opcua_session_t* s=&o->sessions[o->n_sessions++]; amoa_cp(s->client,client,64u); s->active=1u; s->n_subs=0u; return 1u;
}
uint32_t amni_opcua_close(amni_opcua_t* o, uint32_t six){
  if(six>=o->n_sessions) return 0u; o->sessions[six].active=0u; return 1u;
}
uint32_t amni_opcua_create_sub(amni_opcua_t* o, uint32_t six){
  if(six>=o->n_sessions) return 0u; amni_opcua_session_t* s=&o->sessions[six];
  if(!s->active){ ++o->rejected_no_session; return 0u; }
  if(s->n_subs>=AMNI_OPCUA_MAX_SUBS) return 0u;
  amni_opcua_sub_t* sub=&s->subs[s->n_subs++]; sub->n_items=0u; sub->active=1u; return 1u;
}
uint32_t amni_opcua_add_item(amni_opcua_t* o, uint32_t six, uint32_t subix, uint32_t node_id){
  if(six>=o->n_sessions) return 0u; amni_opcua_session_t* s=&o->sessions[six];
  if(!s->active){ ++o->rejected_no_session; return 0u; }
  if(subix>=s->n_subs) return 0u; amni_opcua_sub_t* sub=&s->subs[subix];
  if(sub->n_items>=AMNI_OPCUA_MAX_ITEMS) return 0u;
  sub->items[sub->n_items++]=node_id; return 1u;
}
uint32_t amni_opcua_publish(amni_opcua_t* o, uint32_t six, uint32_t subix){
  if(six>=o->n_sessions) return 0u; amni_opcua_session_t* s=&o->sessions[six];
  if(!s->active){ ++o->rejected_no_session; return 0u; }
  if(subix>=s->n_subs) return 0u;
  ++o->publishes; return 1u;
}
