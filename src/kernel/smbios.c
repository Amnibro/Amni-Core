#include <string.h>
#include "amni_core/smbios.h"
static int checksum(const uint8_t* b, uint32_t len){
    uint8_t s=0u;
    for(uint32_t i=0;i<len;i++)s=(uint8_t)(s+b[i]);
    return s==0u;
}
int amni_smbios_ep_valid(const amni_smbios_ep_t* ep){
    if(!ep)return 0;
    if(memcmp(ep->anchor,"_SM_",4)!=0)return 0;
    if(ep->length<0x1Fu)return 0;
    if(!checksum((const uint8_t*)ep,ep->length))return 0;
    if(memcmp(ep->dmi_anchor,"_DMI_",5)!=0)return 0;
    if(!checksum((const uint8_t*)ep+0x10,15))return 0;
    return 1;
}
const char* amni_smbios_string(const amni_smbios_hdr_t* h, uint32_t struct_len, uint32_t max_bytes, uint8_t index){
    if(!h||index==0u)return "";
    const char* p=(const char*)h+struct_len;
    const char* end=(const char*)h+max_bytes;
    uint8_t i=1u;
    while(p<end&&*p){
        const char* start=p;
        while(p<end&&*p)p++;
        if(i==index)return start;
        if(p<end)p++;
        i++;
    }
    return "";
}
static uint32_t struct_total_len(const uint8_t* p, uint32_t max){
    const amni_smbios_hdr_t* h=(const amni_smbios_hdr_t*)p;
    if(h->length>max)return 0u;
    uint32_t i=h->length;
    while(i+1u<max&&!(p[i]==0u&&p[i+1]==0u))i++;
    if(i+1u>=max)return 0u;
    return i+2u;
}
static void parse_bios(amni_smbios_ctx_t* ctx, const amni_smbios_hdr_t* h, uint32_t tot){
    ctx->bios.vendor=amni_smbios_string(h,h->length,tot,((const uint8_t*)h)[4]);
    ctx->bios.version=amni_smbios_string(h,h->length,tot,((const uint8_t*)h)[5]);
    ctx->bios.release_date=amni_smbios_string(h,h->length,tot,((const uint8_t*)h)[8]);
    if(h->length>=0x18u){
        ctx->bios.major=((const uint8_t*)h)[0x14];
        ctx->bios.minor=((const uint8_t*)h)[0x15];
    }
}
static void parse_system(amni_smbios_ctx_t* ctx, const amni_smbios_hdr_t* h, uint32_t tot){
    ctx->system.manufacturer=amni_smbios_string(h,h->length,tot,((const uint8_t*)h)[4]);
    ctx->system.product=amni_smbios_string(h,h->length,tot,((const uint8_t*)h)[5]);
    ctx->system.version=amni_smbios_string(h,h->length,tot,((const uint8_t*)h)[6]);
    ctx->system.serial=amni_smbios_string(h,h->length,tot,((const uint8_t*)h)[7]);
    if(h->length>=0x19u){
        const uint8_t* u=(const uint8_t*)h+0x08;
        memcpy(ctx->system.uuid,u,16);
    }
}
static void parse_cpu(amni_smbios_ctx_t* ctx, const amni_smbios_hdr_t* h, uint32_t tot){
    if(ctx->cpu_count>=8u)return;
    amni_smbios_cpu_t* c=&ctx->cpus[ctx->cpu_count++];
    const uint8_t* b=(const uint8_t*)h;
    c->socket=amni_smbios_string(h,h->length,tot,b[4]);
    c->manufacturer=amni_smbios_string(h,h->length,tot,b[7]);
    c->version=amni_smbios_string(h,h->length,tot,b[0x10]);
    if(h->length>=0x16u)c->max_mhz=(uint16_t)b[0x14]|((uint16_t)b[0x15]<<8);
    if(h->length>=0x18u)c->current_mhz=(uint16_t)b[0x16]|((uint16_t)b[0x17]<<8);
    if(h->length>=0x24u){c->core_count=b[0x23];}
    if(h->length>=0x26u){c->thread_count=b[0x25];}
}
static void parse_mem(amni_smbios_ctx_t* ctx, const amni_smbios_hdr_t* h, uint32_t tot){
    if(ctx->mem_count>=16u)return;
    amni_smbios_mem_t* m=&ctx->mems[ctx->mem_count++];
    const uint8_t* b=(const uint8_t*)h;
    if(h->length>=0x0Eu){
        uint16_t sz=(uint16_t)b[0x0C]|((uint16_t)b[0x0D]<<8);
        if(sz==0xFFFFu)m->size_bytes=0ull;
        else if(sz&0x8000u)m->size_bytes=((uint64_t)(sz&0x7FFFu))*1024ull;
        else m->size_bytes=((uint64_t)sz)*1024ull*1024ull;
    }
    if(h->length>=0x11u)m->device_locator=amni_smbios_string(h,h->length,tot,b[0x10]);
    if(h->length>=0x13u)m->manufacturer=amni_smbios_string(h,h->length,tot,b[0x17<(int)h->length?0x17:0]);
    if(h->length>=0x13u)m->type=b[0x12];
    if(h->length>=0x17u)m->speed_mts=(uint16_t)b[0x15]|((uint16_t)b[0x16]<<8);
    if(h->length>=0x1Au)m->part_number=amni_smbios_string(h,h->length,tot,b[0x1A<(int)h->length?0x1A:0]);
}
int amni_smbios_init(amni_smbios_ctx_t* ctx, const amni_smbios_ep_t* ep){
    if(!ctx||!ep)return 0;
    memset(ctx,0,sizeof(*ctx));
    if(!amni_smbios_ep_valid(ep)){ctx->errors++;return 0;}
    ctx->ep=ep;
    ctx->table=(const uint8_t*)(uintptr_t)ep->table_address;
    ctx->table_len=ep->table_length;
    ctx->num_structs=ep->num_structs;
    return 1;
}
int amni_smbios_parse(amni_smbios_ctx_t* ctx){
    if(!ctx||!ctx->table||ctx->table_len==0u)return 0;
    uint32_t off=0u;
    uint32_t count=0u;
    while(off+sizeof(amni_smbios_hdr_t)<=ctx->table_len&&count<ctx->num_structs){
        const amni_smbios_hdr_t* h=(const amni_smbios_hdr_t*)(ctx->table+off);
        if(h->type==AMNI_SMBIOS_T_END)break;
        uint32_t tot=struct_total_len(ctx->table+off,ctx->table_len-off);
        if(tot==0u){ctx->errors++;return 0;}
        switch(h->type){
            case AMNI_SMBIOS_T_BIOS:parse_bios(ctx,h,tot);break;
            case AMNI_SMBIOS_T_SYSTEM:parse_system(ctx,h,tot);break;
            case AMNI_SMBIOS_T_CPU:parse_cpu(ctx,h,tot);break;
            case AMNI_SMBIOS_T_MEM_DEV:parse_mem(ctx,h,tot);break;
            default:break;
        }
        off+=tot;
        count++;
    }
    ctx->parsed=count;
    return 1;
}
