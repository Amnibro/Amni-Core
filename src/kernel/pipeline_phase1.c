#include <stdio.h>
#include "amni_core/constants.h"
#include "amni_core/pci.h"
#include "amni_core/mmio.h"
#include "amni_core/ring.h"
#include "amni_core/framebuffer.h"
#include "amni_core/pipeline_phase1.h"
#include "amni_core/backend.h"
#include "amni_core/gpu_governor.h"
#include "amni_core/compat_layer.h"
#include "amni_core/core_broker.h"
static int cp_program_ring(amni_core_broker_t* broker, mmio_map_t* mmio, const ring_buffer_t* ring, uint32_t ring_phys_addr, const amni_ticket_t* t_base, const amni_ticket_t* t_rptr, const amni_ticket_t* t_wptr) {
    if (!amni_core_broker_mmio_write(broker, mmio, CP_RB_BASE, ring_phys_addr, t_base)) return 0;
    if (!amni_core_broker_mmio_write(broker, mmio, CP_RB_RPTR, ring->rptr, t_rptr)) return 0;
    if (!amni_core_broker_mmio_write(broker, mmio, CP_RB_WPTR, ring->wptr, t_wptr)) return 0;
    return 1;
}
static int cp_doorbell(amni_core_broker_t* broker, mmio_map_t* mmio, uint32_t wptr, const amni_ticket_t* t_doorbell) {
    return amni_core_broker_mmio_write(broker, mmio, CP_ME_DOORBELL, wptr, t_doorbell);
}
static int cp_sim_consume(amni_core_broker_t* broker, mmio_map_t* mmio, ring_buffer_t* ring, const amni_ticket_t* t_rptr) {
    uint32_t avail = ring_available(ring);
    ring->rptr = (ring->rptr + avail) % ring->capacity;
    return amni_core_broker_mmio_write(broker, mmio, CP_RB_RPTR, ring->rptr, t_rptr);
}
static int submit_pm4_nop(amni_core_broker_t* broker, mmio_map_t* mmio, ring_buffer_t* ring, const amni_ticket_t* t_wptr, const amni_ticket_t* t_doorbell) {
    if (!ring_push_dword(ring, PM4_NOP_HEADER)) return 0;
    if (!amni_core_broker_mmio_write(broker, mmio, CP_RB_WPTR, ring->wptr, t_wptr)) return 0;
    if (!cp_doorbell(broker, mmio, ring->wptr, t_doorbell)) return 0;
    return 1;
}
int run_phase1_pipeline(const char* output_path) {
    amni_compat_init(AMNI_TARGET_WINDOWS);
    amni_compat_caps_t caps;
    amni_compat_caps(&caps);
    printf("[COMPAT] target=%d fs_case_sensitive=%u iocp=%u epoll=%u kqueue=%u\n", (int)amni_compat_target(), caps.fs_case_sensitive, caps.supports_iocp, caps.supports_epoll, caps.supports_kqueue);
    pci_device_t gpu;
    if (!amni_backend_find_amd_gpu(&gpu)) {
        printf("[FAIL] AMD GPU not found\n");
        return 1;
    }
    printf("[OK] GPU vendor=0x%04X device=0x%04X bus=%u dev=%u fn=%u\n", gpu.vendor_id, gpu.device_id, gpu.bus, gpu.device, gpu.function);
    printf("[OK] BAR0(VRAM)=0x%08X BAR2(MMIO)=0x%08X\n", gpu.bar0, gpu.bar2);
    mmio_map_t mmio;
    if (!amni_backend_mmio_map(&mmio, gpu.bar2)) {
        printf("[FAIL] MMIO map failed\n");
        return 1;
    }
    printf("[OK] MMIO mapped at phys=0x%08X\n", mmio.phys_base);
    amni_core_broker_t broker;
    uint8_t broker_key[64];
    uint8_t broker_salt[16];
    for (uint32_t i = 0; i < 64u; i++) broker_key[i] = (uint8_t)((i * 17u) ^ (gpu.device_id & 0xFFu));
    for (uint32_t i = 0; i < 16u; i++) broker_salt[i] = (uint8_t)((i * 29u) ^ ((gpu.device_id >> 8) & 0xFFu));
    amni_core_broker_init(&broker, broker_key, 64u, broker_salt, 16u, 1000u);
    amni_ticket_t t_base;
    amni_ticket_t t_rptr;
    amni_ticket_t t_wptr;
    amni_ticket_t t_doorbell;
    uint8_t meta[8] = { 'c','o','r','e','-','m','m','i' };
    amni_core_broker_issue_ticket(&broker, &t_base, AMNI_PRIV_MMIO_WRITE, CP_RB_BASE, 60000u, 0xA100u, meta, 8u);
    amni_core_broker_issue_ticket(&broker, &t_rptr, AMNI_PRIV_MMIO_WRITE, CP_RB_RPTR, 60000u, 0xA101u, meta, 8u);
    amni_core_broker_issue_ticket(&broker, &t_wptr, AMNI_PRIV_MMIO_WRITE, CP_RB_WPTR, 60000u, 0xA102u, meta, 8u);
    amni_core_broker_issue_ticket(&broker, &t_doorbell, AMNI_PRIV_MMIO_WRITE, CP_ME_DOORBELL, 60000u, 0xA103u, meta, 8u);
    ring_buffer_t ring;
    ring_init(&ring);
    uint32_t ring_phys_addr = 0xF1000000u;
    if (!cp_program_ring(&broker, &mmio, &ring, ring_phys_addr, &t_base, &t_rptr, &t_wptr)) {
        printf("[FAIL] Broker denied ring programming\n");
        return 1;
    }
    printf("[OK] Ring programmed base=0x%08X rptr=%u wptr=%u\n", amni_backend_mmio_read32(&mmio, CP_RB_BASE), amni_backend_mmio_read32(&mmio, CP_RB_RPTR), amni_backend_mmio_read32(&mmio, CP_RB_WPTR));
    amni_core_broker_tick(&broker, 1200u);
    if (!submit_pm4_nop(&broker, &mmio, &ring, &t_wptr, &t_doorbell)) {
        printf("[FAIL] PM4 submit failed\n");
        return 1;
    }
    printf("[OK] PM4 NOP submitted wptr=%u doorbell=%u\n", amni_backend_mmio_read32(&mmio, CP_RB_WPTR), amni_backend_mmio_read32(&mmio, CP_ME_DOORBELL));
    amni_core_broker_tick(&broker, 1300u);
    if (!cp_sim_consume(&broker, &mmio, &ring, &t_rptr)) {
        printf("[FAIL] Broker denied RPTR consume update\n");
        return 1;
    }
    printf("[OK] CP consumed ring rptr=%u\n", amni_backend_mmio_read32(&mmio, CP_RB_RPTR));
    amni_governor_policy_t policy;
    amni_governor_default_policy(&policy);
    amni_gpu_metrics_t metrics;
    metrics.gpu_util = 0.35f;
    metrics.gpu_temp_c = 57.0f;
    metrics.frame_time_ms = 11.0f;
    metrics.has_user_input = 1u;
    amni_governor_state_t state = amni_governor_decide(&metrics, &policy, 0.0f);
    uint32_t fps = amni_governor_target_fps(state);
    printf("[GOV] state=%d target_fps=%u\n", (int)state, fps);
    framebuffer_t fb;
    if (!framebuffer_init(&fb, FB_WIDTH, FB_HEIGHT)) {
        printf("[FAIL] Framebuffer allocation failed\n");
        return 1;
    }
    gpu_kernel_render(&fb, &gpu);
    if (!framebuffer_write_ppm(&fb, output_path)) {
        framebuffer_free(&fb);
        printf("[FAIL] Framebuffer write failed\n");
        return 1;
    }
    framebuffer_free(&fb);
    printf("[OK] Display artifact: %s\n", output_path);
    printf("[PASS] Phase1 scaffold ready for real MMIO backend\n");
    return 0;
}
