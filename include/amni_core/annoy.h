#ifndef AMNI_CORE_ANNOY_H
#define AMNI_CORE_ANNOY_H
#include <stdint.h>
#define AMNI_AN_MAX 16u
typedef struct { uint32_t forest_id; uint32_t tree_cap; uint32_t trees; } amni_an_forest_t;
typedef struct { amni_an_forest_t f[AMNI_AN_MAX]; uint32_t n; uint32_t added; uint32_t rejected_tree_cap; } amni_an_t;
void amni_an_init(amni_an_t* a);
uint32_t amni_an_create(amni_an_t* a, uint32_t forest_id, uint32_t tree_cap);
uint32_t amni_an_add_tree(amni_an_t* a, uint32_t forest_id);
#endif
