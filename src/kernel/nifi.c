#include "amni_core/nifi.h"
static void amnf_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_nifi_init(amni_nifi_t* n){ n->n_procs=0u; n->q_head=0u; n->q_tail=0u; n->enqueued=0u; n->dequeued=0u; n->rejected_processor_stopped=0u; }
uint32_t amni_nifi_add_proc(amni_nifi_t* n, const char* name){
  if(n->n_procs>=AMNI_NIFI_MAX_PROCS) return 0u;
  amni_nifi_proc_t* p=&n->procs[n->n_procs++]; amnf_cp(p->name,name,64u); p->running=0u; return 1u;
}
uint32_t amni_nifi_start(amni_nifi_t* n, uint32_t pix){
  if(pix>=n->n_procs) return 0u; n->procs[pix].running=1u; return 1u;
}
uint32_t amni_nifi_stop(amni_nifi_t* n, uint32_t pix){
  if(pix>=n->n_procs) return 0u; n->procs[pix].running=0u; return 1u;
}
uint32_t amni_nifi_enqueue(amni_nifi_t* n, uint32_t proc, uint32_t size){
  if(proc>=n->n_procs) return 0u;
  if(!n->procs[proc].running){ ++n->rejected_processor_stopped; return 0u; }
  if(n->q_tail>=AMNI_NIFI_MAX_QUEUE) return 0u;
  amni_nifi_flowfile_t* f=&n->queue[n->q_tail++]; f->proc=proc; f->size=size; ++n->enqueued; return 1u;
}
uint32_t amni_nifi_dequeue(amni_nifi_t* n){
  if(n->q_head>=n->q_tail) return 0u; ++n->q_head; ++n->dequeued; return 1u;
}
