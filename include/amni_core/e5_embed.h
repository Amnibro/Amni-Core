#ifndef AMNI_CORE_E5_EMBED_H
#define AMNI_CORE_E5_EMBED_H
#include <stdint.h>
#define AMNI_E5E_ROLE_QUERY       1u
#define AMNI_E5E_ROLE_PASSAGE     2u
#define AMNI_E5E_ROLE_INSTRUCTION 3u
typedef struct { uint32_t embedded; uint32_t rejected_role_invalid; } amni_e5e_t;
void amni_e5e_init(amni_e5e_t* e);
uint32_t amni_e5e_embed(amni_e5e_t* e, uint32_t role);
#endif
