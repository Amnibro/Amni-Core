#include "amni_core/driver_vendor.h"
typedef struct{uint16_t vid;uint16_t did_lo;uint16_t did_hi;amni_gpu_generation_t gen;const char*name;}gen_row_t;
static const gen_row_t GEN_TABLE[]={
{0x1002,0x7500,0x75FF,AMNI_GEN_AMD_RDNA4,"AMD RDNA4"},
{0x1002,0x7440,0x747F,AMNI_GEN_AMD_RDNA3,"AMD RDNA3"},
{0x1002,0x73A0,0x73FF,AMNI_GEN_AMD_RDNA2,"AMD RDNA2"},
{0x1002,0x7480,0x74BF,AMNI_GEN_AMD_RDNA2,"AMD RDNA2"},
{0x1002,0x7310,0x735F,AMNI_GEN_AMD_RDNA1,"AMD RDNA1"},
{0x1002,0x7300,0x731F,AMNI_GEN_AMD_GCN3,"AMD GCN3 Fiji"},
{0x1002,0x6860,0x687F,AMNI_GEN_AMD_GCN5,"AMD GCN5 Vega"},
{0x1002,0x66A0,0x66AF,AMNI_GEN_AMD_GCN5,"AMD GCN5 Vega20"},
{0x1002,0x15D8,0x15DD,AMNI_GEN_AMD_GCN5,"AMD GCN5 Raven"},
{0x1002,0x67C0,0x67FF,AMNI_GEN_AMD_GCN4,"AMD GCN4 Polaris"},
{0x1002,0x6980,0x699F,AMNI_GEN_AMD_GCN4,"AMD GCN4 Polaris12"},
{0x1002,0x6920,0x692F,AMNI_GEN_AMD_GCN3,"AMD GCN3 Tonga"},
{0x1002,0x6640,0x666F,AMNI_GEN_AMD_GCN2,"AMD GCN2 Bonaire"},
{0x1002,0x67A0,0x67BF,AMNI_GEN_AMD_GCN2,"AMD GCN2 Hawaii"},
{0x1002,0x6900,0x693F,AMNI_GEN_AMD_GCN2,"AMD GCN2 Kabini"},
{0x1002,0x6780,0x679F,AMNI_GEN_AMD_GCN1,"AMD GCN1 Tahiti"},
{0x1002,0x6820,0x683F,AMNI_GEN_AMD_GCN1,"AMD GCN1 Pitcairn"},
{0x1002,0x6600,0x661F,AMNI_GEN_AMD_GCN1,"AMD GCN1 Oland"},
{0x10DE,0x2B00,0x2FFF,AMNI_GEN_NV_BLACKWELL,"NVIDIA Blackwell"},
{0x10DE,0x2600,0x27FF,AMNI_GEN_NV_ADA,"NVIDIA Ada"},
{0x10DE,0x2200,0x25FF,AMNI_GEN_NV_AMPERE,"NVIDIA Ampere"},
{0x10DE,0x2080,0x20FF,AMNI_GEN_NV_AMPERE,"NVIDIA Ampere GA100"},
{0x10DE,0x1E00,0x21FF,AMNI_GEN_NV_TURING,"NVIDIA Turing"},
{0x10DE,0x1B00,0x1DFF,AMNI_GEN_NV_PASCAL,"NVIDIA Pascal"},
{0x10DE,0x15F0,0x15FF,AMNI_GEN_NV_PASCAL,"NVIDIA Pascal GP100"},
{0x10DE,0x1340,0x17FF,AMNI_GEN_NV_MAXWELL,"NVIDIA Maxwell"},
{0x8086,0x7D40,0x7D5F,AMNI_GEN_INTEL_XE_LPG,"Intel Xe-LPG"},
{0x8086,0x5690,0x56BF,AMNI_GEN_INTEL_ARC,"Intel Arc Alchemist"},
{0x8086,0x4905,0x4909,AMNI_GEN_INTEL_GEN12,"Intel DG1"},
{0x8086,0x4626,0x4693,AMNI_GEN_INTEL_GEN12,"Intel Gen12 Alder Lake"},
{0x8086,0x9A40,0x9AFF,AMNI_GEN_INTEL_GEN12,"Intel Gen12 Tiger Lake"},
{0x8086,0x8A50,0x8A79,AMNI_GEN_INTEL_GEN11,"Intel Gen11 Ice Lake"},
{0x8086,0x3E00,0x3EFF,AMNI_GEN_INTEL_GEN9,"Intel Gen9.5 Coffee Lake"},
{0x8086,0x5900,0x5A9F,AMNI_GEN_INTEL_GEN9,"Intel Gen9.5 Kaby Lake-R"},
{0x8086,0x1900,0x197F,AMNI_GEN_INTEL_GEN9,"Intel Gen9 Skylake"},
{0x8086,0x5910,0x591F,AMNI_GEN_INTEL_GEN9,"Intel Gen9 Kaby Lake"},
};
enum{GEN_TABLE_LEN=(int)(sizeof(GEN_TABLE)/sizeof(GEN_TABLE[0]))};
amni_gpu_vendor_t amni_drv_detect_vendor(uint32_t vendor_id){
    return (vendor_id==0x1002u)?AMNI_GPU_VENDOR_AMD:(vendor_id==0x10DEu)?AMNI_GPU_VENDOR_NVIDIA:(vendor_id==0x8086u)?AMNI_GPU_VENDOR_INTEL:AMNI_GPU_VENDOR_UNKNOWN;
}
amni_drv_opt_profile_t amni_drv_opt_profile_for(amni_gpu_vendor_t vendor){
    amni_drv_opt_profile_t p={vendor,0u,32u,0u,0u};
    if(vendor==AMNI_GPU_VENDOR_AMD){p.extension_mask=0x00000007u;p.preferred_wave_size=64u;p.async_copy_supported=1u;p.direct_storage_supported=1u;}
    else if(vendor==AMNI_GPU_VENDOR_NVIDIA){p.extension_mask=0x0000000Bu;p.preferred_wave_size=32u;p.async_copy_supported=1u;p.direct_storage_supported=1u;}
    else if(vendor==AMNI_GPU_VENDOR_INTEL){p.extension_mask=0x00000003u;p.preferred_wave_size=16u;p.async_copy_supported=0u;p.direct_storage_supported=0u;}
    return p;
}
amni_gpu_generation_t amni_drv_detect_generation(uint32_t vendor_id,uint32_t device_id){
    uint16_t vid=(uint16_t)(vendor_id&0xFFFFu);
    uint16_t did=(uint16_t)(device_id&0xFFFFu);
    for(int i=0;i<GEN_TABLE_LEN;i++){
        const gen_row_t*r=&GEN_TABLE[i];
        if(r->vid==vid&&did>=r->did_lo&&did<=r->did_hi)return r->gen;
    }
    return AMNI_GEN_UNKNOWN;
}
const char* amni_drv_family_name(amni_gpu_generation_t generation){
    for(int i=0;i<GEN_TABLE_LEN;i++){
        if(GEN_TABLE[i].gen==generation)return GEN_TABLE[i].name;
    }
    return "Unknown GPU";
}
