#ifndef AMNI_CORE_JENKINS_X_H
#define AMNI_CORE_JENKINS_X_H
#include <stdint.h>
typedef struct { uint32_t env_cap; uint32_t promoted; uint32_t rejected_promo_env_cap; } amni_jxg_t;
void amni_jxg_init(amni_jxg_t* j, uint32_t env_cap);
uint32_t amni_jxg_promote(amni_jxg_t* j, uint32_t env_count);
#endif
