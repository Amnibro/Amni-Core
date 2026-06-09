#include "amni_core/gpu_auto.h"
int amni_gpu_amd_probe(void* hw_ctx){
    amni_gpu_ident_t*id=(amni_gpu_ident_t*)hw_ctx;
    return (id&&id->vendor==AMNI_GPU_VENDOR_AMD)?1:0;
}
int amni_gpu_amd_init(void* hw_ctx){
    amni_gpu_ident_t*id=(amni_gpu_ident_t*)hw_ctx;
    if(!id)return 0;
    int rdna=(id->generation>=AMNI_GEN_AMD_RDNA1&&id->generation<=AMNI_GEN_AMD_RDNA4)?1:0;
    id->family_name=amni_drv_family_name(id->generation);
    return rdna||(id->generation>=AMNI_GEN_AMD_GCN1&&id->generation<=AMNI_GEN_AMD_GCN5);
}
void amni_gpu_amd_shutdown(void* hw_ctx){(void)hw_ctx;}
