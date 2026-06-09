#include "amni_core/jupyter.h"
static void amjp_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_jupyter_init(amni_jupyter_t* j){ j->n_nbs=0u; j->execs_total=0u; j->rejected_kernel_busy=0u; }
uint32_t amni_jupyter_open(amni_jupyter_t* j, const char* name){
  if(j->n_nbs>=AMNI_JUPYTER_MAX_NBS) return 0u;
  amni_jupyter_nb_t* n=&j->nbs[j->n_nbs++]; amjp_cp(n->name,name,64u); n->kernel=AMNI_JUPYTER_IDLE; n->n_cells=0u; return 1u;
}
uint32_t amni_jupyter_add_cell(amni_jupyter_t* j, uint32_t nbi){
  if(nbi>=j->n_nbs) return 0u; amni_jupyter_nb_t* n=&j->nbs[nbi];
  if(n->n_cells>=AMNI_JUPYTER_MAX_CELLS) return 0u;
  n->cells[n->n_cells++].executed=0u; return 1u;
}
uint32_t amni_jupyter_execute(amni_jupyter_t* j, uint32_t nbi, uint32_t cix){
  if(nbi>=j->n_nbs) return 0u; amni_jupyter_nb_t* n=&j->nbs[nbi];
  if(cix>=n->n_cells) return 0u;
  if(n->kernel!=AMNI_JUPYTER_IDLE){ ++j->rejected_kernel_busy; return 0u; }
  n->kernel=AMNI_JUPYTER_BUSY; n->cells[cix].executed=1u; ++j->execs_total; return 1u;
}
uint32_t amni_jupyter_idle(amni_jupyter_t* j, uint32_t nbi){
  if(nbi>=j->n_nbs) return 0u; j->nbs[nbi].kernel=AMNI_JUPYTER_IDLE; return 1u;
}
