#ifndef AMNI_CORE_TENSORBOARD_H
#define AMNI_CORE_TENSORBOARD_H
#include <stdint.h>
#define AMNI_TB_MAX_LOGDIRS 16u
#define AMNI_TB_MAX_EVENTS 32u
typedef struct { char tag[64]; uint32_t step; uint32_t value; } amni_tb_event_t;
typedef struct { char path[128]; amni_tb_event_t events[AMNI_TB_MAX_EVENTS]; uint32_t n_events; } amni_tb_logdir_t;
typedef struct { amni_tb_logdir_t dirs[AMNI_TB_MAX_LOGDIRS]; uint32_t n_dirs; uint32_t events_written; uint32_t rejected_no_logdir; } amni_tb_t;
void amni_tb_init(amni_tb_t*);
uint32_t amni_tb_create_logdir(amni_tb_t*, const char*);
uint32_t amni_tb_write_event(amni_tb_t*, uint32_t, const char*, uint32_t, uint32_t);
#endif
