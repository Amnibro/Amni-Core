#ifndef AMNI_CORE_CREWAI_H
#define AMNI_CORE_CREWAI_H
#include <stdint.h>
#define AMNI_CR_MAX_CREWS 8u
#define AMNI_CR_MAX_ROLES 16u
#define AMNI_CR_MAX_TASKS 16u
typedef struct { uint32_t role_id; uint32_t assigned_task; } amni_cr_role_t;
typedef struct { amni_cr_role_t roles[AMNI_CR_MAX_ROLES]; uint32_t n_roles; uint32_t n_tasks; } amni_cr_crew_t;
typedef struct { amni_cr_crew_t crews[AMNI_CR_MAX_CREWS]; uint32_t n_crews; uint32_t executed; uint32_t rejected_role_unassigned; } amni_cr_t;
void amni_cr_init(amni_cr_t*);
uint32_t amni_cr_create_crew(amni_cr_t*);
uint32_t amni_cr_add_role(amni_cr_t*, uint32_t, uint32_t);
uint32_t amni_cr_assign(amni_cr_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_cr_execute(amni_cr_t*, uint32_t, uint32_t);
#endif
