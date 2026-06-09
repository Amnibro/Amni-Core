#ifndef AMNI_CORE_SEMANTIC_KERNEL_H
#define AMNI_CORE_SEMANTIC_KERNEL_H
#include <stdint.h>
typedef struct { uint32_t allowlist; uint32_t invoked; uint32_t rejected_not_allowlisted; } amni_sk_t;
void amni_sk_init(amni_sk_t* s, uint32_t allowlist_bitmap);
uint32_t amni_sk_invoke(amni_sk_t* s, uint32_t plugin_bit);
#endif
