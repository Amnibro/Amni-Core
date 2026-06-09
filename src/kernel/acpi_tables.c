#include <string.h>
#include "amni_core/acpi_tables.h"
int amni_acpi_checksum(const void* data, uint32_t len){
    const uint8_t* b=(const uint8_t*)data;
    uint8_t sum=0u;
    for(uint32_t i=0;i<len;i++)sum=(uint8_t)(sum+b[i]);
    return sum==0u;
}
int amni_acpi_rsdp_valid(const amni_acpi_rsdp_t* r){
    if(!r)return 0;
    if(memcmp(r->sig,"RSD PTR ",8)!=0)return 0;
    if(!amni_acpi_checksum(r,20))return 0;
    if(r->revision>=2u){
        if(r->length<sizeof(*r))return 0;
        if(!amni_acpi_checksum(r,r->length))return 0;
    }
    return 1;
}
int amni_acpi_sdt_valid(const amni_acpi_sdt_t* s){
    if(!s)return 0;
    if(s->length<sizeof(*s))return 0;
    return amni_acpi_checksum(s,s->length);
}
int amni_acpi_tables_init(amni_acpi_tables_t* t, const amni_acpi_rsdp_t* rsdp){
    if(!t||!rsdp)return 0;
    memset(t,0,sizeof(*t));
    if(!amni_acpi_rsdp_valid(rsdp))return 0;
    t->rsdp=rsdp;
    if(rsdp->revision>=2u&&rsdp->xsdt_addr){
        const amni_acpi_sdt_t* x=(const amni_acpi_sdt_t*)(uintptr_t)rsdp->xsdt_addr;
        if(memcmp(x->sig,"XSDT",4)==0&&amni_acpi_sdt_valid(x))t->xsdt=x;
    }
    if(!t->xsdt&&rsdp->rsdt_addr){
        const amni_acpi_sdt_t* r=(const amni_acpi_sdt_t*)(uintptr_t)rsdp->rsdt_addr;
        if(memcmp(r->sig,"RSDT",4)==0&&amni_acpi_sdt_valid(r))t->rsdt=r;
    }
    const amni_acpi_sdt_t* root=t->xsdt?t->xsdt:t->rsdt;
    if(!root)return 0;
    uint32_t entry_size=t->xsdt?8u:4u;
    uint32_t n=(root->length-sizeof(*root))/entry_size;
    t->sdt_count=n;
    const uint8_t* arr=(const uint8_t*)root+sizeof(*root);
    for(uint32_t i=0;i<n;i++){
        uint64_t addr=0u;
        if(entry_size==8u){for(int k=0;k<8;k++)addr|=((uint64_t)arr[i*8+k])<<(8*k);}
        else{for(int k=0;k<4;k++)addr|=((uint64_t)arr[i*4+k])<<(8*k);}
        if(!addr)continue;
        const amni_acpi_sdt_t* s=(const amni_acpi_sdt_t*)(uintptr_t)addr;
        if(!amni_acpi_sdt_valid(s))continue;
        if(memcmp(s->sig,"APIC",4)==0)t->madt=s;
        else if(memcmp(s->sig,"FACP",4)==0)t->fadt_table=s;
    }
    return 1;
}
int amni_acpi_tables_find(amni_acpi_tables_t* t, const char sig[4], const amni_acpi_sdt_t** out){
    if(!t||!sig||!out)return 0;
    *out=0;
    const amni_acpi_sdt_t* root=t->xsdt?t->xsdt:t->rsdt;
    if(!root)return 0;
    uint32_t entry_size=t->xsdt?8u:4u;
    uint32_t n=(root->length-sizeof(*root))/entry_size;
    const uint8_t* arr=(const uint8_t*)root+sizeof(*root);
    for(uint32_t i=0;i<n;i++){
        uint64_t addr=0u;
        if(entry_size==8u){for(int k=0;k<8;k++)addr|=((uint64_t)arr[i*8+k])<<(8*k);}
        else{for(int k=0;k<4;k++)addr|=((uint64_t)arr[i*4+k])<<(8*k);}
        if(!addr)continue;
        const amni_acpi_sdt_t* s=(const amni_acpi_sdt_t*)(uintptr_t)addr;
        if(memcmp(s->sig,sig,4)==0&&amni_acpi_sdt_valid(s)){*out=s;return 1;}
    }
    return 0;
}
int amni_acpi_tables_parse_madt(amni_acpi_tables_t* t){
    if(!t||!t->madt)return 0;
    const uint8_t* p=(const uint8_t*)t->madt+sizeof(amni_acpi_sdt_t);
    uint32_t remaining=t->madt->length-sizeof(amni_acpi_sdt_t);
    if(remaining<8u)return 0;
    t->lapic_base=(uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
    p+=8;
    remaining-=8u;
    while(remaining>=2u){
        uint8_t type=p[0];
        uint8_t len=p[1];
        if(len<2u||len>remaining)break;
        if(type==AMNI_ACPI_MADT_LAPIC&&len>=8u&&t->cpu_count<AMNI_ACPI_MAX_CPUS){
            amni_acpi_cpu_t* c=&t->cpus[t->cpu_count++];
            c->processor_id=p[2];
            c->apic_id=p[3];
            c->flags=(uint32_t)p[4]|((uint32_t)p[5]<<8)|((uint32_t)p[6]<<16)|((uint32_t)p[7]<<24);
        }else if(type==AMNI_ACPI_MADT_IOAPIC&&len>=12u&&t->ioapic_count<AMNI_ACPI_MAX_IOAPICS){
            amni_acpi_ioapic_t* io=&t->ioapics[t->ioapic_count++];
            io->ioapic_id=p[2];
            io->address=(uint32_t)p[4]|((uint32_t)p[5]<<8)|((uint32_t)p[6]<<16)|((uint32_t)p[7]<<24);
            io->gsi_base=(uint32_t)p[8]|((uint32_t)p[9]<<8)|((uint32_t)p[10]<<16)|((uint32_t)p[11]<<24);
        }
        p+=len;
        remaining-=len;
    }
    return 1;
}
