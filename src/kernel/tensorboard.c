#include "amni_core/tensorboard.h"
static void amtb_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_tb_init(amni_tb_t* t){ t->n_dirs=0u; t->events_written=0u; t->rejected_no_logdir=0u; }
uint32_t amni_tb_create_logdir(amni_tb_t* t, const char* path){
  if(t->n_dirs>=AMNI_TB_MAX_LOGDIRS) return 0u;
  amni_tb_logdir_t* d=&t->dirs[t->n_dirs++]; amtb_cp(d->path,path,128u); d->n_events=0u; return 1u;
}
uint32_t amni_tb_write_event(amni_tb_t* t, uint32_t dir, const char* tag, uint32_t step, uint32_t value){
  if(dir>=t->n_dirs){ ++t->rejected_no_logdir; return 0u; }
  amni_tb_logdir_t* d=&t->dirs[dir];
  if(d->n_events>=AMNI_TB_MAX_EVENTS) return 0u;
  amni_tb_event_t* e=&d->events[d->n_events++]; amtb_cp(e->tag,tag,64u); e->step=step; e->value=value; ++t->events_written; return 1u;
}
