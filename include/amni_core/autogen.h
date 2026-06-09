#ifndef AMNI_CORE_AUTOGEN_H
#define AMNI_CORE_AUTOGEN_H
#include <stdint.h>
#define AMNI_AG_MAX_AGENTS 8u
#define AMNI_AG_MAX_MSGS 32u
typedef struct { uint32_t id; uint32_t inbox; } amni_ag_agent_t;
typedef struct { amni_ag_agent_t agents[AMNI_AG_MAX_AGENTS]; uint32_t n_agents; uint32_t routed; uint32_t rejected_unknown_recipient; } amni_ag_t;
void amni_ag_init(amni_ag_t*);
uint32_t amni_ag_register(amni_ag_t*, uint32_t);
uint32_t amni_ag_send(amni_ag_t*, uint32_t, uint32_t);
#endif
