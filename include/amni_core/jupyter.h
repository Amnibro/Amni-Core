#ifndef AMNI_CORE_JUPYTER_H
#define AMNI_CORE_JUPYTER_H
#include <stdint.h>
#define AMNI_JUPYTER_MAX_NBS 16u
#define AMNI_JUPYTER_MAX_CELLS 32u
#define AMNI_JUPYTER_IDLE 0u
#define AMNI_JUPYTER_BUSY 1u
typedef struct { uint32_t executed; } amni_jupyter_cell_t;
typedef struct { char name[64]; uint32_t kernel; amni_jupyter_cell_t cells[AMNI_JUPYTER_MAX_CELLS]; uint32_t n_cells; } amni_jupyter_nb_t;
typedef struct { amni_jupyter_nb_t nbs[AMNI_JUPYTER_MAX_NBS]; uint32_t n_nbs; uint32_t execs_total; uint32_t rejected_kernel_busy; } amni_jupyter_t;
void amni_jupyter_init(amni_jupyter_t*);
uint32_t amni_jupyter_open(amni_jupyter_t*, const char*);
uint32_t amni_jupyter_add_cell(amni_jupyter_t*, uint32_t);
uint32_t amni_jupyter_execute(amni_jupyter_t*, uint32_t, uint32_t);
uint32_t amni_jupyter_idle(amni_jupyter_t*, uint32_t);
#endif
