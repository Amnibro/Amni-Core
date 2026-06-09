#ifndef AMNI_CORE_LUNARY_H
#define AMNI_CORE_LUNARY_H
#include <stdint.h>
#define AMNI_LNR_MAX 16u
typedef struct { uint32_t session_id; uint32_t last_seq; } amni_lnr_sess_t;
typedef struct { amni_lnr_sess_t s[AMNI_LNR_MAX]; uint32_t n; uint32_t logged; uint32_t rejected_event_seq_regress; } amni_lnr_t;
void amni_lnr_init(amni_lnr_t* l);
uint32_t amni_lnr_open(amni_lnr_t* l, uint32_t session_id);
uint32_t amni_lnr_log(amni_lnr_t* l, uint32_t session_id, uint32_t seq);
#endif
