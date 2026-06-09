#ifndef AMNI_CORE_GPU_AUTO_H
#define AMNI_CORE_GPU_AUTO_H
#include <stdint.h>
#include "amni_core/driver_registry.h"
#include "amni_core/driver_vendor.h"
#include "amni_core/pci.h"
int amni_gpu_auto_register(amni_driver_registry_t* reg, const pci_device_t* gpu, amni_gpu_ident_t* out_ident);
int amni_gpu_auto_register_all(amni_driver_registry_t* reg, amni_gpu_ident_t* out_idents, int max_count);
int amni_gpu_amd_probe(void* hw_ctx);
int amni_gpu_amd_init(void* hw_ctx);
void amni_gpu_amd_shutdown(void* hw_ctx);
int amni_gpu_nvidia_probe(void* hw_ctx);
int amni_gpu_nvidia_init(void* hw_ctx);
void amni_gpu_nvidia_shutdown(void* hw_ctx);
int amni_gpu_intel_probe(void* hw_ctx);
int amni_gpu_intel_init(void* hw_ctx);
void amni_gpu_intel_shutdown(void* hw_ctx);
#endif
