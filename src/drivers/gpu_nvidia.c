#include "amni_core/gpu_auto.h"
int amni_gpu_nvidia_probe(void* hw_ctx){
    amni_gpu_ident_t*id=(amni_gpu_ident_t*)hw_ctx;
    return (id&&id->vendor==AMNI_GPU_VENDOR_NVIDIA)?1:0;
}
int amni_gpu_nvidia_init(void* hw_ctx){
    amni_gpu_ident_t*id=(amni_gpu_ident_t*)hw_ctx;
    if(!id)return 0;
    id->family_name=amni_drv_family_name(id->generation);
    return (id->generation>=AMNI_GEN_NV_MAXWELL&&id->generation<=AMNI_GEN_NV_BLACKWELL)?1:0;
}
void amni_gpu_nvidia_shutdown(void* hw_ctx){(void)hw_ctx;}
