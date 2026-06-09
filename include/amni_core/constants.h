#ifndef AMNI_CORE_CONSTANTS_H
#define AMNI_CORE_CONSTANTS_H
#include <stdint.h>
#define AMD_VENDOR_ID 0x1002u
#define AMD_DEVICE_ID_SAMPLE 0x73BFu
#define PCI_BAR_MEM_MASK 0xFFFFFFF0u
#define CP_RB_BASE 0xC080u
#define CP_RB_RPTR 0xC084u
#define CP_RB_WPTR 0xC088u
#define CP_ME_DOORBELL 0xC08Cu
#define PM4_NOP 0x10u
#define PM4_NOP_HEADER ((3u << 30) | (PM4_NOP << 8))
#define RING_DWORDS 1024u
#define FB_WIDTH 640u
#define FB_HEIGHT 360u

/* Page size constants */
#define AMNI_PAGE_4K 0x1000u
#define AMNI_PAGE_2M 0x200000u
#define AMNI_PAGE_1G 0x40000000u

/* GPUVM register offsets (AMD GFX9+) */
#define GPUVM_PT_BASE 0xD000u
#define GPUVM_CONTEXT0 0xD010u
#define GPUVM_INVALIDATION 0xD020u

/* PM4 opcodes for compute dispatch */
#define PM4_SET_SH_REG      0x76u
#define PM4_DISPATCH_DIRECT  0x15u
#define PM4_EVENT_WRITE      0x46u
#define PM4_RELEASE_MEM      0x49u
#define PM4_ACQUIRE_MEM      0x58u

/* GPU Visual Kernel IDs */
#define KERNEL_ID_BLUR_H           9u
#define KERNEL_ID_BLUR_V          10u
#define KERNEL_ID_BLOOM_EXTRACT   11u
#define KERNEL_ID_PARTICLES_TICK  12u
#define KERNEL_ID_AURORA_RENDER   13u
#define KERNEL_ID_COMPOSITE_BLEND 14u

/* GPU Crypto Kernel IDs */
#define KERNEL_ID_KECCAK_PERMUTE  15u
#define KERNEL_ID_REFFELT_ROUND   16u

#endif
