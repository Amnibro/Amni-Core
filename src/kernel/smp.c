#include <string.h>
#include "amni_core/smp.h"
void amni_smp_init(amni_smp_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
int amni_smp_register_cpu(amni_smp_ctx_t* ctx, uint32_t apic_id){
    if(!ctx||ctx->cpu_count>=AMNI_SMP_MAX_CPUS)return 0;
    for(uint32_t i=0;i<ctx->cpu_count;i++)if(ctx->cpus[i].apic_id==apic_id)return 0;
    amni_cpu_t* c=&ctx->cpus[ctx->cpu_count];
    c->apic_id=apic_id;
    c->online=1u;
    c->ipi_count=0u;
    c->per_cpu=0;
    if(ctx->cpu_count==0u)ctx->bsp_id=apic_id;
    ctx->cpu_count++;
    return 1;
}
uint32_t amni_smp_this_cpu(const amni_smp_ctx_t* ctx){
    return ctx?ctx->bsp_id:0u;
}
static amni_cpu_t* find_cpu(amni_smp_ctx_t* ctx, uint32_t cpu){
    for(uint32_t i=0;i<ctx->cpu_count;i++)if(ctx->cpus[i].apic_id==cpu)return &ctx->cpus[i];
    return 0;
}
int amni_smp_set_per_cpu(amni_smp_ctx_t* ctx, uint32_t cpu, void* data){
    if(!ctx)return 0;
    amni_cpu_t* c=find_cpu(ctx,cpu);
    if(!c)return 0;
    c->per_cpu=data;
    return 1;
}
void* amni_smp_get_per_cpu(const amni_smp_ctx_t* ctx, uint32_t cpu){
    if(!ctx)return 0;
    for(uint32_t i=0;i<ctx->cpu_count;i++)if(ctx->cpus[i].apic_id==cpu&&ctx->cpus[i].online)return ctx->cpus[i].per_cpu;
    return 0;
}
int amni_smp_ipi_send(amni_smp_ctx_t* ctx, uint32_t target_cpu, uint32_t ipi_flags){
    if(!ctx||ipi_flags==0u)return 0;
    if(ctx->cpu_count<=1u){ctx->ipis_dropped++;return 0;}
    amni_cpu_t* c=find_cpu(ctx,target_cpu);
    if(!c||!c->online){ctx->ipis_dropped++;return 0;}
    c->ipi_count++;
    ctx->ipis_sent++;
    return 1;
}
int amni_smp_ipi_broadcast(amni_smp_ctx_t* ctx, uint32_t ipi_flags){
    if(!ctx||ipi_flags==0u)return 0;
    int sent=0;
    for(uint32_t i=0;i<ctx->cpu_count;i++){
        amni_cpu_t* c=&ctx->cpus[i];
        if(c->online&&c->apic_id!=ctx->bsp_id){c->ipi_count++;ctx->ipis_sent++;sent++;}
    }
    return sent;
}
uint32_t amni_smp_online_count(const amni_smp_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<ctx->cpu_count;i++)if(ctx->cpus[i].online)n++;
    return n;
}
