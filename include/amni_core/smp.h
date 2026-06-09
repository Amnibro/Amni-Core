#ifndef AMNI_CORE_SMP_H
#define AMNI_CORE_SMP_H
#include <stdint.h>
#define AMNI_SMP_MAX_CPUS 64u
#define AMNI_SMP_IPI_WAKE   0x1u
#define AMNI_SMP_IPI_RESCHED 0x2u
#define AMNI_SMP_IPI_HALT    0x4u
#define AMNI_SMP_IPI_FLUSH   0x8u
typedef struct{
    uint32_t apic_id;
    uint32_t online;
    uint64_t ipi_count;
    uint64_t idle_ticks;
    uint64_t busy_ticks;
    void* per_cpu;
}amni_cpu_t;
typedef struct{
    amni_cpu_t cpus[AMNI_SMP_MAX_CPUS];
    uint32_t cpu_count;
    uint32_t bsp_id;
    uint64_t ipis_sent;
    uint64_t ipis_dropped;
}amni_smp_ctx_t;
void amni_smp_init(amni_smp_ctx_t* ctx);
int amni_smp_register_cpu(amni_smp_ctx_t* ctx, uint32_t apic_id);
uint32_t amni_smp_this_cpu(const amni_smp_ctx_t* ctx);
int amni_smp_set_per_cpu(amni_smp_ctx_t* ctx, uint32_t cpu, void* data);
void* amni_smp_get_per_cpu(const amni_smp_ctx_t* ctx, uint32_t cpu);
int amni_smp_ipi_send(amni_smp_ctx_t* ctx, uint32_t target_cpu, uint32_t ipi_flags);
int amni_smp_ipi_broadcast(amni_smp_ctx_t* ctx, uint32_t ipi_flags);
uint32_t amni_smp_online_count(const amni_smp_ctx_t* ctx);
#endif
