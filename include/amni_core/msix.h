#ifndef AMNI_CORE_MSIX_H
#define AMNI_CORE_MSIX_H
#include <stdint.h>
#define AMNI_MSIX_MAX_DEVS 32u
#define AMNI_MSIX_MAX_VECTORS 2048u
#define AMNI_MSIX_MAX_PER_DEV 128u
typedef struct{
    uint32_t in_use;
    uint32_t masked;
    uint32_t vector;
    uint32_t cpu_affinity;
    uint32_t dev_id;
    uint32_t irq_count;
    uint32_t last_error;
}amni_msix_vec_t;
typedef struct{
    uint32_t dev_id;
    uint32_t in_use;
    uint32_t table_size;
    uint32_t alloc_base;
    uint32_t alloc_count;
}amni_msix_dev_t;
typedef struct{
    amni_msix_vec_t vecs[AMNI_MSIX_MAX_VECTORS];
    amni_msix_dev_t devs[AMNI_MSIX_MAX_DEVS];
    uint32_t next_vector;
    uint32_t next_dev_id;
    uint64_t allocs;
    uint64_t frees;
    uint64_t alloc_fails;
    uint64_t spurious;
}amni_msix_ctx_t;
void amni_msix_init(amni_msix_ctx_t* ctx);
uint32_t amni_msix_dev_register(amni_msix_ctx_t* ctx, uint32_t table_size);
int amni_msix_alloc(amni_msix_ctx_t* ctx, uint32_t dev_id, uint32_t count, uint32_t* out_base);
int amni_msix_free(amni_msix_ctx_t* ctx, uint32_t vector);
int amni_msix_set_affinity(amni_msix_ctx_t* ctx, uint32_t vector, uint32_t cpu_apic_id);
int amni_msix_mask(amni_msix_ctx_t* ctx, uint32_t vector, int on);
int amni_msix_deliver(amni_msix_ctx_t* ctx, uint32_t vector);
uint32_t amni_msix_dev_vector_count(const amni_msix_ctx_t* ctx, uint32_t dev_id);
#endif
