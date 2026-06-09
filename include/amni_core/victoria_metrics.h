#ifndef AMNI_CORE_VICTORIA_METRICS_H
#define AMNI_CORE_VICTORIA_METRICS_H
#include <stdint.h>
#define AMNI_VM_MAX 16u
typedef struct { uint32_t series_id; uint32_t raw_bytes; uint32_t compressed_bytes; } amni_vm_series_t;
typedef struct { amni_vm_series_t s[AMNI_VM_MAX]; uint32_t n; uint32_t stored; uint32_t rejected_poor_compression; } amni_vm_t;
void amni_vm_init(amni_vm_t* v);
uint32_t amni_vm_commit(amni_vm_t* v, uint32_t series_id, uint32_t raw, uint32_t compressed, uint32_t min_ratio_x10);
#endif
