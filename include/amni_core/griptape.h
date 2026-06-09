#ifndef AMNI_CORE_GRIPTAPE_H
#define AMNI_CORE_GRIPTAPE_H
#include <stdint.h>
#define AMNI_GRT_MAX 16u
typedef struct { uint32_t tool_id; uint32_t signature_hash; } amni_grt_tool_t;
typedef struct { amni_grt_tool_t t[AMNI_GRT_MAX]; uint32_t n; uint32_t invoked; uint32_t rejected_signature_mismatch; } amni_grt_t;
void amni_grt_init(amni_grt_t* g);
uint32_t amni_grt_register(amni_grt_t* g, uint32_t tool_id, uint32_t signature_hash);
uint32_t amni_grt_invoke(amni_grt_t* g, uint32_t tool_id, uint32_t observed_sig);
#endif
