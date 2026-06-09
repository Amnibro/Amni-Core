#include <string.h>
#include "amni_core/gpu_auto.h"
static void build_desc(amni_driver_desc_t*d,amni_gpu_vendor_t v,const pci_device_t*g){
    memset(d,0,sizeof(*d));
    d->type=AMNI_DRV_GPU;
    d->vendor_id=g->vendor_id;
    d->device_id=g->device_id;
    if(v==AMNI_GPU_VENDOR_AMD){
        strncpy(d->name,"amni_gpu_amd",AMNI_DRIVER_NAME_LEN-1);
        d->probe=amni_gpu_amd_probe;d->init=amni_gpu_amd_init;d->shutdown=amni_gpu_amd_shutdown;
    }else if(v==AMNI_GPU_VENDOR_NVIDIA){
        strncpy(d->name,"amni_gpu_nvidia",AMNI_DRIVER_NAME_LEN-1);
        d->probe=amni_gpu_nvidia_probe;d->init=amni_gpu_nvidia_init;d->shutdown=amni_gpu_nvidia_shutdown;
    }else if(v==AMNI_GPU_VENDOR_INTEL){
        strncpy(d->name,"amni_gpu_intel",AMNI_DRIVER_NAME_LEN-1);
        d->probe=amni_gpu_intel_probe;d->init=amni_gpu_intel_init;d->shutdown=amni_gpu_intel_shutdown;
    }else{
        strncpy(d->name,"amni_gpu_generic",AMNI_DRIVER_NAME_LEN-1);
    }
}
int amni_gpu_auto_register(amni_driver_registry_t* reg,const pci_device_t* gpu,amni_gpu_ident_t* out_ident){
    if(!reg||!gpu)return 0;
    amni_gpu_vendor_t v=amni_drv_detect_vendor(gpu->vendor_id);
    amni_gpu_generation_t g=amni_drv_detect_generation(gpu->vendor_id,gpu->device_id);
    if(out_ident){
        out_ident->vendor=v;
        out_ident->generation=g;
        out_ident->vendor_id=gpu->vendor_id;
        out_ident->device_id=gpu->device_id;
        out_ident->family_name=amni_drv_family_name(g);
    }
    amni_driver_desc_t desc;
    build_desc(&desc,v,gpu);
    return amni_drv_register(reg,&desc,(void*)out_ident);
}
int amni_gpu_auto_register_all(amni_driver_registry_t* reg,amni_gpu_ident_t* out_idents,int max_count){
    if(!reg||!out_idents||max_count<=0)return 0;
    pci_device_t gpus[8];
    int found=pci_enumerate_gpus(gpus,(max_count<8)?max_count:8);
    int registered=0;
    for(int i=0;i<found;i++){
        if(amni_gpu_auto_register(reg,&gpus[i],&out_idents[i]))registered++;
    }
    return registered;
}
