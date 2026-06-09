#ifndef AMNI_CORE_NEO4J_H
#define AMNI_CORE_NEO4J_H
#include <stdint.h>
#define AMNI_N4J_MAX 16u
typedef struct { uint32_t labels[AMNI_N4J_MAX]; uint32_t n; uint32_t matched; uint32_t rejected_label_unknown; } amni_n4j_t;
void amni_n4j_init(amni_n4j_t* n);
uint32_t amni_n4j_register(amni_n4j_t* n, uint32_t label);
uint32_t amni_n4j_match(amni_n4j_t* n, uint32_t label);
#endif
