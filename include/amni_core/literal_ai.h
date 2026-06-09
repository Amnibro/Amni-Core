#ifndef AMNI_CORE_LITERAL_AI_H
#define AMNI_CORE_LITERAL_AI_H
#include <stdint.h>
typedef struct { uint32_t attached; uint32_t rejected_thread_ts_future; } amni_lit_t;
void amni_lit_init(amni_lit_t* l);
uint32_t amni_lit_attach(amni_lit_t* l, uint32_t thread_ts, uint32_t now_ts);
#endif
