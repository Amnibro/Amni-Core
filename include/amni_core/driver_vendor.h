#ifndef AMNI_CORE_DRIVER_VENDOR_H
#define AMNI_CORE_DRIVER_VENDOR_H
#include <stdint.h>
typedef enum {
    AMNI_GPU_VENDOR_UNKNOWN = 0,
    AMNI_GPU_VENDOR_AMD,
    AMNI_GPU_VENDOR_NVIDIA,
    AMNI_GPU_VENDOR_INTEL
} amni_gpu_vendor_t;
typedef enum {
    AMNI_GEN_UNKNOWN = 0,
    AMNI_GEN_AMD_GCN1,
    AMNI_GEN_AMD_GCN2,
    AMNI_GEN_AMD_GCN3,
    AMNI_GEN_AMD_GCN4,
    AMNI_GEN_AMD_GCN5,
    AMNI_GEN_AMD_RDNA1,
    AMNI_GEN_AMD_RDNA2,
    AMNI_GEN_AMD_RDNA3,
    AMNI_GEN_AMD_RDNA4,
    AMNI_GEN_NV_MAXWELL,
    AMNI_GEN_NV_PASCAL,
    AMNI_GEN_NV_TURING,
    AMNI_GEN_NV_AMPERE,
    AMNI_GEN_NV_ADA,
    AMNI_GEN_NV_BLACKWELL,
    AMNI_GEN_INTEL_GEN9,
    AMNI_GEN_INTEL_GEN11,
    AMNI_GEN_INTEL_GEN12,
    AMNI_GEN_INTEL_ARC,
    AMNI_GEN_INTEL_XE_LPG
} amni_gpu_generation_t;
typedef struct {
    amni_gpu_vendor_t vendor;
    uint32_t extension_mask;
    uint32_t preferred_wave_size;
    uint32_t async_copy_supported;
    uint32_t direct_storage_supported;
} amni_drv_opt_profile_t;
typedef struct {
    amni_gpu_vendor_t vendor;
    amni_gpu_generation_t generation;
    uint16_t vendor_id;
    uint16_t device_id;
    const char* family_name;
} amni_gpu_ident_t;
amni_gpu_vendor_t amni_drv_detect_vendor(uint32_t vendor_id);
amni_drv_opt_profile_t amni_drv_opt_profile_for(amni_gpu_vendor_t vendor);
amni_gpu_generation_t amni_drv_detect_generation(uint32_t vendor_id, uint32_t device_id);
const char* amni_drv_family_name(amni_gpu_generation_t generation);
#endif
