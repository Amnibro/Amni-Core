#include "amni_core/gpu_auto.h"
int amni_gpu_intel_probe(void* hw_ctx){
    amni_gpu_ident_t*id=(amni_gpu_ident_t*)hw_ctx;
    return (id&&id->vendor==AMNI_GPU_VENDOR_INTEL)?1:0;
}
int amni_gpu_intel_init(void* hw_ctx){
    amni_gpu_ident_t*id=(amni_gpu_ident_t*)hw_ctx;
    if(!id)return 0;
    id->family_name=amni_drv_family_name(id->generation);
    return (id->generation>=AMNI_GEN_INTEL_GEN9&&id->generation<=AMNI_GEN_INTEL_XE_LPG)?1:0;
}
void amni_gpu_intel_shutdown(void* hw_ctx){(void)hw_ctx;}
