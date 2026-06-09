#include "amni_core/mosquitto.h"
static void ammq_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_mosq_init(amni_mosq_t* m){ m->n_topics=0u; m->pubs_total=0u; m->fanouts_total=0u; m->rejected_topic_full=0u; }
uint32_t amni_mosq_topic(amni_mosq_t* m, const char* name){
  if(m->n_topics>=AMNI_MOSQ_MAX_TOPICS) return 0u;
  amni_mosq_topic_t* t=&m->topics[m->n_topics++]; ammq_cp(t->name,name,64u); t->n_subs=0u; t->msgs=0u; return 1u;
}
uint32_t amni_mosq_subscribe(amni_mosq_t* m, uint32_t tix, uint32_t client_id){
  if(tix>=m->n_topics) return 0u; amni_mosq_topic_t* t=&m->topics[tix];
  if(t->n_subs>=AMNI_MOSQ_MAX_SUBS){ ++m->rejected_topic_full; return 0u; }
  t->subs[t->n_subs++]=client_id; return 1u;
}
uint32_t amni_mosq_publish(amni_mosq_t* m, uint32_t tix){
  if(tix>=m->n_topics) return 0u; amni_mosq_topic_t* t=&m->topics[tix];
  ++t->msgs; ++m->pubs_total; m->fanouts_total+=t->n_subs; return 1u;
}
