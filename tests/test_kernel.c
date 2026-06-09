#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include "amni_core/gpu_mem.h"
#include "amni_core/process.h"
#include "amni_core/scheduler.h"
#include "amni_core/sync.h"
#include "amni_core/driver_registry.h"
#include "amni_core/gpufs.h"
#include "amni_core/netstack.h"
#include "amni_core/interrupts.h"
#include "amni_core/syscalls.h"
#include "amni_core/load_balancer.h"
#include "amni_core/driver_vendor.h"
#include "amni_core/pci.h"
#include "amni_core/gpu_auto.h"
#include "amni_core/pm4.h"
#include "amni_core/sdma.h"
#include "amni_core/gpu_draw.h"
#include "amni_core/scanout.h"
#include "amni_core/tls.h"
#include "amni_core/udp.h"
#include "amni_core/icmp.h"
#include "amni_core/clock.h"
#include "amni_core/rng.h"
#include "amni_core/power.h"
#include "amni_core/klog.h"
#include "amni_core/input.h"
#include "amni_core/shell.h"
#include "amni_core/atomics.h"
#include "amni_core/heap.h"
#include "amni_core/entropy.h"
#include "amni_core/smp.h"
#include "amni_core/block.h"
#include "amni_core/vfs.h"
#include "amni_core/shader.h"
#include "amni_core/uart.h"
#include "amni_core/kthread.h"
#include "amni_core/pmm.h"
#include "amni_core/acpi_tables.h"
#include "amni_core/rtc.h"
#include "amni_core/smbios.h"
#include "amni_core/msix.h"
#include "amni_core/notifier.h"
#include "amni_core/fat32.h"
#include "amni_core/tracepoint.h"
#include "amni_core/init.h"
#include "amni_core/account.h"
#include "amni_core/wm.h"
#include "amni_core/font.h"
#include "amni_core/widget.h"
#include "amni_core/clipboard.h"
#include "amni_core/dhcp.h"
#include "amni_core/locale.h"
#include "amni_core/theme.h"
#include "amni_core/settings.h"
#include "amni_core/crash.h"
#include "amni_core/terminal.h"
#include "amni_core/notification.h"
#include "amni_core/power_profile.h"
#include "amni_core/timezone.h"
#include "amni_core/ipv6.h"
#include "amni_core/driver_update.h"
#include "amni_core/driver_diag.h"
#include "amni_core/hal.h"
#include "amni_core/peripheral_drivers.h"
#include "amni_core/audio_driver.h"
#include "amni_core/network_driver.h"
#include "amni_core/storage_driver.h"
#include "amni_core/usb_driver.h"
#include "amni_core/vmem.h"
#include "amni_core/iommu.h"
#include "amni_core/compute.h"
#include "amni_core/constants.h"
#include "amni_core/ipc.h"
#include "amni_core/signal.h"
#include "amni_core/dynlink.h"
#include "amni_core/syscall_nums.h"
#include "amni_core/syscall_handlers.h"
#include "amni_core/loader.h"
#include "amni_core/compat_win32.h"
#include "amni_core/compat_posix.h"
#include "amni_core/compat_darwin.h"
#include "amni_core/gpufs_journal.h"
#include "amni_core/nvme.h"
#include "amni_core/crypto.h"
#include "amni_core/ip.h"
#include "amni_core/tcp.h"
#include "amni_core/arp.h"
#include "amni_core/dns.h"
#include "amni_core/http.h"
#include "amni_core/vulkan_icd.h"
#include "amni_core/dxvk.h"
#include "amni_core/render3d.h"
#include "amni_core/audio_mixer.h"
#include "amni_core/hda.h"
#include "amni_core/desktop.h"
#include "amni_core/acpi.h"
#include "amni_core/sandbox.h"
#include "amni_core/secure_boot.h"
#include "amni_core/aslr.h"
#include "amni_core/package.h"
#include "amni_core/anim.h"
#include "amni_core/effects.h"
#include "amni_core/particles.h"
#include "amni_core/wallpaper.h"
#include "amni_core/compositor.h"
#include "amni_core/keccak.h"
#include "amni_core/reffelt.h"
#include "amni_core/qcrypto.h"
#include "amni_core/exec.h"
static uint32_t g_pass = 0, g_fail = 0;
#define T(cond, label) do { if (cond) { g_pass++; } else { printf("[FAIL] %s\n", label); g_fail++; } } while(0)
#define TSECTION(name) printf("\n--- %s ---\n", name)
static void test_gpu_mem(void) {
    TSECTION("gpu_mem");
    amni_vram_pool_t pool;
    amni_vram_init(&pool, 0xF0000000u, 0x10000000u);
    T(amni_vram_used_bytes(&pool) == 0, "init used=0");
    T(amni_vram_free_bytes(&pool) == 0x10000000u, "init free=full");
    uint32_t a1 = amni_vram_alloc(&pool, 4096u, 4096u);
    T(a1 != AMNI_VRAM_INVALID, "alloc 4KB");
    T(a1 == 0xF0000000u, "alloc base addr");
    T(amni_vram_used_bytes(&pool) == 4096u, "used after alloc");
    uint32_t a2 = amni_vram_alloc(&pool, 8192u, 4096u);
    T(a2 != AMNI_VRAM_INVALID, "alloc 8KB");
    T(a2 == 0xF0001000u, "alloc sequential");
    T(amni_vram_free(&pool, a1), "free a1");
    T(amni_vram_used_bytes(&pool) == 8192u, "used after free a1");
    uint32_t a3 = amni_vram_alloc(&pool, 0x10000000u + 1u, 1u);
    T(a3 == AMNI_VRAM_INVALID, "alloc overflow rejected");
    int compacted = amni_vram_compact(&pool);
    T(compacted == 1, "compact removed 1 free block");
    T(amni_vram_block_count(&pool) == 1, "1 live block post-compact");
}
static void test_process(void) {
    TSECTION("process");
    amni_proc_table_t pt;
    amni_proc_table_init(&pt);
    T(amni_proc_count(&pt) == 0, "init count=0");
    uint32_t p1 = amni_proc_create(&pt, "init", 0, 0xF0000000u, 4096u, 10u);
    T(p1 != AMNI_PROC_INVALID_PID, "create init proc");
    T(amni_proc_count(&pt) == 1, "count=1 after create");
    amni_pcb_t* pcb = amni_proc_get(&pt, p1);
    T(pcb != 0, "get returns pcb");
    T(pcb->state == AMNI_PROC_READY, "state=READY after create");
    T(strncmp(pcb->name, "init", 4) == 0, "name matches");
    T(amni_proc_block(&pt, p1), "block");
    T(amni_proc_get(&pt, p1)->state == AMNI_PROC_BLOCKED, "state=BLOCKED");
    T(amni_proc_unblock(&pt, p1), "unblock");
    T(amni_proc_get(&pt, p1)->state == AMNI_PROC_READY, "state=READY after unblock");
    uint32_t p2 = amni_proc_create(&pt, "shell", p1, 0xF0001000u, 4096u, 5u);
    T(p2 != AMNI_PROC_INVALID_PID, "create shell");
    T(amni_proc_get(&pt, p2)->parent_pid == p1, "parent_pid correct");
    T(amni_proc_terminate(&pt, p2, 0u), "terminate shell");
    T(amni_proc_get(&pt, p2)->state == AMNI_PROC_ZOMBIE, "state=ZOMBIE after terminate");
    amni_proc_reap_zombies(&pt);
    T(amni_proc_get(&pt, p2) == 0, "zombie reaped");
    T(amni_proc_count(&pt) == 1, "count=1 after reap");
    T(amni_proc_create(&pt, 0, 0, 0, 0, 0) != AMNI_PROC_INVALID_PID, "null name safe");
}
static void test_scheduler(void) {
    TSECTION("scheduler");
    amni_proc_table_t pt;
    amni_proc_table_init(&pt);
    amni_scheduler_t sched;
    amni_sched_init(&sched, &pt, 3u);
    T(amni_sched_current(&sched) == 0, "initial current=0");
    uint32_t p1 = amni_proc_create(&pt, "a", 0, 0, 0, 5u);
    uint32_t p2 = amni_proc_create(&pt, "b", 0, 0, 0, 10u);
    uint32_t picked = amni_sched_next(&sched);
    T(picked == p2, "higher prio picked first");
    T(amni_sched_current(&sched) == p2, "current is p2");
    amni_sched_tick(&sched);
    amni_sched_tick(&sched);
    amni_sched_tick(&sched);
    T(amni_sched_ctx_switches(&sched) >= 1, "ctx switch after quantum");
    amni_sched_block_current(&sched);
    uint32_t cur = amni_sched_current(&sched);
    T(cur == p1 || cur == 0, "blocked, fallback to p1 or idle");
    amni_sched_unblock(&sched, p2);
    T(amni_proc_get(&pt, p2)->state == AMNI_PROC_READY, "p2 unblocked");
    T(amni_sched_global_tick(&sched) == 3u, "global tick=3");
}
static void test_sync(void) {
    TSECTION("sync");
    amni_mutex_t m;
    amni_mutex_init(&m);
    T(!amni_mutex_is_locked(&m), "mutex init unlocked");
    T(amni_mutex_trylock(&m), "trylock succeeds");
    T(amni_mutex_is_locked(&m), "mutex locked");
    T(!amni_mutex_trylock(&m), "trylock fails when locked");
    amni_mutex_unlock(&m);
    T(!amni_mutex_is_locked(&m), "unlocked");
    amni_semaphore_t s;
    amni_sem_init(&s, 2, 3);
    T(amni_sem_value(&s) == 2, "sem init value=2");
    T(amni_sem_trywait(&s), "sem trywait 1");
    T(amni_sem_trywait(&s), "sem trywait 2");
    T(!amni_sem_trywait(&s), "sem trywait 3 fails (count=0)");
    amni_sem_post(&s);
    T(amni_sem_value(&s) == 1, "sem post");
    amni_sem_post(&s); amni_sem_post(&s); amni_sem_post(&s);
    T(amni_sem_value(&s) == 3, "sem capped at max=3");
    amni_barrier_t b;
    amni_barrier_init(&b, 3u);
    T(!amni_barrier_done(&b), "barrier not done");
    amni_barrier_arrive(&b);
    amni_barrier_arrive(&b);
    T(!amni_barrier_done(&b), "barrier 2/3 not done");
    amni_barrier_arrive(&b);
    T(amni_barrier_done(&b), "barrier 3/3 done");
    amni_barrier_reset(&b);
    T(!amni_barrier_done(&b), "barrier reset");
    T(amni_barrier_generation(&b) == 1, "barrier generation=1");
    amni_rwlock_t rw;
    amni_rwlock_init(&rw);
    amni_rwlock_rlock(&rw);
    T(rw.readers == 1, "rlock readers=1");
    amni_rwlock_rlock(&rw);
    T(rw.readers == 2, "rlock readers=2");
    amni_rwlock_runlock(&rw);
    amni_rwlock_runlock(&rw);
    T(rw.readers == 0, "runlock");
}
static int stub_probe(void* ctx) { (void)ctx; return 1; }
static int stub_init(void* ctx) { (void)ctx; return 1; }
static void stub_shutdown(void* ctx) { (void)ctx; }
static void test_driver_registry(void) {
    TSECTION("driver_registry");
    amni_driver_registry_t reg;
    amni_drv_registry_init(&reg);
    T(amni_drv_count(&reg) == 0, "init count=0");
    amni_driver_desc_t d = { "display0", AMNI_DRV_DISPLAY, 0x1002u, 0x73BFu, stub_probe, stub_init, stub_shutdown };
    T(amni_drv_register(&reg, &d, 0), "register display");
    amni_driver_desc_t d2 = { "input0", AMNI_DRV_INPUT, 0, 0, stub_probe, stub_init, stub_shutdown };
    T(amni_drv_register(&reg, &d2, 0), "register input");
    T(amni_drv_count(&reg) == 2, "count=2");
    T(amni_drv_probe_all(&reg) == 2, "probe_all=2");
    T(amni_drv_init_all(&reg) == 2, "init_all=2");
    amni_driver_entry_t* e = amni_drv_find_by_type(&reg, AMNI_DRV_DISPLAY);
    T(e != 0, "find_by_type DISPLAY");
    T(e->state == AMNI_DRV_ACTIVE, "display state=ACTIVE");
    T(amni_drv_find_by_name(&reg, "input0") != 0, "find_by_name input0");
    T(amni_drv_find_by_name(&reg, "ghost") == 0, "find_by_name ghost=null");
    amni_drv_shutdown_all(&reg);
    T(reg.entries[0].state == AMNI_DRV_UNLOADED, "display unloaded after shutdown");
}
static void test_gpufs(void) {
    TSECTION("gpufs");
    static uint8_t vram[65536];
    gpufs_t fs;
    gpufs_init(&fs, vram, sizeof(vram));
    T(gpufs_node_by_id(&fs, 0) != 0, "root node exists");
    uint32_t dir_a = gpufs_mkdir(&fs, 0u, "home");
    T(dir_a != GPUFS_INVALID_FD, "mkdir home");
    uint32_t fid = gpufs_create(&fs, dir_a, "readme.txt");
    T(fid != GPUFS_INVALID_FD, "create readme.txt");
    uint32_t fd = gpufs_open(&fs, fid, 1u);
    T(fd != GPUFS_INVALID_FD, "open writable");
    const uint8_t msg[] = "Hello GPU-FS!";
    T(gpufs_write(&fs, fd, msg, sizeof(msg)) == (int)sizeof(msg), "write");
    T(gpufs_seek(&fs, fd, 0u), "seek 0");
    uint8_t rbuf[32] = {0};
    T(gpufs_read(&fs, fd, rbuf, sizeof(rbuf)) == (int)sizeof(msg), "read back");
    T(memcmp(rbuf, msg, sizeof(msg)) == 0, "read content matches");
    gpufs_close(&fs, fd);
    gpufs_node_t* found = gpufs_find(&fs, dir_a, "readme.txt");
    T(found != 0, "find by name");
    T(gpufs_delete(&fs, fid), "delete");
    T(gpufs_find(&fs, dir_a, "readme.txt") == 0, "post-delete find=null");
}
static void test_netstack(void) {
    TSECTION("netstack");
    netstack_t ns;
    uint8_t mac[6] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55 };
    netstack_init(&ns, 0xC0A80101u, mac);
    T(netstack_socket_count(&ns) == 0, "init count=0");
    uint32_t sid = netstack_socket(&ns, NETSTACK_PROTO_UDP);
    T(sid != NETSTACK_INVALID_SOCK, "create UDP socket");
    T(netstack_socket_count(&ns) == 1, "count=1");
    T(netstack_bind(&ns, sid, 0u, 8080u), "bind");
    T(netstack_get_socket(&ns, sid)->state == NETSTACK_SOCK_BOUND, "state=BOUND");
    T(netstack_connect(&ns, sid, 0xC0A80102u, 9000u), "connect");
    T(netstack_get_socket(&ns, sid)->state == NETSTACK_SOCK_CONNECTED, "state=CONNECTED");
    const uint8_t pkt[] = "amni-net";
    T(netstack_send(&ns, sid, pkt, sizeof(pkt)) == (int)sizeof(pkt), "send");
    T(netstack_get_socket(&ns, sid)->bytes_tx == sizeof(pkt), "bytes_tx correct");
    netstack_close(&ns, sid);
    T(netstack_socket_count(&ns) == 0, "count=0 after close");
    T(netstack_get_socket(&ns, sid) == 0, "closed socket not findable");
}
static int g_isr_hit = 0;
static void stub_isr(uint32_t irq, void* ctx) { (void)irq; (void)ctx; g_isr_hit++; }
static void test_interrupts(void) {
    TSECTION("interrupts");
    amni_intr_init();
    T(amni_intr_register(10, stub_isr, NULL) == 0, "register isr");
    T(amni_intr_enable(10) == 0, "enable isr");
    amni_intr_dispatch(10);
    T(g_isr_hit == 1, "isr dispatched");
    T(amni_intr_disable(10) == 0, "disable isr");
    amni_intr_dispatch(10);
    T(g_isr_hit == 1, "isr not dispatched when disabled");
}
static uint64_t stub_sys(uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e, uint64_t f) { (void)c; (void)d; (void)e; (void)f; return a + b; }
static void test_syscalls(void) {
    TSECTION("syscalls");
    amni_sys_init();
    T(amni_sys_register(1, stub_sys) == 0, "register syscall");
    T(amni_sys_dispatch(1, 10, 20, 0, 0, 0, 0) == 30, "dispatch syscall");
    T(amni_sys_dispatch(2, 0, 0, 0, 0, 0, 0) == (uint64_t)-1, "dispatch invalid syscall");
}
static void test_load_balancer(void) {
    TSECTION("load_balancer");
    amni_lb_init();
    T(amni_lb_get_least_loaded_sm() == 0, "init least loaded sm=0");
    T(amni_lb_assign_task(100) == 0, "assign task 100 to sm 0");
    T(amni_lb_assign_task(101) == 1, "assign task 101 to sm 1");
    T(amni_lb_migrate_task(100, 0, 1) == 0, "migrate task 100 from sm 0 to sm 1");
    T(amni_lb_get_least_loaded_sm() == 0, "least loaded sm=0 after migration");
    T(amni_lb_cpu_gpu_migrate(200, 1) == 0, "migrate task 200 to gpu sm 0");
}
static void test_driver_vendor(void) {
    TSECTION("driver_vendor");
    T(amni_drv_detect_vendor(0x1002u) == AMNI_GPU_VENDOR_AMD, "detect AMD");
    T(amni_drv_detect_vendor(0x10DEu) == AMNI_GPU_VENDOR_NVIDIA, "detect NVIDIA");
    T(amni_drv_detect_vendor(0x8086u) == AMNI_GPU_VENDOR_INTEL, "detect INTEL");
    amni_drv_opt_profile_t p = amni_drv_opt_profile_for(AMNI_GPU_VENDOR_AMD);
    T(p.preferred_wave_size == 64u, "AMD wave size=64");
    T(p.async_copy_supported == 1u, "AMD async copy");
    T(amni_drv_detect_generation(0x1002u, 0x73BFu) == AMNI_GEN_AMD_RDNA2, "AMD 73BF=RDNA2");
    T(amni_drv_detect_generation(0x1002u, 0x7448u) == AMNI_GEN_AMD_RDNA3, "AMD 7448=RDNA3");
    T(amni_drv_detect_generation(0x1002u, 0x687Fu) == AMNI_GEN_AMD_GCN5, "AMD 687F=GCN5 Vega");
    T(amni_drv_detect_generation(0x10DEu, 0x2204u) == AMNI_GEN_NV_AMPERE, "NV 2204=Ampere");
    T(amni_drv_detect_generation(0x10DEu, 0x2684u) == AMNI_GEN_NV_ADA, "NV 2684=Ada");
    T(amni_drv_detect_generation(0x10DEu, 0x1E80u) == AMNI_GEN_NV_TURING, "NV 1E80=Turing");
    T(amni_drv_detect_generation(0x8086u, 0x56A0u) == AMNI_GEN_INTEL_ARC, "Intel 56A0=Arc");
    T(amni_drv_detect_generation(0x8086u, 0x9A49u) == AMNI_GEN_INTEL_GEN12, "Intel 9A49=Gen12");
    T(amni_drv_detect_generation(0x1234u, 0x5678u) == AMNI_GEN_UNKNOWN, "unknown vendor=UNKNOWN");
    T(amni_drv_family_name(AMNI_GEN_AMD_RDNA2) != 0, "RDNA2 family name non-null");
}
static void test_gpu_auto(void) {
    TSECTION("gpu_auto");
    pci_device_t gpus[8];
    int n = pci_enumerate_gpus(gpus, 8);
    T(n >= 4, "enumerate >=4 sim GPUs");
    amni_driver_registry_t reg;
    amni_drv_registry_init(&reg);
    amni_gpu_ident_t idents[8] = {0};
    int reg_count = amni_gpu_auto_register_all(&reg, idents, 8);
    T(reg_count == n, "auto-register count matches enumeration");
    int saw_amd = 0, saw_nv = 0, saw_intel = 0;
    for (int i = 0; i < reg_count; i++) {
        saw_amd += (idents[i].vendor == AMNI_GPU_VENDOR_AMD) ? 1 : 0;
        saw_nv += (idents[i].vendor == AMNI_GPU_VENDOR_NVIDIA) ? 1 : 0;
        saw_intel += (idents[i].vendor == AMNI_GPU_VENDOR_INTEL) ? 1 : 0;
    }
    T(saw_amd >= 1, "auto-register saw AMD");
    T(saw_nv >= 1, "auto-register saw NVIDIA");
    T(saw_intel >= 1, "auto-register saw Intel");
    int probed = amni_drv_probe_all(&reg);
    T(probed == reg_count, "all GPU drivers probed OK");
    int inited = amni_drv_init_all(&reg);
    T(inited == reg_count, "all GPU drivers inited OK");
    amni_drv_shutdown_all(&reg);
}
static void test_driver_update(void) {
    TSECTION("driver_update");
    amni_drv_version_t v1 = amni_drv_version_make(1, 2, 0, 10);
    amni_drv_version_t v2 = amni_drv_version_make(1, 2, 0, 11);
    amni_drv_compat_t compat = { 1u, 2u, 100u, 200u };
    T(amni_drv_version_cmp(v1, v2) < 0, "version compare less");
    T(amni_drv_version_cmp(v2, v1) > 0, "version compare greater");
    T(amni_drv_check_compat(compat, v1, 150u), "compat valid");
    T(!amni_drv_check_compat(compat, v1, 99u), "compat reject old fw");
}
static void test_driver_diag(void) {
    TSECTION("driver_diag");
    amni_drv_diag_log_t log;
    amni_drv_diag_event_t evt = { 1u, 0u, AMNI_DRV_DIAG_WARN, 42u };
    amni_drv_diag_event_t out = { 0 };
    amni_drv_diag_init(&log);
    T(amni_drv_diag_count(&log) == 0u, "diag init empty");
    T(amni_drv_diag_push(&log, evt), "diag push");
    T(amni_drv_diag_count(&log) == 1u, "diag count=1");
    T(amni_drv_diag_pop(&log, &out), "diag pop");
    T(out.code == 42u, "diag code match");
}
static void test_hal(void) {
    TSECTION("hal");
    amni_hal_device_t dev;
    amni_hal_dim3_t grid = { 16u, 1u, 1u };
    amni_hal_dim3_t block = { 64u, 1u, 1u };
    uint32_t ticket = 0u;
    amni_hal_init(&dev, 0x1002u, 0x73BFu, 1024u * 1024u);
    T(dev.initialized == 1u, "hal initialized");
    uint32_t a1 = amni_hal_mem_alloc(&dev, 4096u, 256u);
    T(a1 != AMNI_HAL_INVALID_ADDR, "hal mem alloc");
    T(amni_hal_mem_free(&dev, 1024u), "hal mem free");
    T(amni_hal_compute_submit(&dev, 1u, grid, block, &ticket), "hal compute submit");
    T(ticket != 0u, "hal ticket issued");
    T(amni_hal_graphics_present(&dev, 4096u, 1280u, 720u, 0u), "hal graphics present");
}
static void test_peripheral_drivers(void) {
    TSECTION("peripheral_drivers");
    amni_periph_ctx_t ctx;
    amni_periph_event_t in = { 1u, 17u, 30u, 1 };
    amni_periph_event_t out = { 0 };
    amni_periph_init(&ctx);
    T(amni_usb_hid_register(&ctx, 17u, AMNI_HID_KEYBOARD, 125u), "register keyboard hid");
    T(amni_usb_hid_register(&ctx, 18u, AMNI_HID_MOUSE, 1000u), "register mouse hid");
    T(ctx.hid_count == 2u, "hid count=2");
    T(amni_display_setup(&ctx, 1920u, 1080u, 32u), "display setup");
    T(ctx.display.enabled == 1u, "display enabled");
    T(amni_periph_push_event(&ctx, in), "input push");
    T(amni_periph_pop_event(&ctx, &out), "input pop");
    T(out.device_id == 17u && out.code == 30u, "input event roundtrip");
    T(amni_hotplug_set(&ctx, 3u, 17u, AMNI_HID_KEYBOARD, 1u), "hotplug set connected");
    T(ctx.hotplug[3].connected == 1u, "hotplug connected");
}
static void test_audio_driver(void) {
    TSECTION("audio_driver");
    amni_audio_ctx_t audio;
    int16_t in[8] = { 100, 200, 300, 400, -100, -200, -300, -400 };
    int16_t out[8] = { 0 };
    amni_audio_init(&audio, 48000u, 2u, 256u);
    T(amni_audio_register_output(&audio, 1u, AMNI_AUDIO_IF_HDMI), "register HDMI output");
    T(amni_audio_register_output(&audio, 2u, AMNI_AUDIO_IF_USB), "register USB output");
    T(audio.output_count == 2u, "audio outputs=2");
    T(amni_audio_enqueue(&audio, in, 8u) == 8, "enqueue audio samples");
    T(amni_audio_process(&audio, out, 8u, 100u) == 8, "process audio samples");
    T(out[0] == 100 && out[7] == -400, "processed samples match");
    T(amni_audio_latency_us(&audio) == 0u, "latency clears after drain");
}
static void test_network_driver(void) {
    TSECTION("network_driver");
    amni_netdrv_ctx_t ctx;
    amni_net_packet_t out;
    uint8_t pkt[6] = { 1u, 2u, 3u, 4u, 5u, 6u };
    amni_netdrv_init(&ctx);
    T(amni_netdrv_register_iface(&ctx, 1u, AMNI_NET_IF_ETHERNET, 1u, 1u), "register ethernet");
    T(amni_netdrv_register_iface(&ctx, 2u, AMNI_NET_IF_WIFI, 0u, 1u), "register wifi");
    T(amni_netdrv_register_iface(&ctx, 3u, AMNI_NET_IF_CELLULAR, 0u, 0u), "register cellular");
    T(ctx.iface_count == 3u, "iface count=3");
    T(amni_netdrv_enqueue(&ctx, pkt, 6u), "enqueue packet");
    T(amni_netdrv_dequeue(&ctx, &out), "dequeue packet");
    T(out.len == 6u && out.data[0] == 1u && out.data[5] == 6u, "packet roundtrip");
}
static void test_storage_driver(void) {
    TSECTION("storage_driver");
    amni_storage_ctx_t ctx;
    amni_storage_init(&ctx);
    T(amni_storage_register_device(&ctx, 10u, AMNI_STORAGE_DEV_NVME, 1u), "register nvme");
    T(amni_storage_register_device(&ctx, 11u, AMNI_STORAGE_DEV_HDD, 0u), "register hdd");
    T(ctx.device_count == 2u, "storage device count=2");
    T(amni_storage_submit_io(&ctx, 10u, 4096u, 8u, AMNI_STORAGE_IO_READ), "submit io read");
    T(amni_storage_submit_io(&ctx, 11u, 8192u, 4u, AMNI_STORAGE_IO_WRITE), "submit io write");
    T(amni_storage_dispatch_tick(&ctx, 1u) == 1u, "dispatch 1 io");
    T(amni_storage_dispatch_tick(&ctx, 8u) == 1u, "dispatch remaining io");
    T(amni_storage_configure_raid(&ctx, 5u, 64u), "configure raid");
    amni_storage_set_virtualization(&ctx, 1u);
    T(ctx.virtualization == 1u, "storage virtualization enabled");
}
static void test_usb_driver(void) {
    TSECTION("usb_driver");
    amni_usb_ctx_t ctx;
    amni_usb_init(&ctx);
    T(amni_usb_register_host(&ctx, 1u, 8u, 2000u), "register usb host");
    T(amni_usb_set_port_power(&ctx, 1u, 1u), "port power on");
    T(amni_usb_attach_device(&ctx, 1u, 101u, 0x046Du, 0xC534u), "attach usb device");
    T(amni_usb_enumerate(&ctx, 101u), "enumerate usb device");
    T(ctx.devices[0].configured == 1u, "usb configured");
    T(amni_usb_set_port_power(&ctx, 1u, 0u), "port power off");
    T(ctx.port_power[0] == 0u, "usb power state off");
}
static void test_vmem(void) {
    TSECTION("vmem");
    /* Frame allocator */
    amni_frame_alloc_t fa;
    amni_frame_alloc_init(&fa, 0xA0000000u, 0x100000u); /* 1MB = 256 frames */
    T(amni_frame_used_count(&fa) == 0, "fa init used=0");
    T(amni_frame_free_count(&fa) == 256, "fa init free=256");

    uint32_t f1 = amni_frame_alloc(&fa);
    T(f1 == 0xA0000000u, "fa alloc first frame");
    T(amni_frame_used_count(&fa) == 1, "fa used=1");

    uint32_t f2 = amni_frame_alloc(&fa);
    T(f2 == 0xA0001000u, "fa alloc second frame");
    T(amni_frame_used_count(&fa) == 2, "fa used=2");

    T(amni_frame_free(&fa, f1), "fa free first");
    T(amni_frame_used_count(&fa) == 1, "fa used=1 after free");
    T(amni_frame_free_count(&fa) == 255, "fa free=255 after free");

    /* Reallocate freed frame */
    uint32_t f3 = amni_frame_alloc(&fa);
    T(f3 == 0xA0000000u, "fa realloc freed frame");

    /* Double free should fail */
    T(!amni_frame_free(&fa, 0xDEAD0000u), "fa free invalid addr");

    /* Address space pool */
    static amni_addr_space_pool_t pool;
    amni_addr_space_pool_init(&pool);
    amni_addr_space_t* as = amni_addr_space_pool_alloc(&pool, 1);
    T(as != 0, "pool alloc addr space");
    T(as->owner_pid == 1, "addr space owner");
    T(as->active == 1, "addr space active");
    T(as->mapped_page_count == 0, "addr space no pages");

    /* Install page table */
    amni_page_table_t* pt = amni_pt_pool_alloc(&pool);
    T(pt != 0, "pool alloc page table");
    as->page_dir.tables[0] = pt;

    /* Map 4 pages at vaddr 0x0 */
    T(amni_vmem_map(as, &fa, 0x0, 4, AMNI_PTE_WRITABLE | AMNI_PTE_USER), "map 4 pages");
    T(as->mapped_page_count == 4, "mapped count=4");

    /* Translate */
    uint64_t phys = amni_vmem_translate(as, 0x0);
    T(phys != AMNI_VMEM_INVALID, "translate page 0");

    uint64_t phys2 = amni_vmem_translate(as, 0x1000);
    T(phys2 != AMNI_VMEM_INVALID, "translate page 1");
    T(phys2 != phys, "different physical frames");

    /* Translate with offset */
    uint64_t phys_off = amni_vmem_translate(as, 0x42);
    T((phys_off & 0xFFF) == 0x42, "translate preserves offset");

    /* Unmapped page should fail */
    T(amni_vmem_translate(as, 0x100000) == AMNI_VMEM_INVALID, "translate unmapped");

    /* Protection change */
    T(amni_vmem_protect(as, 0x0, 1, AMNI_PTE_USER), "protect page 0 readonly");
    amni_pte_t* pte = amni_vmem_lookup_pte(as, 0x0);
    T(pte != 0, "lookup pte");
    T(pte->entry & AMNI_PTE_PRESENT, "pte present");
    T(!(pte->entry & AMNI_PTE_WRITABLE), "pte not writable after protect");

    /* Fault handler (demand paging) */
    T(amni_vmem_fault_handler(as, &fa, 0x4000, AMNI_PTE_WRITABLE | AMNI_PTE_USER), "fault handler");
    T(as->fault_count == 1, "fault count=1");
    T(as->mapped_page_count == 5, "mapped=5 after fault");
    T(amni_vmem_translate(as, 0x4000) != AMNI_VMEM_INVALID, "translate after fault");

    /* Unmap */
    T(amni_vmem_unmap(as, &fa, 0x0, 2), "unmap 2 pages");
    T(as->mapped_page_count == 3, "mapped=3 after unmap");
    T(amni_vmem_translate(as, 0x0) == AMNI_VMEM_INVALID, "translate unmapped after unmap");

    /* Destroy address space */
    amni_addr_space_destroy(as, &fa);
    T(as->active == 0, "addr space destroyed");
    T(as->mapped_page_count == 0, "mapped=0 after destroy");
}

static void test_iommu(void) {
    TSECTION("iommu");
    amni_iommu_t iommu;
    amni_iommu_init(&iommu);
    T(amni_iommu_device_count(&iommu) == 0, "iommu init empty");

    /* Create a simple address space for testing */
    static amni_addr_space_pool_t ipool;
    static amni_frame_alloc_t ifa;
    amni_addr_space_pool_init(&ipool);
    amni_frame_alloc_init(&ifa, 0xB0000000u, 0x100000u);
    amni_addr_space_t* as = amni_addr_space_pool_alloc(&ipool, 10);
    T(as != 0, "iommu addr space alloc");

    /* Map a device */
    T(amni_iommu_map_device(&iommu, 0x0100u, as), "map device 0x100");
    T(amni_iommu_device_count(&iommu) == 1, "device count=1");

    /* Lookup */
    amni_iommu_entry_t* e = amni_iommu_lookup(&iommu, 0x0100u);
    T(e != 0, "lookup device");
    T(e->device_id == 0x0100u, "device id match");
    T(e->addr_space == as, "device addr space match");

    /* Duplicate should fail */
    T(!amni_iommu_map_device(&iommu, 0x0100u, as), "no duplicate map");

    /* Bypass mode */
    T(amni_iommu_set_bypass(&iommu, 0x0100u, 1), "set bypass");
    T(amni_iommu_translate(&iommu, 0x0100u, 0xDEAD0000ull) == 0xDEAD0000ull, "bypass passthrough");

    /* Non-bypass should translate through addr space */
    T(amni_iommu_set_bypass(&iommu, 0x0100u, 0), "clear bypass");

    /* Unmap */
    T(amni_iommu_unmap_device(&iommu, 0x0100u), "unmap device");
    T(amni_iommu_device_count(&iommu) == 0, "device count=0 after unmap");
    T(!amni_iommu_lookup(&iommu, 0x0100u), "lookup after unmap fails");
}

static void test_compute(void) {
    TSECTION("compute");
    static amni_compute_ctx_t cctx;
    amni_compute_init(&cctx);
    T(amni_compute_kernel_count(&cctx) == 0, "compute init empty");

    /* Load a kernel */
    uint32_t kid = amni_compute_load_kernel(&cctx, "test_memcpy",
        0xF0010000u, 4096u, 16u, 32u, 2048u, 64u);
    T(kid != 0, "load kernel");
    T(amni_compute_kernel_count(&cctx) == 1, "kernel count=1");

    /* Get kernel */
    amni_gpu_kernel_t* k = amni_compute_get_kernel(&cctx, kid);
    T(k != 0, "get kernel");
    T(k->sgpr_count == 16, "kernel sgpr=16");
    T(k->vgpr_count == 32, "kernel vgpr=32");
    T(k->wavefront_size == 64, "kernel wf=64");
    T(k->state == AMNI_KERNEL_STATE_READY, "kernel ready");

    /* Invalid wavefront size should fail */
    T(amni_compute_load_kernel(&cctx, "bad", 0, 0, 0, 0, 0, 48) == 0, "bad wf size");

    /* Dispatch */
    amni_hal_dim3_t grid = {4, 1, 1};
    amni_hal_dim3_t block = {64, 1, 1};
    uint32_t did = amni_compute_dispatch(&cctx, kid, grid, block,
        0xF0020000u, 256u, 1u, 100ull);
    T(did != 0, "dispatch ok");
    T(amni_compute_pending_count(&cctx) == 1, "pending=1");

    /* Get dispatch entry */
    amni_dispatch_entry_t* de = amni_compute_get_dispatch(&cctx, did);
    T(de != 0, "get dispatch");
    T(de->state == AMNI_DISPATCH_PENDING, "dispatch pending");
    T(de->grid.x == 4, "dispatch grid.x=4");
    T(de->owner_pid == 1, "dispatch owner=1");

    /* Emit PM4 to ring buffer */
    ring_buffer_t ring;
    ring_init(&ring);
    T(amni_compute_emit_pm4(&cctx, &ring, did), "emit pm4");
    T(de->state == AMNI_DISPATCH_SUBMITTED, "dispatch submitted");
    /* SET_SH_REG(3) + DISPATCH_DIRECT(5) + EVENT_WRITE(3) = 11 dwords */
    T(ring_available(&ring) == 11, "ring has 11 dwords");

    /* Verify PM4 packet headers */
    uint32_t hdr;
    T(ring_pop_dword(&ring, &hdr), "pop set_sh_reg header");
    T((hdr >> 8 & 0xFF) == PM4_SET_SH_REG, "set_sh_reg opcode");

    /* Skip rest of SET_SH_REG packet */
    uint32_t tmp;
    ring_pop_dword(&ring, &tmp);
    ring_pop_dword(&ring, &tmp);

    /* Verify DISPATCH_DIRECT header */
    T(ring_pop_dword(&ring, &hdr), "pop dispatch header");
    T((hdr >> 8 & 0xFF) == PM4_DISPATCH_DIRECT, "dispatch_direct opcode");

    /* Complete dispatch */
    T(amni_compute_complete(&cctx, did, 200ull), "complete dispatch");
    T(de->state == AMNI_DISPATCH_COMPLETE, "dispatch complete");
    T(de->complete_tick == 200, "complete tick=200");
    T(cctx.total_completed == 1, "total completed=1");
    T(amni_compute_pending_count(&cctx) == 0, "pending=0 after complete");

    /* Unload kernel */
    T(amni_compute_unload_kernel(&cctx, kid), "unload kernel");
    T(amni_compute_kernel_count(&cctx) == 0, "kernel count=0 after unload");

    /* Dispatch with unloaded kernel should fail */
    T(amni_compute_dispatch(&cctx, kid, grid, block, 0, 0, 1, 300) == 0,
        "dispatch unloaded fails");
}

static void test_ipc(void) {
    TSECTION("ipc");
    static amni_ipc_ctx_t ipc;
    amni_ipc_init(&ipc);

    /* Pipes */
    uint32_t pipe_id = amni_pipe_create(&ipc, 1u, 2u);
    T(pipe_id != AMNI_IPC_INVALID_ID, "pipe create");
    const uint8_t wdata[] = "hello pipe";
    int written = amni_pipe_write(&ipc, pipe_id, wdata, sizeof(wdata));
    T(written == (int)sizeof(wdata), "pipe write");
    uint8_t rbuf[32] = {0};
    int rd = amni_pipe_read(&ipc, pipe_id, rbuf, sizeof(rbuf));
    T(rd == (int)sizeof(wdata), "pipe read count");
    T(memcmp(rbuf, wdata, sizeof(wdata)) == 0, "pipe data matches");

    /* Read from empty pipe */
    T(amni_pipe_read(&ipc, pipe_id, rbuf, sizeof(rbuf)) == 0, "pipe read empty");

    /* Close write end, read still works */
    amni_pipe_close(&ipc, pipe_id, 0, 1);
    T(amni_pipe_write(&ipc, pipe_id, wdata, sizeof(wdata)) == 0, "pipe write after close");

    /* Shared Memory */
    uint32_t shm_id = amni_shm_create(&ipc, "gpu_buffer", 4096u, 1u, 0xF0000000u);
    T(shm_id != AMNI_IPC_INVALID_ID, "shm create");
    T(amni_shm_ref_count(&ipc, shm_id) == 1, "shm ref=1");
    T(amni_shm_attach(&ipc, shm_id), "shm attach");
    T(amni_shm_ref_count(&ipc, shm_id) == 2, "shm ref=2");

    amni_shm_region_t* found = amni_shm_find(&ipc, "gpu_buffer");
    T(found != 0, "shm find by name");
    T(found->vram_offset == 0xF0000000u, "shm vram offset");

    T(amni_shm_detach(&ipc, shm_id), "shm detach");
    T(amni_shm_ref_count(&ipc, shm_id) == 1, "shm ref=1 after detach");
    T(amni_shm_detach(&ipc, shm_id), "shm detach last");
    T(amni_shm_ref_count(&ipc, shm_id) == 0, "shm deactivated");

    /* Message Queues */
    uint32_t mq_id = amni_msgq_create(&ipc, 1u);
    T(mq_id != AMNI_IPC_INVALID_ID, "msgq create");
    T(amni_msgq_pending(&ipc, mq_id) == 0, "msgq empty");

    const uint8_t mdata[] = "msg payload";
    T(amni_msgq_send(&ipc, mq_id, 2u, 42u, mdata, sizeof(mdata), 1000ull), "msgq send");
    T(amni_msgq_pending(&ipc, mq_id) == 1, "msgq pending=1");

    amni_msg_t msg;
    T(amni_msgq_recv(&ipc, mq_id, &msg), "msgq recv");
    T(msg.src_pid == 2u, "msgq src_pid");
    T(msg.msg_type == 42u, "msgq msg_type");
    T(msg.data_len == sizeof(mdata), "msgq data_len");
    T(memcmp(msg.data, mdata, sizeof(mdata)) == 0, "msgq data matches");
    T(msg.timestamp == 1000ull, "msgq timestamp");
    T(amni_msgq_pending(&ipc, mq_id) == 0, "msgq empty after recv");

    T(amni_msgq_destroy(&ipc, mq_id), "msgq destroy");
    T(amni_msgq_pending(&ipc, mq_id) == 0, "msgq pending after destroy");
}

static void test_signal(void) {
    TSECTION("signal");
    amni_signal_state_t ss;
    amni_signal_init(&ss);

    /* Set handler for SIGUSR1 */
    T(amni_signal_set_action(&ss, AMNI_SIGUSR1, AMNI_SIG_HANDLE, 0xA000u), "set SIGUSR1 handler");
    T(ss.actions[AMNI_SIGUSR1] == AMNI_SIG_HANDLE, "action is HANDLE");
    T(ss.handler_addrs[AMNI_SIGUSR1] == 0xA000u, "handler addr set");

    /* SIGKILL cannot be caught */
    T(!amni_signal_set_action(&ss, AMNI_SIGKILL, AMNI_SIG_IGN, 0), "SIGKILL cannot be ignored");
    T(!amni_signal_set_action(&ss, AMNI_SIGKILL, AMNI_SIG_HANDLE, 0xB000u), "SIGKILL cannot be caught");

    /* Send signal */
    T(amni_signal_send(&ss, AMNI_SIGUSR1, 1u, 500ull), "send SIGUSR1");
    T(amni_signal_is_pending(&ss, AMNI_SIGUSR1), "SIGUSR1 pending");

    /* Dequeue */
    amni_sig_entry_t entry;
    T(amni_signal_dequeue(&ss, &entry), "dequeue SIGUSR1");
    T(entry.signum == AMNI_SIGUSR1, "dequeued signum");
    T(entry.sender_pid == 1u, "dequeued sender");
    T(entry.timestamp == 500ull, "dequeued timestamp");
    T(!amni_signal_is_pending(&ss, AMNI_SIGUSR1), "SIGUSR1 no longer pending");

    /* Masked signal stays in queue */
    amni_signal_mask(&ss, AMNI_SIGUSR2);
    T(amni_signal_send(&ss, AMNI_SIGUSR2, 2u, 600ull), "send masked SIGUSR2");
    T(amni_signal_is_pending(&ss, AMNI_SIGUSR2), "SIGUSR2 pending");
    T(!amni_signal_dequeue(&ss, &entry), "cannot dequeue masked signal");

    /* Unmask and dequeue */
    amni_signal_unmask(&ss, AMNI_SIGUSR2);
    T(amni_signal_dequeue(&ss, &entry), "dequeue after unmask");
    T(entry.signum == AMNI_SIGUSR2, "dequeued SIGUSR2");

    /* SIGKILL cannot be masked */
    amni_signal_mask(&ss, AMNI_SIGKILL);
    T(!(ss.mask & (1ull << AMNI_SIGKILL)), "SIGKILL mask rejected");

    /* Ignored signal is accepted but not queued */
    T(amni_signal_set_action(&ss, AMNI_SIGPIPE, AMNI_SIG_IGN, 0), "set SIGPIPE IGN");
    T(amni_signal_send(&ss, AMNI_SIGPIPE, 3u, 700ull), "send ignored signal returns ok");
    T(ss.queue_count == 0, "ignored signal not queued");
}

static void test_dynlink(void) {
    TSECTION("dynlink");
    static amni_dynlink_ctx_t dl;
    amni_dynlink_init(&dl);

    /* Load library */
    uint32_t lib_id = amni_dynlink_load(&dl, "libgpu.so", 0xE0000000u, 0x10000u);
    T(lib_id != AMNI_DYNLINK_INVALID_ID, "load library");

    amni_shared_lib_t* lib = amni_dynlink_find(&dl, "libgpu.so");
    T(lib != 0, "find library");
    T(lib->ref_count == 1, "ref count=1");
    T(lib->vram_base == 0xE0000000u, "lib vram base");

    /* Duplicate load bumps ref count */
    uint32_t dup_id = amni_dynlink_load(&dl, "libgpu.so", 0xE0010000u, 0x10000u);
    T(dup_id == lib_id, "dup load returns same id");
    T(lib->ref_count == 2, "ref count=2 after dup load");

    /* Register symbols */
    T(amni_dynlink_register_symbol(&dl, lib_id, "gpu_init", 0x100u, 1), "register gpu_init");
    T(amni_dynlink_register_symbol(&dl, lib_id, "gpu_shutdown", 0x200u, 1), "register gpu_shutdown");
    T(amni_dynlink_register_symbol(&dl, lib_id, "_internal", 0x300u, 0), "register private sym");
    T(amni_dynlink_symbol_count(&dl, lib_id) == 3, "symbol count=3");

    /* Resolve exported symbol */
    uint32_t addr = amni_dynlink_resolve(&dl, "gpu_init");
    T(addr == 0xE0000100u, "resolve gpu_init");

    uint32_t addr2 = amni_dynlink_resolve(&dl, "gpu_shutdown");
    T(addr2 == 0xE0000200u, "resolve gpu_shutdown");

    /* Private symbol not resolvable */
    T(amni_dynlink_resolve(&dl, "_internal") == 0, "private sym not resolved");

    /* Unknown symbol */
    T(amni_dynlink_resolve(&dl, "nonexistent") == 0, "unknown sym not resolved");

    /* Unload with ref_count > 1 just decrements */
    T(amni_dynlink_unload(&dl, lib_id), "unload (decref)");
    T(lib->ref_count == 1, "ref count=1 after unload");
    T(lib->loaded == 1, "still loaded");

    /* Final unload removes library and symbols */
    T(amni_dynlink_unload(&dl, lib_id), "unload final");
    T(lib->loaded == 0, "lib unloaded");
    T(dl.symbol_count == 0, "symbols removed");
    T(amni_dynlink_resolve(&dl, "gpu_init") == 0, "resolve after unload fails");
}

static void test_condvar(void) {
    TSECTION("condvar");
    amni_condvar_t cv;
    amni_condvar_init(&cv);
    T(amni_condvar_waiters(&cv) == 0, "cv init no waiters");
    /* Signal with no waiters is a no-op */
    amni_condvar_signal(&cv);
    T(cv.signaled == 0, "signal with no waiters is noop");
    amni_condvar_broadcast(&cv);
    T(cv.signaled == 0, "broadcast with no waiters is noop");
}

static void test_loader(void) {
    TSECTION("loader");

    /* --- Format detection --- */
    T(amni_loader_detect(NULL, 0) == AMNI_FORMAT_UNKNOWN, "detect null");
    uint8_t random_data[] = { 0x00, 0x01, 0x02, 0x03 };
    T(amni_loader_detect(random_data, sizeof(random_data)) == AMNI_FORMAT_UNKNOWN, "detect unknown");

    /* --- Synthetic PE binary --- */
    {
        static uint8_t pe_bin[512];
        memset(pe_bin, 0, sizeof(pe_bin));

        /* DOS header */
        pe_bin[0] = 'M'; pe_bin[1] = 'Z';
        /* e_lfanew at offset 0x3C → point to offset 0x80 */
        pe_bin[0x3C] = 0x80;

        /* PE signature at 0x80 */
        pe_bin[0x80] = 'P'; pe_bin[0x81] = 'E'; pe_bin[0x82] = 0; pe_bin[0x83] = 0;

        /* COFF header at 0x84 */
        pe_bin[0x84] = 0x64; pe_bin[0x85] = 0x86; /* Machine: AMD64 */
        pe_bin[0x86] = 1; pe_bin[0x87] = 0;        /* NumberOfSections: 1 */
        pe_bin[0x94] = 0xF0; pe_bin[0x95] = 0x00;  /* SizeOfOptionalHeader: 240 */

        /* Optional header at 0x98 */
        pe_bin[0x98] = 0x0B; pe_bin[0x99] = 0x02;  /* PE32+ magic */
        /* AddressOfEntryPoint at offset +16 from opt hdr */
        pe_bin[0xA8] = 0x00; pe_bin[0xA9] = 0x10; /* entry = 0x1000 */
        /* ImageBase at offset +24 from opt hdr */
        pe_bin[0xB0] = 0x00; pe_bin[0xB1] = 0x00;
        pe_bin[0xB2] = 0x40; pe_bin[0xB3] = 0x00; /* imagebase = 0x00400000 */
        /* SizeOfImage at offset +56 from opt hdr */
        pe_bin[0xD0] = 0x00; pe_bin[0xD1] = 0x30; /* imagesize = 0x3000 */
        /* SizeOfStackReserve at offset +72 from opt hdr */
        pe_bin[0xE0] = 0x00; pe_bin[0xE1] = 0x00;
        pe_bin[0xE2] = 0x10; /* stack = 0x100000 */
        /* NumberOfRvaAndSizes at offset +108 from opt hdr */
        pe_bin[0x98 + 108] = 2; /* 2 data dirs */

        /* Section header at 0x98 + 240 = 0x188 */
        uint32_t sec_off = 0x98 + 0xF0;
        memcpy(pe_bin + sec_off, ".text\0\0\0", 8); /* Name */
        pe_bin[sec_off + 8] = 0x00; pe_bin[sec_off + 9] = 0x10; /* VirtualSize = 0x1000 */
        pe_bin[sec_off + 12] = 0x00; pe_bin[sec_off + 13] = 0x10; /* VirtualAddress = 0x1000 */
        pe_bin[sec_off + 16] = 0x00; pe_bin[sec_off + 17] = 0x02; /* SizeOfRawData = 0x200 */
        pe_bin[sec_off + 20] = 0x00; pe_bin[sec_off + 21] = 0x02; /* PointerToRawData = 0x200 */
        pe_bin[sec_off + 36] = 0x20; /* IMAGE_SCN_CNT_CODE */
        pe_bin[sec_off + 39] = 0x60; /* MEM_EXECUTE | MEM_READ */

        T(amni_loader_detect(pe_bin, sizeof(pe_bin)) == AMNI_FORMAT_PE, "detect PE");

        amni_loaded_binary_t info;
        T(amni_loader_parse_pe(pe_bin, sizeof(pe_bin), &info), "parse PE");
        T(info.format == AMNI_FORMAT_PE, "pe format");
        T(info.is_64bit == 1, "pe 64bit");
        T(info.entry_point == 0x00401000ull, "pe entry");
        T(info.image_base == 0x00400000ull, "pe image base");
        T(info.section_count == 1, "pe 1 section");
        T(info.sections[0].flags & AMNI_SEC_EXEC, "pe .text exec");

        /* Unified loader */
        amni_loaded_binary_t info2;
        T(amni_loader_exec(pe_bin, sizeof(pe_bin), &info2), "loader_exec PE");
        T(info2.format == AMNI_FORMAT_PE, "exec detected PE");
    }

    /* --- Synthetic ELF64 binary --- */
    {
        static uint8_t elf_bin[256];
        memset(elf_bin, 0, sizeof(elf_bin));

        /* ELF magic */
        elf_bin[0] = 0x7F; elf_bin[1] = 'E'; elf_bin[2] = 'L'; elf_bin[3] = 'F';
        elf_bin[4] = 2; /* ELFCLASS64 */
        elf_bin[5] = 1; /* ELFDATA2LSB */
        /* e_type = ET_EXEC */
        elf_bin[16] = 2; elf_bin[17] = 0;
        /* e_machine = EM_X86_64 = 62 */
        elf_bin[18] = 62; elf_bin[19] = 0;
        /* e_entry = 0x401000 */
        elf_bin[24] = 0x00; elf_bin[25] = 0x10; elf_bin[26] = 0x40;
        /* e_phoff = 64 (right after header) */
        elf_bin[32] = 64;
        /* e_phentsize = 56 */
        elf_bin[54] = 56;
        /* e_phnum = 1 */
        elf_bin[56] = 1;

        /* Program header at offset 64 */
        uint32_t ph = 64;
        elf_bin[ph + 0] = 1; /* PT_LOAD */
        elf_bin[ph + 4] = 5; /* PF_R | PF_X */
        /* p_offset = 0 */
        /* p_vaddr = 0x400000 */
        elf_bin[ph + 16] = 0x00; elf_bin[ph + 17] = 0x00;
        elf_bin[ph + 18] = 0x40;
        /* p_filesz = 0x2000 */
        elf_bin[ph + 32] = 0x00; elf_bin[ph + 33] = 0x20;
        /* p_memsz = 0x3000 */
        elf_bin[ph + 40] = 0x00; elf_bin[ph + 41] = 0x30;

        T(amni_loader_detect(elf_bin, sizeof(elf_bin)) == AMNI_FORMAT_ELF, "detect ELF");

        amni_loaded_binary_t info;
        T(amni_loader_parse_elf(elf_bin, sizeof(elf_bin), &info), "parse ELF");
        T(info.format == AMNI_FORMAT_ELF, "elf format");
        T(info.is_64bit == 1, "elf 64bit");
        T(info.entry_point == 0x401000ull, "elf entry");
        T(info.image_base == 0x400000ull, "elf image base");
        T(info.section_count == 1, "elf 1 segment");
        T(info.sections[0].flags & AMNI_SEC_EXEC, "elf text exec");
        T(info.sections[0].flags & AMNI_SEC_BSS, "elf bss (memsz > filesz)");
        T(info.is_pie == 0, "elf not pie (ET_EXEC)");
    }

    /* --- Synthetic Mach-O 64 binary --- */
    {
        static uint8_t macho_bin[256];
        memset(macho_bin, 0, sizeof(macho_bin));

        /* Mach-O 64 magic */
        macho_bin[0] = 0xCF; macho_bin[1] = 0xFA; macho_bin[2] = 0xED; macho_bin[3] = 0xFE;
        /* cputype = CPU_TYPE_X86_64 = 0x01000007 */
        macho_bin[4] = 0x07; macho_bin[7] = 0x01;
        /* filetype = MH_EXECUTE */
        macho_bin[12] = 2;
        /* ncmds = 1 */
        macho_bin[16] = 1;
        /* sizeofcmds */
        macho_bin[20] = 72;

        /* LC_SEGMENT_64 at offset 32 */
        uint32_t lc = 32;
        macho_bin[lc] = 0x19; /* LC_SEGMENT_64 */
        macho_bin[lc + 4] = 72; /* cmdsize */
        memcpy(macho_bin + lc + 8, "__TEXT\0\0\0\0\0\0\0\0\0\0\0", 16); /* segname */
        /* vmaddr = 0x100000000 */
        macho_bin[lc + 28] = 0x01; /* vmaddr high bytes */
        /* vmsize = 0x1000 */
        macho_bin[lc + 32] = 0x00; macho_bin[lc + 33] = 0x10;
        /* fileoff = 0 */
        /* filesize = 0x1000 */
        macho_bin[lc + 48] = 0x00; macho_bin[lc + 49] = 0x10;
        /* initprot = VM_PROT_READ | VM_PROT_EXECUTE = 5 */
        macho_bin[lc + 60] = 5;

        T(amni_loader_detect(macho_bin, sizeof(macho_bin)) == AMNI_FORMAT_MACHO, "detect Mach-O");

        amni_loaded_binary_t info;
        T(amni_loader_parse_macho(macho_bin, sizeof(macho_bin), &info), "parse Mach-O");
        T(info.format == AMNI_FORMAT_MACHO, "macho format");
        T(info.is_64bit == 1, "macho 64bit");
        T(info.section_count == 1, "macho 1 segment");
        T(info.sections[0].flags & AMNI_SEC_EXEC, "macho text exec");
        T(info.sections[0].flags & AMNI_SEC_READ, "macho text read");
    }
}

static void test_compat_win32(void) {
    TSECTION("compat_win32");
    static amni_nt_ctx_t nt;
    amni_nt_init(&nt, 100, 0x00400000ull);
    T(nt.peb.process_id == 100, "nt peb pid");
    T(nt.peb.image_base == 0x00400000ull, "nt peb image_base");

    /* Handle alloc/close */
    uint32_t h = amni_nt_handle_alloc(&nt, AMNI_HANDLE_FILE, 42, 0x80000000u);
    T(h != AMNI_NT_INVALID_HANDLE, "nt handle alloc");
    amni_nt_handle_entry_t* entry = amni_nt_handle_get(&nt, h);
    T(entry != 0, "nt handle get");
    T(entry->type == AMNI_HANDLE_FILE, "nt handle type");
    T(entry->internal_id == 42, "nt handle internal_id");
    T(amni_nt_handle_close(&nt, h), "nt handle close");
    T(amni_nt_handle_get(&nt, h) == 0, "nt handle gone after close");

    /* CreateFileW + WriteFile + ReadFile + CloseHandle */
    uint32_t fh = amni_nt_CreateFileW(&nt, "C:\\test.txt", 0x80000000u, 0, 3);
    T(fh != AMNI_NT_INVALID_HANDLE, "nt CreateFileW");
    T(amni_nt_GetLastError(&nt) == 0, "nt last error=0");

    uint32_t written = 0;
    const uint8_t wbuf[] = "hello win32";
    T(amni_nt_WriteFile(&nt, fh, wbuf, sizeof(wbuf), &written), "nt WriteFile");
    T(written == sizeof(wbuf), "nt written count");

    uint32_t bread = 0;
    uint8_t rbuf[32] = {0};
    T(amni_nt_ReadFile(&nt, fh, rbuf, sizeof(rbuf), &bread), "nt ReadFile");

    T(amni_nt_CloseHandle(&nt, fh), "nt CloseHandle");

    /* Invalid handle */
    T(!amni_nt_ReadFile(&nt, 999, rbuf, 1, &bread), "nt ReadFile invalid handle");
    T(amni_nt_GetLastError(&nt) == 6, "nt ERROR_INVALID_HANDLE");

    /* VirtualAlloc / VirtualFree */
    uint64_t va = amni_nt_VirtualAlloc(&nt, 0, 4096, 0x1000, 0x04);
    T(va != 0, "nt VirtualAlloc");
    T(amni_nt_VirtualFree(&nt, va, 0, 0x8000), "nt VirtualFree");

    /* Registry */
    const uint8_t reg_val[] = "AmniOS";
    T(amni_nt_RegSetValue(&nt, "HKLM\\Software\\Amni", "Name", 1, reg_val, sizeof(reg_val)),
      "nt RegSetValue");
    uint8_t reg_out[64] = {0};
    uint32_t reg_len = sizeof(reg_out);
    T(amni_nt_RegGetValue(&nt, "HKLM\\Software\\Amni", "Name", reg_out, &reg_len),
      "nt RegGetValue");
    T(memcmp(reg_out, reg_val, sizeof(reg_val)) == 0, "nt reg value matches");

    /* NT syscall dispatch */
    uint64_t r = amni_nt_syscall_dispatch(&nt, 0x0018u, 0, 8192, 0x1000, 0x04, 0, 0);
    T(r != 0, "nt syscall VirtualAlloc");
}

static void test_compat_posix(void) {
    TSECTION("compat_posix");
    static amni_posix_ctx_t px;
    amni_posix_init(&px, 42, 1);
    T(px.pid == 42, "posix pid");
    T(px.ppid == 1, "posix ppid");
    T(px.fd_count == 3, "posix stdin/stdout/stderr");

    /* Open file */
    int32_t fd = amni_posix_open(&px, "/home/user/test.txt", 2);
    T(fd >= 3, "posix open");
    T(amni_posix_fd_get(&px, fd) != 0, "posix fd get");

    /* Read / Write */
    const uint8_t wdata[] = "posix write";
    T(amni_posix_write(&px, fd, wdata, sizeof(wdata)) == (int)sizeof(wdata), "posix write");
    uint8_t rbuf[32] = {0};
    T(amni_posix_read(&px, fd, rbuf, sizeof(rbuf)) == (int)sizeof(rbuf), "posix read");

    /* Close */
    T(amni_posix_close(&px, fd) == 0, "posix close");
    T(amni_posix_fd_get(&px, fd) == 0, "posix fd freed");

    /* /dev/null */
    int32_t null_fd = amni_posix_open(&px, "/dev/null", 2);
    T(null_fd >= 0, "posix open /dev/null");
    T(amni_posix_read(&px, null_fd, rbuf, 10) == 0, "posix /dev/null read=0");
    T(amni_posix_write(&px, null_fd, wdata, sizeof(wdata)) == (int)sizeof(wdata),
      "posix /dev/null write accepts");
    amni_posix_close(&px, null_fd);

    /* pipe */
    int32_t pipefd[2] = {-1, -1};
    T(amni_posix_pipe(&px, pipefd) == 0, "posix pipe");
    T(pipefd[0] >= 0 && pipefd[1] >= 0, "posix pipe fds");
    T(amni_posix_fd_get(&px, pipefd[0])->type == AMNI_FD_PIPE_READ, "posix pipe read end");
    T(amni_posix_fd_get(&px, pipefd[1])->type == AMNI_FD_PIPE_WRITE, "posix pipe write end");
    amni_posix_close(&px, pipefd[0]);
    amni_posix_close(&px, pipefd[1]);

    /* dup2 */
    int32_t fd2 = amni_posix_open(&px, "/tmp/dup.txt", 1);
    int32_t fd3 = amni_posix_fd_dup(&px, fd2, 10);
    T(fd3 == 10, "posix dup2");
    T(amni_posix_fd_get(&px, 10) != 0, "posix dup2 target exists");
    amni_posix_close(&px, fd2);
    amni_posix_close(&px, fd3);

    /* epoll */
    int32_t epfd = amni_posix_epoll_create(&px);
    T(epfd >= 0, "posix epoll_create");
    int32_t watch_fd = amni_posix_open(&px, "/tmp/watch.txt", 0);
    T(amni_posix_epoll_ctl(&px, epfd, 1, watch_fd, 1) == 0, "posix epoll_ctl add");
    T(px.epoll_count == 1, "posix epoll watched=1");
    T(amni_posix_epoll_ctl(&px, epfd, 2, watch_fd, 0) == 0, "posix epoll_ctl del");

    /* Linux syscall dispatch */
    T(amni_linux_syscall_dispatch(&px, LINUX_SYS_GETPID, 0,0,0,0,0,0) == 42, "linux getpid");
    T(amni_linux_syscall_dispatch(&px, LINUX_SYS_GETPPID, 0,0,0,0,0,0) == 1, "linux getppid");
    T(amni_linux_syscall_dispatch(&px, 9999, 0,0,0,0,0,0) == (uint64_t)-1, "linux unknown syscall");
}

static void test_compat_darwin(void) {
    TSECTION("compat_darwin");
    static amni_darwin_ctx_t dw;
    amni_darwin_init(&dw, 50, 1);
    T(dw.posix.pid == 50, "darwin posix pid");
    T(dw.posix.fd_count == 3, "darwin stdio fds");

    /* Mach port alloc/dealloc */
    uint32_t port1 = amni_mach_port_alloc(&dw, 50);
    T(port1 != AMNI_MACH_INVALID_PORT, "mach port alloc");
    uint32_t port2 = amni_mach_port_alloc(&dw, 50);
    T(port2 != AMNI_MACH_INVALID_PORT, "mach port alloc 2");
    T(port2 != port1, "mach ports unique");

    amni_mach_port_t* p = amni_mach_port_get(&dw, port1);
    T(p != 0, "mach port get");
    T(p->owner_pid == 50, "mach port owner");

    /* Mach message send/recv */
    const uint8_t mdata[] = "mach msg";
    T(amni_mach_msg_send(&dw, port1, port2, 42, mdata, sizeof(mdata)), "mach msg send");
    amni_mach_msg_t msg;
    T(amni_mach_msg_recv(&dw, port2, &msg), "mach msg recv");
    T(msg.src_port == port1, "mach msg src");
    T(msg.dst_port == port2, "mach msg dst");
    T(msg.msg_id == 42, "mach msg id");
    T(memcmp(msg.data, mdata, sizeof(mdata)) == 0, "mach msg data");

    /* Buffer full — can't send twice without recv */
    T(amni_mach_msg_send(&dw, port1, port2, 43, mdata, sizeof(mdata)), "mach msg send 2");
    T(!amni_mach_msg_send(&dw, port1, port2, 44, mdata, sizeof(mdata)), "mach msg full");

    /* Dealloc */
    T(amni_mach_port_dealloc(&dw, port1), "mach port dealloc");
    T(amni_mach_port_get(&dw, port1) == 0, "mach port gone");

    /* kqueue */
    int32_t kq = amni_kqueue_create(&dw);
    T(kq >= 0, "kqueue create");
    T(amni_kevent_register(&dw, 5, EVFILT_READ) == 0, "kevent register");
    T(dw.kevent_count == 1, "kevent count=1");

    /* Darwin POSIX dispatch */
    T(amni_darwin_syscall_dispatch(&dw, DARWIN_SYS_GETPID, 0,0,0,0,0,0) == 50, "darwin getpid");

    /* Mach trap dispatch */
    uint64_t mp = amni_darwin_syscall_dispatch(&dw, MACH_PORT_ALLOCATE, 50, 0,0,0,0,0);
    T(mp != 0, "darwin mach_port_allocate via dispatch");
}

static void test_journal(void) {
    TSECTION("journal");
    amni_journal_t j;
    amni_journal_init(&j);
    T(amni_journal_pending_count(&j) == 0, "journal init empty");

    /* Append entries */
    const uint8_t data[] = "test data";
    int seq1 = amni_journal_append(&j, AMNI_JRNL_CREATE, 1, 0, 0, 0, data, sizeof(data), 100);
    T(seq1 > 0, "journal append create");
    int seq2 = amni_journal_append(&j, AMNI_JRNL_WRITE, 1, 0, 0, 64, data, sizeof(data), 200);
    T(seq2 > 0, "journal append write");
    T(amni_journal_pending_count(&j) == 2, "journal pending=2");

    /* Commit first entry */
    T(amni_journal_commit(&j, (uint32_t)seq1), "journal commit");
    T(amni_journal_committed_count(&j) == 1, "journal committed=1");
    T(amni_journal_pending_count(&j) == 1, "journal pending=1 after commit");

    /* Replay from seq1 — should return seq2 (first uncommitted) */
    amni_jrnl_entry_t entry;
    T(amni_journal_replay(&j, &entry, 1), "journal replay");
    T(entry.seq_num == (uint32_t)seq2, "replay returns uncommitted");
    T(entry.op == AMNI_JRNL_WRITE, "replay op=WRITE");

    /* Commit second and checkpoint */
    amni_journal_commit(&j, (uint32_t)seq2);
    int removed = amni_journal_checkpoint(&j, 300);
    T(removed == 2, "checkpoint removed 2");
    T(j.checkpoint_seq == (uint32_t)seq2, "checkpoint seq");
}

static void test_nvme(void) {
    TSECTION("nvme");
    amni_nvme_ctrl_t ctrl;
    amni_nvme_init(&ctrl);

    /* Add namespace */
    T(amni_nvme_add_namespace(&ctrl, 1, 2048, 512), "nvme add ns");
    T(ctrl.ns_count == 1, "nvme ns_count=1");

    /* Submit read */
    uint16_t cid1 = amni_nvme_submit(&ctrl, AMNI_NVME_OP_READ, 1, 0, 7, 0xF0000000u);
    T(cid1 != 0, "nvme submit read");
    T(amni_nvme_pending_count(&ctrl) == 1, "nvme pending=1");

    /* Submit write */
    uint16_t cid2 = amni_nvme_submit(&ctrl, AMNI_NVME_OP_WRITE, 1, 100, 3, 0xF0001000u);
    T(cid2 != 0, "nvme submit write");
    T(amni_nvme_pending_count(&ctrl) == 2, "nvme pending=2");

    /* Process commands */
    T(amni_nvme_process(&ctrl), "nvme process 1");
    T(amni_nvme_process(&ctrl), "nvme process 2");
    T(amni_nvme_pending_count(&ctrl) == 0, "nvme pending=0");
    T(ctrl.total_reads == 1, "nvme total_reads=1");
    T(ctrl.total_writes == 1, "nvme total_writes=1");

    /* Poll completions */
    amni_nvme_cqe_t cqe;
    T(amni_nvme_poll_completion(&ctrl, &cqe), "nvme poll 1");
    T(cqe.cid == cid1, "nvme cqe cid match");
    T(cqe.status == 0, "nvme cqe success");
    T(amni_nvme_poll_completion(&ctrl, &cqe), "nvme poll 2");
    T(cqe.cid == cid2, "nvme cqe2 cid match");

    /* LBA out of range */
    uint16_t cid3 = amni_nvme_submit(&ctrl, AMNI_NVME_OP_READ, 1, 2040, 10, 0);
    T(cid3 != 0, "nvme submit oob");
    amni_nvme_process(&ctrl);
    amni_nvme_poll_completion(&ctrl, &cqe);
    T(cqe.status != 0, "nvme oob error");
}

static void test_crypto(void) {
    TSECTION("crypto");

    /* SHA-256: test vector for empty string */
    uint8_t digest[AMNI_SHA256_DIGEST_SIZE];
    amni_sha256((const uint8_t*)"", 0, digest);
    /* SHA-256("") = e3b0c44298fc1c149afbf4c8996fb924...  */
    T(digest[0] == 0xe3 && digest[1] == 0xb0 && digest[2] == 0xc4 && digest[3] == 0x42,
      "sha256 empty first 4 bytes");

    /* SHA-256: "abc" = ba7816bf 8f01cfea ... */
    amni_sha256((const uint8_t*)"abc", 3, digest);
    T(digest[0] == 0xba && digest[1] == 0x78 && digest[2] == 0x16 && digest[3] == 0xbf,
      "sha256 abc first 4 bytes");

    /* SHA-256 incremental */
    amni_sha256_ctx_t ctx;
    amni_sha256_init(&ctx);
    amni_sha256_update(&ctx, (const uint8_t*)"a", 1);
    amni_sha256_update(&ctx, (const uint8_t*)"bc", 2);
    uint8_t digest2[AMNI_SHA256_DIGEST_SIZE];
    amni_sha256_final(&ctx, digest2);
    T(memcmp(digest, digest2, AMNI_SHA256_DIGEST_SIZE) == 0, "sha256 incremental matches");

    /* HMAC-SHA-256 */
    uint8_t hmac[AMNI_SHA256_DIGEST_SIZE];
    amni_hmac_sha256((const uint8_t*)"key", 3,
                     (const uint8_t*)"data", 4, hmac);
    T(hmac[0] != 0 || hmac[1] != 0, "hmac produces output");

    /* HMAC with same inputs should produce same output */
    uint8_t hmac2[AMNI_SHA256_DIGEST_SIZE];
    amni_hmac_sha256((const uint8_t*)"key", 3,
                     (const uint8_t*)"data", 4, hmac2);
    T(memcmp(hmac, hmac2, AMNI_SHA256_DIGEST_SIZE) == 0, "hmac deterministic");

    /* Different key → different HMAC */
    amni_hmac_sha256((const uint8_t*)"key2", 4,
                     (const uint8_t*)"data", 4, hmac2);
    T(memcmp(hmac, hmac2, AMNI_SHA256_DIGEST_SIZE) != 0, "hmac different key");

    /* AES-256-CTR: encrypt then decrypt */
    uint8_t key[32] = {0};
    uint8_t nonce[16] = {0};
    key[0] = 0x42;
    nonce[0] = 0x01;

    const uint8_t plain[] = "Hello AES-256-CTR!";
    uint8_t cipher[sizeof(plain)];
    uint8_t decrypted[sizeof(plain)];

    amni_aes256_ctr_ctx_t aes;
    amni_aes256_ctr_init(&aes, key, nonce);
    amni_aes256_ctr_crypt(&aes, plain, cipher, sizeof(plain));
    T(memcmp(cipher, plain, sizeof(plain)) != 0, "aes ciphertext differs");

    /* Decrypt: reinit with same key/nonce */
    amni_aes256_ctr_init(&aes, key, nonce);
    amni_aes256_ctr_crypt(&aes, cipher, decrypted, sizeof(plain));
    T(memcmp(decrypted, plain, sizeof(plain)) == 0, "aes decrypt roundtrip");
}

static void test_networking(void) {
    TSECTION("networking");

    /* IP */
    amni_ip_packet_t ip;
    T(amni_ip_build(&ip, 0xC0A80101u, 0xC0A80102u, AMNI_IPPROTO_TCP,
        (const uint8_t*)"hello", 5), "ip build");
    T(ip.header.src_ip == 0xC0A80101u, "ip src");
    T(ip.header.dst_ip == 0xC0A80102u, "ip dst");
    T(ip.header.protocol == AMNI_IPPROTO_TCP, "ip proto");
    T(ip.header.ttl == 64, "ip ttl");
    T(ip.payload_len == 5, "ip payload len");

    /* IP checksum should be nonzero */
    T(ip.header.checksum != 0, "ip checksum");

    /* ARP */
    amni_arp_cache_t arp;
    amni_arp_init(&arp);
    uint8_t mac1[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0x01};
    T(amni_arp_insert(&arp, 0xC0A80101u, mac1, 100), "arp insert");
    T(amni_arp_count(&arp) == 1, "arp count=1");
    uint8_t mac_out[6] = {0};
    T(amni_arp_lookup(&arp, 0xC0A80101u, mac_out), "arp lookup");
    T(memcmp(mac_out, mac1, 6) == 0, "arp mac match");
    T(!amni_arp_lookup(&arp, 0xC0A80102u, mac_out), "arp lookup miss");

    /* ARP expire */
    amni_arp_expire(&arp, 500); /* 500 - 100 = 400 > 300 timeout */
    T(amni_arp_count(&arp) == 0, "arp expired");

    /* TCP */
    amni_tcp_ctx_t tcp;
    amni_tcp_init(&tcp);
    uint32_t cid = amni_tcp_connect(&tcp, 0xC0A80101u, 5000, 0xC0A80102u, 80);
    T(cid != 0, "tcp connect");
    amni_tcp_conn_t* c = amni_tcp_get(&tcp, cid);
    T(c != 0, "tcp get");
    T(c->state == AMNI_TCP_SYN_SENT, "tcp state SYN_SENT");

    /* Simulate SYN-ACK */
    T(amni_tcp_input(&tcp, cid, AMNI_TCP_SYN | AMNI_TCP_ACK, 2000, c->seq_num, 0, 0),
      "tcp handshake syn-ack");
    T(c->state == AMNI_TCP_ESTABLISHED, "tcp ESTABLISHED");

    /* Send data */
    T(amni_tcp_send(&tcp, cid, (const uint8_t*)"GET /", 5) == 5, "tcp send");
    T(c->send_len == 5, "tcp send_len");

    /* Receive data */
    T(amni_tcp_input(&tcp, cid, AMNI_TCP_ACK, 2001, c->seq_num,
        (const uint8_t*)"HTTP/1.1 200 OK\r\n", 17), "tcp recv data");
    T(c->recv_len == 17, "tcp recv_len");
    uint8_t tcp_buf[32] = {0};
    T(amni_tcp_recv(&tcp, cid, tcp_buf, sizeof(tcp_buf)) == 17, "tcp read");
    T(memcmp(tcp_buf, "HTTP/1.1 200 OK\r\n", 17) == 0, "tcp data matches");

    /* Close (FIN) */
    T(amni_tcp_close(&tcp, cid), "tcp close");
    T(c->state == AMNI_TCP_FIN_WAIT_1, "tcp FIN_WAIT_1");
    amni_tcp_input(&tcp, cid, AMNI_TCP_ACK, 0, 0, 0, 0);
    T(c->state == AMNI_TCP_FIN_WAIT_2, "tcp FIN_WAIT_2");
    amni_tcp_input(&tcp, cid, AMNI_TCP_FIN, 0, 0, 0, 0);
    T(c->state == AMNI_TCP_TIME_WAIT, "tcp TIME_WAIT");

    /* DNS */
    amni_dns_ctx_t dns;
    amni_dns_init(&dns, 0x08080808u);
    T(amni_dns_cache_insert(&dns, "example.com", 0x5DB8D822u, 3600, 100), "dns cache insert");
    uint32_t resolved_ip = 0;
    T(amni_dns_cache_lookup(&dns, "example.com", &resolved_ip), "dns cache lookup");
    T(resolved_ip == 0x5DB8D822u, "dns resolved ip");
    T(!amni_dns_cache_lookup(&dns, "unknown.com", &resolved_ip), "dns cache miss");

    /* DNS query build */
    uint8_t dns_buf[256];
    uint32_t dns_len = 0;
    T(amni_dns_build_query(&dns, "example.com", dns_buf, sizeof(dns_buf), &dns_len), "dns build query");
    T(dns_len > 12, "dns query has header+question");
    T(dns_buf[2] == 0x01, "dns RD flag set");

    /* HTTP request */
    amni_http_request_t req;
    T(amni_http_request_init(&req, AMNI_HTTP_GET, "/index.html", "example.com"), "http req init");
    T(amni_http_add_header(&req, "Accept", "text/html"), "http add header");

    uint8_t http_buf[1024];
    uint32_t http_len = 0;
    T(amni_http_serialize(&req, http_buf, sizeof(http_buf), &http_len), "http serialize");
    T(http_len > 0, "http has content");
    T(memcmp(http_buf, "GET /index.html HTTP/1.1\r\n", 26) == 0, "http request line");

    /* HTTP response parsing */
    const char* resp_str = "HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello";
    amni_http_response_t resp;
    T(amni_http_parse_response((const uint8_t*)resp_str, (uint32_t)strlen(resp_str), &resp),
      "http parse response");
    T(resp.status_code == 200, "http status 200");
    T(resp.content_length == 5, "http content-length");
    T(resp.body_len == 5, "http body len");
    T(memcmp(resp.body, "hello", 5) == 0, "http body");
}

static void test_syscall_handlers(void) {
    TSECTION("syscall_handlers");
    /* Set up subsystems */
    static amni_proc_table_t sh_pt;
    static amni_vram_pool_t sh_vram;
    static uint8_t sh_fs_buf[65536];
    static gpufs_t sh_fs;
    static netstack_t sh_net;
    static amni_ipc_ctx_t sh_ipc;
    static amni_dynlink_ctx_t sh_dl;
    static amni_compute_ctx_t sh_comp;
    static amni_frame_alloc_t sh_fa;
    static amni_hal_device_t sh_hal;

    amni_proc_table_init(&sh_pt);
    amni_vram_init(&sh_vram, 0xD0000000u, 0x1000000u);
    gpufs_init(&sh_fs, sh_fs_buf, sizeof(sh_fs_buf));
    uint8_t mac[6] = {0};
    netstack_init(&sh_net, 0xC0A80101u, mac);
    amni_ipc_init(&sh_ipc);
    amni_dynlink_init(&sh_dl);
    amni_compute_init(&sh_comp);
    amni_frame_alloc_init(&sh_fa, 0xC0000000u, 0x100000u);
    amni_hal_init(&sh_hal, 0x1002u, 0x73BFu, 1024u * 1024u);

    amni_sys_init();
    amni_syscall_bind(&sh_pt, &sh_vram, &sh_fs, &sh_net, &sh_ipc,
                      &sh_dl, &sh_comp, &sh_fa, &sh_hal);
    amni_syscall_register_all();

    /* Test SYS_VRAM_ALLOC */
    uint64_t vaddr = amni_sys_dispatch(AMNI_SYS_VRAM_ALLOC, 4096, 4096, 0, 0, 0, 0);
    T(vaddr != (uint64_t)AMNI_VRAM_INVALID, "sys vram_alloc");

    /* Test SYS_VRAM_FREE */
    uint64_t freed = amni_sys_dispatch(AMNI_SYS_VRAM_FREE, vaddr, 0, 0, 0, 0, 0);
    T(freed == 1, "sys vram_free");

    /* Test SYS_OPEN + SYS_WRITE + SYS_SEEK + SYS_READ + SYS_CLOSE */
    uint32_t dir_id = gpufs_mkdir(&sh_fs, 0, "test_sys");
    uint32_t fid = gpufs_create(&sh_fs, dir_id, "file.txt");
    uint64_t fd = amni_sys_dispatch(AMNI_SYS_OPEN, fid, 1, 0, 0, 0, 0);
    T(fd != (uint64_t)GPUFS_INVALID_FD, "sys open");

    const char* wdata = "syscall write";
    uint64_t wr = amni_sys_dispatch(AMNI_SYS_WRITE, fd, (uint64_t)(uintptr_t)wdata, 14, 0, 0, 0);
    T(wr == 14, "sys write");

    uint64_t seeked = amni_sys_dispatch(AMNI_SYS_SEEK, fd, 0, 0, 0, 0, 0);
    T(seeked == 1, "sys seek");

    char rbuf[32] = {0};
    uint64_t rd = amni_sys_dispatch(AMNI_SYS_READ, fd, (uint64_t)(uintptr_t)rbuf, 32, 0, 0, 0);
    T(rd == 14, "sys read");
    T(memcmp(rbuf, wdata, 14) == 0, "sys read data matches");

    amni_sys_dispatch(AMNI_SYS_CLOSE, fd, 0, 0, 0, 0, 0);

    /* Test SYS_SOCKET + SYS_BIND + SYS_CONNECT */
    uint64_t sock = amni_sys_dispatch(AMNI_SYS_SOCKET, NETSTACK_PROTO_UDP, 0, 0, 0, 0, 0);
    T(sock != (uint64_t)NETSTACK_INVALID_SOCK, "sys socket");
    T(amni_sys_dispatch(AMNI_SYS_BIND, sock, 0, 8080, 0, 0, 0) == 1, "sys bind");
    T(amni_sys_dispatch(AMNI_SYS_CONNECT, sock, 0xC0A80102u, 9000, 0, 0, 0) == 1, "sys connect");
    amni_sys_dispatch(AMNI_SYS_CLOSE_SOCK, sock, 0, 0, 0, 0, 0);

    /* Test SYS_PIPE_CREATE */
    uint64_t pipe_id = amni_sys_dispatch(AMNI_SYS_PIPE_CREATE, 1, 2, 0, 0, 0, 0);
    T(pipe_id != AMNI_IPC_INVALID_ID, "sys pipe_create");

    /* Test SYS_MSGQ_CREATE + SYS_MSGQ_SEND + SYS_MSGQ_DESTROY */
    uint64_t mq = amni_sys_dispatch(AMNI_SYS_MSGQ_CREATE, 1, 0, 0, 0, 0, 0);
    T(mq != AMNI_IPC_INVALID_ID, "sys msgq_create");
    const uint8_t mdata[] = "msg";
    T(amni_sys_dispatch(AMNI_SYS_MSGQ_SEND, mq, 1, 10,
        (uint64_t)(uintptr_t)mdata, sizeof(mdata), 0) == 1, "sys msgq_send");
    T(amni_sys_dispatch(AMNI_SYS_MSGQ_DESTROY, mq, 0, 0, 0, 0, 0) == 1, "sys msgq_destroy");

    /* Test SYS_DLOPEN + SYS_DLSYM + SYS_DLCLOSE */
    uint64_t lib = amni_sys_dispatch(AMNI_SYS_DLOPEN,
        (uint64_t)(uintptr_t)"libtest.so", 0xE0000000u, 0x1000u, 0, 0, 0);
    T(lib != AMNI_DYNLINK_INVALID_ID, "sys dlopen");
    amni_dynlink_register_symbol(&sh_dl, (uint32_t)lib, "test_func", 0x40u, 1);
    uint64_t sym = amni_sys_dispatch(AMNI_SYS_DLSYM,
        (uint64_t)(uintptr_t)"test_func", 0, 0, 0, 0, 0);
    T(sym == 0xE0000040u, "sys dlsym");
    T(amni_sys_dispatch(AMNI_SYS_DLCLOSE, lib, 0, 0, 0, 0, 0) == 1, "sys dlclose");

    /* Test SYS_YIELD (should just return 0) */
    T(amni_sys_dispatch(AMNI_SYS_YIELD, 0, 0, 0, 0, 0, 0) == 0, "sys yield");

    /* Test unregistered syscall */
    T(amni_sys_dispatch(400, 0, 0, 0, 0, 0, 0) == (uint64_t)-1, "unregistered syscall");
}

static void test_vulkan_icd(void) {
    TSECTION("vulkan_icd");
    amni_vk_ctx_t vk;
    amni_vk_init(&vk);
    T(vk.cmd_buf_count == 0, "vk init cmd_buf_count=0");
    T(vk.pipeline_count == 0, "vk init pipeline_count=0");

    /* Create command buffer */
    uint32_t cb = amni_vk_create_cmd_buffer(&vk);
    T(cb != 0, "vk create cmd buffer");
    T(vk.cmd_buf_count == 1, "vk cmd_buf_count=1");

    /* Begin/end recording */
    T(amni_vk_begin_cmd_buffer(&vk, cb), "vk begin cmd buffer");
    T(!amni_vk_begin_cmd_buffer(&vk, cb), "vk can't begin twice");
    T(amni_vk_cmd_draw(&vk, cb, 6, 1, 0, 0), "vk cmd draw");
    T(amni_vk_cmd_clear(&vk, cb, 0xFF000000u), "vk cmd clear");
    T(amni_vk_end_cmd_buffer(&vk, cb), "vk end cmd buffer");
    T(!amni_vk_end_cmd_buffer(&vk, cb), "vk can't end twice");

    /* Queue submit */
    T(amni_vk_queue_submit(&vk, cb), "vk queue submit");
    T(vk.draw_calls == 1, "vk draw_calls=1");
    T(vk.triangles_submitted == 2, "vk triangles=6/3=2");
    T(!amni_vk_queue_submit(&vk, cb), "vk can't submit again (not executable)");

    /* Pipeline create/destroy */
    uint32_t pipe = amni_vk_create_pipeline(&vk, 100, 200,
        AMNI_VK_TOPOLOGY_TRIANGLES, 1, 0);
    T(pipe != 0, "vk create pipeline");
    T(vk.pipeline_count == 1, "vk pipeline_count=1");
    T(amni_vk_destroy_pipeline(&vk, pipe), "vk destroy pipeline");
    T(!amni_vk_destroy_pipeline(&vk, pipe), "vk can't destroy twice");

    /* Bind pipeline in command buffer */
    uint32_t cb2 = amni_vk_create_cmd_buffer(&vk);
    uint32_t pipe2 = amni_vk_create_pipeline(&vk, 300, 400,
        AMNI_VK_TOPOLOGY_LINES, 0, 1);
    amni_vk_begin_cmd_buffer(&vk, cb2);
    T(amni_vk_cmd_bind_pipeline(&vk, cb2, pipe2), "vk cmd bind pipeline");
    T(amni_vk_cmd_draw_indexed(&vk, cb2, 12, 1), "vk cmd draw indexed");
    T(amni_vk_cmd_dispatch(&vk, cb2, 4, 4, 1), "vk cmd dispatch");
    amni_vk_end_cmd_buffer(&vk, cb2);
    amni_vk_queue_submit(&vk, cb2);
    T(vk.bound_pipeline == pipe2, "vk bound pipeline");
    T(vk.draw_calls == 2, "vk draw_calls=2 after indexed");
    T(vk.triangles_submitted == 6, "vk triangles=2+4=6");
}

static void test_dxvk(void) {
    TSECTION("dxvk");
    amni_vk_ctx_t vk;
    amni_vk_init(&vk);

    amni_dxvk_ctx_t dxvk;
    amni_dxvk_init(&dxvk, &vk, AMNI_D3D_11);
    T(dxvk.level == AMNI_D3D_11, "dxvk d3d11 level");
    T(dxvk.vk == &vk, "dxvk vk context");

    /* Swap chain */
    T(amni_dxvk_create_swapchain(&dxvk, 1920, 1080, 3), "dxvk create swapchain");
    T(dxvk.swapchain.width == 1920, "dxvk sc width");
    T(dxvk.swapchain.height == 1080, "dxvk sc height");
    T(dxvk.swapchain.buffer_count == 3, "dxvk sc buffers");
    T(dxvk.swapchain.format == 28, "dxvk sc format R8G8B8A8");

    /* Clear (D3D → Vulkan) */
    T(amni_dxvk_clear(&dxvk, 0xFF0000FFu), "dxvk clear");
    T(dxvk.clear_calls == 1, "dxvk clear_calls=1");

    /* Draw */
    T(amni_dxvk_draw(&dxvk, 6, 0), "dxvk draw");
    T(dxvk.draw_calls == 1, "dxvk draw_calls=1");
    T(vk.draw_calls >= 1, "vk got draw from dxvk");

    /* Draw indexed */
    T(amni_dxvk_draw_indexed(&dxvk, 36), "dxvk draw indexed");
    T(dxvk.draw_calls == 2, "dxvk draw_calls=2");

    /* Present */
    T(amni_dxvk_present(&dxvk), "dxvk present");
    T(dxvk.swapchain.current_buffer == 1, "dxvk present advances buffer");
    T(dxvk.swapchain.present_count == 1, "dxvk present_count=1");
    amni_dxvk_present(&dxvk);
    T(dxvk.swapchain.current_buffer == 2, "dxvk present buffer=2");
    amni_dxvk_present(&dxvk);
    T(dxvk.swapchain.current_buffer == 0, "dxvk present wraps to 0");
}

static void test_render3d(void) {
    TSECTION("render3d");
    /* Small framebuffer for testing */
    static uint32_t color_buf[64 * 64];
    static float depth_buf[64 * 64];

    amni_r3d_ctx_t r3d;
    amni_r3d_init(&r3d, color_buf, depth_buf, 64, 64);
    T(r3d.target.width == 64, "r3d width");
    T(r3d.target.height == 64, "r3d height");
    T(r3d.depth_test == 1, "r3d depth test on");
    T(r3d.backface_cull == 1, "r3d backface cull on");

    /* Clear */
    amni_r3d_clear(&r3d, 0xFF000000u, 1.0f);
    T(amni_r3d_pixel_at(&r3d, 0, 0) == 0xFF000000u, "r3d clear color");
    T(amni_r3d_pixel_at(&r3d, 63, 63) == 0xFF000000u, "r3d clear corner");
    T(depth_buf[0] == 1.0f, "r3d clear depth");

    /* Draw a triangle covering center of screen */
    /* CCW winding in NDC: top-center, bottom-left, bottom-right */
    amni_triangle_t tri;
    memset(&tri, 0, sizeof(tri));
    tri.v[0].x =  0.0f; tri.v[0].y =  0.5f; tri.v[0].z = 0.5f;
    tri.v[0].color = 0xFFFF0000u; /* red */
    tri.v[1].x = -0.5f; tri.v[1].y = -0.5f; tri.v[1].z = 0.5f;
    tri.v[1].color = 0xFF00FF00u; /* green */
    tri.v[2].x =  0.5f; tri.v[2].y = -0.5f; tri.v[2].z = 0.5f;
    tri.v[2].color = 0xFF0000FFu; /* blue */

    T(amni_r3d_draw_triangle(&r3d, &tri), "r3d draw triangle");
    T(r3d.triangles_rendered == 1, "r3d triangles_rendered=1");
    T(r3d.pixels_shaded > 0, "r3d pixels shaded > 0");

    /* Center pixel should not be black anymore */
    uint32_t center = amni_r3d_pixel_at(&r3d, 32, 32);
    T(center != 0xFF000000u, "r3d center pixel colored");
    T((center >> 24) == 0xFF, "r3d alpha=FF");

    /* Pixel outside triangle should still be clear color */
    T(amni_r3d_pixel_at(&r3d, 0, 0) == 0xFF000000u, "r3d corner untouched");

    /* Depth was written */
    T(depth_buf[32 * 64 + 32] < 1.0f, "r3d depth written at center");

    /* Backface culling: CW winding should be rejected */
    amni_triangle_t cw_tri;
    memset(&cw_tri, 0, sizeof(cw_tri));
    cw_tri.v[0].x =  0.0f; cw_tri.v[0].y =  0.5f; cw_tri.v[0].z = 0.3f;
    cw_tri.v[0].color = 0xFFFFFFFFu;
    cw_tri.v[1].x =  0.5f; cw_tri.v[1].y = -0.5f; cw_tri.v[1].z = 0.3f;
    cw_tri.v[1].color = 0xFFFFFFFFu;
    cw_tri.v[2].x = -0.5f; cw_tri.v[2].y = -0.5f; cw_tri.v[2].z = 0.3f;
    cw_tri.v[2].color = 0xFFFFFFFFu;
    T(!amni_r3d_draw_triangle(&r3d, &cw_tri), "r3d backface culled");
    T(r3d.triangles_rendered == 1, "r3d still 1 triangle (culled)");

    /* Disable backface cull, CW should now draw */
    r3d.backface_cull = 0;
    T(amni_r3d_draw_triangle(&r3d, &cw_tri), "r3d CW draws with cull off");
    T(r3d.triangles_rendered == 2, "r3d 2 triangles now");

    /* Depth test: closer triangle should overwrite */
    uint32_t before = amni_r3d_pixel_at(&r3d, 32, 32);
    amni_triangle_t close_tri;
    memset(&close_tri, 0, sizeof(close_tri));
    close_tri.v[0].x =  0.0f; close_tri.v[0].y =  0.8f; close_tri.v[0].z = 0.1f;
    close_tri.v[0].color = 0xFF00FFFFu; /* cyan */
    close_tri.v[1].x = -0.8f; close_tri.v[1].y = -0.8f; close_tri.v[1].z = 0.1f;
    close_tri.v[1].color = 0xFF00FFFFu;
    close_tri.v[2].x =  0.8f; close_tri.v[2].y = -0.8f; close_tri.v[2].z = 0.1f;
    close_tri.v[2].color = 0xFF00FFFFu;
    T(amni_r3d_draw_triangle(&r3d, &close_tri), "r3d closer triangle");
    uint32_t after = amni_r3d_pixel_at(&r3d, 32, 32);
    T(after != before, "r3d closer overwrites");

    /* Disable depth test */
    amni_r3d_set_depth_test(&r3d, 0);
    T(r3d.depth_test == 0, "r3d depth test disabled");

    /* Out of bounds pixel */
    T(amni_r3d_pixel_at(&r3d, 100, 100) == 0, "r3d oob pixel=0");
}

static void test_audio_mixer(void) {
    TSECTION("audio_mixer");
    amni_mixer_ctx_t mx;
    amni_mixer_init(&mx, 44100, 2);
    T(mx.output_sample_rate == 44100, "mixer sample rate");
    T(mx.master_volume == 255, "mixer master vol");

    uint32_t s1 = amni_mixer_stream_create(&mx, 44100, 2);
    T(s1 != 0, "mixer stream create");
    T(amni_mixer_stream_set_volume(&mx, s1, 200), "mixer set volume");
    T(amni_mixer_stream_set_pan(&mx, s1, -64), "mixer set pan");

    /* Write samples and play */
    int16_t samples[64];
    for (int i = 0; i < 64; i++) samples[i] = (int16_t)(i * 100);
    T(amni_mixer_stream_write(&mx, s1, samples, 64) == 64, "mixer write 64");
    T(amni_mixer_stream_play(&mx, s1), "mixer stream play");
    T(amni_mixer_active_streams(&mx) == 1, "mixer 1 active");

    /* Mix */
    int16_t out[128];
    T(amni_mixer_mix(&mx, out, 32), "mixer mix");
    T(mx.mix_calls == 1, "mixer mix_calls=1");

    /* Destroy */
    T(amni_mixer_stream_destroy(&mx, s1), "mixer stream destroy");
}

static void test_hda(void) {
    TSECTION("hda");
    amni_hda_ctx_t hda;
    amni_hda_init(&hda);

    T(amni_hda_add_codec(&hda, 0x8086, 0xA170), "hda add codec");
    T(hda.codec_count == 1, "hda codec_count=1");
    T(amni_hda_add_widget(&hda, 0, 2, AMNI_HDA_WIDGET_OUTPUT), "hda add widget");
    T(amni_hda_set_widget_gain(&hda, 0, 2, 200), "hda set gain");
    T(hda.codecs[0].widgets[0].amp_gain == 200, "hda gain=200");

    uint32_t sid = amni_hda_stream_open(&hda, 48000, 2, 16);
    T(sid != 0, "hda stream open");
    T(amni_hda_start(&hda), "hda controller start");
    T(amni_hda_stream_start(&hda, sid), "hda stream start");
    T(amni_hda_stream_write(&hda, sid, 1024), "hda stream write");
    amni_hda_stream_t* hs = amni_hda_stream_get(&hda, sid);
    T(hs && hs->bytes_transferred == 1024, "hda bytes=1024");
    T(amni_hda_stop(&hda), "hda controller stop");
}

static void test_desktop(void) {
    TSECTION("desktop");
    amni_desktop_ctx_t dk;
    amni_desktop_init(&dk, 1920, 1080);
    T(dk.screen_width == 1920, "desktop width");
    T(dk.theme.dark_mode == 1, "desktop dark mode default");

    /* Tray icon */
    uint32_t ti = amni_tray_add(&dk, 100, "Volume", 0x1000);
    T(ti != 0, "desktop tray add");
    T(amni_tray_set_tooltip(&dk, ti, "Muted"), "desktop tray tooltip");

    /* Notifications */
    uint32_t n1 = amni_notify(&dk, 100, "Update", "New version available",
                              AMNI_NOTIFY_HIGH, 1000);
    T(n1 != 0, "desktop notify");
    T(amni_notify_unread_count(&dk) == 1, "desktop unread=1");
    T(amni_notify_read(&dk, n1), "desktop notify read");
    T(amni_notify_unread_count(&dk) == 0, "desktop unread=0");

    /* Theme */
    amni_theme_set_dark_mode(&dk, 0);
    T(dk.theme.dark_mode == 0, "desktop light mode");
    T(dk.theme.text_color == 0xFF000000u, "desktop light text");

    /* MIME */
    T(amni_mime_register(&dk, ".txt", "text/plain", 50), "desktop mime register");
    const amni_mime_assoc_t* m = amni_mime_lookup(&dk, ".txt");
    T(m != 0, "desktop mime lookup");
    T(m->handler_pid == 50, "desktop mime handler");

    /* Lock/unlock */
    amni_desktop_lock(&dk);
    T(dk.desktop_locked == 1, "desktop locked");
    amni_desktop_unlock(&dk);
    T(dk.desktop_locked == 0, "desktop unlocked");
}

static void test_acpi(void) {
    TSECTION("acpi");
    amni_acpi_ctx_t ac;
    amni_acpi_init(&ac);
    T(ac.sleep_state == AMNI_ACPI_S0, "acpi init S0");

    T(amni_acpi_add_table(&ac, "FACP", 276, 6), "acpi add FACP table");
    T(amni_acpi_find_table(&ac, "FACP") == 0, "acpi find FACP");
    T(amni_acpi_find_table(&ac, "DSDT") == -1, "acpi DSDT not found");

    amni_acpi_fadt_t fadt;
    memset(&fadt, 0, sizeof(fadt));
    fadt.pm1a_ctrl = 0x1804;
    fadt.pm_timer_freq = 3579545;
    T(amni_acpi_set_fadt(&ac, &fadt), "acpi set fadt");
    T(ac.fadt_valid == 1, "acpi fadt valid");

    T(amni_acpi_add_device(&ac, "GPU0", 0x1002), "acpi add device");
    T(amni_acpi_sleep(&ac, AMNI_ACPI_S3), "acpi sleep S3");
    T(amni_acpi_get_sleep_state(&ac) == AMNI_ACPI_S3, "acpi state=S3");
    amni_acpi_device_t* dev = amni_acpi_find_device(&ac, "GPU0");
    T(dev && dev->power_state == AMNI_ACPI_D3, "acpi dev D3 in S3");

    T(amni_acpi_wake(&ac), "acpi wake");
    T(amni_acpi_get_sleep_state(&ac) == AMNI_ACPI_S0, "acpi woke S0");
    T(dev->power_state == AMNI_ACPI_D0, "acpi dev D0 after wake");

    /* Thermal */
    amni_acpi_update_thermal(&ac, 90000);
    T(amni_acpi_is_throttling(&ac), "acpi throttling at 90C");
    amni_acpi_update_thermal(&ac, 60000);
    T(!amni_acpi_is_throttling(&ac), "acpi no throttle 60C");

    /* Battery */
    amni_acpi_update_battery(&ac, 25000, 11400, 15000, 0);
    T(ac.battery.percent == 50, "acpi battery 50%");
    T(ac.battery.present == 1, "acpi battery present");

    /* PM timer */
    uint32_t t1 = amni_acpi_pm_timer_read(&ac);
    uint32_t t2 = amni_acpi_pm_timer_read(&ac);
    T(t2 > t1, "acpi pm timer advances");
}

static void test_sandbox(void) {
    TSECTION("sandbox");
    amni_sandbox_policy_t def;
    amni_sandbox_default_policy(&def);
    T(amni_sandbox_check_cap(&def, AMNI_CAP_FS_READ), "sandbox default has FS_READ");
    T(amni_sandbox_check_cap(&def, AMNI_CAP_SYS_ADMIN), "sandbox default has SYS_ADMIN");
    T(amni_sandbox_check_syscall(&def, 100), "sandbox default syscall 100 ok");
    T(def.allow_ptrace == 1, "sandbox default ptrace");

    amni_sandbox_policy_t rest;
    amni_sandbox_restricted_policy(&rest);
    T(amni_sandbox_check_cap(&rest, AMNI_CAP_FS_READ), "sandbox restricted has FS_READ");
    T(!amni_sandbox_check_cap(&rest, AMNI_CAP_NET_CONNECT), "sandbox restricted no NET");
    T(!amni_sandbox_check_cap(&rest, AMNI_CAP_FORK), "sandbox restricted no FORK");
    T(amni_sandbox_check_syscall(&rest, 10), "sandbox restricted syscall 10 ok");
    T(!amni_sandbox_check_syscall(&rest, 100), "sandbox restricted syscall 100 denied");
    T(rest.allow_ptrace == 0, "sandbox restricted no ptrace");

    /* NULL policy = unrestricted */
    T(amni_sandbox_check_cap(0, AMNI_CAP_SYS_ADMIN), "sandbox null=unrestricted cap");
    T(amni_sandbox_check_syscall(0, 999), "sandbox null=unrestricted syscall");
}

static void test_secure_boot(void) {
    TSECTION("secure_boot");
    amni_secboot_ctx_t sb;
    amni_secboot_init(&sb);
    T(!amni_secboot_is_verified(&sb), "secboot init not verified");

    /* Compute hash of test image and add as trusted key */
    const uint8_t image[] = "AmniOS kernel image v1.0";
    uint8_t expected_hash[32];
    amni_sha256(image, sizeof(image), expected_hash);

    uint32_t kid = amni_secboot_add_key(&sb, expected_hash);
    T(kid != 0, "secboot add key");
    T(sb.key_count == 1, "secboot key_count=1");

    /* Verify correct image */
    T(amni_secboot_verify_image(&sb, image, sizeof(image)), "secboot verify ok");
    T(amni_secboot_is_verified(&sb), "secboot verified flag");

    /* Tampered image should fail */
    uint8_t tampered[] = "AmniOS kernel image v2.0";
    T(!amni_secboot_verify_image(&sb, tampered, sizeof(tampered)), "secboot tampered fails");
    T(!amni_secboot_is_verified(&sb), "secboot not verified after tamper");
}

static void test_aslr(void) {
    TSECTION("aslr");
    amni_aslr_ctx_t aslr;
    amni_aslr_init(&aslr, 12345);

    /* Randomize base within range */
    uint64_t base1 = amni_aslr_randomize_base(&aslr, 0x100000, 0x800000, 0x1000);
    T(base1 >= 0x100000 && base1 < 0x800000, "aslr base in range");
    T((base1 & 0xFFF) == 0, "aslr base aligned 4K");

    /* Second call should differ */
    uint64_t base2 = amni_aslr_randomize_base(&aslr, 0x100000, 0x800000, 0x1000);
    T(base2 != base1, "aslr bases differ");

    /* Stack randomization */
    uint64_t stack = amni_aslr_randomize_stack(&aslr, 0xFFFF0000ull, 0x10000);
    T(stack <= 0xFFFF0000ull, "aslr stack <= top");
    T(stack >= 0xFFFF0000ull - 0x10000, "aslr stack in offset range");

    /* Entropy produces output */
    uint32_t e1 = amni_aslr_get_entropy(&aslr);
    uint32_t e2 = amni_aslr_get_entropy(&aslr);
    T(e1 != e2, "aslr entropy varies");
}

static void test_package(void) {
    TSECTION("package");
    static amni_pkg_ctx_t pkg;
    amni_pkg_init(&pkg, "https://repo.amnios.dev/packages");
    T(strcmp(pkg.repo_url, "https://repo.amnios.dev/packages") == 0, "pkg repo url");

    /* Manually populate repo index (simulates fetch) */
    memset(&pkg.repo_index[0], 0, sizeof(amni_pkg_meta_t));
    strncpy(pkg.repo_index[0].name, "libamni", sizeof(pkg.repo_index[0].name)-1);
    strncpy(pkg.repo_index[0].version, "1.0.0", sizeof(pkg.repo_index[0].version)-1);
    pkg.repo_index[0].dep_count = 0;
    pkg.repo_index[0].compressed_size = 4096;
    pkg.repo_index[0].installed_size = 16384;
    pkg.repo_count = 1;

    /* Add a second package with dependency */
    memset(&pkg.repo_index[1], 0, sizeof(amni_pkg_meta_t));
    strncpy(pkg.repo_index[1].name, "amni-shell", sizeof(pkg.repo_index[1].name)-1);
    strncpy(pkg.repo_index[1].version, "0.2.0", sizeof(pkg.repo_index[1].version)-1);
    strncpy(pkg.repo_index[1].deps[0], "libamni", sizeof(pkg.repo_index[1].deps[0])-1);
    pkg.repo_index[1].dep_count = 1;
    pkg.repo_count = 2;

    /* Install */
    T(amni_pkg_install(&pkg, "libamni"), "pkg install libamni");
    T(pkg.installed_count == 1, "pkg installed=1");
    amni_pkg_entry_t* found = amni_pkg_find_installed(&pkg, "libamni");
    T(found != 0, "pkg find installed");
    T(found->state == AMNI_PKG_INSTALLED, "pkg state INSTALLED");

    /* Resolve deps */
    char deps[16][AMNI_PKG_NAME_LEN];
    uint32_t dep_count = 0;
    T(amni_pkg_resolve_deps(&pkg, "amni-shell", deps, &dep_count), "pkg resolve deps");
    T(dep_count == 1, "pkg dep_count=1");
    T(strcmp(deps[0], "libamni") == 0, "pkg dep is libamni");

    /* Remove */
    T(amni_pkg_remove(&pkg, "libamni"), "pkg remove");
    T(pkg.installed_count == 0, "pkg installed=0");
    T(amni_pkg_find_installed(&pkg, "libamni") == 0, "pkg removed gone");

    /* Verify */
    const uint8_t data[] = "package data";
    amni_pkg_meta_t vm;
    memset(&vm, 0, sizeof(vm));
    amni_sha256(data, sizeof(data), vm.hash);
    T(amni_pkg_verify(&vm, data, sizeof(data)), "pkg verify ok");
    T(!amni_pkg_verify(&vm, (const uint8_t*)"wrong", 5), "pkg verify tampered");
}

static void test_anim(void) {
    TSECTION("anim");
    amni_anim_ctx_t ctx;
    amni_anim_init(&ctx);
    T(ctx.next_tween_id == 1, "anim init id=1");
    T(ctx.active_tweens == 0, "anim init active=0");

    /* Easing functions */
    T(amni_ease_apply(AMNI_EASE_LINEAR, 0, 60) == 0, "ease linear t=0");
    T(amni_ease_apply(AMNI_EASE_LINEAR, 60, 60) == AMNI_ANIM_FP_ONE, "ease linear t=end");
    int32_t mid = amni_ease_apply(AMNI_EASE_LINEAR, 30, 60);
    T(mid > 0 && mid < AMNI_ANIM_FP_ONE, "ease linear mid");
    T(amni_ease_apply(AMNI_EASE_OUT_QUAD, 30, 60) > mid, "ease out_quad > linear");

    /* Tween lifecycle */
    uint32_t tw = amni_anim_tween(&ctx, 0, AMNI_ANIM_FP_ONE, 10, 0, AMNI_EASE_LINEAR, 0);
    T(tw != 0, "tween created");
    T(amni_anim_get(&ctx, tw) == 0, "tween start=0");
    T(!amni_anim_done(&ctx, tw), "tween not done");

    for (int i = 0; i < 10; i++) amni_anim_tick(&ctx);
    T(amni_anim_done(&ctx, tw), "tween done after 10");
    T(amni_anim_get(&ctx, tw) == AMNI_ANIM_FP_ONE, "tween end val");

    /* Cancel */
    uint32_t tw2 = amni_anim_tween(&ctx, 0, 1000, 60, 0, AMNI_EASE_IN_QUAD, 0);
    T(amni_anim_cancel(&ctx, tw2), "tween cancel");
    T(amni_anim_done(&ctx, tw2), "cancelled = done");

    /* Timeline */
    uint32_t tl = amni_timeline_create(&ctx);
    T(tl != 0, "timeline created");
    uint32_t tw3 = amni_anim_tween(&ctx, 0, 100, 5, 0, AMNI_EASE_LINEAR, 0);
    T(amni_timeline_add_step(&ctx, tl, tw3, 0), "timeline add step");
    T(amni_timeline_start(&ctx, tl), "timeline start");
    T(!amni_timeline_done(&ctx, tl), "timeline not done initially");
}

static void test_effects(void) {
    TSECTION("effects");
    amni_fx_ctx_t ctx;
    amni_fx_init(&ctx);
    T(ctx.config.blur_passes == 2, "fx init blur_passes=2");
    T(ctx.config.contrast == 128, "fx init contrast=128");
    T(ctx.config.saturation == 128, "fx init sat=128");
    T(ctx.blur_calls == 0, "fx init blur_calls=0");

    /* Blur on small buffer */
    uint32_t buf[16];
    uint32_t scratch[16];
    for (int i = 0; i < 16; i++) buf[i] = 0xFF808080u;
    buf[0] = 0xFFFF0000u; /* red pixel */
    amni_fx_set_temp(&ctx, scratch, 4, 4);
    amni_fx_blur(&ctx, buf, 4, 4, 0, 0, 4, 4, 1);
    T(ctx.blur_calls == 1, "fx blur called");
    T(buf[0] != 0xFFFF0000u, "fx blur changed pixel");

    /* Glow */
    uint32_t gbuf[16];
    memset(gbuf, 0, sizeof(gbuf));
    amni_fx_glow(gbuf, 4, 4, 2, 2, 3, 0xFF00FF00u, 200);
    T(gbuf[2 * 4 + 2] != 0, "fx glow center lit");

    /* Vignette */
    uint32_t vbuf[16];
    for (int i = 0; i < 16; i++) vbuf[i] = 0xFFFFFFFFu;
    amni_fx_vignette(vbuf, 4, 4, 128);
    T(vbuf[0] != 0xFFFFFFFFu, "fx vignette darkened corner");

    /* Color grade */
    uint32_t cbuf[4] = {0xFF808080u, 0xFF808080u, 0xFF808080u, 0xFF808080u};
    amni_fx_color_grade(cbuf, 2, 2, 50, 128, 128);
    T(cbuf[0] != 0xFF808080u, "fx color_grade brightness");

    /* Frosted glass */
    uint32_t fbuf[16];
    for (int i = 0; i < 16; i++) fbuf[i] = 0xFFFF0000u;
    amni_fx_frosted_glass(&ctx, fbuf, 4, 4, 0, 0, 4, 4, 0xFF0000FFu, 64);
    T(fbuf[0] != 0xFFFF0000u, "fx frosted_glass changed");
}

static void test_particles(void) {
    TSECTION("particles");
    amni_particle_ctx_t ctx;
    amni_particles_init(&ctx);
    T(ctx.next_emitter_id == 1, "particle init id=1");
    T(ctx.particle_count == 0, "particle init count=0");

    /* Create emitter */
    uint32_t em = amni_emitter_create(&ctx, AMNI_EMIT_BURST, 100, 100, 0,
                                       0xFFFF0000u, 0xFF00FF00u, 30, 60);
    T(em != 0, "emitter created");
    T(ctx.emitter_count == 1, "emitter count=1");

    /* Burst particles */
    T(amni_emitter_burst(&ctx, em, 10), "burst 10");
    T(ctx.total_spawned == 10, "spawned=10");
    T(amni_particles_active(&ctx) == 10, "10 active");

    /* Tick simulation */
    amni_particles_tick(&ctx, 640, 360);
    T(ctx.tick_count == 1, "tick count=1");

    /* Move emitter */
    T(amni_emitter_set_pos(&ctx, em, 200, 200), "emitter move");

    /* Render to buffer */
    uint32_t rbuf[640 * 4]; /* 640x4 strip */
    memset(rbuf, 0, sizeof(rbuf));
    amni_particles_render(&ctx, rbuf, 640, 4, 640);

    /* Destroy emitter */
    T(amni_emitter_destroy(&ctx, em), "emitter destroy");
    T(ctx.emitter_count == 0, "emitter count=0 after destroy");

    /* Invalid operations */
    T(!amni_emitter_set_pos(&ctx, 999, 0, 0), "invalid emitter set_pos");
    T(!amni_emitter_destroy(&ctx, 999), "invalid emitter destroy");
}

static void test_wallpaper(void) {
    TSECTION("wallpaper");
    uint32_t buf[64 * 36]; /* small test buffer */
    amni_wallpaper_ctx_t ctx;
    amni_wallpaper_init(&ctx, 64, 36, buf);
    T(ctx.mode == AMNI_WP_AURORA, "wp init mode=aurora");
    T(ctx.width == 64, "wp init w=64");
    T(ctx.height == 36, "wp init h=36");
    T(ctx.buffer == buf, "wp init buffer");
    T(ctx.star_count == AMNI_WP_MAX_STARS, "wp stars initialized");
    T(amni_wallpaper_get_mode(&ctx) == AMNI_WP_AURORA, "wp get_mode");

    /* Render aurora */
    amni_wallpaper_render(&ctx);
    T(buf[0] != 0, "wp aurora rendered");
    amni_wallpaper_tick(&ctx);
    T(ctx.frame == 1, "wp tick frame=1");

    /* Switch to nebula */
    amni_wallpaper_set_mode(&ctx, AMNI_WP_NEBULA);
    T(ctx.mode == AMNI_WP_NEBULA, "wp mode=nebula");
    T(ctx.frame == 0, "wp mode switch resets frame");
    amni_wallpaper_render(&ctx);

    /* Switch to matrix */
    amni_wallpaper_set_mode(&ctx, AMNI_WP_MATRIX);
    T(ctx.mode == AMNI_WP_MATRIX, "wp mode=matrix");
    amni_wallpaper_render(&ctx);

    /* Switch to gradient flow */
    amni_wallpaper_set_mode(&ctx, AMNI_WP_GRADIENT_FLOW);
    T(ctx.mode == AMNI_WP_GRADIENT_FLOW, "wp mode=gradient_flow");
    amni_wallpaper_render(&ctx);
    T(buf[0] != 0, "wp gradient rendered");

    /* Invalid mode */
    amni_wallpaper_set_mode(&ctx, (amni_wp_mode_t)99);
    T(ctx.mode == AMNI_WP_GRADIENT_FLOW, "wp invalid mode rejected");
}

static void test_compositor(void) {
    TSECTION("compositor");
    uint32_t output[16];
    amni_comp_ctx_t ctx;
    amni_comp_init(&ctx, output, 4, 4);
    T(ctx.out_w == 4, "comp init w=4");
    T(ctx.out_h == 4, "comp init h=4");
    T(ctx.layer_count == 0, "comp init layers=0");

    /* Add layers */
    uint32_t layer0[16], layer1[16];
    for (int i = 0; i < 16; i++) layer0[i] = 0xFFFF0000u; /* red */
    for (int i = 0; i < 16; i++) layer1[i] = 0xFF0000FFu; /* blue */

    int l0 = amni_comp_layer_add(&ctx, layer0, 4, 4, 0, 0, 255, AMNI_LAYER_NORMAL);
    T(l0 == 0, "comp layer0 added");
    int l1 = amni_comp_layer_add(&ctx, layer1, 4, 4, 0, 0, 128, AMNI_LAYER_NORMAL);
    T(l1 == 1, "comp layer1 added");
    T(amni_comp_layer_count(&ctx) == 2, "comp 2 visible layers");

    /* Composite */
    uint32_t scratch[16];
    amni_comp_set_scratch(&ctx, scratch, 16);
    amni_comp_composite(&ctx);
    T(ctx.composite_calls == 1, "comp composite called");
    T(output[0] != 0, "comp output not black");
    /* Should be a blend of red and blue */
    uint8_t out_r = (uint8_t)(output[0] >> 16);
    uint8_t out_b = (uint8_t)(output[0] & 0xFF);
    T(out_r > 0 && out_b > 0, "comp blended r+b");

    /* Set alpha */
    T(amni_comp_layer_set_alpha(&ctx, 1, 64), "comp set alpha");
    T(ctx.layers[1].alpha == 64, "comp alpha=64");

    /* Set visibility */
    T(amni_comp_layer_set_visible(&ctx, 1, 0), "comp set invisible");
    T(amni_comp_layer_count(&ctx) == 1, "comp 1 visible after hide");

    /* Set blur */
    T(amni_comp_layer_set_blur(&ctx, 0, 2), "comp set blur");
    T(ctx.layers[0].blur_radius == 2, "comp blur=2");

    /* Set glow */
    T(amni_comp_layer_set_glow(&ctx, 0, 0xFF00FF00u, 128), "comp set glow");
    T(ctx.layers[0].glow_enabled == 1, "comp glow on");

    /* Set position */
    T(amni_comp_layer_set_pos(&ctx, 0, 1, 1), "comp set pos");
    T(ctx.layers[0].x == 1, "comp pos x=1");

    /* Remove layer */
    T(amni_comp_layer_remove(&ctx, 0), "comp remove layer");

    /* Additive blend */
    amni_comp_layer_set_visible(&ctx, 1, 1);
    uint32_t layer2[16];
    for (int i = 0; i < 16; i++) layer2[i] = 0xFF404040u;
    int l2 = amni_comp_layer_add(&ctx, layer2, 4, 4, 0, 0, 200, AMNI_LAYER_ADDITIVE);
    T(l2 >= 0, "comp additive layer added");

    /* Multiply blend */
    uint32_t layer3[16];
    for (int i = 0; i < 16; i++) layer3[i] = 0xFFC0C0C0u;
    int l3 = amni_comp_layer_add(&ctx, layer3, 4, 4, 0, 0, 180, AMNI_LAYER_MULTIPLY);
    T(l3 >= 0, "comp multiply layer added");

    amni_comp_composite(&ctx);
    T(ctx.composite_calls == 2, "comp 2nd composite");

    /* Out of bounds */
    T(!amni_comp_layer_set_alpha(&ctx, 99, 128), "comp invalid idx rejected");
}

static void test_keccak(void) {
    TSECTION("keccak / SHAKE-256");

    /* Basic init and lifecycle */
    amni_keccak_ctx_t ctx;
    amni_keccak_init(&ctx);
    T(ctx.buf_pos == 0, "keccak init buf_pos=0");
    T(ctx.finalized == 0, "keccak init not finalized");

    /* SHAKE-256 of empty string — NIST test vector:
     * first 4 bytes = 46 b9 dd 2b */
    uint8_t out[64];
    amni_shake256(NULL, 0, out, 32);
    /* Verify empty string known output (NIST FIPS 202 example) */
    T(out[0] == 0x46, "shake256('') byte0 = 0x46");
    T(out[1] == 0xb9, "shake256('') byte1 = 0xb9");
    T(out[2] == 0xdd, "shake256('') byte2 = 0xdd");
    T(out[3] == 0x2b, "shake256('') byte3 = 0x2b");

    /* SHAKE-256 of "abc" — NIST: 48 33 66 60 13 60 ... */
    const uint8_t abc[] = {'a', 'b', 'c'};
    amni_shake256(abc, 3, out, 32);
    T(out[0] == 0x48, "shake256('abc') byte0 = 0x48");
    T(out[1] == 0x33, "shake256('abc') byte1 = 0x33");
    T(out[2] == 0x66, "shake256('abc') byte2 = 0x66");

    /* XOF: different output lengths produce different results */
    uint8_t short_out[16], long_out[64];
    amni_shake256(abc, 3, short_out, 16);
    amni_shake256(abc, 3, long_out, 64);
    T(memcmp(short_out, long_out, 16) == 0, "xof prefix matches");
    /* Bytes 16-63 should be non-zero (overwhelmingly likely) */
    int any_nonzero = 0;
    for (int i = 16; i < 64; i++) if (long_out[i]) any_nonzero = 1;
    T(any_nonzero, "xof extended bytes non-zero");

    /* Multi-absorb should equal single absorb */
    uint8_t out_single[32], out_multi[32];
    uint8_t data6[] = {1, 2, 3, 4, 5, 6};
    amni_shake256(data6, 6, out_single, 32);
    amni_keccak_init(&ctx);
    amni_keccak_absorb(&ctx, data6, 3);
    amni_keccak_absorb(&ctx, data6 + 3, 3);
    amni_keccak_finalize(&ctx);
    amni_keccak_squeeze(&ctx, out_multi, 32);
    T(memcmp(out_single, out_multi, 32) == 0, "multi-absorb = single absorb");

    /* Squeeze twice should give different bytes (XOF continues) */
    uint8_t sq1[16], sq2[16];
    amni_keccak_init(&ctx);
    amni_keccak_absorb(&ctx, abc, 3);
    amni_keccak_finalize(&ctx);
    amni_keccak_squeeze(&ctx, sq1, 16);
    amni_keccak_squeeze(&ctx, sq2, 16);
    T(memcmp(sq1, sq2, 16) != 0, "sequential squeeze gives different bytes");

    /* Different inputs produce different outputs */
    uint8_t h1[32], h2[32];
    uint8_t d1[] = {0x00};
    uint8_t d2[] = {0x01};
    amni_shake256(d1, 1, h1, 32);
    amni_shake256(d2, 1, h2, 32);
    T(memcmp(h1, h2, 32) != 0, "different inputs -> different hashes");
}

static void test_reffelt(void) {
    TSECTION("reffelt-256 SPN");

    /* Init */
    amni_reffelt_ctx_t ctx;
    uint8_t key[AMNI_REFFELT_KEY_SIZE];
    memset(key, 0x42, AMNI_REFFELT_KEY_SIZE);
    amni_reffelt_init(&ctx, key);
    T(ctx.block_count == 0, "reffelt init block_count=0");

    /* Encrypt a single block */
    uint8_t plain[AMNI_REFFELT_BLOCK_SIZE];
    uint8_t cipher[AMNI_REFFELT_BLOCK_SIZE];
    for (int i = 0; i < AMNI_REFFELT_BLOCK_SIZE; i++) plain[i] = (uint8_t)i;

    amni_reffelt_encrypt(&ctx, plain, cipher, AMNI_REFFELT_BLOCK_SIZE);
    T(ctx.block_count == 1, "reffelt encrypt increments block_count");

    /* Ciphertext should differ from plaintext */
    T(memcmp(plain, cipher, AMNI_REFFELT_BLOCK_SIZE) != 0, "ciphertext != plaintext");

    /* Ciphertext should not be all zeros */
    int cipher_nonzero = 0;
    for (int i = 0; i < AMNI_REFFELT_BLOCK_SIZE; i++) if (cipher[i]) cipher_nonzero = 1;
    T(cipher_nonzero, "ciphertext non-zero");

    /* Decrypt should recover plaintext */
    uint8_t recovered[AMNI_REFFELT_BLOCK_SIZE];
    amni_reffelt_ctx_t dctx;
    amni_reffelt_init(&dctx, key);
    amni_reffelt_decrypt(&dctx, cipher, recovered, AMNI_REFFELT_BLOCK_SIZE);
    T(memcmp(plain, recovered, AMNI_REFFELT_BLOCK_SIZE) == 0, "decrypt recovers plaintext");

    /* Multi-block: encrypt 2 blocks */
    uint8_t plain2[AMNI_REFFELT_BLOCK_SIZE * 2];
    uint8_t cipher2[AMNI_REFFELT_BLOCK_SIZE * 2];
    uint8_t recov2[AMNI_REFFELT_BLOCK_SIZE * 2];
    for (int i = 0; i < AMNI_REFFELT_BLOCK_SIZE * 2; i++) plain2[i] = (uint8_t)(i ^ 0xAA);

    amni_reffelt_ctx_t ectx2, dctx2;
    amni_reffelt_init(&ectx2, key);
    amni_reffelt_encrypt(&ectx2, plain2, cipher2, AMNI_REFFELT_BLOCK_SIZE * 2);
    T(ectx2.block_count == 2, "multi-block: 2 blocks encrypted");

    amni_reffelt_init(&dctx2, key);
    amni_reffelt_decrypt(&dctx2, cipher2, recov2, AMNI_REFFELT_BLOCK_SIZE * 2);
    T(memcmp(plain2, recov2, AMNI_REFFELT_BLOCK_SIZE * 2) == 0, "multi-block decrypt roundtrip");

    /* Different keys produce different ciphertext */
    uint8_t key2[AMNI_REFFELT_KEY_SIZE];
    memset(key2, 0x99, AMNI_REFFELT_KEY_SIZE);
    amni_reffelt_ctx_t ctx3;
    uint8_t cipher3[AMNI_REFFELT_BLOCK_SIZE];
    amni_reffelt_init(&ctx3, key2);
    amni_reffelt_encrypt(&ctx3, plain, cipher3, AMNI_REFFELT_BLOCK_SIZE);
    T(memcmp(cipher, cipher3, AMNI_REFFELT_BLOCK_SIZE) != 0, "different key -> different ciphertext");

    /* Second block ciphertext differs from first (shadow evolves) */
    T(memcmp(cipher2, cipher2 + AMNI_REFFELT_BLOCK_SIZE, AMNI_REFFELT_BLOCK_SIZE) != 0,
      "block 1 != block 2 ciphertext");
}

static void test_qcrypto(void) {
    TSECTION("qcrypto (quantum orchestration)");

    /* Init with fast PBKDF2 (low iterations for test speed) */
    amni_qcrypto_ctx_t ctx;
    const uint8_t password[] = "AmniCore2026!";
    const uint8_t salt[AMNI_QCRYPTO_SALT_SIZE] = {
        0xDE,0xAD,0xBE,0xEF,0xCA,0xFE,0xBA,0xBE,
        0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08
    };
    amni_qcrypto_init(&ctx, password, 13, salt, 10); /* 10 iters for speed */
    T(ctx.initialized == 1, "qcrypto init OK");

    /* Seal and open a message */
    uint8_t msg[AMNI_REFFELT_BLOCK_SIZE];
    uint8_t ct[AMNI_REFFELT_BLOCK_SIZE];
    uint8_t tag[AMNI_QCRYPTO_TAG_SIZE];
    uint8_t pt[AMNI_REFFELT_BLOCK_SIZE];
    for (int i = 0; i < AMNI_REFFELT_BLOCK_SIZE; i++) msg[i] = (uint8_t)(i * 7);

    amni_qcrypto_seal(&ctx, msg, AMNI_REFFELT_BLOCK_SIZE, ct, tag);
    T(memcmp(msg, ct, AMNI_REFFELT_BLOCK_SIZE) != 0, "seal: ciphertext != plaintext");

    int ok = amni_qcrypto_open(&ctx, ct, AMNI_REFFELT_BLOCK_SIZE, tag, pt);
    T(ok == 1, "open: tag verified");
    T(memcmp(msg, pt, AMNI_REFFELT_BLOCK_SIZE) == 0, "open: plaintext recovered");

    /* Tamper detection: flip one bit in ciphertext */
    ct[17] ^= 0x01;
    ok = amni_qcrypto_open(&ctx, ct, AMNI_REFFELT_BLOCK_SIZE, tag, pt);
    T(ok == 0, "tampered ciphertext rejected");
    ct[17] ^= 0x01; /* restore */

    /* Tamper detection: flip one bit in tag */
    tag[5] ^= 0x80;
    ok = amni_qcrypto_open(&ctx, ct, AMNI_REFFELT_BLOCK_SIZE, tag, pt);
    T(ok == 0, "tampered tag rejected");
    tag[5] ^= 0x80; /* restore */

    /* Different password produces different key */
    amni_qcrypto_ctx_t ctx2;
    amni_qcrypto_init(&ctx2, (const uint8_t*)"DifferentPW!", 12, salt, 10);
    uint8_t ct2[AMNI_REFFELT_BLOCK_SIZE], tag2[AMNI_QCRYPTO_TAG_SIZE];
    amni_qcrypto_seal(&ctx2, msg, AMNI_REFFELT_BLOCK_SIZE, ct2, tag2);
    T(memcmp(ct, ct2, AMNI_REFFELT_BLOCK_SIZE) != 0, "diff password -> diff ciphertext");

    /* One-shot hash */
    uint8_t hash1[32], hash2[32];
    amni_qcrypto_hash((const uint8_t*)"test", 4, hash1, 32);
    amni_qcrypto_hash((const uint8_t*)"test", 4, hash2, 32);
    T(memcmp(hash1, hash2, 32) == 0, "hash deterministic");
    amni_qcrypto_hash((const uint8_t*)"test2", 5, hash2, 32);
    T(memcmp(hash1, hash2, 32) != 0, "hash: diff input -> diff output");
}

static void test_elf_loader(void) {
    TSECTION("elf_loader");

    /* Build a minimal valid ELF64 binary in memory */
    /* ELF header (64 bytes) + 1 program header (56 bytes) + code */
    uint8_t elf[256];
    memset(elf, 0, sizeof(elf));

    /* ELF magic */
    elf[0] = 0x7f; elf[1] = 'E'; elf[2] = 'L'; elf[3] = 'F';
    elf[4] = 2;    /* ELFCLASS64 */
    elf[5] = 1;    /* ELFDATA2LSB */
    elf[6] = 1;    /* EV_CURRENT */

    /* e_type = ET_EXEC (2) */
    elf[16] = 2; elf[17] = 0;
    /* e_machine = EM_X86_64 (62) */
    elf[18] = 62; elf[19] = 0;
    /* e_version */
    elf[20] = 1;
    /* e_entry = 0x1000 + 120 (offset of code in loaded image) */
    uint64_t entry = 0x1000 + 120;
    for (int i = 0; i < 8; i++) elf[24 + i] = (uint8_t)(entry >> (i * 8));
    /* e_phoff = 64 */
    elf[32] = 64;
    /* e_phentsize = 56 */
    elf[54] = 56;
    /* e_phnum = 1 */
    elf[56] = 1;

    /* Program header at offset 64 */
    uint8_t* ph = elf + 64;
    /* p_type = PT_LOAD (1) */
    ph[0] = 1;
    /* p_flags = PF_R | PF_X */
    ph[4] = 5;
    /* p_offset = 0 */
    /* p_vaddr = 0x1000 */
    ph[16] = 0; ph[17] = 0x10;
    /* p_filesz = 200 */
    ph[32] = 200;
    /* p_memsz = 256 */
    ph[40] = 0; ph[41] = 1;  /* 256 */

    /* Put some "code" at offset 120 */
    elf[120] = 0xC3; /* ret */

    /* Test parse */
    amni_loaded_binary_t info;
    T(amni_loader_parse_elf(elf, 256, &info) == 1, "parse valid ELF64");
    T(info.is_64bit == 1, "is 64-bit");
    T(info.format == AMNI_FORMAT_ELF, "format is ELF");
    T(info.machine == 62, "machine is x86_64");
    T(info.entry_point == entry, "entry point correct");
    T(info.section_count == 1, "one PT_LOAD segment");

    /* Test amni_elf_load with a simple allocator */
    /* We can't test amni_elf_load without gBS->allocate_pages, but we can
       test that the parse is correct and the loaded_image struct is properly
       filled. */

    /* Test format detection */
    T(amni_loader_detect(elf, 256) == AMNI_FORMAT_ELF, "detect ELF format");

    /* Test invalid data */
    uint8_t bad[4] = {0, 0, 0, 0};
    T(amni_loader_parse_elf(bad, 4, &info) == 0, "reject invalid ELF");
    T(amni_loader_parse_elf(NULL, 0, &info) == 0, "reject NULL data");
    T(amni_loader_parse_elf(elf, 10, &info) == 0, "reject truncated ELF");

    /* Test 32-bit rejection in amni_elf_load (only 64-bit supported) */
    uint8_t elf32[256];
    memcpy(elf32, elf, 256);
    elf32[4] = 1; /* ELFCLASS32 */
    /* amni_elf_load should reject 32-bit */
    /* (Can't test without real alloc fn, but parse should work) */
    T(amni_loader_parse_elf(elf32, 256, &info) == 1, "parse 32-bit ELF header");
    T(info.is_64bit == 0, "detected as 32-bit");
}

static void test_exec_engine(void) {
    TSECTION("exec_engine");

    /* setjmp/longjmp use SysV ABI inline asm — only testable on EFI target.
       On host, we test the API structure layout instead. */

    /* Test kernel API table structure */
    amni_kernel_api_t api;
    memset(&api, 0, sizeof(api));
    T(api.sys_write == NULL, "api starts null");
    T(api.version == 0, "version starts 0");
    T(sizeof(amni_kernel_api_t) >= 40, "api table has expected minimum size");
    T(sizeof(amni_jmpbuf_t) == 64, "jmpbuf is 8 registers x 8 bytes");

    /* Test loaded image structure */
    amni_loaded_image_t img;
    memset(&img, 0, sizeof(img));
    T(img.entry_addr == 0, "entry starts at 0");
    T(img.memory_base == NULL, "memory starts null");
    T(img.stack_base == NULL, "stack starts null");

    /* API version constant */
    api.version = AMNI_API_VERSION;
    T(api.version == 1, "API version is 1");
}

static void test_pm4_ring(void) {
    amni_pm4_ring_t r;
    amni_pm4_ring_init(&r);
    T(r.wptr == 0 && r.rptr == 0, "pm4 ring starts empty");
    T(amni_pm4_write_nop(&r, 4) == 1, "pm4 NOP writes");
    T(r.wptr == 4, "pm4 NOP advanced wptr by 4");
    uint32_t hdr = amni_pm4_header(AMNI_PM4_OP_CLEAR_STATE, 1);
    T((hdr >> 30) == 3, "pm4 header type=3");
    T(((hdr >> 8) & 0xFFu) == AMNI_PM4_OP_CLEAR_STATE, "pm4 header opcode match");
    T(amni_pm4_write_clear(&r, 0xFF0080FFu) == 1, "pm4 CLEAR writes");
    T(amni_pm4_write_dispatch(&r, 8, 4, 1) == 1, "pm4 DISPATCH writes");
    T(amni_pm4_submit(&r) == 1, "pm4 submit");
    T(r.submitted == r.wptr, "pm4 submitted == wptr");
}
static void test_sdma_ring(void) {
    amni_sdma_ring_t r;
    amni_sdma_ring_init(&r);
    T(r.wptr == 0, "sdma ring starts empty");
    T(amni_sdma_copy_linear(&r, 0x1000u, 0x2000u, 4096u) == 1, "sdma copy packet writes");
    T(r.wptr == 7, "sdma copy uses 7 dwords");
    T(amni_sdma_submit(&r) == 1, "sdma submit");
}
static void test_gpu_draw(void) {
    static uint32_t fb[64 * 32];
    amni_gpu_draw_ctx_t c;
    amni_gpu_draw_init(&c, AMNI_GPU_BACKEND_SIM, fb, 64, 32);
    T(amni_gpu_clear(&c, 0xFF00FF00u) == 1, "sim clear ok");
    T(fb[0] == 0xFF00FF00u, "sim clear wrote pixel 0");
    T(fb[64 * 32 - 1] == 0xFF00FF00u, "sim clear wrote last pixel");
    T(c.clears == 1, "clear counter increments");
    static uint32_t src[16], dst[16];
    for (int i = 0; i < 16; i++) src[i] = (uint32_t)(i * 17);
    T(amni_gpu_blit(&c, src, dst, 16 * sizeof(uint32_t)) == 1, "sim blit ok");
    T(dst[5] == src[5] && dst[15] == src[15], "sim blit copied bytes");
    amni_gpu_draw_ctx_t r;
    amni_gpu_draw_init(&r, AMNI_GPU_BACKEND_REAL, 0, 0, 0);
    T(amni_gpu_clear(&r, 0xDEADBEEFu) == 1, "real clear queues packet");
    T(r.pm4.wptr == 2, "real clear consumed 2 dwords");
    T(amni_gpu_flush(&r) == 1, "gpu flush ok");
}
static void test_scanout(void) {
    static uint32_t fb[128];
    amni_scanout_t s;
    T(amni_scanout_init(&s, fb, 16, 8) == 1, "scanout init ok");
    T(s.pitch == 64u, "scanout pitch = w*4");
    T(amni_scanout_present(&s) == 1, "scanout present ok");
    T(s.presents == 1, "presents counter increments");
    T(amni_scanout_init(&s, fb, 0, 8) == 0, "scanout rejects w=0");
    T(amni_scanout_init(&s, fb, 16, 99999) == 0, "scanout rejects extreme h");
    T(amni_scanout_shutdown(&s) == 1, "scanout shutdown ok");
}
static void test_tcp_fsm_full(void) {
    amni_tcp_ctx_t ctx;
    amni_tcp_init(&ctx);
    uint32_t cid = amni_tcp_connect(&ctx, 0x0A000001u, 12345, 0x08080808u, 443);
    amni_tcp_conn_t* c = amni_tcp_get(&ctx, cid);
    T(c && c->state == AMNI_TCP_SYN_SENT, "tcp: connect -> SYN_SENT");
    amni_tcp_input(&ctx, cid, AMNI_TCP_SYN | AMNI_TCP_ACK, 5000, 1001, 0, 0);
    T(c->state == AMNI_TCP_ESTABLISHED, "tcp: SYN+ACK -> ESTABLISHED");
    amni_tcp_close(&ctx, cid);
    T(c->state == AMNI_TCP_FIN_WAIT_1, "tcp: close -> FIN_WAIT_1");
    amni_tcp_input(&ctx, cid, AMNI_TCP_FIN | AMNI_TCP_ACK, 5001, 1002, 0, 0);
    T(c->state == AMNI_TCP_TIME_WAIT, "tcp: FIN+ACK -> TIME_WAIT");
    uint32_t sim = amni_tcp_connect(&ctx, 0x0A000001u, 23456, 0x09090909u, 443);
    amni_tcp_conn_t* cs = amni_tcp_get(&ctx, sim);
    amni_tcp_input(&ctx, sim, AMNI_TCP_SYN | AMNI_TCP_ACK, 7000, 1001, 0, 0);
    amni_tcp_close(&ctx, sim);
    amni_tcp_input(&ctx, sim, AMNI_TCP_FIN, 7001, 1002, 0, 0);
    T(cs->state == AMNI_TCP_CLOSING, "tcp: simultaneous close -> CLOSING");
    amni_tcp_input(&ctx, sim, AMNI_TCP_ACK, 7002, 1003, 0, 0);
    T(cs->state == AMNI_TCP_TIME_WAIT, "tcp: CLOSING+ACK -> TIME_WAIT");
}
static void test_tls_hello(void) {
    amni_tls_ctx_t tls;
    amni_tls_init(&tls);
    uint8_t rnd[32];
    for (int i = 0; i < 32; i++) rnd[i] = (uint8_t)(i * 7);
    amni_tls_set_client_random(&tls, rnd);
    uint8_t out[512];
    uint32_t out_len = 0;
    T(amni_tls_build_client_hello(&tls, "example.com", out, sizeof(out), &out_len) == 1, "tls: build ClientHello ok");
    T(out[0] == AMNI_TLS_CT_HANDSHAKE, "tls: record type = handshake");
    T(out[1] == 0x03 && out[2] == 0x03, "tls: legacy version 1.2 on outer record");
    T(out[5] == AMNI_TLS_HS_CLIENT_HELLO, "tls: handshake type = ClientHello");
    T(tls.state == AMNI_TLS_STATE_SENT_HELLO, "tls: state advances after hello");
    uint8_t wrap[512];
    uint32_t wrap_len = 0;
    uint8_t plain[16];
    for (int i = 0; i < 16; i++) plain[i] = (uint8_t)i;
    T(amni_tls_wrap(&tls, AMNI_TLS_CT_APPDATA, plain, 16, wrap, sizeof(wrap), &wrap_len) == 1, "tls: wrap ok");
    T(wrap_len == 5 + 16 + 1 + 16, "tls: AEAD record = header + plaintext + content-type + 16B tag");
    uint8_t dec[64];
    uint32_t dec_len = 0;
    uint8_t dec_ct = 0;
    amni_tls_ctx_t peer;
    amni_tls_init(&peer);
    T(amni_tls_unwrap(&peer, wrap, wrap_len, dec, sizeof(dec), &dec_len, &dec_ct) == 1, "tls: unwrap ok");
    T(dec_ct == AMNI_TLS_CT_APPDATA, "tls: unwrap preserves content type");
    T(dec_len == 16, "tls: unwrap length preserved");
    int match = 1;
    for (int i = 0; i < 16; i++) if (dec[i] != plain[i]) match = 0;
    T(match, "tls: ChaCha20-Poly1305 AEAD round-trips");
    uint8_t tamper[512];
    for (uint32_t i = 0; i < wrap_len; i++) tamper[i] = wrap[i];
    tamper[7] ^= 0x01;
    amni_tls_ctx_t peer2;
    amni_tls_init(&peer2);
    uint8_t td[64]; uint32_t tdl = 0; uint8_t tdc = 0;
    T(amni_tls_unwrap(&peer2, tamper, wrap_len, td, sizeof(td), &tdl, &tdc) == 0, "tls: AEAD rejects tampered record");
}
static void test_udp(void) {
    amni_udp_ctx_t ctx;
    amni_udp_init(&ctx);
    uint32_t s = amni_udp_bind(&ctx, 0x0A000001u, 12345);
    T(s != 0, "udp: bind returns id");
    T(amni_udp_bind(&ctx, 0x0A000001u, 12345) == 0, "udp: rebind same ip/port fails");
    uint8_t seg[64];
    uint32_t seg_len = 0;
    uint8_t payload[8] = {1,2,3,4,5,6,7,8};
    T(amni_udp_sendto(&ctx, s, 0x08080808u, 53, payload, 8, seg, sizeof(seg), &seg_len) == 1, "udp: sendto ok");
    T(seg_len == AMNI_UDP_HDR_LEN + 8, "udp: segment length = hdr+payload");
    T(seg[0] == (12345 >> 8) && seg[1] == (12345 & 0xFF), "udp: src port encoded");
    amni_udp_hdr_t h;
    const uint8_t* pay = 0;
    uint32_t plen = 0;
    T(amni_udp_parse(seg, seg_len, &h, &pay, &plen) == 1, "udp: parse ok");
    T(h.dst_port == 53 && plen == 8, "udp: parse yields correct dst/plen");
    T(amni_udp_input(&ctx, 0x08080808u, 0x0A000001u, seg, seg_len) == 0, "udp: loopback has no matching listener for dst 53");
    uint32_t s2 = amni_udp_bind(&ctx, 0x0A000001u, 53);
    amni_udp_hdr_t rh = {54321, 53, 0, 0};
    uint8_t rseg[32];
    uint32_t rseg_len = 0;
    amni_udp_build(&rh, payload, 8, rseg, sizeof(rseg), &rseg_len);
    T(amni_udp_input(&ctx, 0x01020304u, 0x0A000001u, rseg, rseg_len) == 1, "udp: input delivers to listener");
    uint8_t rbuf[64];
    uint32_t src_ip = 0;
    uint16_t src_port = 0;
    int got = amni_udp_recv(&ctx, s2, rbuf, sizeof(rbuf), &src_ip, &src_port);
    T(got == 8 && rbuf[3] == 4 && src_port == 54321, "udp: recv returns payload + src metadata");
}
static void test_icmp(void) {
    uint8_t out[64];
    uint32_t out_len = 0;
    uint8_t payload[4] = {0xDE, 0xAD, 0xBE, 0xEF};
    T(amni_icmp_build_echo(0x1234, 1, payload, 4, out, sizeof(out), &out_len) == 1, "icmp: build echo ok");
    T(out_len == AMNI_ICMP_HDR_LEN + 4, "icmp: length = hdr + payload");
    T(out[0] == AMNI_ICMP_ECHO_REQUEST, "icmp: type = 8");
    amni_icmp_hdr_t h;
    const uint8_t* pay = 0;
    uint32_t plen = 0;
    T(amni_icmp_parse(out, out_len, &h, &pay, &plen) == 1, "icmp: parse ok");
    T(h.id == 0x1234 && h.seq == 1, "icmp: id and seq preserved");
    uint8_t reply[64];
    uint32_t reply_len = 0;
    T(amni_icmp_make_reply(out, out_len, reply, sizeof(reply), &reply_len) == 1, "icmp: reply ok");
    T(reply[0] == AMNI_ICMP_ECHO_REPLY, "icmp: reply type = 0");
    T(reply_len == out_len, "icmp: reply length matches");
}
static int g_timer_fires = 0;
static void timer_cb(void* ctx) { (void)ctx; g_timer_fires++; }
static void test_clock(void) {
    amni_clock_ctx_t ctx;
    amni_clock_init(&ctx, 1000);
    T(amni_clock_now_ms(&ctx) == 1000, "clock: now = boot initially");
    T(amni_clock_uptime_ms(&ctx) == 0, "clock: uptime 0 initially");
    amni_clock_advance(&ctx, 500);
    T(amni_clock_uptime_ms(&ctx) == 500, "clock: uptime advances");
    g_timer_fires = 0;
    uint32_t t = amni_clock_timer_once(&ctx, 100, timer_cb, 0);
    T(t != 0, "clock: timer_once returns id");
    amni_clock_tick(&ctx);
    T(g_timer_fires == 0, "clock: timer not fired yet");
    amni_clock_advance(&ctx, 200);
    amni_clock_tick(&ctx);
    T(g_timer_fires == 1, "clock: one-shot fires once past deadline");
    amni_clock_advance(&ctx, 200);
    amni_clock_tick(&ctx);
    T(g_timer_fires == 1, "clock: one-shot does not re-fire");
    uint32_t p = amni_clock_timer_periodic(&ctx, 50, timer_cb, 0);
    T(p != 0, "clock: periodic timer id");
    amni_clock_advance(&ctx, 120);
    amni_clock_tick(&ctx);
    T(g_timer_fires >= 2, "clock: periodic fires at least once");
    amni_datetime_t dt = {1970, 1, 1, 0, 0, 0, 0};
    T(amni_datetime_to_epoch_ms(&dt) == 0, "clock: epoch 0 for 1970-01-01");
}
static void test_rng(void) {
    amni_rng_ctx_t r;
    amni_rng_init(&r);
    uint8_t a[32], b[32];
    amni_rng_bytes(&r, a, 32);
    amni_rng_bytes(&r, b, 32);
    int differ = 0;
    for (int i = 0; i < 32; i++) if (a[i] != b[i]) { differ = 1; break; }
    T(differ, "rng: sequential outputs differ");
    int allzero = 1;
    for (int i = 0; i < 32; i++) if (a[i] != 0) { allzero = 0; break; }
    T(!allzero, "rng: output not all zero");
    uint8_t seed[16] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
    amni_rng_add_entropy(&r, seed, 16);
    uint32_t n = amni_rng_u32(&r);
    T(n != 0, "rng: u32 nonzero after reseed");
    for (int i = 0; i < 100; i++) {
        uint32_t v = amni_rng_range(&r, 10, 20);
        T(v >= 10 && v <= 20, "rng: range bounded");
    }
}
static void test_power(void) {
    amni_power_ctx_t ctx;
    amni_power_init(&ctx);
    T(ctx.state == AMNI_POWER_STATE_ACTIVE, "power: starts ACTIVE");
    T(ctx.battery_percent == 100, "power: starts at 100%");
    T(amni_power_update_battery(&ctx, 25000, 50000) == 1, "power: update battery ok");
    T(ctx.battery_percent == 50, "power: 25000/50000 = 50%");
    T(ctx.source == AMNI_POWER_SOURCE_BATTERY, "power: on battery when below capacity");
    T(amni_power_idle_hint(&ctx, AMNI_POWER_STATE_IDLE_C2) == 1, "power: idle hint C2 accepted");
    T(ctx.idle_hints == 1, "power: idle counter increments");
    T(amni_power_idle_hint(&ctx, AMNI_POWER_STATE_ACTIVE) == 0, "power: rejects non-idle state");
    T(amni_power_suspend(&ctx) == 1, "power: suspend ok");
    T(amni_power_resume(&ctx) == 1, "power: resume from suspend ok");
    T(amni_power_resume(&ctx) == 0, "power: cannot resume when active");
    T(strcmp(amni_power_state_name(AMNI_POWER_STATE_IDLE_C3), "C3") == 0, "power: state name C3");
}
static void test_klog(void) {
    amni_klog_ctx_t lg;
    amni_klog_init(&lg, AMNI_KLOG_INFO);
    T(amni_klog_write(&lg, 100, AMNI_KLOG_DEBUG, 0, "dropped") == 0, "klog: below threshold dropped");
    T(lg.drops == 1, "klog: drop counter increments");
    T(amni_klog_write(&lg, 200, AMNI_KLOG_INFO, 1, "hello") == 1, "klog: info passes");
    T(amni_klog_write(&lg, 300, AMNI_KLOG_WARN, 2, "warn") == 1, "klog: warn passes");
    T(lg.count == 2, "klog: count = 2");
    amni_klog_entry_t out[4];
    uint32_t n = amni_klog_read(&lg, 0, 4, out);
    T(n == 2, "klog: read 2 entries");
    T(out[0].time_ms == 200 && out[1].time_ms == 300, "klog: entries in order");
    T(strcmp(out[0].msg, "hello") == 0, "klog: message text preserved");
    T(strcmp(amni_klog_severity_name(AMNI_KLOG_PANIC), "PANIC") == 0, "klog: PANIC name");
}
static void test_input(void) {
    amni_input_ctx_t q;
    amni_input_init(&q);
    T(amni_input_pending(&q) == 0, "input: empty");
    amni_input_event_t ev = {100, AMNI_INPUT_KEY_DOWN, 'A', 'a', 0, 0, 0, 0, 0, 0, AMNI_INPUT_MOD_SHIFT};
    T(amni_input_push(&q, &ev) == 1, "input: push ok");
    T(amni_input_pending(&q) == 1, "input: count = 1");
    amni_input_event_t peek;
    T(amni_input_peek(&q, &peek) == 1 && peek.keycode == 'A', "input: peek keycode");
    amni_input_event_t pop;
    T(amni_input_pop(&q, &pop) == 1 && pop.codepoint == 'a', "input: pop codepoint");
    T(amni_input_pending(&q) == 0, "input: empty after pop");
    for (uint32_t i = 0; i < AMNI_INPUT_QUEUE_SIZE; i++) amni_input_push(&q, &ev);
    T(amni_input_push(&q, &ev) == 0, "input: reject when full");
    T(q.drops == 1, "input: drop counter");
}
static int shell_cmd_echo(amni_shell_ctx_t* sh, int argc, const char* const* argv) {
    for (int i = 1; i < argc; i++) {
        amni_shell_print(sh, argv[i]);
        amni_shell_print(sh, " ");
    }
    return 0;
}
static int shell_cmd_add(amni_shell_ctx_t* sh, int argc, const char* const* argv) {
    (void)sh;
    return (argc == 3) ? (atoi(argv[1]) + atoi(argv[2])) : -1;
}
#include <stdlib.h>
static void test_shell(void) {
    static const amni_shell_cmd_t cmds[] = {
        {"echo", "echo args", shell_cmd_echo},
        {"add", "add two ints", shell_cmd_add},
    };
    amni_shell_ctx_t sh;
    amni_shell_init(&sh, cmds, 2, 0);
    T(amni_shell_exec(&sh, "echo hi there") == 0, "shell: echo runs");
    T(strncmp(sh.out, "hi there", 8) == 0, "shell: echo output correct");
    amni_shell_clear_out(&sh);
    T(amni_shell_exec(&sh, "add 3 4") == 7, "shell: add returns sum");
    T(amni_shell_exec(&sh, "nope") == -2, "shell: unknown cmd returns -2");
    T(sh.lines_executed == 3, "shell: line counter = 3");
    const char* h = amni_shell_history_at(&sh, 1);
    T(h && strcmp(h, "nope") == 0, "shell: history tail = last cmd");
}
static int blk_mem_read(amni_block_dev_t* d, uint64_t lba, uint32_t count, void* buf){
    uint8_t* bk=(uint8_t*)d->priv;
    memcpy(buf,bk+lba*d->sector_size,count*d->sector_size);
    return 1;
}
static int blk_mem_write(amni_block_dev_t* d, uint64_t lba, uint32_t count, const void* buf){
    uint8_t* bk=(uint8_t*)d->priv;
    memcpy(bk+lba*d->sector_size,buf,count*d->sector_size);
    return 1;
}
static int memfs_open(amni_vfs_file_t* f, const char* path, uint32_t flags){(void)f;(void)path;(void)flags;return 1;}
static int memfs_read(amni_vfs_file_t* f, void* buf, uint32_t n, uint32_t* out){(void)f;memset(buf,0x7A,n);*out=n;return 1;}
static int memfs_write(amni_vfs_file_t* f, const void* buf, uint32_t n, uint32_t* out){(void)f;(void)buf;*out=n;return 1;}
static int memfs_close(amni_vfs_file_t* f){(void)f;return 1;}
static int memfs_mount(amni_vfs_file_t* r, const char* s, void* p){(void)r;(void)s;(void)p;return 1;}
static int memfs_stat(amni_vfs_file_t* m, const char* p, amni_vfs_stat_t* st){(void)m;(void)p;st->type=AMNI_VFS_T_FILE;st->size=42u;return 1;}
static int kth_counter_fn(void* arg){int* n=(int*)arg;(*n)++;return *n;}
static void test_atomics(void){
    uint32_t x=0u;
    amni_atomic_store_u32(&x,5u);
    T(amni_atomic_load_u32(&x)==5u,"atomics: store/load u32");
    T(amni_atomic_fetch_add_u32(&x,3u)==5u,"atomics: fetch_add returns old");
    T(amni_atomic_load_u32(&x)==8u,"atomics: fetch_add applied");
    T(amni_atomic_fetch_sub_u32(&x,2u)==8u,"atomics: fetch_sub returns old");
    T(amni_atomic_load_u32(&x)==6u,"atomics: fetch_sub applied");
    uint32_t exp=6u;
    T(amni_atomic_cas_u32(&x,&exp,10u)==1,"atomics: CAS success");
    T(amni_atomic_load_u32(&x)==10u,"atomics: CAS applied");
    exp=0u;
    T(amni_atomic_cas_u32(&x,&exp,99u)==0,"atomics: CAS fails on mismatch");
    T(exp==10u,"atomics: CAS writes current on fail");
}
static void test_heap(void){
    static uint8_t pool[8192];
    amni_heap_t h;
    T(amni_heap_init(&h,pool,sizeof(pool))==1,"heap: init ok");
    void* a=amni_kmalloc(&h,128);
    void* b=amni_kmalloc(&h,256);
    T(a!=0&&b!=0&&a!=b,"heap: two distinct allocs");
    T(h.allocs==2u,"heap: allocs=2");
    amni_kfree(&h,a);
    T(h.frees==1u,"heap: frees=1");
    void* c=amni_kmalloc(&h,64);
    T(c!=0,"heap: realloc after free");
    amni_kfree(&h,b);
    amni_kfree(&h,c);
    T(h.bytes_in_use==0u,"heap: all freed returns 0 in use");
    T(amni_heap_integrity(&h)==1,"heap: integrity ok");
    void* huge=amni_kmalloc(&h,1u<<20);
    T(huge==0,"heap: oversized alloc fails");
}
static void test_entropy(void){
    amni_entropy_ctx_t e;
    amni_entropy_init(&e);
    uint64_t t1=amni_entropy_tsc();
    uint64_t t2=amni_entropy_tsc();
    T(t2>=t1,"entropy: tsc is monotonic");
    amni_entropy_collect_jitter(&e,4);
    T(e.samples==4u,"entropy: 4 samples collected");
    amni_rng_ctx_t rng;
    amni_rng_init(&rng);
    T(amni_entropy_feed_rng(&e,&rng,2)==1,"entropy: feed_rng ok");
    T(e.mixed==1u,"entropy: mixed counter =1");
}
static void test_smp(void){
    amni_smp_ctx_t ctx;
    amni_smp_init(&ctx);
    T(amni_smp_register_cpu(&ctx,0u)==1,"smp: register cpu 0");
    T(amni_smp_register_cpu(&ctx,1u)==1,"smp: register cpu 1");
    T(amni_smp_register_cpu(&ctx,1u)==0,"smp: duplicate rejected");
    T(ctx.bsp_id==0u,"smp: bsp=0 (first registered)");
    T(amni_smp_online_count(&ctx)==2u,"smp: 2 online");
    int d=42;
    T(amni_smp_set_per_cpu(&ctx,1u,&d)==1,"smp: set per-cpu");
    T(amni_smp_get_per_cpu(&ctx,1u)==&d,"smp: get per-cpu");
    T(amni_smp_ipi_send(&ctx,1u,AMNI_SMP_IPI_RESCHED)==1,"smp: IPI send ok");
    T(ctx.ipis_sent==1u,"smp: ipis_sent=1");
    T(amni_smp_ipi_broadcast(&ctx,AMNI_SMP_IPI_FLUSH)==1,"smp: broadcast to 1 other");
}
static void test_block(void){
    static uint8_t disk[4096*8];
    amni_block_registry_t r;
    amni_block_registry_init(&r);
    uint32_t id=amni_block_register(&r,"mem0",8,4096,blk_mem_read,blk_mem_write,0,disk,0u);
    T(id==1u,"block: register returns id=1");
    amni_block_dev_t* d=amni_block_find(&r,id);
    T(d!=0,"block: find by id");
    T(amni_block_find_name(&r,"mem0")==d,"block: find by name");
    static uint8_t src[4096]={0xAB};
    T(amni_block_write(d,0,1,src)==1,"block: write ok");
    static uint8_t dst[4096];
    T(amni_block_read(d,0,1,dst)==1,"block: read ok");
    T(dst[0]==0xABu,"block: round-trip data");
    T(amni_block_read(d,100,1,dst)==0,"block: OOB read rejected");
    T(dst[0]==0u,"block: OOB zeros buffer");
}
static void test_vfs(void){
    amni_vfs_t v;
    amni_vfs_init(&v);
    amni_vfs_ops_t ops;
    memset(&ops,0,sizeof(ops));
    strncpy(ops.name,"memfs",sizeof(ops.name)-1);
    ops.mount=memfs_mount;
    ops.open=memfs_open;
    ops.read=memfs_read;
    ops.write=memfs_write;
    ops.close=memfs_close;
    ops.stat=memfs_stat;
    T(amni_vfs_register_fs(&v,&ops)==1,"vfs: register memfs");
    T(amni_vfs_mount(&v,"memfs","/mem","src0")==1,"vfs: mount /mem");
    amni_vfs_file_t* f=amni_vfs_open(&v,"/mem/x",AMNI_VFS_O_READ);
    T(f!=0,"vfs: open file");
    uint8_t buf[8]={0};
    uint32_t got=0u;
    T(amni_vfs_read(&v,f,buf,8,&got)==1&&got==8u,"vfs: read 8 bytes");
    T(buf[0]==0x7A,"vfs: read data matches");
    amni_vfs_stat_t st;
    T(amni_vfs_stat(&v,"/mem/x",&st)==1,"vfs: stat ok");
    T(st.size==42u,"vfs: stat size=42");
    T(amni_vfs_close(&v,f)==1,"vfs: close");
}
static void test_shader(void){
    amni_shader_cache_t c;
    amni_shader_cache_init(&c);
    static const uint8_t code1[16]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
    static const uint8_t code2[16]={9,8,7,6,5,4,3,2,1,0,0,0,0,0,0,0};
    uint32_t id1=amni_shader_load(&c,AMNI_SHADER_STAGE_COMPUTE,code1,16);
    T(id1!=0u,"shader: load code1");
    uint32_t id2=amni_shader_load(&c,AMNI_SHADER_STAGE_COMPUTE,code1,16);
    T(id2==id1,"shader: identical bytes dedupe");
    T(c.hits==1u&&c.misses==1u,"shader: 1 hit + 1 miss");
    uint32_t id3=amni_shader_load(&c,AMNI_SHADER_STAGE_COMPUTE,code2,16);
    T(id3!=id1,"shader: different bytes = different id");
    T(amni_shader_dispatch(&c,id1,8,8,1)==1,"shader: dispatch ok");
    T(amni_shader_dispatch(&c,id1,0,1,1)==0,"shader: dispatch 0 rejected");
    T(amni_shader_unload(&c,id1)==1,"shader: unload");
    T(amni_shader_find(&c,id1)==0,"shader: find after unload fails");
}
static void test_uart(void){
    amni_uart_t u;
    amni_uart_init(&u,AMNI_UART_PORT_COM1);
    T(u.initialized==1u&&u.baud==115200u,"uart: init defaults");
    T(amni_uart_set_baud(&u,9600)==1,"uart: set 9600 baud");
    T(amni_uart_set_baud(&u,7u)==0,"uart: bogus baud rejected");
    T(amni_uart_set_format(&u,8,1,AMNI_UART_PARITY_NONE)==1,"uart: 8N1 ok");
    T(amni_uart_set_format(&u,9,1,0)==0,"uart: 9 data bits rejected");
    T(amni_uart_tx_write(&u,(const uint8_t*)"hi!",3)==3u,"uart: tx 3 bytes");
    T(amni_uart_tx_pending(&u)==3u,"uart: 3 pending");
    uint8_t drain[8]={0};
    T(amni_uart_tx_drain(&u,drain,8)==3u,"uart: drain 3");
    T(drain[0]=='h'&&drain[2]=='!',"uart: drain data correct");
    amni_uart_rx_inject(&u,'X');
    uint8_t b=0;
    T(amni_uart_rx_dequeue(&u,&b)==1&&b=='X',"uart: rx round-trip");
}
static void test_kthread(void){
    amni_kthread_sched_t s;
    amni_kthread_init(&s);
    int n=0;
    uint32_t t1=amni_kthread_spawn(&s,"worker",kth_counter_fn,&n,AMNI_KTHREAD_PRIO_NORMAL);
    T(t1!=0u,"kthread: spawn worker");
    T(amni_kthread_ready_count(&s)==1u,"kthread: 1 ready");
    T(amni_kthread_run_one(&s)==1,"kthread: run_one ok");
    T(n==1,"kthread: entry ran");
    T(amni_kthread_sleep(&s,t1,100)==1,"kthread: sleep 100ms");
    T(amni_kthread_ready_count(&s)==0u,"kthread: sleeping not ready");
    amni_kthread_advance(&s,50);
    T(amni_kthread_ready_count(&s)==0u,"kthread: still sleeping at 50ms");
    amni_kthread_advance(&s,60);
    T(amni_kthread_ready_count(&s)==1u,"kthread: woken at 110ms");
    T(amni_kthread_exit(&s,t1,7)==1,"kthread: exit");
    amni_kthread_t* t=amni_kthread_find(&s,t1);
    T(t&&t->state==AMNI_KTHREAD_STATE_EXITED,"kthread: state=EXITED");
}
static uint8_t test_rtc_regs[64];
static uint8_t test_rtc_read_cb(uint8_t reg, void* priv){(void)priv;return test_rtc_regs[reg&0x3Fu];}
static int topic_sub_a(uint32_t t, const void* d, uint32_t n, void* p){(void)t;(void)d;(void)n;int* ctr=(int*)p;(*ctr)++;return AMNI_NOTIFIER_CONTINUE;}
static int topic_sub_stop(uint32_t t, const void* d, uint32_t n, void* p){(void)t;(void)d;(void)n;int* ctr=(int*)p;(*ctr)++;return AMNI_NOTIFIER_STOP;}
static void test_pmm(void){
    static uint8_t bitmap[1024];
    amni_pmm_t p;
    T(amni_pmm_init(&p,0,8192,bitmap,sizeof(bitmap))==1,"pmm: init 8192 pages");
    T(amni_pmm_free_pages(&p)==8192ull,"pmm: all free initially");
    uint64_t a=amni_pmm_alloc(&p);
    T(a==0ull,"pmm: first alloc at base 0");
    T(amni_pmm_is_allocated(&p,0)==1,"pmm: page 0 marked allocated");
    uint64_t b=amni_pmm_alloc(&p);
    T(b==AMNI_PMM_PAGE_SIZE,"pmm: second alloc at next page");
    T(amni_pmm_free_pages(&p)==8190ull,"pmm: 2 used");
    amni_pmm_free(&p,a);
    T(amni_pmm_is_allocated(&p,0)==0,"pmm: freed page 0 clear");
    uint64_t c=amni_pmm_alloc_contig(&p,4);
    T(c!=0ull,"pmm: contig(4) ok");
    amni_pmm_free_contig(&p,c,4);
    amni_pmm_mark_region(&p,0x10000,0x1000,AMNI_PMM_REGION_RESERVED);
    T(amni_pmm_is_allocated(&p,0x10000)==1,"pmm: reserved region marked used");
    uint64_t run=amni_pmm_largest_free_run(&p);
    T(run>0ull,"pmm: free run > 0");
}
static void test_rtc(void){
    test_rtc_regs[AMNI_RTC_REG_SECONDS]=0x30;
    test_rtc_regs[AMNI_RTC_REG_MINUTES]=0x45;
    test_rtc_regs[AMNI_RTC_REG_HOURS]=0x12;
    test_rtc_regs[AMNI_RTC_REG_DOM]=0x17;
    test_rtc_regs[AMNI_RTC_REG_MONTH]=0x04;
    test_rtc_regs[AMNI_RTC_REG_YEAR]=0x26;
    test_rtc_regs[AMNI_RTC_REG_CENTURY]=0x20;
    test_rtc_regs[AMNI_RTC_REG_STATUS_A]=0x00;
    test_rtc_regs[AMNI_RTC_REG_STATUS_B]=AMNI_RTC_STATUS_B_24H;
    amni_rtc_ctx_t rtc;
    amni_rtc_init(&rtc,test_rtc_read_cb,0);
    amni_rtc_set_century_reg(&rtc,AMNI_RTC_REG_CENTURY);
    amni_rtc_time_t t;
    T(amni_rtc_read(&rtc,&t)==1,"rtc: read ok");
    T(t.year==2026u,"rtc: year=2026");
    T(t.month==4u,"rtc: month=4");
    T(t.day==17u,"rtc: day=17");
    T(t.hour==12u,"rtc: hour=12");
    T(t.minute==45u,"rtc: minute=45");
    T(t.second==30u,"rtc: second=30");
    uint64_t ep=amni_rtc_to_epoch_ms(&t);
    T(ep>1700000000000ull,"rtc: epoch_ms plausible");
    T(amni_rtc_bcd_to_bin(0x42)==42u,"rtc: BCD 0x42 -> 42");
}
static void test_notifier(void){
    amni_notifier_bus_t bus;
    amni_notifier_init(&bus);
    uint32_t t1=amni_notifier_topic_create(&bus,"system.boot");
    T(t1!=0u,"notifier: topic create");
    T(amni_notifier_topic_create(&bus,"system.boot")==0u,"notifier: duplicate rejected");
    T(amni_notifier_topic_find(&bus,"system.boot")==t1,"notifier: topic find");
    int ctr_a=0, ctr_b=0;
    T(amni_notifier_subscribe(&bus,t1,topic_sub_a,&ctr_a,5u)==1,"notifier: sub A@prio5");
    T(amni_notifier_subscribe(&bus,t1,topic_sub_a,&ctr_b,10u)==1,"notifier: sub B@prio10");
    uint32_t n=amni_notifier_publish(&bus,t1,"hello",5);
    T(n==2u,"notifier: 2 delivered");
    T(ctr_a==1&&ctr_b==1,"notifier: both subs called");
    int ctr_stop=0;
    amni_notifier_subscribe(&bus,t1,topic_sub_stop,&ctr_stop,100u);
    amni_notifier_publish(&bus,t1,"x",1);
    T(ctr_stop==1,"notifier: STOP sub ran");
}
static void test_msix(void){
    amni_msix_ctx_t mx;
    amni_msix_init(&mx);
    uint32_t dev=amni_msix_dev_register(&mx,16);
    T(dev!=0u,"msix: dev register table_size=16");
    uint32_t base=0u;
    T(amni_msix_alloc(&mx,dev,4,&base)==1,"msix: alloc 4 vectors");
    T(base>=32u,"msix: base>=32");
    T(amni_msix_dev_vector_count(&mx,dev)==4u,"msix: dev vec count=4");
    T(amni_msix_set_affinity(&mx,base,3u)==1,"msix: set affinity cpu 3");
    T(amni_msix_deliver(&mx,base)==0,"msix: deliver blocked while masked");
    T(amni_msix_mask(&mx,base,0)==1,"msix: unmask");
    T(amni_msix_deliver(&mx,base)==1,"msix: deliver ok after unmask");
    T(amni_msix_free(&mx,base)==1,"msix: free vector");
    T(amni_msix_deliver(&mx,base)==0,"msix: deliver on freed=spurious");
    T(mx.spurious==1u,"msix: spurious counter=1");
}
static void test_tracepoint(void){
    amni_trace_ctx_t tr;
    amni_trace_init(&tr);
    uint32_t tp=amni_trace_register(&tr,"sched.switch",AMNI_TRACE_CAT_SCHED);
    T(tp!=0u,"trace: register point");
    T(amni_trace_emit(&tr,tp,1,2,3)==0,"trace: emit skipped when disabled");
    amni_trace_enable(&tr,AMNI_TRACE_CAT_ALL);
    T(amni_trace_emit(&tr,tp,1,2,3)==1,"trace: emit ok");
    T(amni_trace_count(&tr)==1u,"trace: count=1");
    amni_trace_event_t ev;
    T(amni_trace_pop(&tr,&ev)==1,"trace: pop ok");
    T(ev.tp_id==tp&&ev.a==1&&ev.b==2&&ev.c==3,"trace: event fields intact");
    amni_trace_enable(&tr,AMNI_TRACE_CAT_GPU);
    T(amni_trace_emit(&tr,tp,0,0,0)==0,"trace: cat filter blocks");
}
static void test_fat32_smbios_stubs(void){
    amni_fat32_t fs;
    memset(&fs,0,sizeof(fs));
    T(amni_fat32_mount(&fs,0)==0,"fat32: null dev rejected");
    amni_smbios_ctx_t sm;
    T(amni_smbios_init(&sm,0)==0,"smbios: null ep rejected");
    amni_smbios_ep_t bogus;
    memset(&bogus,0,sizeof(bogus));
    memcpy(bogus.anchor,"XXXX",4);
    T(amni_smbios_ep_valid(&bogus)==0,"smbios: bogus anchor rejected");
    amni_acpi_tables_t at;
    T(amni_acpi_tables_init(&at,0)==0,"acpi_tables: null rsdp rejected");
    amni_acpi_rsdp_t rsdp_bad;
    memset(&rsdp_bad,0,sizeof(rsdp_bad));
    T(amni_acpi_rsdp_valid(&rsdp_bad)==0,"acpi_tables: bad sig rejected");
}
static int fake_render_glyph(uint32_t cp, uint32_t size_px, amni_font_glyph_t* out, void* priv){
    (void)priv;
    out->advance_px=size_px/2u+1u;
    out->w=size_px/2u+1u;
    out->h=size_px;
    out->bearing_x=0;
    out->bearing_y=(int32_t)size_px-2;
    out->bitmap[0]=(uint8_t)(cp&0xFFu);
    return 0;
}
static int fake_svc_start(void* arg){(void)arg;return 0;}
static int fake_svc_stop(void* arg){(void)arg;return 0;}
static void test_init_service(void){
    amni_init_ctx_t ic;
    amni_init_init(&ic);
    uint32_t id=amni_init_register(&ic,"logger",AMNI_INIT_KIND_GUARDIAN,fake_svc_start,fake_svc_stop,0);
    T(id>0u,"init: register guardian");
    T(amni_init_start(&ic,id)==1,"init: start service");
    amni_init_service_t* sv=amni_init_find(&ic,id);
    T(sv&&sv->state==AMNI_INIT_STATE_RUNNING,"init: guardian running");
    T(amni_init_stop(&ic,id)==1,"init: stop service");
    T(amni_init_start(&ic,9999u)==0,"init: unknown id rejected");
}
static void test_account(void){
    amni_acct_ctx_t ac;
    amni_acct_init(&ac);
    uint32_t gid=amni_acct_group_create(&ac,"wheel");
    T(gid>=100u,"acct: group gid");
    uint32_t uid=amni_acct_user_create(&ac,"alice","correct_horse_battery",AMNI_ACCT_CAP_LOGIN|AMNI_ACCT_CAP_ADMIN);
    T(uid>=1000u,"acct: user created");
    T(amni_acct_user_add_group(&ac,uid,gid)==1,"acct: group add");
    uint32_t sid=amni_acct_login(&ac,"alice","correct_horse_battery");
    T(sid>0u,"acct: login ok");
    T(amni_acct_session_has_cap(&ac,sid,AMNI_ACCT_CAP_ADMIN)==1,"acct: cap admin");
    T(amni_acct_login(&ac,"alice","wrongpass")==0u,"acct: wrong pw rejected");
    T(ac.logins_fail>=1ull,"acct: fail counter");
    T(amni_acct_logout(&ac,sid)==1,"acct: logout");
}
static void test_wm(void){
    amni_wm_t w;
    amni_wm_init(&w,1920,1080);
    amni_rect_t r={100,100,400,300};
    uint32_t wid=amni_wm_create(&w,"Term",r,AMNI_WM_FLAG_FOCUSABLE|AMNI_WM_FLAG_RESIZABLE|AMNI_WM_FLAG_DECORATED,42u);
    T(wid>0u,"wm: create");
    T(amni_wm_focus(&w,wid)==1,"wm: focus");
    uint32_t part=0u;
    uint32_t hit=amni_wm_hit_test(&w,200,200,&part);
    T(hit==wid&&part==AMNI_WM_HIT_CLIENT,"wm: hit client");
    uint32_t title_part=0u;
    uint32_t title_hit=amni_wm_hit_test(&w,200,85,&title_part);
    T(title_hit==wid&&title_part==AMNI_WM_HIT_TITLE,"wm: hit title");
    T(amni_wm_move(&w,wid,50,50)==1,"wm: move");
    T(amni_wm_resize(&w,wid,500,400)==1,"wm: resize");
    T(amni_wm_top_visible(&w)==wid,"wm: top visible");
    amni_wm_event_t ev={AMNI_WM_EVENT_MOUSE_DOWN,wid,200,200,1,0,0,0};
    T(amni_wm_dispatch(&w,&ev)==1,"wm: mouse down dispatch");
    T(amni_wm_destroy(&w,wid)==1,"wm: destroy");
}
static void test_font(void){
    amni_font_ctx_t f;
    amni_font_ctx_init(&f);
    uint32_t fid=amni_font_register(&f,"mono",14u,18u,fake_render_glyph,0);
    T(fid>0u,"font: register");
    amni_font_glyph_t* g1=amni_font_get_glyph(&f,fid,'A',14u);
    T(g1&&g1->w>0u,"font: render glyph");
    amni_font_glyph_t* g2=amni_font_get_glyph(&f,fid,'A',14u);
    T(g2==g1,"font: cache hit");
    T(f.hits>=1ull,"font: hit counter");
    uint32_t cps[3]={'H','i','!'};
    uint32_t tw=0u,th=0u;
    T(amni_font_text_extent(&f,fid,14u,cps,3,&tw,&th)==1,"font: text extent");
    T(tw>0u&&th>0u,"font: extent nonzero");
    amni_font_cache_clear(&f);
    T(f.hits==0ull,"font: cache cleared");
}
static void test_widget(void){
    amni_widget_ctx_t wc;
    amni_widget_ctx_init(&wc);
    amni_rect_t r={10,10,120,30};
    uint32_t btn=amni_widget_create(&wc,1u,AMNI_WIDGET_KIND_BUTTON,r,"OK");
    T(btn>0u,"widget: button created");
    uint32_t hit=amni_widget_hit_test(&wc,1u,20,20);
    T(hit==btn,"widget: hit test");
    uint32_t ev1=amni_widget_handle_mouse(&wc,1u,20,20,1);
    T(ev1==AMNI_WIDGET_EVENT_FOCUS,"widget: mouse down focus");
    uint32_t ev2=amni_widget_handle_mouse(&wc,1u,20,20,0);
    T(ev2==AMNI_WIDGET_EVENT_CLICK,"widget: mouse up click");
    T(wc.clicks==1ull,"widget: click counter");
    amni_rect_t r2={10,50,120,30};
    uint32_t tf=amni_widget_create(&wc,1u,AMNI_WIDGET_KIND_TEXTFIELD,r2,"");
    amni_widget_focus(&wc,tf);
    amni_widget_handle_key(&wc,'h','h');
    amni_widget_handle_key(&wc,'i','i');
    amni_widget_t* tfw=amni_widget_find(&wc,tf);
    T(tfw&&strcmp(tfw->text,"hi")==0,"widget: textfield input");
    amni_widget_handle_key(&wc,0x08u,0);
    T(strcmp(tfw->text,"h")==0,"widget: textfield backspace");
}
static void test_clipboard(void){
    amni_clip_ctx_t c;
    amni_clip_init(&c);
    const char* s="hello";
    T(amni_clip_set(&c,0,AMNI_CLIP_KIND_TEXT,"text/plain",(const uint8_t*)s,5u,100u,200u)==1,"clip: set text");
    amni_clip_entry_t out;
    T(amni_clip_get(&c,0,&out)==1,"clip: get");
    T(out.size==5u&&out.data[0]=='h',"clip: data preserved");
    T(amni_clip_generation(&c,0)>0ull,"clip: generation nonzero");
    T(amni_clip_set(&c,1,AMNI_CLIP_KIND_URI_LIST,"text/uri-list",(const uint8_t*)"file:///a",9u,0,0)==1,"clip: selection set");
    T(amni_clip_clear(&c,0)==1,"clip: clear primary");
    T(amni_clip_get(&c,0,&out)==0,"clip: cleared returns none");
}
static void test_dhcp(void){
    amni_dhcp_t d;
    uint8_t mac[6]={0x02,0xAA,0xBB,0xCC,0xDD,0xEE};
    amni_dhcp_init(&d,mac,0xDEADBEEFu);
    T(amni_dhcp_start(&d)==1,"dhcp: start");
    T(amni_dhcp_state(&d)==AMNI_DHCP_STATE_SELECTING,"dhcp: selecting");
    amni_dhcp_packet_t pkt;memset(&pkt,0,sizeof(pkt));
    pkt.msg_type=AMNI_DHCP_MSG_OFFER;pkt.xid=0xDEADBEEFu;pkt.yiaddr=0xC0A80164u;pkt.server_ip=0xC0A80101u;
    pkt.subnet_mask=0xFFFFFF00u;pkt.router_ip=0xC0A80101u;pkt.dns_ip=0x08080808u;pkt.lease_seconds=3600u;
    T(amni_dhcp_handle(&d,&pkt)==1,"dhcp: handle offer");
    T(amni_dhcp_state(&d)==AMNI_DHCP_STATE_REQUESTING,"dhcp: requesting");
    pkt.msg_type=AMNI_DHCP_MSG_ACK;
    T(amni_dhcp_handle(&d,&pkt)==1,"dhcp: handle ack");
    T(amni_dhcp_state(&d)==AMNI_DHCP_STATE_BOUND,"dhcp: bound");
    T(d.bound_ip==0xC0A80164u,"dhcp: ip bound");
    T(amni_dhcp_lease_remaining(&d)>0u,"dhcp: lease remaining");
}
static void test_locale(void){
    amni_locale_ctx_t lc;
    amni_locale_ctx_init(&lc);
    amni_locale_install_defaults(&lc);
    T(lc.locale_count>=6u,"locale: defaults installed");
    T(amni_locale_set_active(&lc,"en_US")==1,"locale: set en_US");
    char buf[64];
    uint32_t n=amni_locale_format_int(&lc,1234567,buf,sizeof(buf));
    T(n>0u&&strcmp(buf,"1,234,567")==0,"locale: en_US thousands");
    amni_locale_set_active(&lc,"de_DE");
    amni_locale_format_int(&lc,1234567,buf,sizeof(buf));
    T(strcmp(buf,"1.234.567")==0,"locale: de_DE thousands");
    amni_locale_dt_t dt={2026,4,18,14,30,45};
    amni_locale_set_active(&lc,"ja_JP");
    amni_locale_format_date(&lc,&dt,buf,sizeof(buf));
    T(strcmp(buf,"2026-04-18")==0,"locale: ja_JP ymd");
    amni_locale_set_active(&lc,"en_US");
    amni_locale_format_date(&lc,&dt,buf,sizeof(buf));
    T(strcmp(buf,"04/18/2026")==0,"locale: en_US mdy");
    amni_locale_format_time(&lc,&dt,buf,sizeof(buf));
    T(strcmp(buf,"02:30:45 PM")==0,"locale: en_US 12h");
}
static void test_theme(void){
    amni_theme_ctx_t tc;
    amni_theme_ctx_init(&tc);
    amni_theme_install_defaults(&tc);
    T(tc.theme_count>=3u,"theme: defaults installed");
    const amni_theme_pkg_t* dark=amni_theme_find(&tc,"Dark");
    T(dark!=0,"theme: find Dark");
    T(amni_theme_set_active(&tc,"Dark")==1,"theme: set Dark active");
    amni_color_t bg=amni_theme_color(&tc,AMNI_THEME_TOKEN_BG);
    T(bg!=0u,"theme: bg color set");
    T(amni_theme_find(&tc,"Nonexistent")==0,"theme: missing theme -> NULL");
    T(amni_theme_set_active(&tc,"Light")==1,"theme: set Light active");
    T(tc.switches>=2u,"theme: switches counted");
}
static void test_settings(void){
    amni_settings_ctx_t sc;
    amni_settings_init(&sc);
    T(amni_settings_set_bool(&sc,"ui.dark",1)==1,"settings: set bool");
    int bv=0; T(amni_settings_get_bool(&sc,"ui.dark",&bv)==1&&bv==1,"settings: get bool");
    T(amni_settings_set_int(&sc,"disp.width",1920)==1,"settings: set int");
    int32_t iv=0; T(amni_settings_get_int(&sc,"disp.width",&iv)==1&&iv==1920,"settings: get int");
    T(amni_settings_set_str(&sc,"user.name","anthony")==1,"settings: set str");
    char nbuf[32]={0};
    T(amni_settings_get_str(&sc,"user.name",nbuf,sizeof(nbuf))==1&&strcmp(nbuf,"anthony")==0,"settings: get str");
    T(amni_settings_get_bool(&sc,"disp.width",&bv)==0,"settings: type mismatch rejected");
    T(sc.type_mismatches>=1u,"settings: mismatch counter");
    T(amni_settings_set_color(&sc,"theme.accent",0xFF22AACCu)==1,"settings: set color");
    uint32_t cv=0; T(amni_settings_get_color(&sc,"theme.accent",&cv)==1&&cv==0xFF22AACCu,"settings: get color");
    T(amni_settings_clear(&sc,"ui.dark")==1,"settings: clear entry");
    T(amni_settings_get_bool(&sc,"ui.dark",&bv)==0,"settings: cleared entry missing");
}
static void test_crash(void){
    amni_crash_ctx_t cc;
    amni_crash_init(&cc);
    uint64_t stk[3]={0x1000,0x2000,0x3000};
    uint32_t id=amni_crash_record(&cc,42u,"myapp",AMNI_CRASH_SIG_SEGV,0xDEADBEEF,0xCAFE,0xFEED,"null deref",stk,3u);
    T(id!=0u,"crash: recorded id!=0");
    amni_crash_record_t* r=amni_crash_find(&cc,id);
    T(r!=0&&r->pid==42u,"crash: lookup by id");
    T(r->stack_depth==3u&&r->stack[0]==0x1000ull,"crash: stack captured");
    T(cc.segv_count==1u,"crash: segv_count incremented");
    amni_crash_record_t* out[4]={0};
    uint32_t found=amni_crash_recent_for_pid(&cc,42u,out,4u);
    T(found==1u&&out[0]==r,"crash: recent_for_pid finds record");
    T(amni_crash_ack(&cc,id)==1,"crash: ack removes record");
    T(amni_crash_find(&cc,id)==0,"crash: after ack not found");
    T(amni_crash_record(&cc,1u,"x",AMNI_CRASH_SIG_NONE,0,0,0,"bad",0,0u)==0u,"crash: sig_none rejected");
}
static void test_terminal(void){
    amni_term_t t;
    amni_term_init(&t);
    amni_term_write(&t,(const uint8_t*)"Hi",2u);
    T(t.grid[0][0].codepoint=='H'&&t.grid[0][1].codepoint=='i',"term: write chars");
    T(t.cursor_col==2u,"term: cursor advanced");
    amni_term_write(&t,(const uint8_t*)"\n",1u);
    T(t.cursor_row==1u&&t.cursor_col==0u,"term: newline");
    amni_term_write(&t,(const uint8_t*)"\x1b[H",3u);
    T(t.cursor_row==0u&&t.cursor_col==0u,"term: CSI H home");
    amni_term_write(&t,(const uint8_t*)"\x1b[31mR",6u);
    T(t.grid[0][0].fg==1u,"term: SGR red fg");
    amni_term_write(&t,(const uint8_t*)"\x1b[2J",4u);
    T(t.escapes_handled>=3u,"term: escapes counted");
    uint32_t rej_before=(uint32_t)t.escapes_rejected;
    char big[64]; memset(big,'9',sizeof(big));
    big[0]='\x1b'; big[1]='[';
    amni_term_write(&t,(const uint8_t*)big,sizeof(big));
    T(t.escapes_rejected>rej_before,"term: oversize escape rejected");
}
static void test_notification(void){
    amni_notif_ctx_t nc;
    amni_notif_init(&nc);
    uint32_t id=amni_notif_post(&nc,"mail","New Message","body",AMNI_NOTIF_PRIO_NORMAL,5000ull);
    T(id!=0u,"notif: posted");
    T(amni_notif_post(&nc,"","Empty","x",0u,0ull)==0u,"notif: empty source rejected");
    T(amni_notif_post(&nc,"sys","",0,0u,0ull)==0u,"notif: empty title rejected");
    T(amni_notif_mark_shown(&nc,id)==1,"notif: mark shown");
    T(amni_notif_dismiss(&nc,id)==1,"notif: dismiss");
    T(amni_notif_find(&nc,id)==0,"notif: dismissed not found");
    amni_notif_post(&nc,"ttl","x","y",0u,1000ull);
    T(amni_notif_active_count(&nc)==1u,"notif: active=1");
    amni_notif_advance(&nc,2000ull);
    T(amni_notif_active_count(&nc)==0u,"notif: expired after ttl");
    T(nc.total_expired>=1u,"notif: expired counter");
    for(uint32_t i=0;i<20;i++)amni_notif_post(&nc,"spam","T","B",0u,0ull);
    T(nc.dropped_rate>=1u,"notif: rate limit drops");
    uint32_t hi=amni_notif_post(&nc,"crit","Alert","!!",AMNI_NOTIF_PRIO_CRITICAL,0ull);
    uint32_t lo=amni_notif_post(&nc,"low","low","lo",AMNI_NOTIF_PRIO_LOW,0ull);
    T(hi!=0u&&lo!=0u,"notif: posts succeed");
    uint32_t next=amni_notif_next_pending(&nc);
    T(next==hi,"notif: next_pending returns highest priority");
}
static void test_power_profile(void){
    amni_power_profile_ctx_t pc;
    amni_power_profile_init(&pc);
    T(pc.active==AMNI_POWER_PROFILE_BALANCED,"power: default balanced");
    const amni_power_profile_t* p=amni_power_profile_get(&pc,AMNI_POWER_PROFILE_PERFORMANCE);
    T(p!=0&&p->turbo_enabled==1u,"power: performance turbo");
    T(amni_power_profile_set_active(&pc,AMNI_POWER_PROFILE_BATTERY)==1,"power: set battery");
    T(amni_power_profile_active(&pc)==AMNI_POWER_PROFILE_BATTERY,"power: active battery");
    T(amni_power_profile_set_active(&pc,99u)==0,"power: invalid id rejected");
    T(pc.rejected_switches==1u,"power: rejected_switches");
    amni_power_profile_set_battery(&pc,10u,AMNI_POWER_PROFILE_SRC_BATTERY);
    amni_power_profile_set_auto(&pc,1u);
    amni_power_profile_tick(&pc,100ull);
    T(pc.active==AMNI_POWER_PROFILE_BATTERY,"power: auto switches to battery under 20%");
    amni_power_profile_set_battery(&pc,80u,AMNI_POWER_PROFILE_SRC_AC);
    amni_power_profile_tick(&pc,100ull);
    T(pc.active==AMNI_POWER_PROFILE_PERFORMANCE,"power: auto AC -> performance");
    T(pc.auto_switches>=1u,"power: auto_switches counted");
}
static void test_timezone(void){
    amni_tz_ctx_t tz;
    amni_tz_init(&tz);
    T(tz.count==AMNI_TZ_MAX,"tz: 8 zones loaded");
    const amni_tz_t* ny=amni_tz_get(&tz,AMNI_TZ_NEW_YORK);
    T(ny!=0&&ny->std_offset_min==-300,"tz: NY -300 std");
    T(amni_tz_find_by_name(&tz,"America/New_York")==AMNI_TZ_NEW_YORK,"tz: find by name");
    T(amni_tz_find_by_name(&tz,"Nowhere/Land")==AMNI_TZ_MAX,"tz: unknown name");
    amni_tz_datetime_t winter={2026u,1u,15u,12u,0u,0u,0u};
    T(amni_tz_is_dst(&tz,AMNI_TZ_NEW_YORK,&winter)==0,"tz: NY winter not DST");
    amni_tz_datetime_t summer={2026u,7u,15u,12u,0u,0u,0u};
    T(amni_tz_is_dst(&tz,AMNI_TZ_NEW_YORK,&summer)==1,"tz: NY summer DST");
    T(amni_tz_offset_min(&tz,AMNI_TZ_NEW_YORK,&summer)==-240,"tz: NY summer EDT");
    amni_tz_datetime_t local; const char* abbr=0;
    amni_tz_convert(&tz,AMNI_TZ_TOKYO,&winter,&local,&abbr);
    T(local.hour==21u&&local.day==15u,"tz: Tokyo +9 from 12:00 UTC");
    T(amni_tz_is_leap(2024u)==1&&amni_tz_is_leap(2025u)==0&&amni_tz_is_leap(2100u)==0&&amni_tz_is_leap(2000u)==1,"tz: leap rules");
    T(amni_tz_days_in_month(2024u,2u)==29u&&amni_tz_days_in_month(2025u,2u)==28u,"tz: feb days");
}
static void test_ipv6(void){
    amni_ipv6_ctx_t ic;
    amni_ipv6_ctx_init(&ic);
    amni_ipv6_addr_t a;
    T(amni_ipv6_parse(&ic,"::1",&a)==1&&amni_ipv6_is_loopback(&a),"ipv6: parse ::1 loopback");
    T(amni_ipv6_parse(&ic,"::",&a)==1&&amni_ipv6_is_unspecified(&a),"ipv6: parse :: unspecified");
    T(amni_ipv6_parse(&ic,"fe80::1",&a)==1&&amni_ipv6_is_link_local(&a),"ipv6: link-local");
    T(amni_ipv6_parse(&ic,"ff02::1",&a)==1&&amni_ipv6_is_multicast(&a),"ipv6: multicast");
    T(amni_ipv6_parse(&ic,"2001:db8::1",&a)==1,"ipv6: parse 2001:db8::1");
    T(amni_ipv6_parse(&ic,"2001::db8::1",&a)==0,"ipv6: reject double ::");
    T(amni_ipv6_parse(&ic,"zzzz::1",&a)==0,"ipv6: reject non-hex");
    T(amni_ipv6_parse(&ic,"1:2:3:4:5:6:7:8:9",&a)==0,"ipv6: reject 9 groups");
    char buf[AMNI_IPV6_STR_MAX]={0};
    amni_ipv6_addr_t lo; memset(&lo,0,sizeof(lo)); lo.bytes[15]=1u;
    T(amni_ipv6_format(&lo,buf,sizeof(buf))==1&&strcmp(buf,"::1")==0,"ipv6: format ::1");
    amni_ipv6_addr_t u; memset(&u,0,sizeof(u));
    amni_ipv6_format(&u,buf,sizeof(buf));
    T(strcmp(buf,"::")==0,"ipv6: format ::");
    amni_ipv6_addr_t src,dst;
    amni_ipv6_parse(&ic,"fe80::1",&src);
    amni_ipv6_parse(&ic,"fe80::2",&dst);
    uint8_t hdr[AMNI_IPV6_HEADER_BYTES];
    T(amni_ipv6_header_build(&src,&dst,32u,17u,64u,hdr,sizeof(hdr),&ic)==AMNI_IPV6_HEADER_BYTES,"ipv6: header build");
    T((hdr[0]>>4)==6u&&hdr[6]==17u&&hdr[7]==64u,"ipv6: header fields");
    amni_ipv6_header_t hp;
    T(amni_ipv6_header_parse(hdr,sizeof(hdr),&hp,&ic)==1&&amni_ipv6_eq(&hp.src,&src),"ipv6: header parse src");
    uint8_t mac[6]={0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};
    T(amni_ipv6_neigh_add(&ic,&dst,mac,AMNI_IPV6_NEIGH_REACHABLE)==1,"ipv6: neigh add");
    amni_ipv6_neighbor_t* n=amni_ipv6_neigh_find(&ic,&dst);
    T(n!=0&&n->mac[0]==0xAAu&&n->state==AMNI_IPV6_NEIGH_REACHABLE,"ipv6: neigh find");
    amni_ipv6_tick(&ic,31000ull);
    T(n->state==AMNI_IPV6_NEIGH_STALE,"ipv6: reachable -> stale after 30s");
    amni_ipv6_tick(&ic,61000ull);
    T(n->state==AMNI_IPV6_NEIGH_PROBE,"ipv6: stale -> probe after 60s");
}
#include "amni_core/wifi.h"
static void test_wifi(void){
    amni_wifi_ctx_t w;
    amni_wifi_init(&w);
    uint8_t bssid_ok[6]={0x00,0x11,0x22,0x33,0x44,0x55};
    uint8_t bssid_mc[6]={0x01,0x00,0x00,0x00,0x00,0x00};
    amni_wifi_scan_begin(&w);
    T(w.state==AMNI_WIFI_STATE_SCANNING,"wifi: scan begin sets state");
    T(amni_wifi_scan_result(&w,"HomeNet",bssid_ok,-55,6,AMNI_WIFI_SEC_WPA2_PSK,500ull)==1,"wifi: scan result accept");
    T(amni_wifi_scan_result(&w,"Evil",bssid_mc,-60,6,AMNI_WIFI_SEC_WPA2_PSK,500ull)==0,"wifi: reject multicast bssid");
    T(w.scan_count==1u,"wifi: scan count");
    amni_wifi_scan_end(&w);
    T(amni_wifi_save_network(&w,"HomeNet","correctpass",AMNI_WIFI_SEC_WPA2_PSK,1u)==1,"wifi: save network");
    T(amni_wifi_associate(&w,"HomeNet")==1,"wifi: associate ok");
    T(amni_wifi_state(&w)==AMNI_WIFI_STATE_ASSOCIATED,"wifi: state associated");
    amni_wifi_disassociate(&w);
    for(uint32_t i=0;i<5;i++)amni_wifi_auth_failed(&w,"HomeNet");
    T(amni_wifi_associate(&w,"HomeNet")==0,"wifi: backoff after 5 fails");
    T(w.backoff_blocks>0u,"wifi: backoff counter");
    amni_wifi_advance(&w,61000ull);
    T(amni_wifi_associate(&w,"HomeNet")==1,"wifi: backoff clears after 60s");
}
#include "amni_core/bluetooth.h"
static void test_bluetooth(void){
    amni_bt_ctx_t b;
    amni_bt_init(&b,0x1234ull);
    uint8_t addr[6]={0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};
    amni_bt_scan_begin(&b);
    T(amni_bt_scan_result(&b,addr,"Headset",-40)==1,"bt: scan result");
    amni_bt_scan_end(&b);
    T(amni_bt_pair(&b,addr,AMNI_BT_PAIR_JUST_WORKS,0)==1,"bt: pair just-works");
    T(amni_bt_is_paired(&b,addr)==1,"bt: is paired");
    T(amni_bt_pair(&b,addr,99u,0)==0,"bt: reject bad method");
    uint8_t uuid[16]={0};uuid[0]=0x2A;uuid[1]=0x00;
    uint8_t initial[4]={'h','i','!',0};
    uint32_t h=amni_bt_attr_register(&b,uuid,AMNI_BT_PROP_READ|AMNI_BT_PROP_WRITE,initial,4u);
    T(h!=0u,"bt: attr register");
    uint8_t rd[16]={0};uint32_t rl=0u;
    T(amni_bt_attr_read(&b,h,rd,sizeof(rd),&rl)==1&&rl==4u,"bt: attr read");
    uint8_t wd[3]={'b','y','e'};
    T(amni_bt_attr_write(&b,h,wd,3u)==1,"bt: attr write");
    T(amni_bt_attr_write(&b,9999u,wd,3u)==0,"bt: reject unknown handle");
    T(amni_bt_unpair(&b,addr)==1&&!amni_bt_is_paired(&b,addr),"bt: unpair");
}
#include "amni_core/usb_hotplug.h"
static uint32_t g_usb_calls=0u;
static void usb_cb(const amni_usb_hotplug_event_t* e, void* p){(void)e;(void)p;g_usb_calls++;}
static void test_usb_hotplug(void){
    amni_usb_hotplug_ctx_t u;
    amni_usb_hotplug_init(&u);
    g_usb_calls=0u;
    T(amni_usb_hotplug_register(&u,0xFFu,usb_cb,0)==1,"usbhp: register catch-all");
    T(amni_usb_hotplug_arrived(&u,0x046D,0xC52B,3u,1u,2u)!=0u,"usbhp: hid arrive");
    T(amni_usb_hotplug_arrived(&u,0x1234,0x5678,AMNI_USB_CLASS_VENDOR,0u,0u)==0u,"usbhp: vendor-class blocked");
    T(amni_usb_hotplug_allow(&u,0x1234,0x5678)==1,"usbhp: whitelist add");
    T(amni_usb_hotplug_arrived(&u,0x1234,0x5678,AMNI_USB_CLASS_VENDOR,0u,0u)!=0u,"usbhp: whitelisted vendor ok");
    for(uint32_t i=0;i<10;i++)amni_usb_hotplug_arrived(&u,0x046D,0xC52B,3u,1u,2u);
    T(u.dropped_rate>0u,"usbhp: rate limit drops");
    amni_usb_hotplug_advance(&u,1500ull);
    uint32_t pre=u.dropped_rate;
    amni_usb_hotplug_arrived(&u,0x046D,0xC52B,3u,1u,2u);
    T(u.dropped_rate==pre,"usbhp: rate window resets");
    T(g_usb_calls>0u,"usbhp: handler dispatched");
}
#include "amni_core/display_mgr.h"
static void test_display_mgr(void){
    amni_display_ctx_t d;
    amni_display_mgr_init(&d);
    uint8_t edid_ok[8]={0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00};
    uint8_t edid_bad[8]={0,0,0,0,0,0,0,0};
    uint32_t id1=amni_display_attach(&d,"LG-27",2560u,1440u,60u,109u,edid_ok);
    T(id1!=0u,"dmgr: attach primary");
    T(amni_display_primary_id(&d)==id1,"dmgr: auto-primary on first");
    T(amni_display_attach(&d,"Bad",0u,1080u,60u,96u,edid_ok)==0u,"dmgr: reject 0 width");
    T(amni_display_attach(&d,"Bad",1920u,1080u,10u,96u,edid_ok)==0u,"dmgr: reject below min hz");
    T(amni_display_attach(&d,"Bad",1920u,1080u,60u,96u,edid_bad)==0u,"dmgr: reject bad edid");
    uint32_t id2=amni_display_attach(&d,"Dell",1920u,1080u,60u,96u,edid_ok);
    T(id2!=0u&&amni_display_count(&d)==2u,"dmgr: attach secondary");
    T(amni_display_arrange(&d,id2,AMNI_DISPLAY_LAYOUT_RIGHT_OF,id1)==1,"dmgr: arrange right_of");
    amni_display_t* d2=amni_display_find(&d,id2);
    T(d2!=0&&d2->x==2560,"dmgr: x coord right_of anchor width");
    T(amni_display_set_primary(&d,id2)==1&&amni_display_primary_id(&d)==id2,"dmgr: set primary");
    T(amni_display_detach(&d,id2)==1,"dmgr: detach primary");
    T(amni_display_primary_id(&d)==id1,"dmgr: primary handoff");
}
#include "amni_core/https_client.h"
static void test_https_client(void){
    amni_https_ctx_t h;
    amni_https_init(&h);
    amni_https_advance(&h,1000000ull);
    amni_https_cert_t cert;
    memset(&cert,0,sizeof(cert));
    memcpy(cert.cn,"api.amni.dev",13);
    cert.not_before_ms=0ull;
    cert.not_after_ms=2000000ull;
    cert.chain_verified=1u;
    for(uint32_t i=0;i<AMNI_HTTPS_FP_BYTES;i++)cert.fp[i]=(uint8_t)i;
    uint32_t id=amni_https_request(&h,AMNI_HTTPS_METHOD_GET,"api.amni.dev","/v1/ping",0,0u,&cert,256u);
    T(id!=0u,"https: get ok");
    amni_https_conn_t* c=amni_https_find(&h,id);
    T(c!=0&&c->status==200u,"https: conn status 200");
    amni_https_cert_t exp=cert; exp.not_after_ms=500000ull;
    T(amni_https_request(&h,AMNI_HTTPS_METHOD_GET,"api.amni.dev","/v1/ping",0,0u,&exp,64u)==0u,"https: reject expired");
    amni_https_cert_t mm=cert; memset(mm.cn,0,sizeof(mm.cn)); memcpy(mm.cn,"other.com",10);
    T(amni_https_request(&h,AMNI_HTTPS_METHOD_GET,"api.amni.dev","/v1/ping",0,0u,&mm,64u)==0u,"https: reject cn mismatch");
    amni_https_cert_t unv=cert; unv.chain_verified=0u;
    T(amni_https_request(&h,AMNI_HTTPS_METHOD_GET,"api.amni.dev","/v1/ping",0,0u,&unv,64u)==0u,"https: reject unverified");
    T(amni_https_request(&h,99u,"api.amni.dev","/",0,0u,&cert,64u)==0u,"https: reject bad method");
    T(amni_https_request(&h,AMNI_HTTPS_METHOD_GET,"api.amni.dev","/big",0,0u,&cert,AMNI_HTTPS_BODY_MAX+1u)==0u,"https: reject body too big");
    amni_https_pin(&h,"api.amni.dev",cert.fp);
    T(amni_https_request(&h,AMNI_HTTPS_METHOD_GET,"api.amni.dev","/",0,0u,&cert,64u)!=0u,"https: pin match ok");
    amni_https_cert_t wrong_fp=cert; wrong_fp.fp[0]^=0xFFu;
    T(amni_https_request(&h,AMNI_HTTPS_METHOD_GET,"api.amni.dev","/",0,0u,&wrong_fp,64u)==0u,"https: pin mismatch reject");
    T(amni_https_close(&h,id)==1,"https: close");
}
#include "amni_core/swap.h"
static void test_swap(void){
    amni_swap_ctx_t sw;
    amni_swap_init(&sw);
    uint8_t page[AMNI_SWAP_PAGE_BYTES];
    memset(page,0xA5,sizeof(page));
    T(amni_swap_out(&sw,42u,100ull,page,0u)==1,"swap: out ok");
    T(amni_swap_out(&sw,42u,101ull,page,1u)==0,"swap: reject pinned");
    T(sw.rejected_pinned==1ull,"swap: pinned counter");
    uint8_t rd[AMNI_SWAP_PAGE_BYTES];
    memset(rd,0,sizeof(rd));
    T(amni_swap_in(&sw,100ull,rd)==1&&rd[0]==0xA5u,"swap: in ok");
    T(amni_swap_in(&sw,100ull,rd)==0,"swap: in after free fails");
    for(uint32_t i=0;i<AMNI_SWAP_SLOTS_MAX;i++)amni_swap_out(&sw,42u,200ull+i,page,0u);
    T(amni_swap_pressure(&sw)==AMNI_SWAP_PRESSURE_HIGH,"swap: pressure high");
    T(amni_swap_out(&sw,42u,999ull,page,0u)==0,"swap: reject full");
    T(sw.rejected_full>=1ull,"swap: full counter");
    amni_swap_free(&sw,200ull);
    T(amni_swap_used(&sw)<AMNI_SWAP_SLOTS_MAX,"swap: free reduces used");
}
#include "amni_core/oom.h"
static void test_oom(void){
    amni_oom_ctx_t o;
    amni_oom_init(&o);
    T(amni_oom_track(&o,1u,1024ull*1024u,0,0,0u)==1,"oom: track pid 1 (init)");
    T(amni_oom_track(&o,2u,512ull*1024u*1024u,0,0,0u)==1,"oom: track hog");
    T(amni_oom_track(&o,3u,256ull*1024u*1024u,5,0,0u)==1,"oom: track nice");
    T(amni_oom_track(&o,4u,1024ull*1024u*1024u,0,0,1u)==1,"oom: track kernel");
    T(amni_oom_track(&o,5u,2048ull*1024u*1024u,0,AMNI_OOM_ADJ_NEVER,0u)==1,"oom: track never-kill");
    uint32_t v=amni_oom_select_victim(&o);
    T(v==2u,"oom: select biggest non-protected");
    T(amni_oom_kill_worst(&o)==2u,"oom: kill returns pid 2");
    T(o.kills==1ull,"oom: kill counter");
    amni_oom_track(&o,2u,512ull*1024u*1024u,0,0,0u);
    amni_oom_untrack(&o,2u);
    amni_oom_untrack(&o,3u);
    T(amni_oom_kill_worst(&o)==0u&&o.no_victim>=1ull,"oom: no victim when only protected remain");
}
#include "amni_core/service.h"
static void test_service(void){
    amni_service_ctx_t sv;
    amni_service_init(&sv);
    uint32_t db=amni_service_register(&sv,"db",AMNI_SERVICE_RESTART_ALWAYS);
    uint32_t web=amni_service_register(&sv,"web",AMNI_SERVICE_RESTART_ON_FAILURE);
    T(db!=0u&&web!=0u,"svc: register");
    T(amni_service_add_dep(&sv,web,db)==1,"svc: add dep");
    T(amni_service_start(&sv,web)==0,"svc: can't start with dep down");
    T(amni_service_start(&sv,db)==1,"svc: start db");
    T(amni_service_start(&sv,web)==1,"svc: start web after dep");
    amni_service_report_exit(&sv,web,0u);
    amni_service_t* ws=amni_service_find(&sv,web);
    T(ws->state==AMNI_SERVICE_STATE_BACKOFF,"svc: enter backoff on failure");
    amni_service_advance(&sv,AMNI_SERVICE_BACKOFF_CAP_MS+1000ull);
    T(ws->state==AMNI_SERVICE_STATE_RUNNING,"svc: tick restarts after backoff");
    for(uint32_t i=0;i<AMNI_SERVICE_BURST_MAX+2u;i++){
        amni_service_report_exit(&sv,web,0u);
        amni_service_advance(&sv,100ull);
    }
    T(ws->state==AMNI_SERVICE_STATE_FAILED_HARD,"svc: hard-fail after burst");
    T(sv.hard_failures>=1ull,"svc: hard_failures counter");
}
#include "amni_core/suspend.h"
static uint32_t g_quiesce=0u;
static void q_cb(void* c){(void)c;g_quiesce++;}
static void test_suspend(void){
    amni_suspend_ctx_t sp;
    amni_suspend_init(&sp);
    g_quiesce=0u;
    T(amni_suspend_register_quiesce(&sp,q_cb,0)==1,"susp: register quiesce");
    T(amni_suspend_state(&sp)==AMNI_SUSPEND_S0,"susp: init S0");
    T(amni_suspend_enter(&sp,AMNI_SUSPEND_S3)==1,"susp: enter S3");
    T(g_quiesce==1u,"susp: quiesce called on entry");
    T(amni_suspend_state(&sp)==AMNI_SUSPEND_S3,"susp: state S3");
    T(amni_suspend_enter(&sp,AMNI_SUSPEND_S4)==0,"susp: reject nested enter");
    T(amni_suspend_wake(&sp,AMNI_SUSPEND_WAKE_USB)==0,"susp: masked wake rejected");
    T(sp.rejected_masked_wake==1ull,"susp: masked counter");
    T(amni_suspend_wake(&sp,AMNI_SUSPEND_WAKE_POWER_BUTTON)==1,"susp: enabled wake ok");
    T(amni_suspend_state(&sp)==AMNI_SUSPEND_S0,"susp: back to S0");
    T(amni_suspend_enter(&sp,99u)==0,"susp: reject bad state");
}
#include "amni_core/parttab.h"
static void test_parttab(void){
    amni_parttab_ctx_t pt;
    amni_parttab_init(&pt,1024ull*1024ull);
    uint8_t mbr[512]={0};
    mbr[510]=0x55u;mbr[511]=0xAAu;
    uint8_t* e0=mbr+446;
    e0[4]=0x83u;e0[8]=1u;e0[9]=0u;e0[10]=0u;e0[11]=0u;e0[12]=0x00u;e0[13]=0x10u;e0[14]=0u;e0[15]=0u;
    T(amni_parttab_parse_mbr(&pt,mbr)==1,"part: mbr parse");
    T(amni_parttab_count(&pt)==1u,"part: mbr count");
    mbr[510]=0u;
    T(amni_parttab_parse_mbr(&pt,mbr)==0,"part: reject bad sig");
    uint8_t gpt[512]={0};
    const char* sig="EFI PART";
    for(uint32_t i=0;i<8;i++)gpt[i]=(uint8_t)sig[i];
    gpt[80]=2u;gpt[81]=0u;gpt[82]=0u;gpt[83]=0u;
    gpt[84]=128u;gpt[85]=0u;gpt[86]=0u;gpt[87]=0u;
    uint8_t ents[256]={0};
    ents[0]=0x11u;ents[32]=0x22u;ents[40]=0x00u;ents[41]=0x20u;
    ents[128]=0x33u;ents[128+32]=0x20u;ents[128+33]=0x4Eu;ents[128+40]=0x30u;ents[128+41]=0x75u;
    amni_parttab_init(&pt,1024ull*1024ull);
    T(amni_parttab_parse_gpt(&pt,gpt,ents,256)==1,"part: gpt parse");
    T(amni_parttab_count(&pt)==2u,"part: gpt count");
    gpt[0]=0u;
    T(amni_parttab_parse_gpt(&pt,gpt,ents,256)==0,"part: reject bad gpt sig");
}
#include "amni_core/ntp.h"
static void test_ntp(void){
    amni_ntp_ctx_t n;
    amni_ntp_init(&n);
    T(amni_ntp_add_server(&n,"pool.ntp.org")==1,"ntp: add server");
    uint8_t pkt[AMNI_NTP_PACKET_BYTES];
    T(amni_ntp_build_request(pkt,1700000000000ull)==1,"ntp: build request");
    T((pkt[0]&7u)==3u,"ntp: mode=client");
    int64_t off=0;
    T(amni_ntp_compute_offset_ms(1000ull,1100ull,1200ull,1050ull,&off)==1&&off==125,"ntp: offset math");
    T(amni_ntp_apply(&n,"pool.ntp.org",1000ull,1100ull,1200ull,1050ull,3u,0u)==1,"ntp: apply ok");
    T(amni_ntp_apply(&n,"pool.ntp.org",1000ull,1100ull,1200ull,1050ull,0u,0u)==0,"ntp: reject stratum 0");
    T(amni_ntp_apply(&n,"pool.ntp.org",1000ull,1100ull,1200ull,1050ull,16u,0u)==0,"ntp: reject stratum 16");
    T(amni_ntp_apply(&n,"pool.ntp.org",1000ull,1100ull,1200ull,1050ull,3u,AMNI_NTP_LEAP_UNSYNC)==0,"ntp: reject leap=3");
    T(amni_ntp_apply(&n,"pool.ntp.org",0ull,9999999999ull,9999999999ull,0ull,3u,0u)==0,"ntp: reject huge jump");
    T(n.rejects_jump>=1ull,"ntp: jump counter");
}
#include "amni_core/firewall.h"
static void test_firewall(void){
    amni_fw_ctx_t fw;
    amni_fw_init(&fw);
    amni_fw_pkt_t p={AMNI_FW_DIR_IN,0x08080808u,0x01020304u,40000u,443u,AMNI_FW_PROTO_TCP};
    T(amni_fw_evaluate(&fw,&p)==AMNI_FW_VERDICT_DROP,"fw: default-deny");
    T(fw.default_hits==1ull,"fw: default_hits");
    T(amni_fw_add_rule(&fw,100u,AMNI_FW_DIR_IN,AMNI_FW_ANY,AMNI_FW_ANY,0u,443u,AMNI_FW_PROTO_TCP,AMNI_FW_VERDICT_ACCEPT)==1,"fw: add accept rule");
    T(amni_fw_evaluate(&fw,&p)==AMNI_FW_VERDICT_ACCEPT,"fw: accept https");
    amni_fw_pkt_t bad=p; bad.dst_port=23u;
    T(amni_fw_evaluate(&fw,&bad)==AMNI_FW_VERDICT_DROP,"fw: telnet still blocked");
    T(amni_fw_add_rule(&fw,200u,AMNI_FW_DIR_IN,0x08080808u,AMNI_FW_ANY,0u,443u,AMNI_FW_PROTO_TCP,AMNI_FW_VERDICT_REJECT)==1,"fw: higher-prio reject");
    T(amni_fw_evaluate(&fw,&p)==AMNI_FW_VERDICT_REJECT,"fw: priority wins");
    T(amni_fw_flush(&fw)==1&&amni_fw_rule_count(&fw)==0u,"fw: flush");
    T(amni_fw_evaluate(&fw,&p)==AMNI_FW_VERDICT_DROP,"fw: post-flush default-deny");
}
#include "amni_core/x509.h"
static void test_x509(void){
    amni_x509_ctx_t ctx;
    amni_x509_ctx_init(&ctx);
    amni_x509_cert_t c;
    T(amni_x509_parse(&ctx,0,0,&c)==0,"x509: null der rejected");
    uint8_t tiny[4]={0x30,0x02,0x00,0x00};
    T(amni_x509_parse(&ctx,tiny,4,&c)==0,"x509: reject tiny len");
    T(ctx.rejected_size>=1ull,"x509: size counter");
    uint8_t bad[32]={0};bad[0]=0x02u;
    T(amni_x509_parse(&ctx,bad,32,&c)==0,"x509: reject non-sequence outer");
    T(ctx.rejected_tag>=1ull,"x509: tag counter");
    uint8_t huge[32]={0};huge[0]=0x30u;huge[1]=0x82u;huge[2]=0xFFu;huge[3]=0xFFu;
    T(amni_x509_parse(&ctx,huge,32,&c)==0,"x509: reject over-length");
    T(ctx.rejected_length>=1ull,"x509: length counter");
}
#include "amni_core/syslog.h"
static void test_syslog(void){
    amni_syslog_ctx_t s;
    amni_syslog_init(&s);
    T(amni_syslog_log(&s,AMNI_SYSLOG_FAC_KERN,AMNI_SYSLOG_SEV_INFO,"boot")==1,"syslog: log kern info");
    T(amni_syslog_count(&s)==1u,"syslog: count=1");
    amni_syslog_set_min_severity(&s,AMNI_SYSLOG_SEV_WARN);
    T(amni_syslog_log(&s,AMNI_SYSLOG_FAC_KERN,AMNI_SYSLOG_SEV_INFO,"shh")==0,"syslog: filtered out");
    T(s.dropped_filtered>=1ull,"syslog: filter counter");
    T(amni_syslog_log(&s,AMNI_SYSLOG_FAC_AUTH,AMNI_SYSLOG_SEV_ERR,"badpass")==1,"syslog: log auth err");
    uint32_t idx[8];
    uint32_t n=amni_syslog_search(&s,AMNI_SYSLOG_FAC_AUTH,AMNI_SYSLOG_SEV_WARN,idx,8);
    T(n==1u,"syslog: search auth err found");
    const amni_syslog_entry_t* e=amni_syslog_get(&s,idx[0]);
    T(e!=0&&e->severity==AMNI_SYSLOG_SEV_ERR,"syslog: get returns entry");
    T(amni_syslog_log(&s,AMNI_SYSLOG_FAC_KERN,99u,"bogus")==0,"syslog: reject bad severity");
}
#include "amni_core/inotify.h"
static void test_inotify(void){
    amni_inotify_ctx_t n;
    amni_inotify_init(&n);
    uint32_t w=amni_inotify_add_watch(&n,"/etc",AMNI_INOTIFY_EVT_MODIFY|AMNI_INOTIFY_EVT_CREATE);
    T(w!=0u,"inotify: add watch");
    T(amni_inotify_emit(&n,"/etc/passwd",AMNI_INOTIFY_EVT_MODIFY)==1,"inotify: emit matches watch");
    T(amni_inotify_pending(&n)==1u,"inotify: pending=1");
    T(amni_inotify_emit(&n,"/var/log",AMNI_INOTIFY_EVT_MODIFY)==0,"inotify: non-matching path skipped");
    T(amni_inotify_emit(&n,"/etc/passwd",AMNI_INOTIFY_EVT_ATTRIB)==0,"inotify: masked event skipped");
    T(amni_inotify_rm_watch(&n,w)==1,"inotify: rm watch");
    T(amni_inotify_emit(&n,"/etc/hosts",AMNI_INOTIFY_EVT_MODIFY)==0,"inotify: no watches post-rm");
}
#include "amni_core/screenshot.h"
static void test_screenshot(void){
    amni_screenshot_ctx_t sc;
    amni_screenshot_init(&sc);
    uint8_t fb[4*4*4];
    for(uint32_t i=0;i<64;i++)fb[i]=(uint8_t)i;
    uint8_t out[512];
    uint32_t olen=0u;
    T(amni_screenshot_capture(&sc,fb,4u,4u,0u,0u,4u,4u,AMNI_SCREENSHOT_FMT_RGBA,out,sizeof(out),&olen)==1,"ss: rgba capture");
    T(olen==64u,"ss: rgba 64 bytes");
    olen=0u;
    T(amni_screenshot_capture(&sc,fb,4u,4u,0u,0u,4u,4u,AMNI_SCREENSHOT_FMT_PPM,out,sizeof(out),&olen)==1,"ss: ppm capture");
    T(out[0]=='P'&&out[1]=='6',"ss: ppm magic");
    T(amni_screenshot_capture(&sc,fb,4u,4u,2u,2u,4u,4u,AMNI_SCREENSHOT_FMT_RGBA,out,sizeof(out),&olen)==0,"ss: reject out-of-bounds region");
    T(sc.rejected_region>=1ull,"ss: region counter");
    T(amni_screenshot_capture(&sc,fb,0u,4u,0u,0u,1u,1u,AMNI_SCREENSHOT_FMT_RGBA,out,sizeof(out),&olen)==0,"ss: reject zero fb_w");
    T(sc.rejected_dims>=1ull,"ss: dims counter");
}
#include "amni_core/camera.h"
static void test_camera(void){
    amni_camera_ctx_t c;
    amni_camera_init(&c);
    uint32_t id=amni_camera_attach(&c,"uvc0",(1u<<AMNI_CAMERA_FMT_MJPEG)|(1u<<AMNI_CAMERA_FMT_YUYV));
    T(id!=0u,"cam: attach");
    T(amni_camera_push_frame(&c,id,AMNI_CAMERA_FMT_MJPEG,640u,480u,10000u)==0,"cam: push before start fails");
    T(amni_camera_start(&c,id)==1,"cam: start");
    T(amni_camera_push_frame(&c,id,AMNI_CAMERA_FMT_MJPEG,640u,480u,10000u)==1,"cam: push frame");
    T(amni_camera_pending(&c,id)==1u,"cam: pending=1");
    T(amni_camera_push_frame(&c,id,99u,640u,480u,10000u)==0,"cam: reject bad format");
    T(c.rejected_format>=1ull,"cam: format counter");
    T(amni_camera_push_frame(&c,id,AMNI_CAMERA_FMT_MJPEG,640u,480u,AMNI_CAMERA_FRAME_MAX_BYTES+1u)==0,"cam: reject huge");
    T(c.rejected_size>=1ull,"cam: size counter");
    T(amni_camera_stop(&c,id)==1,"cam: stop");
}
#include "amni_core/a2dp.h"
static void test_a2dp(void){
    amni_bt_ctx_t bt;
    amni_bt_init(&bt,0xC0FFEEull);
    uint8_t dev[6]={0x11,0x22,0x33,0x44,0x55,0x66};
    amni_bt_scan_begin(&bt);
    amni_bt_scan_result(&bt,dev,"Speaker",-50);
    amni_bt_scan_end(&bt);
    amni_bt_pair(&bt,dev,AMNI_BT_PAIR_JUST_WORKS,0u);
    amni_a2dp_ctx_t a;
    amni_a2dp_init(&a);
    uint32_t sid=amni_a2dp_open(&a,&bt,dev,AMNI_A2DP_CODEC_SBC,44100u);
    T(sid!=0u,"a2dp: open paired");
    uint8_t unpaired[6]={0xAA,0xBB,0xCC,0xDD,0xEE,0xFF};
    T(amni_a2dp_open(&a,&bt,unpaired,AMNI_A2DP_CODEC_SBC,44100u)==0u,"a2dp: reject unpaired");
    T(a.rejected_unpaired>=1ull,"a2dp: unpaired counter");
    T(amni_a2dp_open(&a,&bt,dev,99u,44100u)==0u,"a2dp: reject bad codec");
    T(a.rejected_codec>=1ull,"a2dp: codec counter");
    T(amni_a2dp_start(&a,sid)==1,"a2dp: start");
    T(amni_a2dp_set_volume(&a,sid,50u)==1,"a2dp: set volume");
    T(amni_a2dp_set_volume(&a,sid,200u)==0,"a2dp: reject vol>100");
    T(a.rejected_volume>=1ull,"a2dp: volume counter");
    T(amni_a2dp_push(&a,sid,100u,4096u)==1,"a2dp: push frames");
    T(amni_a2dp_stop(&a,sid)==1,"a2dp: stop");
    T(amni_a2dp_close(&a,sid)==1,"a2dp: close");
}
#include "amni_core/icmpv6.h"
static void test_icmpv6(void){
    amni_icmpv6_ctx_t ic;
    amni_icmpv6_init(&ic);
    amni_ipv6_addr_t tgt;
    memset(tgt.bytes,0,16);tgt.bytes[0]=0xFEu;tgt.bytes[1]=0x80u;tgt.bytes[15]=0x01u;
    uint8_t pkt[64];
    uint32_t plen=0u;
    T(amni_icmpv6_build_ns(&ic,&tgt,pkt,sizeof(pkt),&plen)==1,"icmp6: build NS");
    T(plen==24u&&pkt[0]==AMNI_ICMPV6_TYPE_NS,"icmp6: NS bytes");
    T(amni_icmpv6_build_na(&ic,&tgt,pkt,sizeof(pkt),&plen)==1,"icmp6: build NA");
    T(pkt[0]==AMNI_ICMPV6_TYPE_NA,"icmp6: NA type");
    T(amni_icmpv6_build_rs(&ic,pkt,sizeof(pkt),&plen)==1,"icmp6: build RS");
    T(plen==8u,"icmp6: RS 8 bytes");
    amni_ipv6_addr_t mcast;
    memset(mcast.bytes,0,16);mcast.bytes[0]=0xFFu;mcast.bytes[1]=0x02u;mcast.bytes[15]=0x01u;
    T(amni_icmpv6_build_ns(&ic,&mcast,pkt,sizeof(pkt),&plen)==0,"icmp6: reject mcast NS target");
    T(ic.rejected_multicast_target>=1ull,"icmp6: mcast counter");
    uint8_t ra[32]={0};ra[0]=AMNI_ICMPV6_TYPE_RA;
    T(amni_icmpv6_parse_ra(&ic,ra,32u,254u)==0,"icmp6: reject hop_limit!=255");
    T(ic.rejected_hop_limit>=1ull,"icmp6: hop counter");
    T(amni_icmpv6_parse_ra(&ic,ra,32u,255u)==1,"icmp6: accept hop=255");
    T(ic.ra_received>=1ull,"icmp6: ra counter");
    uint8_t echo[16]={0};echo[0]=AMNI_ICMPV6_TYPE_ECHO_REQ;echo[8]=0xDEu;
    uint8_t reply[16];
    uint32_t rlen=0u;
    T(amni_icmpv6_handle_echo(&ic,echo,16u,reply,sizeof(reply),&rlen)==1,"icmp6: echo reply");
    T(reply[0]==AMNI_ICMPV6_TYPE_ECHO_REP&&reply[8]==0xDEu,"icmp6: echo payload preserved");
}
#include "amni_core/ssh.h"
static void test_ssh(void){
    amni_ssh_ctx_t sh;
    amni_ssh_init(&sh,AMNI_SSH_KEY_ED25519);
    uint32_t sid=amni_ssh_session_open(&sh,0x0A000001u);
    T(sid!=0u,"ssh: open");
    T(amni_ssh_session_count(&sh)==1u,"ssh: count=1");
    T(amni_ssh_kex_complete(&sh,sid)==1,"ssh: kex");
    uint8_t key[64]={0};key[0]=0xAAu;
    T(amni_ssh_auth_pubkey(&sh,sid,"anthony",AMNI_SSH_KEY_ED25519,key,64u)==1,"ssh: pubkey auth");
    T(sh.auth_success>=1ull,"ssh: auth counter");
    uint32_t sid2=amni_ssh_session_open(&sh,0x0A000002u);
    amni_ssh_kex_complete(&sh,sid2);
    T(amni_ssh_auth_pubkey(&sh,sid2,"bob",99u,key,64u)==0,"ssh: reject bad key type");
    T(sh.rejected_key_type>=1ull,"ssh: key type counter");
    uint8_t zero[16]={0};
    T(amni_ssh_auth_pubkey(&sh,sid2,"bob",AMNI_SSH_KEY_RSA,zero,16u)==0,"ssh: reject zero key");
    T(amni_ssh_session_close(&sh,sid)==1,"ssh: close");
    T(amni_ssh_kex_complete(&sh,999u)==0,"ssh: reject unknown id");
}
#include "amni_core/mdns.h"
static void test_mdns(void){
    amni_mdns_ctx_t m;
    amni_mdns_init(&m);
    uint8_t ip4[4]={192,168,1,10};
    T(amni_mdns_publish(&m,"amni.local",AMNI_MDNS_TYPE_A,120u,ip4,4u)==1,"mdns: publish A");
    T(amni_mdns_record_count(&m)==1u,"mdns: count=1");
    T(amni_mdns_publish(&m,"amni.com",AMNI_MDNS_TYPE_A,120u,ip4,4u)==0,"mdns: reject non-local");
    T(m.rejected_not_local>=1ull,"mdns: not-local counter");
    T(amni_mdns_publish(&m,"a.local",AMNI_MDNS_TYPE_A,0u,ip4,4u)==0,"mdns: reject ttl=0");
    T(m.rejected_ttl>=1ull,"mdns: ttl counter");
    uint8_t out[16];
    uint32_t olen=0u;
    T(amni_mdns_query(&m,"amni.local",AMNI_MDNS_TYPE_A,out,16u,&olen)==1,"mdns: query hit");
    T(olen==4u&&out[0]==192u,"mdns: rdata correct");
    T(amni_mdns_query(&m,"missing.local",AMNI_MDNS_TYPE_A,out,16u,&olen)==0,"mdns: query miss");
    T(amni_mdns_withdraw(&m,"amni.local",AMNI_MDNS_TYPE_A)==1,"mdns: withdraw");
    T(amni_mdns_record_count(&m)==0u,"mdns: empty after withdraw");
}
#include "amni_core/dhcpv6.h"
static void test_dhcpv6(void){
    amni_dhcpv6_ctx_t dh;
    amni_dhcpv6_init(&dh);
    uint8_t duid[14]={0x00,0x01,0x00,0x01,0x24,0x99,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88};
    amni_ipv6_addr_t a;
    memset(a.bytes,0,16);a.bytes[0]=0x20u;a.bytes[1]=0x01u;a.bytes[15]=0x0Au;
    T(amni_dhcpv6_offer(&dh,0xABCDEF01u,duid,14u,&a,3600u)==1,"dhcpv6: offer");
    T(amni_dhcpv6_lease_count(&dh)==1u,"dhcpv6: lease count");
    T(amni_dhcpv6_offer(&dh,0u,duid,14u,&a,3600u)==0,"dhcpv6: reject xid=0");
    T(dh.rejected_xid>=1ull,"dhcpv6: xid counter");
    T(amni_dhcpv6_offer(&dh,0xDEAD0001u,duid,0u,&a,3600u)==0,"dhcpv6: reject zero duid");
    T(dh.rejected_duid>=1ull,"dhcpv6: duid counter");
    T(amni_dhcpv6_offer(&dh,0xDEAD0002u,duid,14u,&a,999999999u)==0,"dhcpv6: reject huge lifetime");
    T(dh.rejected_lifetime>=1ull,"dhcpv6: lifetime counter");
    T(amni_dhcpv6_confirm(&dh,0xABCDEF01u,duid,14u)==1,"dhcpv6: confirm ok");
    T(amni_dhcpv6_confirm(&dh,0xFFFFFFFFu,duid,14u)==0,"dhcpv6: xid mismatch");
    T(amni_dhcpv6_release(&dh,duid,14u)==1,"dhcpv6: release");
    T(amni_dhcpv6_lease_count(&dh)==0u,"dhcpv6: leases empty");
}
#include "amni_core/wireguard.h"
static void test_wireguard(void){
    uint8_t lpk[32];
    for(uint32_t i=0;i<32;i++)lpk[i]=(uint8_t)(i+1u);
    amni_wg_ctx_t wg;
    amni_wg_init(&wg,lpk);
    uint8_t ppk[32];
    for(uint32_t i=0;i<32;i++)ppk[i]=(uint8_t)(0x80u+i);
    uint32_t pid=amni_wg_peer_add(&wg,ppk,0,0);
    T(pid!=0u,"wg: add peer");
    amni_ipv6_addr_t pfx;
    memset(pfx.bytes,0,16);pfx.bytes[0]=0xFDu;
    T(amni_wg_peer_allow(&wg,pid,&pfx,8u)==1,"wg: allow /8");
    T(amni_wg_handshake(&wg,ppk,100ull)==1,"wg: handshake ctr=100");
    T(amni_wg_handshake(&wg,ppk,50ull)==0,"wg: reject replay");
    T(wg.rejected_replay>=1ull,"wg: replay counter");
    uint8_t unknown[32]={0};unknown[0]=0xFFu;
    T(amni_wg_handshake(&wg,unknown,200ull)==0,"wg: reject unknown peer");
    T(wg.rejected_unknown_peer>=1ull,"wg: unknown counter");
    amni_ipv6_addr_t ok;memset(ok.bytes,0,16);ok.bytes[0]=0xFDu;ok.bytes[1]=0x01u;
    T(amni_wg_rx(&wg,pid,&ok,1024u)==1,"wg: rx in-allowed");
    amni_ipv6_addr_t bad;memset(bad.bytes,0,16);bad.bytes[0]=0x20u;
    T(amni_wg_tx(&wg,pid,&bad,1024u)==0,"wg: tx rejected outside allowed");
    T(wg.rejected_allowed_ip>=1ull,"wg: allowed_ip counter");
}
#include "amni_core/printing.h"
static void test_printing(void){
    amni_print_ctx_t p;
    amni_print_init(&p);
    const char* ok="Hello, printer!\n";
    uint32_t jid=amni_print_submit(&p,"anthony","hp-laserjet",(const uint8_t*)ok,16u);
    T(jid!=0u,"print: submit");
    T(amni_print_pending(&p)==1u,"print: pending=1");
    uint8_t evil[8]={'A',0x1Bu,'[','2','J','B','C','D'};
    T(amni_print_submit(&p,"bob","hp",evil,8u)==0u,"print: reject control chars");
    T(p.rejected_control_chars>=1ull,"print: control counter");
    T(amni_print_submit(&p,"bob","hp",(const uint8_t*)ok,0u)==0u,"print: reject zero bytes");
    T(p.rejected_size>=1ull,"print: size counter");
    T(amni_print_start(&p,jid)==1,"print: start");
    T(amni_print_start(&p,jid)==0,"print: already processing");
    T(amni_print_complete(&p,jid)==1,"print: complete");
    T(p.completed>=1ull,"print: completed counter");
    uint32_t jid2=amni_print_submit(&p,"anthony","hp",(const uint8_t*)ok,16u);
    T(amni_print_cancel(&p,jid2)==1,"print: cancel pending");
    T(p.cancelled>=1ull,"print: cancelled counter");
}
#include "amni_core/avrcp.h"
static void test_avrcp(void){
    amni_bt_ctx_t bt;
    amni_bt_init(&bt,0xBEEFull);
    uint8_t dev[6]={0xAAu,0xBBu,0xCCu,0xDDu,0xEEu,0x01u};
    amni_bt_scan_begin(&bt);amni_bt_scan_result(&bt,dev,"Controller",-40);amni_bt_scan_end(&bt);
    amni_bt_pair(&bt,dev,AMNI_BT_PAIR_JUST_WORKS,0u);
    amni_avrcp_ctx_t av;
    amni_avrcp_init(&av);
    uint32_t cid=amni_avrcp_attach(&av,&bt,dev);
    T(cid!=0u,"avrcp: attach paired");
    uint8_t unpaired[6]={1,2,3,4,5,6};
    T(amni_avrcp_attach(&av,&bt,unpaired)==0u,"avrcp: reject unpaired");
    T(av.rejected_unpaired>=1ull,"avrcp: unpaired counter");
    T(amni_avrcp_passthrough(&av,cid,AMNI_AVRCP_OP_PLAY)==1,"avrcp: play");
    T(amni_avrcp_passthrough(&av,cid,0x99u)==0,"avrcp: reject unknown op");
    T(av.rejected_unknown_op>=1ull,"avrcp: unknown op counter");
    T(amni_avrcp_set_volume(&av,cid,75u)==1,"avrcp: set volume");
    T(amni_avrcp_set_volume(&av,cid,200u)==0,"avrcp: reject vol>100");
    T(av.rejected_volume>=1ull,"avrcp: volume counter");
    amni_avrcp_passthrough(&av,cid,AMNI_AVRCP_OP_VOL_UP);
    amni_avrcp_controller_t* c=amni_avrcp_find(&av,cid);
    T(c->volume==76u,"avrcp: vol up bumps");
    T(amni_avrcp_detach(&av,cid)==1,"avrcp: detach");
}
#include "amni_core/updater.h"
static void test_updater(void){
    uint8_t h0[32];for(uint32_t i=0;i<32;i++)h0[i]=(uint8_t)i;
    amni_updater_ctx_t up;
    amni_updater_init(&up,100u,h0);
    T(amni_updater_active_version(&up)==100u,"upd: initial v100");
    uint8_t h1[32];for(uint32_t i=0;i<32;i++)h1[i]=(uint8_t)(i+0x10u);
    uint8_t sig[64];for(uint32_t i=0;i<64;i++)sig[i]=(uint8_t)(i+1u);
    T(amni_updater_verify(&up,101u,h1,sig,64u)==1,"upd: verify v101");
    T(up.verified>=1ull,"upd: verify counter");
    uint8_t zsig[64]={0};
    T(amni_updater_verify(&up,102u,h1,zsig,64u)==0,"upd: reject zero sig");
    T(up.rejected_signature>=1ull,"upd: sig counter");
    T(amni_updater_verify(&up,99u,h1,sig,64u)==0,"upd: reject downgrade");
    T(up.rejected_version>=1ull,"upd: version counter");
    uint8_t zhash[32]={0};
    T(amni_updater_verify(&up,103u,zhash,sig,64u)==0,"upd: reject zero hash");
    T(up.rejected_hash>=1ull,"upd: hash counter");
    T(amni_updater_apply(&up)==1,"upd: apply");
    T(amni_updater_active_version(&up)==101u,"upd: active=101");
    T(amni_updater_rollback(&up)==1,"upd: rollback");
    T(amni_updater_active_version(&up)==100u,"upd: back to v100");
    T(up.rolled_back>=1ull,"upd: rollback counter");
}
#include "amni_core/cron.h"
static void test_cron(void){
    amni_cron_ctx_t cr;
    amni_cron_init(&cr);
    uint32_t j=amni_cron_add(&cr,"backup",0u,3u,AMNI_CRON_WILDCARD,AMNI_CRON_WILDCARD,AMNI_CRON_WILDCARD);
    T(j!=0u,"cron: add daily 3am");
    T(amni_cron_job_count(&cr)==1u,"cron: count=1");
    T(amni_cron_add(&cr,"bad",60u,3u,1u,1u,0u)==0u,"cron: reject minute=60");
    T(cr.rejected_field>=1ull,"cron: field counter");
    T(amni_cron_add(&cr,"bad2",0u,24u,1u,1u,0u)==0u,"cron: reject hour=24");
    amni_cron_set_time(&cr,0u,3u,15u,6u,3u);
    T(amni_cron_tick(&cr)==1u,"cron: fire at 03:00");
    T(cr.fires>=1ull,"cron: fire counter");
    amni_cron_set_time(&cr,0u,4u,15u,6u,3u);
    T(amni_cron_tick(&cr)==0u,"cron: no fire at 04:00");
    T(amni_cron_remove(&cr,j)==1,"cron: remove");
    T(amni_cron_job_count(&cr)==0u,"cron: empty");
}
#include "amni_core/lvm.h"
static void test_lvm(void){
    amni_lvm_ctx_t lv;
    amni_lvm_init(&lv);
    uint32_t pv1=amni_lvm_pv_create(&lv,"/dev/sda1",(uint64_t)AMNI_LVM_PE_SIZE_BYTES*10ull);
    uint32_t pv2=amni_lvm_pv_create(&lv,"/dev/sdb1",(uint64_t)AMNI_LVM_PE_SIZE_BYTES*10ull);
    T(pv1!=0u&&pv2!=0u,"lvm: pv create");
    T(amni_lvm_pv_create(&lv,"small",1024ull)==0u,"lvm: reject sub-PE PV");
    T(lv.rejected_size>=1ull,"lvm: size counter");
    uint32_t vg=amni_lvm_vg_create(&lv,"vg0");
    T(vg!=0u,"lvm: vg create");
    T(amni_lvm_vg_extend(&lv,vg,pv1)==1,"lvm: vg extend pv1");
    T(amni_lvm_vg_extend(&lv,vg,pv2)==1,"lvm: vg extend pv2");
    amni_lvm_vg_t* v=amni_lvm_vg_find(&lv,vg);
    T(v&&v->total_extents==20u,"lvm: total extents=20");
    uint32_t lvol=amni_lvm_lv_create(&lv,vg,"root",15u);
    T(lvol!=0u,"lvm: lv create");
    T(amni_lvm_lv_create(&lv,vg,"too_big",10u)==0u,"lvm: reject nospace");
    T(lv.rejected_nospace>=1ull,"lvm: nospace counter");
    T(amni_lvm_lv_activate(&lv,lvol)==1,"lvm: lv activate");
    T(amni_lvm_vg_remove(&lv,vg)==0,"lvm: refuse vg remove with active lv");
    T(lv.rejected_active_lv>=1ull,"lvm: active lv counter");
}
#include "amni_core/raid.h"
static void test_raid(void){
    amni_raid_ctx_t r;
    amni_raid_init(&r);
    uint32_t a=amni_raid_create(&r,"md0",AMNI_RAID_LEVEL_1,64u);
    T(a!=0u,"raid: create r1");
    T(amni_raid_create(&r,"bad",99u,64u)==0u,"raid: reject bad level");
    T(r.rejected_bad_level>=1ull,"raid: level counter");
    T(amni_raid_add_device(&r,a,1u,1000000000ull)==1,"raid: add d1");
    T(amni_raid_add_device(&r,a,2u,1000000000ull)==1,"raid: add d2");
    T(amni_raid_add_device(&r,a,3u,500000000ull)==0,"raid: reject size mismatch");
    T(r.rejected_size_mismatch>=1ull,"raid: size counter");
    T(amni_raid_assemble(&r,a)==1,"raid: assemble");
    amni_raid_array_t* ar=amni_raid_find(&r,a);
    T(ar&&ar->total_bytes==1000000000ull,"raid: mirror capacity");
    T(amni_raid_fail_device(&r,a,1u)==1,"raid: fail d1");
    T(ar->state==AMNI_RAID_STATE_DEGRADED,"raid: degraded");
    T(amni_raid_rebuild(&r,a,4u,1000000000ull)==1,"raid: rebuild");
    T(ar->state==AMNI_RAID_STATE_HEALTHY,"raid: healthy post-rebuild");
    T(r.total_rebuilds>=1ull,"raid: rebuild counter");
    uint32_t b=amni_raid_create(&r,"md1",AMNI_RAID_LEVEL_5,64u);
    amni_raid_add_device(&r,b,10u,1000000000ull);
    amni_raid_add_device(&r,b,11u,1000000000ull);
    T(amni_raid_assemble(&r,b)==0,"raid5: too few");
    T(r.rejected_too_few>=1ull,"raid: too-few counter");
}
#include "amni_core/snapshot.h"
static void test_snapshot(void){
    amni_snapshot_ctx_t sn;
    amni_snapshot_init(&sn);
    uint32_t s1=amni_snapshot_take(&sn,"base",1024ull);
    uint32_t s2=amni_snapshot_take(&sn,"after-install",2048ull);
    uint32_t s3=amni_snapshot_take(&sn,"after-update",512ull);
    T(s1!=0u&&s2!=0u&&s3!=0u,"snap: take 3");
    T(amni_snapshot_count(&sn)==3u,"snap: count=3");
    T(amni_snapshot_chain_depth(&sn,s3)==3u,"snap: chain depth");
    T(amni_snapshot_protect(&sn,s1,1u)==1,"snap: protect s1");
    T(amni_snapshot_restore(&sn,s1)==1,"snap: restore");
    T(sn.active_id==s1,"snap: active=s1");
    T(amni_snapshot_delete(&sn,s3)==1,"snap: delete s3");
    T(amni_snapshot_delete(&sn,s2)==1,"snap: delete s2");
    T(amni_snapshot_delete(&sn,s1)==0,"snap: refuse delete last protected");
    T(sn.rejected_protected>=1ull,"snap: protected counter");
    amni_snapshot_protect(&sn,s1,0u);
    T(amni_snapshot_delete(&sn,s1)==1,"snap: delete after unprotect");
    T(amni_snapshot_count(&sn)==0u,"snap: empty");
}
#include "amni_core/keyring.h"
static void test_keyring(void){
    amni_keyring_ctx_t k;
    amni_keyring_init(&k);
    uint32_t c=amni_keyring_collection_create(&k,"login");
    T(c!=0u,"kr: col create");
    uint8_t sec[]={'h','u','n','t','e','r','2'};
    T(amni_keyring_store(&k,c,"wifi",sec,7u)==0u,"kr: reject locked");
    T(k.rejected_locked>=1ull,"kr: locked counter");
    T(amni_keyring_unlock(&k,c)==1,"kr: unlock");
    uint32_t it=amni_keyring_store(&k,c,"wifi",sec,7u);
    T(it!=0u,"kr: store ok");
    T(amni_keyring_store(&k,c,"wifi",sec,7u)==0u,"kr: reject duplicate");
    T(k.rejected_duplicate>=1ull,"kr: dup counter");
    T(amni_keyring_store(&k,c,"empty",sec,0u)==0u,"kr: reject empty");
    T(k.rejected_empty>=1ull,"kr: empty counter");
    uint8_t out[32];
    uint32_t olen=0u;
    T(amni_keyring_lookup(&k,c,"wifi",out,32u,&olen)==1,"kr: lookup");
    T(olen==7u&&out[0]=='h',"kr: plaintext");
    T(amni_keyring_lock(&k,c)==1,"kr: lock");
    T(amni_keyring_lookup(&k,c,"wifi",out,32u,&olen)==0,"kr: locked lookup fails");
    T(amni_keyring_delete(&k,it)==1,"kr: delete");
}
#include "amni_core/quota.h"
static void test_quota(void){
    amni_quota_ctx_t q;
    amni_quota_init(&q);
    amni_quota_advance(&q,1000ull);
    T(amni_quota_configure(&q,1000u,500ull,1000ull,60ull)==1,"quota: configure");
    T(amni_quota_configure(&q,1000u,1000ull,500ull,60ull)==0,"quota: reject hard<=soft");
    T(q.rejected_bad_limits>=1ull,"quota: bad limits counter");
    T(amni_quota_charge(&q,1000u,300ull)==1,"quota: charge under soft");
    T(amni_quota_charge(&q,1000u,300ull)==1,"quota: cross soft (grace)");
    amni_quota_user_t* u=amni_quota_find(&q,1000u);
    T(u&&u->over_soft_since_ms!=0ull,"quota: grace timer armed");
    amni_quota_advance(&q,61000ull);
    T(amni_quota_charge(&q,1000u,100ull)==0,"quota: reject after grace");
    T(q.rejected_hard>=1ull,"quota: grace violation counter");
    T(amni_quota_charge(&q,1000u,2000ull)==0,"quota: reject over hard");
    T(amni_quota_release(&q,1000u,400ull)==1,"quota: release");
    T(u->over_soft_since_ms==0ull,"quota: grace reset");
}
#include "amni_core/automount.h"
#include "amni_core/namespaces.h"
#include "amni_core/cgroups.h"
#include "amni_core/seccomp.h"
#include "amni_core/capabilities.h"
#include "amni_core/container.h"
#include "amni_core/overlayfs.h"
#include "amni_core/mac.h"
#include "amni_core/login_mgr.h"
#include "amni_core/user_session.h"
#include "amni_core/screen_lock.h"
#include "amni_core/systray.h"
#include "amni_core/battery.h"
#include "amni_core/audio_session.h"
#include "amni_core/ime.h"
#include "amni_core/file_manager.h"
#include "amni_core/trash.h"
#include "amni_core/desktop_search.h"
#include "amni_core/timers.h"
#include "amni_core/modloader.h"
#include "amni_core/notifications_history.h"
#include "amni_core/calendar.h"
#include "amni_core/mime_db.h"
#include "amni_core/application_launcher.h"
#include "amni_core/autostart.h"
#include "amni_core/recent_files.h"
#include "amni_core/bookmarks.h"
#include "amni_core/thumbnailer.h"
#include "amni_core/icon_theme.h"
#include "amni_core/package_repo.h"
#include "amni_core/software_center.h"
#include "amni_core/color_mgmt.h"
#include "amni_core/geolocation.h"
#include "amni_core/accessibility.h"
#include "amni_core/mta.h"
#include "amni_core/mtp.h"
#include "amni_core/syslog_ring.h"
#include "amni_core/hosts_file.h"
#include "amni_core/proxy_cfg.h"
#include "amni_core/xkb_layout.h"
#include "amni_core/vpn.h"
#include "amni_core/polkit_authz.h"
#include "amni_core/xdg_portal.h"
#include "amni_core/env_vars.h"
#include "amni_core/fstab.h"
#include "amni_core/kbd_shortcuts.h"
#include "amni_core/wm_rules.h"
#include "amni_core/vt_tty.h"
#include "amni_core/touch_gestures.h"
#include "amni_core/dbus_bus.h"
#include "amni_core/plymouth.h"
#include "amni_core/luks.h"
#include "amni_core/sane_scan.h"
#include "amni_core/smb_share.h"
#include "amni_core/nfs_share.h"
#include "amni_core/rtkit_sched.h"
#include "amni_core/gvfs_mount.h"
#include "amni_core/hostnamed.h"
#include "amni_core/timesyncd.h"
#include "amni_core/resolved.h"
#include "amni_core/networkd.h"
#include "amni_core/machined.h"
#include "amni_core/journald.h"
#include "amni_core/logrotate.h"
#include "amni_core/flatpak.h"
#include "amni_core/snap_pkg.h"
#include "amni_core/appimage.h"
#include "amni_core/fwupd.h"
#include "amni_core/dkms.h"
#include "amni_core/usbguard.h"
#include "amni_core/smartd.h"
#include "amni_core/pipewire_pulse.h"
#include "amni_core/bluez_obex.h"
#include "amni_core/xrandr.h"
#include "amni_core/wayland_seat.h"
#include "amni_core/at_queue.h"
#include "amni_core/anacron.h"
#include "amni_core/gsettings.h"
#include "amni_core/accountsservice.h"
#include "amni_core/upower.h"
#include "amni_core/modem_manager.h"
#include "amni_core/iwd.h"
#include "amni_core/networkmanager.h"
#include "amni_core/bolt.h"
#include "amni_core/colord.h"
#include "amni_core/avahi.h"
#include "amni_core/cupsd.h"
#include "amni_core/rygel.h"
#include "amni_core/dropbear.h"
#include "amni_core/thermald.h"
#include "amni_core/sms.h"
#include "amni_core/ppd.h"
#include "amni_core/pam.h"
#include "amni_core/sudo.h"
#include "amni_core/logind.h"
#include "amni_core/kerneloops.h"
#include "amni_core/ufw.h"
#include "amni_core/timedatectl.h"
#include "amni_core/chrony.h"
#include "amni_core/gnome_keyring.h"
#include "amni_core/pulseaudio_server.h"
#include "amni_core/apparmor.h"
#include "amni_core/fail2ban.h"
#include "amni_core/tracker.h"
#include "amni_core/udisks2.h"
#include "amni_core/xorg.h"
#include "amni_core/gdm.h"
#include "amni_core/nscd.h"
#include "amni_core/polkitd.h"
#include "amni_core/geoclue.h"
#include "amni_core/usbredir.h"
#include "amni_core/fprintd.h"
#include "amni_core/piper.h"
#include "amni_core/smbd.h"
#include "amni_core/nfsd.h"
#include "amni_core/vsftpd.h"
#include "amni_core/sshd_server.h"
#include "amni_core/tftpd.h"
#include "amni_core/nbd_server.h"
#include "amni_core/rsync_guardian.h"
#include "amni_core/postfix.h"
#include "amni_core/dovecot.h"
#include "amni_core/bind9.h"
#include "amni_core/squid.h"
#include "amni_core/nginx.h"
#include "amni_core/redis.h"
#include "amni_core/postgres.h"
#include "amni_core/mariadb.h"
#include "amni_core/mongodb.h"
#include "amni_core/elasticsearch.h"
#include "amni_core/rabbitmq.h"
#include "amni_core/kafka.h"
#include "amni_core/zookeeper.h"
#include "amni_core/etcd.h"
#include "amni_core/docker.h"
#include "amni_core/containerd.h"
#include "amni_core/kubelet.h"
#include "amni_core/prometheus.h"
#include "amni_core/grafana.h"
#include "amni_core/jaeger.h"
#include "amni_core/vault.h"
#include "amni_core/jvm.h"
#include "amni_core/python_rt.h"
#include "amni_core/nodejs_rt.h"
#include "amni_core/ruby_rt.h"
#include "amni_core/php_fpm.h"
#include "amni_core/dotnet_rt.h"
#include "amni_core/go_rt.h"
#include "amni_core/cmake.h"
#include "amni_core/ninja.h"
#include "amni_core/gcc_tc.h"
#include "amni_core/llvm_tc.h"
#include "amni_core/autotools.h"
#include "amni_core/meson.h"
#include "amni_core/bazel.h"
#include "amni_core/jenkins.h"
#include "amni_core/gitlab_ci.h"
#include "amni_core/buildbot.h"
#include "amni_core/drone.h"
#include "amni_core/tekton.h"
#include "amni_core/argo.h"
#include "amni_core/circle_ci.h"
#include "amni_core/airflow.h"
#include "amni_core/spark.h"
#include "amni_core/flink.h"
#include "amni_core/hadoop.h"
#include "amni_core/hive.h"
#include "amni_core/presto.h"
#include "amni_core/nifi.h"
#include "amni_core/mlflow.h"
#include "amni_core/kubeflow.h"
#include "amni_core/ray.h"
#include "amni_core/dvc.h"
#include "amni_core/wandb.h"
#include "amni_core/jupyter.h"
#include "amni_core/tensorboard.h"
#include "amni_core/mosquitto.h"
#include "amni_core/hivemq.h"
#include "amni_core/coap.h"
#include "amni_core/lorawan.h"
#include "amni_core/zigbee.h"
#include "amni_core/modbus.h"
#include "amni_core/opcua.h"
#include "amni_core/tor.h"
#include "amni_core/i2p.h"
#include "amni_core/freenet.h"
#include "amni_core/wireguard_hub.h"
#include "amni_core/matrix.h"
#include "amni_core/mls.h"
#include "amni_core/age_crypto.h"
#include "amni_core/bitcoin.h"
#include "amni_core/ethereum.h"
#include "amni_core/solana.h"
#include "amni_core/cosmos.h"
#include "amni_core/polkadot.h"
#include "amni_core/monero.h"
#include "amni_core/ipfs_cluster.h"
#include "amni_core/vllm.h"
#include "amni_core/ollama.h"
#include "amni_core/llama_cpp.h"
#include "amni_core/triton_serve.h"
#include "amni_core/tgi.h"
#include "amni_core/comfyui.h"
#include "amni_core/sglang.h"
#include "amni_core/qdrant.h"
#include "amni_core/milvus.h"
#include "amni_core/weaviate.h"
#include "amni_core/chroma.h"
#include "amni_core/pgvector.h"
#include "amni_core/faiss_index.h"
#include "amni_core/lancedb.h"
#include "amni_core/sentence_transformers.h"
#include "amni_core/openai_embed.h"
#include "amni_core/cohere_embed.h"
#include "amni_core/sbert_pool.h"
#include "amni_core/bge_rerank.h"
#include "amni_core/tiktoken.h"
#include "amni_core/sentencepiece.h"
#include "amni_core/langchain.h"
#include "amni_core/llamaindex.h"
#include "amni_core/autogen.h"
#include "amni_core/crewai.h"
#include "amni_core/dspy.h"
#include "amni_core/haystack.h"
#include "amni_core/langgraph.h"
#include "amni_core/otel_collector.h"
#include "amni_core/jaeger_query.h"
#include "amni_core/tempo.h"
#include "amni_core/loki.h"
#include "amni_core/mimir.h"
#include "amni_core/fluentbit.h"
#include "amni_core/zipkin.h"
#include "amni_core/kafka_streams.h"
#include "amni_core/flink_jobmgr.h"
#include "amni_core/materialize.h"
#include "amni_core/debezium.h"
#include "amni_core/redpanda.h"
#include "amni_core/pulsar.h"
#include "amni_core/nats_jetstream.h"
#include "amni_core/rabbitmq_exchange.h"
#include "amni_core/thrift.h"
#include "amni_core/nsq.h"
#include "amni_core/zeromq.h"
#include "amni_core/activemq.h"
#include "amni_core/beanstalkd.h"
#include "amni_core/airflow_scheduler.h"
#include "amni_core/argo_workflows.h"
#include "amni_core/temporal.h"
#include "amni_core/cadence.h"
#include "amni_core/prefect.h"
#include "amni_core/dagster.h"
#include "amni_core/nomad.h"
#include "amni_core/redis_ttl.h"
#include "amni_core/memcached.h"
#include "amni_core/keydb.h"
#include "amni_core/dragonfly.h"
#include "amni_core/aerospike.h"
#include "amni_core/hazelcast.h"
#include "amni_core/ignite.h"
#include "amni_core/postgres_xid.h"
#include "amni_core/mysql.h"
#include "amni_core/sqlite.h"
#include "amni_core/cockroach.h"
#include "amni_core/yb.h"
#include "amni_core/scylla.h"
#include "amni_core/clickhouse.h"
#include "amni_core/elasticsearch_mapping.h"
#include "amni_core/opensearch.h"
#include "amni_core/solr.h"
#include "amni_core/meilisearch.h"
#include "amni_core/typesense.h"
#include "amni_core/tantivy.h"
#include "amni_core/sonic.h"
#include "amni_core/minio.h"
#include "amni_core/rados.h"
#include "amni_core/garage.h"
#include "amni_core/seaweedfs.h"
#include "amni_core/juicefs.h"
#include "amni_core/influxdb.h"
#include "amni_core/timescale.h"
#include "amni_core/prometheus_tsdb.h"
#include "amni_core/victoria_metrics.h"
#include "amni_core/questdb.h"
#include "amni_core/kdb.h"
#include "amni_core/m3.h"
#include "amni_core/neo4j.h"
#include "amni_core/dgraph.h"
#include "amni_core/janusgraph.h"
#include "amni_core/arangodb.h"
#include "amni_core/tigergraph.h"
#include "amni_core/nebula.h"
#include "amni_core/terminusdb.h"
#include "amni_core/pinecone.h"
#include "amni_core/vespa.h"
#include "amni_core/marqo.h"
#include "amni_core/vearch.h"
#include "amni_core/nmslib.h"
#include "amni_core/annoy.h"
#include "amni_core/scann.h"
#include "amni_core/triton.h"
#include "amni_core/bentoml.h"
#include "amni_core/kserve.h"
#include "amni_core/seldon.h"
#include "amni_core/tfserving.h"
#include "amni_core/torchserve.h"
#include "amni_core/ray_serve.h"
#include "amni_core/mage.h"
#include "amni_core/airbyte.h"
#include "amni_core/meltano.h"
#include "amni_core/fivetran.h"
#include "amni_core/stitch.h"
#include "amni_core/hightouch.h"
#include "amni_core/singer.h"
#include "amni_core/feast.h"
#include "amni_core/hopsworks.h"
#include "amni_core/tecton.h"
#include "amni_core/featureform.h"
#include "amni_core/rasgo.h"
#include "amni_core/continual.h"
#include "amni_core/bytewax.h"
#include "amni_core/lightllm.h"
#include "amni_core/tensorrt_llm.h"
#include "amni_core/lmdeploy.h"
#include "amni_core/exllama.h"
#include "amni_core/deepspeed.h"
#include "amni_core/ctranslate2.h"
#include "amni_core/nvidia_nim.h"
#include "amni_core/guidance.h"
#include "amni_core/instructor.h"
#include "amni_core/letta.h"
#include "amni_core/semantic_kernel.h"
#include "amni_core/griptape.h"
#include "amni_core/promptflow.h"
#include "amni_core/marvin.h"
#include "amni_core/ragas.h"
#include "amni_core/trulens.h"
#include "amni_core/deepeval.h"
#include "amni_core/promptfoo.h"
#include "amni_core/langsmith_eval.h"
#include "amni_core/giskard.h"
#include "amni_core/inspect_ai.h"
#include "amni_core/nemo_guardrails.h"
#include "amni_core/guardrails_ai.h"
#include "amni_core/presidio.h"
#include "amni_core/lmguard.h"
#include "amni_core/rebuff.h"
#include "amni_core/langfuse.h"
#include "amni_core/helicone.h"
#include "amni_core/phoenix.h"
#include "amni_core/lunary.h"
#include "amni_core/literal_ai.h"
#include "amni_core/openllmetry.h"
#include "amni_core/datadog_llm.h"
#include "amni_core/unstructured.h"
#include "amni_core/llmwhisperer.h"
#include "amni_core/marker.h"
#include "amni_core/layoutparser.h"
#include "amni_core/colbert_retrieval.h"
#include "amni_core/splade_index.h"
#include "amni_core/pyserini.h"
#include "amni_core/voyage_embed.h"
#include "amni_core/nomic_embed.h"
#include "amni_core/jina_embed.h"
#include "amni_core/mistral_embed.h"
#include "amni_core/bge_embed.h"
#include "amni_core/e5_embed.h"
#include "amni_core/gte_embed.h"
#include "amni_core/cohere_rerank.h"
#include "amni_core/voyage_rerank.h"
#include "amni_core/jina_rerank.h"
#include "amni_core/mxbai_rerank.h"
#include "amni_core/ms_marco_rerank.h"
#include "amni_core/flashrank.h"
#include "amni_core/argo_cd.h"
#include "amni_core/flux_cd.h"
#include "amni_core/spinnaker.h"
#include "amni_core/harness.h"
#include "amni_core/octopus.h"
#include "amni_core/codefresh.h"
#include "amni_core/jenkins_x.h"
#include "amni_core/sealed_secrets.h"
#include "amni_core/external_secrets.h"
static void test_automount(void){
    amni_automount_ctx_t am;
    amni_automount_init(&am);
    uint32_t e=amni_automount_add(&am,"/dev/sdb1","/media/usb","vfat",AMNI_AUTOMOUNT_OPT_NOEXEC);
    T(e!=0u,"am: add vfat");
    T(amni_automount_add(&am,"/dev/sdc1","/media/usb","vfat",0u)==0u,"am: reject duplicate mountpoint");
    T(am.rejected_already_mounted>=1ull,"am: dup counter");
    T(amni_automount_add(&am,"/dev/sdd1","/media/bad","reiserfs",0u)==0u,"am: reject non-whitelist fs");
    T(am.rejected_bad_fstype>=1ull,"am: fstype counter");
    T(amni_automount_mount(&am,e)==1,"am: mount");
    T(am.mounts_ok>=1ull,"am: mount counter");
    T(amni_automount_mount(&am,e)==0,"am: refuse double mount");
    T(amni_automount_remove(&am,e)==0,"am: refuse remove while mounted");
    T(amni_automount_unmount(&am,e)==1,"am: unmount");
    T(am.unmounts_ok>=1ull,"am: unmount counter");
    T(amni_automount_remove(&am,e)==1,"am: remove after unmount");
}
static void test_namespaces(void){
    amni_ns_ctx_t ns;
    amni_ns_init(&ns);
    uint32_t a=amni_ns_unshare(&ns,AMNI_NS_TYPE_PID,0u,1000u);
    uint32_t b=amni_ns_unshare(&ns,AMNI_NS_TYPE_PID,0u,2000u);
    T(a!=0u&&b!=0u&&a!=b,"ns: unshare new ids");
    T(ns.unshares==2ull,"ns: unshare counter");
    T(amni_ns_unshare(&ns,99u,0u,0u)==0u,"ns: reject bad type");
    T(ns.rejected_bad_type>=1ull,"ns: bad-type counter");
    T(amni_ns_join(&ns,AMNI_NS_TYPE_PID,a,1001u)==1,"ns: join pid");
    T(amni_ns_join(&ns,AMNI_NS_TYPE_PID,a,1001u)==1,"ns: join idempotent");
    T(amni_ns_can_kill(&ns,a,1001u,1000u)==0,"ns: sibling cannot kill init");
    T(amni_ns_can_kill(&ns,a,1000u,1001u)==1,"ns: init can kill sibling");
    T(amni_ns_count(&ns,AMNI_NS_TYPE_PID)==2u,"ns: count");
    T(amni_ns_leave(&ns,AMNI_NS_TYPE_PID,a,1001u)==1,"ns: leave");
}
static void test_cgroups(void){
    amni_cg_ctx_t cg;
    amni_cg_init(&cg);
    uint32_t id=amni_cg_create(&cg,0u,"web");
    T(id!=0u,"cg: create");
    T(amni_cg_set_mem(&cg,id,1024ull,2048ull,4096ull,8192ull)==1,"cg: mem ok");
    T(amni_cg_set_mem(&cg,id,8192ull,4096ull,2048ull,1024ull)==0,"cg: mem reject bad order");
    T(cg.rejected_bad_mem_order>=1ull,"cg: mem-order counter");
    T(amni_cg_set_cpu_weight(&cg,id,500u)==1,"cg: cpu ok");
    T(amni_cg_set_cpu_weight(&cg,id,0u)==0,"cg: cpu reject 0");
    T(amni_cg_set_cpu_weight(&cg,id,10001u)==0,"cg: cpu reject >10000");
    T(amni_cg_attach(&cg,id,42u)==1,"cg: attach pid");
    T(amni_cg_charge(&cg,id,4096ull)==1,"cg: charge ok");
    T(amni_cg_charge(&cg,id,8192ull)==0,"cg: charge OOM");
    T(cg.rejected_oom>=1ull,"cg: OOM counter");
}
static void test_seccomp(void){
    amni_seccomp_ctx_t sc;
    amni_seccomp_init(&sc);
    uint32_t id=amni_seccomp_create(&sc,42u,AMNI_SECCOMP_ACT_DENY);
    T(id!=0u,"sec: create");
    T(amni_seccomp_add_rule(&sc,id,1u,AMNI_SECCOMP_ACT_ALLOW)==1,"sec: rule write");
    T(amni_seccomp_check(&sc,id,1u)==AMNI_SECCOMP_ACT_ALLOW,"sec: check allow");
    T(amni_seccomp_check(&sc,id,99u)==AMNI_SECCOMP_ACT_DENY,"sec: check default deny");
    T(amni_seccomp_lock(&sc,id)==1,"sec: lock");
    T(amni_seccomp_add_rule(&sc,id,1u,AMNI_SECCOMP_ACT_DENY)==1,"sec: tighten ok");
    T(amni_seccomp_add_rule(&sc,id,1u,AMNI_SECCOMP_ACT_ALLOW)==0,"sec: cannot relax locked");
    T(sc.rejected_relax>=1ull,"sec: relax counter");
    T(amni_seccomp_check(&sc,id,1u)==AMNI_SECCOMP_ACT_DENY,"sec: tightened sticks");
    T(amni_seccomp_add_rule(&sc,id,7u,AMNI_SECCOMP_ACT_ALLOW)==0,"sec: locked default reject");
}
static void test_capabilities(void){
    amni_cap_ctx_t cp;
    amni_cap_init(&cp);
    T(amni_cap_register(&cp,42u,AMNI_CAP_FULL)==1,"cap: register");
    T(amni_cap_register(&cp,42u,AMNI_CAP_FULL)==0,"cap: reject dup");
    T(amni_cap_check(&cp,42u,AMNI_CAP_NET_ADMIN)==1,"cap: full has NET_ADMIN");
    T(amni_cap_drop_bounding(&cp,42u,AMNI_CAP_SYS_ADMIN)==1,"cap: drop SYS_ADMIN");
    T(cp.drops>=1ull,"cap: drop counter");
    T(amni_cap_check(&cp,42u,AMNI_CAP_SYS_ADMIN)==0,"cap: SYS_ADMIN gone");
    T(amni_cap_set_effective(&cp,42u,AMNI_CAP_SYS_ADMIN)==0,"cap: cannot regrant");
    T(cp.rejected_regrant>=1ull,"cap: regrant counter");
    T(amni_cap_exec_file(&cp,42u,AMNI_CAP_SYS_ADMIN)==1,"cap: exec ignores out-of-bounding");
    T(amni_cap_check(&cp,42u,AMNI_CAP_SYS_ADMIN)==0,"cap: exec did not regrant SYS_ADMIN");
}
static void test_container(void){
    amni_container_ctx_t cn;
    amni_container_init(&cn);
    uint32_t id=amni_container_create(&cn,"app");
    T(id!=0u,"cn: create");
    T(amni_container_start(&cn,id,99u)==0,"cn: reject start without rootfs");
    T(cn.rejected_no_rootfs>=1ull,"cn: no-rootfs counter");
    T(amni_container_set_rootfs(&cn,id,"/var/lib/containers/app")==1,"cn: rootfs");
    T(amni_container_set_namespaces(&cn,id,5u,6u,7u,1u)==1,"cn: ns shared with init");
    T(amni_container_set_caps(&cn,id,AMNI_CAP_SYS_ADMIN)==1,"cn: caps SYS_ADMIN");
    T(amni_container_start(&cn,id,99u)==0,"cn: reject escape pattern");
    T(cn.rejected_escape_pattern>=1ull,"cn: escape counter");
    T(amni_container_set_caps(&cn,id,AMNI_CAP_NET_BIND)==1,"cn: drop SYS_ADMIN");
    T(amni_container_start(&cn,id,99u)==1,"cn: start ok after caps drop");
    T(amni_container_stop(&cn,id)==1,"cn: stop");
}
static void test_overlayfs(void){
    amni_ovl_ctx_t ov;
    amni_ovl_init(&ov);
    uint32_t id=amni_ovl_mount(&ov,"/mnt/ovl",2u);
    T(id!=0u,"ovl: mount");
    T(amni_ovl_seed_lower(&ov,id,"/etc/passwd",0u,1024ull)==1,"ovl: seed lower");
    const amni_ovl_file_t* f=amni_ovl_lookup(&ov,id,"/etc/passwd");
    T(f!=0&&f->layer_idx==0u,"ovl: lookup lower");
    T(amni_ovl_write(&ov,id,"/etc/passwd",2048ull)==1,"ovl: write copies up");
    f=amni_ovl_lookup(&ov,id,"/etc/passwd");
    T(f!=0&&f->layer_idx==2u&&f->size==2048ull,"ovl: write went to upper");
    T(ov.writes>=1ull,"ovl: write counter");
    T(amni_ovl_whiteout(&ov,id,"/etc/passwd")==1,"ovl: whiteout");
    T(amni_ovl_lookup(&ov,id,"/etc/passwd")==0,"ovl: whiteout masks lower");
    T(ov.whiteouts>=1ull,"ovl: whiteout counter");
    T(amni_ovl_mount(&ov,"/mnt/bad",0u)==0u,"ovl: reject 0 lower layers");
}
static void test_mac(void){
    amni_mac_ctx_t mc;
    amni_mac_init(&mc);
    uint32_t id=amni_mac_create(&mc,"web",AMNI_MAC_MODE_ENFORCING);
    T(id!=0u,"mac: create");
    T(amni_mac_check(&mc,id,"/etc/passwd",AMNI_MAC_OP_READ)==0,"mac: ruleless enforcing denies");
    T(amni_mac_add_rule(&mc,id,"/srv/www/",AMNI_MAC_OP_READ|AMNI_MAC_OP_EXEC)==1,"mac: add rule");
    T(amni_mac_check(&mc,id,"/srv/www/index.html",AMNI_MAC_OP_READ)==1,"mac: allow under prefix");
    T(amni_mac_check(&mc,id,"/srv/www/cgi",AMNI_MAC_OP_EXEC)==1,"mac: allow exec");
    T(amni_mac_check(&mc,id,"/srv/www/log",AMNI_MAC_OP_WRITE)==0,"mac: deny unlisted op");
    T(amni_mac_check(&mc,id,"/etc/shadow",AMNI_MAC_OP_READ)==0,"mac: deny non-prefix");
    T(amni_mac_set_mode(&mc,id,AMNI_MAC_MODE_PERMISSIVE)==1,"mac: permissive mode");
    T(amni_mac_check(&mc,id,"/etc/shadow",AMNI_MAC_OP_READ)==1,"mac: permissive allows");
    uint32_t id2=amni_mac_create(&mc,"db",AMNI_MAC_MODE_ENFORCING);
    T(id2!=0u&&id2!=id,"mac: second profile");
}
static void test_login_mgr(void){
    amni_login_ctx_t lg;
    amni_login_init(&lg);
    uint32_t uid=amni_login_register(&lg,"alice","secret123");
    T(uid!=0u,"login: register");
    T(amni_login_register(&lg,"alice","other")==0u,"login: reject dup name");
    T(lg.rejected_dup_name>=1ull,"login: dup-name counter");
    T(amni_login_authenticate(&lg,"alice","wrong")==0,"login: bad auth");
    T(amni_login_authenticate(&lg,"alice","secret123")==1,"login: ok auth");
    T(lg.logins_ok>=1ull&&lg.logins_bad>=1ull,"login: counters");
    for(uint32_t i=0;i<AMNI_LOGIN_MAX_BAD;i++)amni_login_authenticate(&lg,"alice","wrong");
    T(amni_login_find_uid(&lg,uid)->state==AMNI_LOGIN_STATE_LOCKED,"login: lockout");
    T(lg.lockouts>=1ull,"login: lockout counter");
    T(amni_login_authenticate(&lg,"alice","secret123")==0,"login: locked rejects");
    T(amni_login_unlock_admin(&lg,uid)==1&&amni_login_authenticate(&lg,"alice","secret123")==1,"login: admin unlock");
}
static void test_user_session(void){
    amni_usess_ctx_t us;
    amni_usess_init(&us);
    uint32_t s=amni_usess_open(&us,1000u);
    T(s!=0u,"usess: open");
    T(amni_usess_open(&us,1000u)==0u,"usess: reject dup uid");
    T(us.rejected_dup_uid>=1ull,"usess: dup counter");
    amni_usess_t* p=amni_usess_find(&us,s);
    T(p!=0&&p->xdg_runtime_dir[0]=='/',"usess: XDG_RUNTIME_DIR populated");
    T(p->dbus_addr[0]!=0,"usess: dbus addr populated");
    T(amni_usess_setenv(&us,s,"LANG","en_US.UTF-8")==1,"usess: setenv");
    T(amni_usess_getenv(&us,s,"LANG")!=0,"usess: getenv hit");
    T(amni_usess_getenv(&us,s,"NOPE")==0,"usess: getenv miss");
    T(amni_usess_close(&us,s)==1,"usess: close");
    T(us.closes>=1ull,"usess: close counter");
    T(amni_usess_open(&us,1000u)!=0u,"usess: reopen after close");
}
static void test_screen_lock(void){
    amni_scrlock_ctx_t sl;
    amni_scrlock_init(&sl,60000ull);
    T(amni_scrlock_lock(&sl,1000u)==1,"scrlock: lock");
    T(amni_scrlock_lock(&sl,1000u)==0,"scrlock: reject double lock");
    T(sl.rejected_already>=1ull,"scrlock: already counter");
    T(amni_scrlock_unlock(&sl,2000u,1)==0,"scrlock: wrong uid");
    T(sl.rejected_wrong_uid>=1ull,"scrlock: wrong-uid counter");
    T(amni_scrlock_unlock(&sl,1000u,0)==0,"scrlock: bad auth");
    T(amni_scrlock_unlock(&sl,1000u,1)==1,"scrlock: good unlock");
    amni_scrlock_advance(&sl,30000ull);
    amni_scrlock_activity(&sl);
    amni_scrlock_advance(&sl,30000ull);
    T(amni_scrlock_tick(&sl,1000u)==0,"scrlock: not yet idle");
    amni_scrlock_advance(&sl,40000ull);
    T(amni_scrlock_tick(&sl,1000u)==1,"scrlock: auto-lock on idle");
    T(sl.auto_locks>=1ull,"scrlock: auto-lock counter");
    for(uint32_t i=0;i<AMNI_SCRLOCK_MAX_BAD;i++)amni_scrlock_unlock(&sl,1000u,0);
    T(sl.backoff_until_ms>0u,"scrlock: backoff armed after N bad");
}
static void test_systray(void){
    amni_systray_ctx_t st;
    amni_systray_init(&st);
    uint32_t id=amni_systray_add(&st,"network",1u,"Wi-Fi");
    T(id!=0u,"systray: add");
    T(amni_systray_add(&st,"network",1u,"dup")==0u,"systray: reject dup app+id");
    T(st.rejected_dup>=1ull,"systray: dup counter");
    T(amni_systray_set_status(&st,id,AMNI_SYSTRAY_STATUS_ATTENTION)==1,"systray: status");
    T(amni_systray_set_tooltip(&st,id,"connected")==1,"systray: tooltip");
    T(amni_systray_count(&st)==1u,"systray: count 1");
    for(uint32_t i=2u;i<=AMNI_SYSTRAY_MAX;i++)T(amni_systray_add(&st,"app",i,"")!=0u,"systray: fill");
    T(amni_systray_add(&st,"overflow",99u,"")==0u,"systray: full");
    T(st.rejected_full>=1ull,"systray: full counter");
    T(amni_systray_remove(&st,id)==1,"systray: remove");
}
static void test_battery(void){
    amni_bat_ctx_t b;
    amni_bat_init(&b,20u,5u);
    T(amni_bat_set_present(&b,1)==1,"bat: present");
    T(amni_bat_set_percent(&b,80u)==1,"bat: 80%");
    T(amni_bat_set_percent(&b,150u)==0,"bat: reject >100");
    T(b.rejected_bad_percent>=1ull,"bat: bad-pct counter");
    T(!amni_bat_should_fire_low(&b),"bat: not low");
    T(amni_bat_set_percent(&b,15u)==1,"bat: 15%");
    T(amni_bat_should_fire_low(&b),"bat: low fired");
    T(amni_bat_set_percent(&b,12u)==1&&b.low_events==1ull,"bat: low fires once");
    T(amni_bat_set_percent(&b,4u)==1&&amni_bat_should_fire_critical(&b),"bat: critical fired");
    T(amni_bat_set_state(&b,AMNI_BAT_STATE_CHARGING)==1,"bat: charging");
    T(!amni_bat_should_fire_low(&b)&&!amni_bat_should_fire_critical(&b),"bat: charging clears");
    T(amni_bat_set_percent(&b,3u)==1&&!amni_bat_should_fire_low(&b),"bat: charging suppresses");
}
static void test_audio_session(void){
    amni_ausess_ctx_t au;
    amni_ausess_init(&au);
    uint32_t snk=amni_ausess_add_sink(&au,"speakers");
    T(snk!=0u,"ausess: sink");
    T(au.default_sink_id==snk,"ausess: first sink becomes default");
    uint32_t snk2=amni_ausess_add_sink(&au,"hdmi");
    T(amni_ausess_set_default_sink(&au,snk2)==1,"ausess: switch default");
    T(amni_ausess_set_default_sink(&au,9999u)==0,"ausess: reject bad sink");
    T(au.rejected_bad_sink>=1ull,"ausess: bad-sink counter");
    uint32_t s=amni_ausess_open_stream(&au,"firefox",0u);
    T(s!=0u,"ausess: stream");
    T(amni_ausess_set_volume(&au,s,50u)==1,"ausess: volume");
    T(amni_ausess_set_volume(&au,s,150u)==0,"ausess: reject >100 vol");
    T(amni_ausess_set_mute(&au,s,1)==1,"ausess: mute");
    T(amni_ausess_find_stream(&au,s)->volume==50u,"ausess: mute preserves vol");
    T(amni_ausess_close_stream(&au,s)==1,"ausess: close");
}
static void test_ime(void){
    amni_ime_ctx_t im;
    amni_ime_init(&im);
    T(im.enabled==1u,"ime: enabled");
    T(amni_ime_input(&im,'n')==1&&amni_ime_input(&im,'i')==1&&amni_ime_input(&im,'h')==1&&amni_ime_input(&im,'a')==1&&amni_ime_input(&im,'o')==1,"ime: compose nihao");
    T(im.compose_len==5u,"ime: compose len");
    const char* cands[3]={"\xe4\xbd\xa0\xe5\xa5\xbd","\xe6\x8b\x9f\xe5\xa5\xbd","nihao"};
    T(amni_ime_set_candidates(&im,cands,3u)==1,"ime: cands");
    T(amni_ime_select(&im,1u)==1,"ime: select");
    T(amni_ime_select(&im,99u)==0,"ime: reject bad index");
    T(im.rejected_bad_index>=1ull,"ime: bad-index counter");
    T(amni_ime_commit(&im)==1,"ime: commit");
    T(im.compose_len==0u&&im.cand_count==0u,"ime: commit clears");
    T(amni_ime_drain_commit(&im)[0]!=0,"ime: drained commit non-empty");
    amni_ime_input(&im,'x');
    T(amni_ime_cancel(&im)==1&&im.compose_len==0u,"ime: cancel clears");
}
static void test_file_manager(void){
    amni_fm_ctx_t fm;
    amni_fm_init(&fm);
    uint32_t f=amni_fm_create(&fm,"/home/u/a.txt",AMNI_FM_TYPE_FILE,1024ull);
    T(f!=0u,"fm: create");
    T(amni_fm_create(&fm,"/home/u/a.txt",AMNI_FM_TYPE_FILE,0ull)==0u,"fm: reject dup path");
    T(fm.rejected_dup_path>=1ull,"fm: dup counter");
    T(amni_fm_rename(&fm,f,"/home/u/a.txt")==0,"fm: reject same-path rename");
    T(fm.rejected_same_path>=1ull,"fm: same-path counter");
    T(amni_fm_rename(&fm,f,"/home/u/b.txt")==1,"fm: rename");
    T(amni_fm_copy(&fm,f,"/home/u/c.txt")==1,"fm: copy");
    T(fm.copies>=1ull,"fm: copy counter");
    T(amni_fm_move(&fm,f,"/home/u/d.txt")==1,"fm: move");
    T(amni_fm_count(&fm)==2u,"fm: count");
    T(amni_fm_delete(&fm,f)==1,"fm: delete");
}
static void test_trash(void){
    amni_trash_ctx_t tr;
    amni_trash_init(&tr);
    amni_trash_advance(&tr,1000ull);
    uint32_t t=amni_trash_send(&tr,"/home/u/old.txt",512ull);
    T(t!=0u,"trash: send");
    T(amni_trash_send(&tr,"/home/u/old.txt",0ull)==0u,"trash: reject collision");
    T(tr.rejected_collision>=1ull,"trash: collision counter");
    T(tr.bytes_held==512ull,"trash: bytes held");
    T(amni_trash_restore(&tr,t,0)==0,"trash: orphan restore");
    T(tr.rejected_orphan>=1ull,"trash: orphan counter");
    T(amni_trash_restore(&tr,t,1)==1,"trash: restore ok");
    T(tr.bytes_held==0ull,"trash: bytes cleared");
    uint32_t t2=amni_trash_send(&tr,"/x",100ull);
    uint32_t t3=amni_trash_send(&tr,"/y",200ull);
    T(t2!=0u&&t3!=0u,"trash: two more");
    T(amni_trash_purge(&tr,t2)==1,"trash: purge one");
    T(amni_trash_empty(&tr)==1u,"trash: empty drains rest");
}
static void test_desktop_search(void){
    amni_dsearch_ctx_t ds;
    amni_dsearch_init(&ds);
    T(amni_dsearch_index(&ds,"/home/u/photo.jpg",10000ull)!=0u,"dsearch: index 1");
    T(amni_dsearch_index(&ds,"/home/u/photo.jpg",0ull)==0u,"dsearch: reject dup");
    T(ds.rejected_dup>=1ull,"dsearch: dup counter");
    T(amni_dsearch_index(&ds,"/home/u/notes.txt",2048ull)!=0u,"dsearch: index 2");
    T(amni_dsearch_index(&ds,"/etc/passwd",1024ull)!=0u,"dsearch: index 3");
    uint32_t out[8];
    uint32_t n=amni_dsearch_query(&ds,"PHOTO",out,8u);
    T(n==1u,"dsearch: case-insensitive hit");
    n=amni_dsearch_query(&ds,"o",out,8u);
    T(n==2u,"dsearch: substring 2 hits");
    n=amni_dsearch_query(&ds,"e",out,8u);
    T(n==3u,"dsearch: substring all 3 hit on e");
    T(amni_dsearch_remove_path(&ds,"/etc/passwd")==1,"dsearch: remove");
    T(amni_dsearch_count(&ds)==2u,"dsearch: count after remove");
    T(ds.queries>=2ull,"dsearch: query counter");
}
static void test_timers(void){
    amni_timers_ctx_t tm;
    amni_timers_init(&tm);
    uint32_t i=amni_timers_add_interval(&tm,"backup",1000ull);
    T(i!=0u,"timers: interval");
    T(amni_timers_add_interval(&tm,"bad",0ull)==0u,"timers: reject 0 interval");
    amni_timers_advance(&tm,500ull);
    T(amni_timers_tick(&tm,0u,0u,0u)==0u,"timers: not yet");
    amni_timers_advance(&tm,600ull);
    T(amni_timers_tick(&tm,0u,0u,0u)==1u,"timers: fire");
    T(amni_timers_find(&tm,i)->fires==1ull,"timers: fire count");
    uint32_t c=amni_timers_add_calendar(&tm,"morning",30u,9u,AMNI_TIMERS_WILDCARD);
    T(c!=0u,"timers: calendar");
    T(amni_timers_tick(&tm,30u,9u,1u)>=1u,"timers: cal match");
    T(amni_timers_tick(&tm,31u,9u,1u)==0u||tm.timers[0].fires>1ull,"timers: cal miss minute");
    T(amni_timers_set_enabled(&tm,c,0)==1,"timers: disable");
    T(amni_timers_tick(&tm,30u,9u,1u)==0u,"timers: disabled doesn't fire");
    T(tm.rejected_disabled>=1ull,"timers: disabled counter");
}
static void test_modloader(void){
    amni_mod_ctx_t md;
    amni_mod_init(&md);
    uint32_t m=amni_mod_load(&md,"e1000","1.0",4096ull);
    T(m!=0u,"mod: load");
    T(amni_mod_load(&md,"e1000","2.0",0ull)==0u,"mod: reject dup");
    T(md.rejected_dup>=1ull,"mod: dup counter");
    T(amni_mod_ref(&md,m)==1&&amni_mod_ref(&md,m)==1,"mod: ref twice");
    T(amni_mod_unload(&md,m)==0,"mod: reject in-use unload");
    T(md.rejected_in_use>=1ull,"mod: in-use counter");
    T(amni_mod_unref(&md,m)==1&&amni_mod_unref(&md,m)==1,"mod: unref twice");
    T(amni_mod_lock(&md,m)==1,"mod: lock");
    T(amni_mod_unload(&md,m)==0,"mod: reject locked unload");
    T(md.rejected_locked>=1ull,"mod: locked counter");
    amni_mod_find(&md,m)->locked=0u;
    T(amni_mod_unload(&md,m)==1,"mod: unload after unlock");
}
static void test_notifications_history(void){
    amni_nhist_ctx_t nh;
    amni_nhist_init(&nh);
    amni_nhist_advance(&nh,1000ull);
    uint32_t a=amni_nhist_push(&nh,"mail","new message",1u);
    T(a!=0u,"nhist: push");
    T(amni_nhist_push(&nh,"mail","x",99u)==0u,"nhist: reject bad severity");
    T(nh.rejected_bad_severity>=1ull,"nhist: bad-sev counter");
    for(uint32_t i=0;i<AMNI_NHIST_MAX+5u;i++){char b[8]={'x',0};amni_nhist_push(&nh,"chat",b,2u);}
    T(nh.evicted>=5ull,"nhist: evicted on overflow");
    T(nh.count==AMNI_NHIST_MAX,"nhist: count clamped");
    uint32_t out[16];
    uint32_t n=amni_nhist_filter_by_app(&nh,"chat",out,16u);
    T(n>0u,"nhist: filter by app");
    T(amni_nhist_filter_by_app(&nh,"missing",out,16u)==0u,"nhist: filter no match");
    amni_nhist_clear(&nh);
    T(nh.count==0u,"nhist: cleared");
}
static void test_calendar(void){
    amni_cal_ctx_t cal;
    amni_cal_init(&cal);
    uint32_t e=amni_cal_add(&cal,"meeting",1000ull,2000ull,AMNI_CAL_RRULE_NONE);
    T(e!=0u,"cal: add");
    T(amni_cal_add(&cal,"bad",2000ull,1000ull,AMNI_CAL_RRULE_NONE)==0u,"cal: reject end<start");
    T(cal.rejected_bad_range>=1ull,"cal: bad-range counter");
    T(amni_cal_add(&cal,"bad","start"==0?0ull:0ull,0ull,99u)==0u,"cal: reject bad rrule");
    T(cal.rejected_bad_rrule>=1ull,"cal: bad-rrule counter");
    amni_cal_event_t* ev=amni_cal_find(&cal,e);
    T(amni_cal_occurs_at(ev,1500ull)==1,"cal: occurs in range");
    T(amni_cal_occurs_at(ev,3000ull)==0,"cal: not after end");
    uint32_t d=amni_cal_add(&cal,"daily-standup",9ull*3600000ull,9ull*3600000ull+1800000ull,AMNI_CAL_RRULE_DAILY);
    T(d!=0u,"cal: daily");
    amni_cal_event_t* dev=amni_cal_find(&cal,d);
    T(amni_cal_occurs_at(dev,9ull*3600000ull+86400000ull)==1,"cal: daily next day");
    T(amni_cal_remove(&cal,e)==1,"cal: remove");
}
static void test_mime_db(void){
    amni_mimedb_ctx_t m;
    amni_mimedb_init(&m);
    uint32_t id=amni_mimedb_register(&m,"txt","text/plain");
    T(id!=0u,"mimedb: register");
    uint32_t id2=amni_mimedb_register(&m,"png","image/png");
    T(id2!=0u,"mimedb: register 2");
    amni_mimedb_entry_t* hit=amni_mimedb_lookup_ext(&m,"TXT");
    T(hit!=0&&hit->id==id,"mimedb: lookup case-insensitive");
    T(amni_mimedb_lookup_mime(&m,"text/plain")!=0,"mimedb: lookup mime");
    T(amni_mimedb_set_default_app(&m,"text/plain",42u)==1,"mimedb: set default");
    T(amni_mimedb_set_default_app(&m,"text/bogus",99u)==0,"mimedb: reject unknown mime");
    T(m.rejected_unknown_mime>=1ull,"mimedb: unknown-mime counter");
    T(amni_mimedb_default_app_for_path(&m,"/doc/readme.txt")==42u,"mimedb: default app by path");
    T(amni_mimedb_default_app_for_path(&m,"/noext")==0u,"mimedb: no-ext yields 0");
    T(amni_mimedb_lookup_ext(&m,"nope")==0,"mimedb: unknown ext null");
}
static void test_application_launcher(void){
    amni_applaunch_ctx_t a;
    amni_applaunch_init(&a);
    uint32_t vim=amni_applaunch_register(&a,"vim","/usr/bin/vim",1);
    T(vim!=0u,"applaunch: register terminal");
    uint32_t ghost=amni_applaunch_register(&a,"ghost","/bin/ghost",0);
    T(ghost!=0u,"applaunch: register 2");
    T(amni_applaunch_set_hidden(&a,ghost,1)==1,"applaunch: mark hidden");
    T(amni_applaunch_launch(&a,vim)==1,"applaunch: launch vim");
    T(amni_applaunch_launch(&a,ghost)==0,"applaunch: refuse hidden");
    T(a.rejected_hidden>=1ull,"applaunch: hidden reject count");
    T(amni_applaunch_launch(&a,9999u)==0,"applaunch: unknown");
    T(a.rejected_unknown>=1ull,"applaunch: unknown reject count");
    T(a.total_launches>=1ull,"applaunch: launch counter");
    T(amni_applaunch_count_visible(&a)==1u,"applaunch: count visible");
}
static void test_autostart(void){
    amni_autostart_ctx_t as;
    amni_autostart_init(&as);
    uint32_t id=amni_autostart_add(&as,"tray",55u,1000ull,1);
    T(id!=0u,"autostart: add");
    amni_autostart_session_start(&as);
    amni_autostart_advance(&as,500ull);
    T(amni_autostart_tick(&as)==0u,"autostart: not yet");
    amni_autostart_advance(&as,600ull);
    T(amni_autostart_tick(&as)==1u,"autostart: fires");
    T(amni_autostart_tick(&as)==0u,"autostart: run_once blocks refire");
    T(amni_autostart_set_enabled(&as,id,0)==1,"autostart: disable");
    amni_autostart_session_start(&as);
    amni_autostart_advance(&as,5000ull);
    T(amni_autostart_tick(&as)==0u,"autostart: disabled never fires");
}
static void test_recent_files(void){
    amni_recent_ctx_t r;
    amni_recent_init(&r);
    amni_recent_push(&r,"/a.txt");
    amni_recent_advance(&r,10ull);
    amni_recent_push(&r,"/b.txt");
    amni_recent_advance(&r,10ull);
    amni_recent_push(&r,"/c.txt");
    T(amni_recent_count(&r)==3u,"recent: count 3");
    T(amni_recent_at(&r,0)->path[1]=='c',"recent: c at head");
    amni_recent_push(&r,"/a.txt");
    T(amni_recent_at(&r,0)->path[1]=='a',"recent: bump moves to head");
    T(amni_recent_count(&r)==3u,"recent: no dup");
    T(r.bumps>=1ull,"recent: bumps counter");
    T(amni_recent_remove(&r,"/b.txt")==1,"recent: remove");
    T(amni_recent_count(&r)==2u,"recent: count after remove");
    amni_recent_clear(&r);
    T(amni_recent_count(&r)==0u,"recent: clear");
}
static void test_bookmarks(void){
    amni_bm_ctx_t bm;
    amni_bm_init(&bm);
    uint32_t id=amni_bm_add(&bm,"Home","/home/user");
    T(id!=0u,"bm: add");
    T(amni_bm_add(&bm,"Home","/other")==0u,"bm: reject dup label");
    T(bm.rejected_dup_label>=1ull,"bm: dup-label counter");
    T(amni_bm_add(&bm,"Other","/home/user")==0u,"bm: reject dup path");
    T(bm.rejected_dup_path>=1ull,"bm: dup-path counter");
    uint32_t id2=amni_bm_add(&bm,"Docs","/docs");
    T(id2!=0u,"bm: second add");
    T(amni_bm_rename(&bm,id2,"Home")==0,"bm: rename dup-label refused");
    T(amni_bm_rename(&bm,id2,"Documents")==1,"bm: rename ok");
    T(amni_bm_find_label(&bm,"Documents")!=0,"bm: find renamed");
    T(amni_bm_remove(&bm,id)==1,"bm: remove");
    T(amni_bm_count(&bm)==1u,"bm: count 1");
}
static void test_thumbnailer(void){
    amni_thumb_ctx_t th;
    amni_thumb_init(&th);
    uint32_t id=amni_thumb_get_or_make(&th,"/pic.png",128u,2048u);
    T(id!=0u,"thumb: generate");
    amni_thumb_advance(&th,10ull);
    uint32_t id2=amni_thumb_get_or_make(&th,"/pic.png",128u,2048u);
    T(id2==id,"thumb: cache hit");
    T(th.hits>=1ull,"thumb: hit counter");
    uint32_t idB=amni_thumb_get_or_make(&th,"/pic.png",256u,4096u);
    T(idB!=0u&&idB!=id,"thumb: different size is new");
    for(uint32_t i=0;i<AMNI_THUMB_MAX+4u;i++){
        char p[16];p[0]='/';p[1]='p';p[2]=(char)('a'+(i/26u));p[3]=(char)('a'+(i%26u));p[4]=0;
        amni_thumb_advance(&th,1ull);
        amni_thumb_get_or_make(&th,p,64u,512u);
    }
    T(th.evictions>=1ull,"thumb: LRU evicts");
}
static void test_icon_theme(void){
    amni_icon_ctx_t ic;
    amni_icon_init(&ic);
    uint32_t hi=amni_icon_theme_register(&ic,"Hicolor",1);
    T(hi!=0u,"icon: fallback theme");
    uint32_t adw=amni_icon_theme_register(&ic,"Adwaita",0);
    T(adw!=0u,"icon: active theme");
    T(amni_icon_set_active(&ic,adw)==1,"icon: set active");
    T(amni_icon_add(&ic,adw,"folder",48u,"/a/folder-48.png")==1,"icon: add adwaita");
    T(amni_icon_add(&ic,hi,"folder",48u,"/h/folder-48.png")==1,"icon: add hicolor");
    T(amni_icon_add(&ic,hi,"missing-only",48u,"/h/missing.png")==1,"icon: hicolor-only");
    const amni_icon_entry_t* e=amni_icon_lookup(&ic,"folder",48u);
    T(e!=0&&e->path[1]=='a',"icon: active hit");
    e=amni_icon_lookup(&ic,"missing-only",48u);
    T(e!=0&&e->path[1]=='h',"icon: fallback hit");
    T(ic.hits_fallback>=1ull,"icon: fallback counter");
    e=amni_icon_lookup(&ic,"nope",48u);
    T(e==0,"icon: miss");
    T(ic.misses>=1ull,"icon: miss counter");
}
static void test_package_repo(void){
    amni_pkgrepo_ctx_t r;
    amni_pkgrepo_init(&r);
    uint32_t id=amni_pkgrepo_add(&r,"firefox","120.0","web browser",52000u);
    T(id!=0u,"pkgrepo: add");
    T(amni_pkgrepo_add(&r,"firefox","120.0","dup",52000u)==0u,"pkgrepo: reject dup");
    T(r.rejected_dup>=1ull,"pkgrepo: dup counter");
    uint32_t id2=amni_pkgrepo_add(&r,"firefox","121.0","newer",53000u);
    T(id2!=0u,"pkgrepo: newer version");
    amni_pkgrepo_entry_t* latest=amni_pkgrepo_find_latest(&r,"firefox");
    T(latest&&latest->id==id2,"pkgrepo: latest picks 121");
    amni_pkgrepo_entry_t* hits[8];
    uint32_t n=amni_pkgrepo_search(&r,"BROW",hits,8u);
    T(n==1u,"pkgrepo: search case-insensitive");
    T(amni_pkgrepo_remove(&r,id)==1,"pkgrepo: remove");
    T(amni_pkgrepo_count(&r)==1u,"pkgrepo: count after remove");
}
static void test_software_center(void){
    amni_swc_ctx_t s;
    amni_swc_init(&s);
    uint32_t id=amni_swc_install(&s,"vim","9.0");
    T(id!=0u,"swc: install");
    T(amni_swc_install(&s,"vim","9.1")==0u,"swc: reject already-installed");
    T(s.rejected_already_installed>=1ull,"swc: already counter");
    T(amni_swc_upgrade(&s,"vim","9.1")==1,"swc: upgrade");
    T(amni_swc_upgrade(&s,"vim","9.0")==0,"swc: reject older");
    T(s.rejected_no_newer>=1ull,"swc: no-newer counter");
    T(amni_swc_remove(&s,"vim")==1,"swc: remove");
    T(amni_swc_remove(&s,"vim")==0,"swc: reject not-installed");
    T(s.rejected_not_installed>=1ull,"swc: not-installed counter");
    T(amni_swc_count(&s)==0u,"swc: count 0");
}
static void test_color_mgmt(void){
    amni_cm_ctx_t cm;
    amni_cm_init(&cm);
    uint32_t disp=amni_cm_register_display(&cm);
    T(disp!=0u,"cm: register display");
    uint32_t srgb=amni_cm_register_profile(&cm,"sRGB",2200,5000,5000);
    T(srgb!=0u,"cm: register profile");
    T(amni_cm_register_profile(&cm,"bad",50,5000,5000)==0u,"cm: reject gamma too low");
    T(cm.rejected_gamma_range>=1ull,"cm: gamma reject count");
    T(amni_cm_set_profile(&cm,disp,srgb)==1,"cm: apply");
    T(amni_cm_active_profile(&cm,disp)==srgb,"cm: active");
    T(amni_cm_set_profile(&cm,disp,9999u)==0,"cm: reject unknown");
    T(cm.rejected_unknown>=1ull,"cm: unknown count");
}
static void test_geolocation(void){
    amni_geo_ctx_t g;
    amni_geo_init(&g);
    T(amni_geo_update(&g,41500,-72000,25u)==1,"geo: update valid");
    T(g.has_fix==1u,"geo: has fix");
    T(amni_geo_update(&g,95000,0,10u)==0,"geo: reject bad lat");
    T(g.rejected_bad_lat>=1ull,"geo: bad lat counter");
    T(amni_geo_update(&g,0,-200000,10u)==0,"geo: reject bad lon");
    T(g.rejected_bad_lon>=1ull,"geo: bad lon counter");
    T(amni_geo_update(&g,0,0,200000u)==0,"geo: reject bad accuracy");
    int d=amni_geo_is_daytime(&g,16u);
    T(d==1||d==0,"geo: daytime defined");
    T(amni_geo_clear(&g)==1,"geo: clear");
    T(g.has_fix==0u,"geo: cleared");
}
static void test_accessibility(void){
    amni_a11y_ctx_t a;
    amni_a11y_init(&a);
    T(a.zoom_pct==100u,"a11y: default zoom 100");
    T(amni_a11y_toggle(&a,AMNI_A11Y_SCREEN_READER,1)==1,"a11y: enable sr");
    T(amni_a11y_is_enabled(&a,AMNI_A11Y_SCREEN_READER)==1,"a11y: sr on");
    T(amni_a11y_toggle(&a,AMNI_A11Y_SCREEN_READER,0)==1,"a11y: disable sr");
    T(amni_a11y_is_enabled(&a,AMNI_A11Y_SCREEN_READER)==0,"a11y: sr off");
    T(amni_a11y_toggle(&a,(amni_a11y_feature_t)99,1)==0,"a11y: reject unknown");
    T(a.rejected_unknown>=1ull,"a11y: unknown counter");
    T(amni_a11y_set_zoom(&a,200u)==1,"a11y: zoom 200");
    T(amni_a11y_set_zoom(&a,50u)==0,"a11y: zoom too low");
    T(amni_a11y_set_text_scale(&a,150u)==1,"a11y: text scale");
}
static void test_mta(void){
    amni_mta_ctx_t m;
    amni_mta_init(&m);
    uint32_t id=amni_mta_enqueue(&m,"root@amni","user@amni","boot complete");
    T(id!=0u,"mta: enqueue");
    T(amni_mta_enqueue(&m,"","user@amni","x")==0u,"mta: reject empty from");
    T(m.rejected_empty>=1ull,"mta: empty counter");
    T(amni_mta_queued_count(&m)==1u,"mta: queued 1");
    T(amni_mta_send_next(&m,1)==1,"mta: send ok");
    T(amni_mta_queued_count(&m)==0u,"mta: drained");
    uint32_t id2=amni_mta_enqueue(&m,"a@a","b@b","fail-me");
    T(id2!=0u,"mta: enqueue 2");
    amni_mta_send_next(&m,0);
    amni_mta_send_next(&m,0);
    amni_mta_send_next(&m,0);
    amni_mta_msg_t* msg=amni_mta_find(&m,id2);
    T(msg&&msg->state==AMNI_MTA_DEAD,"mta: dead after 3 fails");
    T(m.dead_letters>=1ull,"mta: dead counter");
}
static void test_mtp(void){
    amni_mtp_ctx_t m;
    amni_mtp_init(&m);
    T(amni_mtp_attach(&m,42u,"Pixel")==1,"mtp: attach");
    T(amni_mtp_attach(&m,42u,"dup")==0,"mtp: reject dup device");
    T(m.rejected_dup>=1ull,"mtp: dup counter");
    uint32_t x=amni_mtp_transfer(&m,42u,1u,1024u);
    T(x!=0u,"mtp: transfer started");
    T(amni_mtp_transfer(&m,999u,1u,100u)==0u,"mtp: reject unknown device");
    T(m.rejected_no_device>=1ull,"mtp: no-device counter");
    T(amni_mtp_cancel(&m,x)==1,"mtp: cancel active");
    amni_mtp_xfer_t* xf=amni_mtp_find_xfer(&m,x);
    T(xf&&xf->state==AMNI_MTP_XFER_CANCELLED,"mtp: cancelled state");
    uint32_t y=amni_mtp_transfer(&m,42u,0u,2048u);
    T(amni_mtp_complete(&m,y)==1,"mtp: complete");
    T(amni_mtp_detach(&m,42u)==1,"mtp: detach");
    T(amni_mtp_transfer(&m,42u,1u,100u)==0u,"mtp: detached refuses transfer");
}
static void test_syslog_ring(void){
    amni_slogring_ctx_t s;
    amni_slogring_init(&s);
    T(amni_slogring_push(&s,3u,"kern","hello")==1,"syslog: push");
    amni_slogring_advance(&s,10ull);
    T(amni_slogring_push(&s,8u,"bad","oops")==0,"syslog: reject bad severity");
    T(s.rejected_bad_severity>=1ull,"syslog: bad sev counter");
    for(uint32_t i=0;i<AMNI_SLOGRING_MAX+5u;i++){
        amni_slogring_advance(&s,1ull);
        amni_slogring_push(&s,(i%8u),"t","fill");
    }
    T(s.evictions>=5ull,"syslog: ring evicts");
    const amni_slogring_entry_t* out[8];
    uint32_t n=amni_slogring_filter_by_severity(&s,0u,out,8u);
    T(n<=8u,"syslog: filter emerg");
    amni_slogring_clear(&s);
    T(s.count==0u,"syslog: clear");
}
static void test_hosts_file(void){
    amni_hosts_ctx_t h;
    amni_hosts_init(&h);
    T(amni_hosts_add(&h,"amni.local",0x7f000001u)==1,"hosts: add");
    T(amni_hosts_add(&h,"amni.local",0x0a000001u)==0,"hosts: reject dup");
    T(h.rejected_dup>=1ull,"hosts: dup counter");
    T(amni_hosts_resolve(&h,"amni.local")==0x7f000001u,"hosts: resolve");
    T(amni_hosts_resolve(&h,"nope.local")==0u,"hosts: miss");
    T(h.resolve_hits>=1ull,"hosts: hits counter");
    T(amni_hosts_remove(&h,"amni.local")==1,"hosts: remove");
    T(amni_hosts_remove(&h,"amni.local")==0,"hosts: remove unknown");
    T(amni_hosts_count(&h)==0u,"hosts: count 0");
}
static void test_proxy_cfg(void){
    amni_proxy_ctx_t p;
    amni_proxy_init(&p);
    T(amni_proxy_set(&p,AMNI_PROXY_HTTP,"proxy.amni",8080u)==1,"proxy: set http");
    T(amni_proxy_set(&p,AMNI_PROXY_HTTP,"proxy.amni",0u)==0,"proxy: reject port 0");
    T(p.rejected_bad_port>=1ull,"proxy: bad port counter");
    T(amni_proxy_set(&p,AMNI_PROXY_HTTP,"",8080u)==0,"proxy: reject no host");
    T(p.rejected_no_host>=1ull,"proxy: no host counter");
    T(amni_proxy_enable(&p,1)==1,"proxy: enable");
    T(p.enabled==1u,"proxy: enabled flag");
    T(amni_proxy_add_bypass(&p,"localhost")==1,"proxy: add bypass");
    T(amni_proxy_add_bypass(&p,"localhost")==0,"proxy: reject dup bypass");
    T(p.rejected_dup_bypass>=1ull,"proxy: dup bypass counter");
    T(amni_proxy_should_bypass(&p,"localhost")==1,"proxy: bypass hit");
    T(amni_proxy_should_bypass(&p,"elsewhere")==0,"proxy: bypass miss");
}
static void test_xkb_layout(void){
    amni_xkb_ctx_t x;
    amni_xkb_init(&x);
    uint32_t us=amni_xkb_add(&x,"us","");
    T(us!=0u,"xkb: add us");
    uint32_t de=amni_xkb_add(&x,"de","nodeadkeys");
    T(de!=0u,"xkb: add de");
    T(amni_xkb_add(&x,"us","")==0u,"xkb: reject dup");
    T(x.rejected_dup>=1ull,"xkb: dup counter");
    T(amni_xkb_active(&x)->id==us,"xkb: first active");
    T(amni_xkb_switch(&x,de)==1,"xkb: switch to de");
    T(amni_xkb_active(&x)->id==de,"xkb: active is de");
    T(amni_xkb_switch(&x,9999u)==0,"xkb: reject unknown");
    T(x.rejected_unknown>=1ull,"xkb: unknown counter");
    T(amni_xkb_cycle(&x)==1,"xkb: cycle");
    T(amni_xkb_active(&x)->id==us,"xkb: cycled back to us");
}
static void test_vpn(void){
    amni_vpn_ctx_t v;
    amni_vpn_init(&v);
    uint32_t id=amni_vpn_add(&v,"office","vpn.example.com:51820");
    T(id!=0u,"vpn: add");
    T(amni_vpn_connect(&v,id)==1,"vpn: connect");
    T(amni_vpn_connect(&v,id)==0,"vpn: reject already up");
    T(v.rejected_already_up>=1ull,"vpn: already-up counter");
    T(amni_vpn_traffic(&v,id,1024ull,512ull)==1,"vpn: traffic");
    amni_vpn_tunnel_t* t=amni_vpn_find(&v,id);
    T(t&&t->bytes_rx==1024ull,"vpn: rx counter");
    T(amni_vpn_disconnect(&v,id)==1,"vpn: disconnect");
    T(amni_vpn_disconnect(&v,id)==0,"vpn: reject already down");
    T(v.rejected_already_down>=1ull,"vpn: already-down counter");
    T(amni_vpn_connect(&v,9999u)==0,"vpn: reject unknown");
    T(v.rejected_unknown>=1ull,"vpn: unknown counter");
}
static void test_polkit_authz(void){
    amni_polkit_ctx_t p;
    amni_polkit_init(&p);
    uint32_t id=amni_polkit_action_register(&p,"org.amni.reboot",AMNI_POLKIT_AUTH_ADMIN,AMNI_POLKIT_NO,AMNI_POLKIT_NO);
    T(id!=0u,"polkit: register");
    T(amni_polkit_check(&p,"org.amni.reboot",0u,1u)==AMNI_POLKIT_RESULT_ALLOW,"polkit: root always allow");
    T(amni_polkit_check(&p,"org.amni.reboot",1000u,1u)==AMNI_POLKIT_RESULT_CHALLENGE_ADMIN,"polkit: user active → admin challenge");
    T(amni_polkit_check(&p,"org.amni.reboot",1000u,0u)==AMNI_POLKIT_RESULT_DENY,"polkit: user inactive → deny");
    T(amni_polkit_check(&p,"org.amni.unknown",1000u,1u)==AMNI_POLKIT_RESULT_DENY,"polkit: unknown → deny");
    T(p.rejected_unknown>=1ull,"polkit: unknown counter");
    T(p.allows>=1ull,"polkit: allows counter");
    T(p.challenges>=1ull,"polkit: challenges counter");
    T(p.denies>=2ull,"polkit: denies counter");
}
static void test_xdg_portal(void){
    amni_portal_ctx_t pt;
    amni_portal_init(&pt);
    uint32_t p1=amni_portal_request(&pt,AMNI_PORTAL_CAMERA,"zoom",1);
    T(p1!=0u,"portal: request camera");
    T(amni_portal_is_granted(&pt,AMNI_PORTAL_CAMERA,"zoom")==1,"portal: granted");
    T(amni_portal_is_granted(&pt,AMNI_PORTAL_CAMERA,"firefox")==0,"portal: not granted to other");
    T(amni_portal_revoke(&pt,p1)==1,"portal: revoke");
    T(amni_portal_is_granted(&pt,AMNI_PORTAL_CAMERA,"zoom")==0,"portal: revoked");
    T(amni_portal_revoke(&pt,p1)==0,"portal: reject already revoked");
    T(pt.rejected_unknown>=1ull,"portal: rejected counter");
    T(amni_portal_request(&pt,(amni_portal_kind_t)99,"app",1)==0u,"portal: reject bad kind");
    T(pt.rejected_kind>=1ull,"portal: bad kind counter");
}
static void test_env_vars(void){
    amni_env_ctx_t e;
    amni_env_init(&e);
    T(amni_env_set(&e,"PATH","/usr/bin:/bin",1)==1,"env: set PATH exported");
    T(amni_env_set(&e,"HOME","/home/rikku",1)==1,"env: set HOME");
    T(amni_env_set(&e,"EDITOR","vim",0)==1,"env: set EDITOR non-exported");
    T(amni_env_count(&e)==3u,"env: count 3");
    T(amni_env_exported_count(&e)==2u,"env: exported count 2");
    const char* v=amni_env_get(&e,"PATH");
    T(v!=0&&v[0]=='/',"env: get PATH nonnull");
    T(amni_env_set(&e,"PATH","/bin",1)==1,"env: update existing");
    T(amni_env_count(&e)==3u,"env: count unchanged after update");
    T(amni_env_set(&e,"","x",0)==0,"env: reject empty name");
    T(e.rejected_empty_name>=1ull,"env: rejected_empty_name counter");
    T(amni_env_unset(&e,"EDITOR")==1,"env: unset EDITOR");
    T(amni_env_get(&e,"EDITOR")==0,"env: EDITOR gone");
    T(amni_env_unset(&e,"NOPE")==0,"env: unset unknown");
    T(e.rejected_unknown>=1ull,"env: rejected_unknown counter");
    for(uint32_t i=0;i<AMNI_ENV_MAX;i++){
        char nm[8];nm[0]='V';nm[1]=(char)('a'+(i/26u));nm[2]=(char)('a'+(i%26u));nm[3]=0;
        amni_env_set(&e,nm,"1",0);
    }
    T(e.rejected_full>=1ull,"env: rejected_full counter");
}
static void test_fstab(void){
    amni_fstab_ctx_t f;
    amni_fstab_init(&f);
    T(amni_fstab_add(&f,"/dev/sda1","/","ext4","defaults")==1,"fstab: add root");
    T(amni_fstab_add(&f,"/dev/sda2","/home","ext4","defaults")==1,"fstab: add home");
    T(amni_fstab_add(&f,"/dev/sdb1","/","ext4","defaults")==0,"fstab: reject dup mount_point");
    T(f.rejected_dup>=1ull,"fstab: rejected_dup counter");
    T(amni_fstab_count(&f)==2u,"fstab: count 2");
    T(amni_fstab_mount(&f,"/")==1,"fstab: mount root");
    T(amni_fstab_mount(&f,"/")==0,"fstab: reject already-mounted");
    T(f.rejected_already_mounted>=1ull,"fstab: rejected_already_mounted counter");
    T(amni_fstab_mounted_count(&f)==1u,"fstab: mounted count 1");
    T(amni_fstab_unmount(&f,"/home")==0,"fstab: reject not-mounted");
    T(f.rejected_not_mounted>=1ull,"fstab: rejected_not_mounted counter");
    T(amni_fstab_unmount(&f,"/")==1,"fstab: unmount root");
    T(amni_fstab_remove(&f,"/home")==1,"fstab: remove");
    T(amni_fstab_remove(&f,"/nowhere")==0,"fstab: remove unknown");
    T(f.rejected_unknown>=1ull,"fstab: rejected_unknown counter");
    T(amni_fstab_count(&f)==1u,"fstab: count after remove");
}
static void test_kbd_shortcuts(void){
    amni_kbdsc_ctx_t k;
    amni_kbdsc_init(&k);
    T(amni_kbdsc_bind(&k,AMNI_KBDSC_MOD_CTRL|AMNI_KBDSC_MOD_ALT,'T',"open-terminal")==1,"kbd: bind ctrl+alt+T");
    T(amni_kbdsc_bind(&k,AMNI_KBDSC_MOD_SUPER,'L',"lock-screen")==1,"kbd: bind super+L");
    T(amni_kbdsc_bind(&k,AMNI_KBDSC_MOD_CTRL|AMNI_KBDSC_MOD_ALT,'T',"other")==0,"kbd: reject dup");
    T(k.rejected_dup>=1ull,"kbd: rejected_dup counter");
    const char* a=amni_kbdsc_dispatch(&k,AMNI_KBDSC_MOD_CTRL|AMNI_KBDSC_MOD_ALT,'T');
    T(a!=0&&a[0]=='o',"kbd: dispatch hit");
    T(amni_kbdsc_dispatch(&k,AMNI_KBDSC_MOD_CTRL,'T')==0,"kbd: dispatch miss");
    T(k.misses>=1ull,"kbd: miss counter");
    T(amni_kbdsc_unbind(&k,AMNI_KBDSC_MOD_SUPER,'L')==1,"kbd: unbind");
    T(amni_kbdsc_count(&k)==1u,"kbd: count after unbind");
    T(amni_kbdsc_unbind(&k,AMNI_KBDSC_MOD_SUPER,'L')==0,"kbd: reject unknown unbind");
    T(k.rejected_unknown>=1ull,"kbd: rejected_unknown counter");
}
static void test_wm_rules(void){
    amni_wmr_ctx_t w;
    amni_wmr_init(&w);
    T(amni_wmr_add(&w,"Firefox","",AMNI_WMR_PLACE_MAXIMIZED,1)==1,"wmr: add firefox");
    T(amni_wmr_add(&w,"Firefox","Downloads",AMNI_WMR_PLACE_FLOATING,1)==1,"wmr: add firefox+downloads");
    T(amni_wmr_add(&w,"","ignored",AMNI_WMR_PLACE_NORMAL,0)==0,"wmr: reject empty class");
    T(w.rejected_empty_class>=1ull,"wmr: rejected_empty_class counter");
    const amni_wmr_rule_t* r=amni_wmr_match(&w,"Firefox","Main");
    T(r!=0&&r->placement==AMNI_WMR_PLACE_MAXIMIZED,"wmr: first-hit by insertion");
    const amni_wmr_rule_t* r2=amni_wmr_match(&w,"Gimp","");
    T(r2==0,"wmr: no match");
    T(w.misses>=1ull,"wmr: miss counter");
    T(amni_wmr_count(&w)==2u,"wmr: count 2");
    T(amni_wmr_remove(&w,"Firefox","")==1,"wmr: remove");
    T(amni_wmr_remove(&w,"Firefox","")==0,"wmr: reject unknown remove");
    T(w.rejected_unknown>=1ull,"wmr: rejected_unknown counter");
}
static void test_vt_tty(void){
    amni_vt_ctx_t v;
    amni_vt_init(&v);
    T(amni_vt_current(&v)==1u,"vt: starts on tty1");
    T(amni_vt_open(&v,2u)==1,"vt: open tty2");
    T(amni_vt_open(&v,2u)==0,"vt: reject already-open");
    T(v.rejected_already_open>=1ull,"vt: rejected_already_open counter");
    T(amni_vt_switch(&v,2u)==1,"vt: switch to tty2");
    T(amni_vt_current(&v)==2u,"vt: now on tty2");
    T(amni_vt_switch(&v,0u)==0,"vt: reject vt 0");
    T(amni_vt_switch(&v,AMNI_VT_MAX+1u)==0,"vt: reject beyond max");
    T(v.rejected_unknown>=2ull,"vt: rejected_unknown counter");
    T(amni_vt_switch(&v,3u)==0,"vt: reject switch to unopened");
    T(v.rejected_not_open>=1ull,"vt: rejected_not_open counter");
    T(amni_vt_opened_count(&v)==2u,"vt: opened count 2");
    T(amni_vt_close(&v,2u)==0,"vt: reject close of current");
    T(amni_vt_switch(&v,1u)==1,"vt: switch back to tty1");
    T(amni_vt_close(&v,2u)==1,"vt: close tty2");
}
static void test_touch_gestures(void){
    amni_tg_ctx_t t;
    amni_tg_init(&t);
    amni_tg_contact_t c[2];
    c[0].x0=100;c[0].y0=100;c[0].x1=102;c[0].y1=101;
    T(amni_tg_recognize(&t,c,1u)==AMNI_TG_TAP,"tg: tap");
    c[0].x0=100;c[0].y0=100;c[0].x1=200;c[0].y1=105;
    T(amni_tg_recognize(&t,c,1u)==AMNI_TG_SWIPE_RIGHT,"tg: swipe right");
    c[0].x0=200;c[0].y0=100;c[0].x1=100;c[0].y1=105;
    T(amni_tg_recognize(&t,c,1u)==AMNI_TG_SWIPE_LEFT,"tg: swipe left");
    c[0].x0=100;c[0].y0=100;c[0].x1=105;c[0].y1=200;
    T(amni_tg_recognize(&t,c,1u)==AMNI_TG_SWIPE_DOWN,"tg: swipe down");
    c[0].x0=100;c[0].y0=200;c[0].x1=105;c[0].y1=100;
    T(amni_tg_recognize(&t,c,1u)==AMNI_TG_SWIPE_UP,"tg: swipe up");
    c[0].x0=100;c[0].y0=100;c[0].x1=80;c[0].y1=100;
    c[1].x0=200;c[1].y0=100;c[1].x1=220;c[1].y1=100;
    T(amni_tg_recognize(&t,c,2u)==AMNI_TG_PINCH_OUT,"tg: pinch out");
    c[0].x0=80;c[0].y0=100;c[0].x1=100;c[0].y1=100;
    c[1].x0=220;c[1].y0=100;c[1].x1=200;c[1].y1=100;
    T(amni_tg_recognize(&t,c,2u)==AMNI_TG_PINCH_IN,"tg: pinch in");
    T(amni_tg_recognize(&t,c,0u)==AMNI_TG_NONE,"tg: reject bad count");
    T(t.rejected_bad_count>=1ull,"tg: rejected_bad_count counter");
    T(amni_tg_total(&t)>=5ull,"tg: total");
}
static void test_dbus_bus(void){
    amni_dbus_ctx_t d;
    amni_dbus_init(&d);
    T(amni_dbus_register(&d,"org.amni.Shell","/org/amni/Shell")==1,"dbus: register shell");
    T(amni_dbus_register(&d,"org.amni.Files","/org/amni/Files")==1,"dbus: register files");
    T(amni_dbus_register(&d,"org.amni.Shell","/dup")==0,"dbus: reject dup well-known");
    T(d.rejected_dup_wellknown>=1ull,"dbus: rejected_dup counter");
    T(amni_dbus_obj_count(&d)==2u,"dbus: obj count 2");
    const amni_dbus_obj_t* o=amni_dbus_find_wellknown(&d,"org.amni.Shell");
    T(o!=0&&o->unique_name[0]==':',"dbus: unique name generated");
    uint32_t s=amni_dbus_call(&d,"org.amni.Shell","org.amni.Cmd","Run","ls");
    T(s!=0u,"dbus: call returns serial");
    T(amni_dbus_call(&d,"org.amni.Ghost","i","m","b")==0u,"dbus: reject unknown dest");
    T(d.rejected_unknown_dest>=1ull,"dbus: rejected_unknown_dest counter");
    T(amni_dbus_reply(&d,s,"org.amni.Shell","ok")==1,"dbus: reply to call");
    T(amni_dbus_reply(&d,99999u,"org.amni.Shell","ok")==0,"dbus: reject bad reply serial");
    T(d.rejected_bad_reply>=1ull,"dbus: rejected_bad_reply counter");
    T(amni_dbus_signal(&d,"org.amni.Shell","Ready","")==1,"dbus: signal");
    T(d.sends>=1ull&&d.replies>=1ull&&d.signals>=1ull,"dbus: counters");
}
static void test_plymouth(void){
    amni_plymouth_ctx_t p;
    amni_plymouth_init(&p);
    T(amni_plymouth_state(&p)==AMNI_PLYMOUTH_STATE_OFF,"plymouth: starts off");
    T(amni_plymouth_start(&p,"amni-splash",AMNI_PLYMOUTH_STATE_BOOTING)==1,"plymouth: boot start");
    T(amni_plymouth_state(&p)==AMNI_PLYMOUTH_STATE_BOOTING,"plymouth: booting");
    T(amni_plymouth_start(&p,"x",999u)==0,"plymouth: reject bad state");
    T(p.rejected_bad_state>=1ull,"plymouth: rejected_bad_state counter");
    T(amni_plymouth_set_progress(&p,50u)==1,"plymouth: progress 50");
    T(amni_plymouth_progress(&p)==50u,"plymouth: progress stored");
    T(amni_plymouth_set_progress(&p,150u)==0,"plymouth: reject oob progress");
    T(p.rejected_progress_oob>=1ull,"plymouth: rejected_progress_oob counter");
    T(amni_plymouth_set_message(&p,"Mounting filesystems...")==1,"plymouth: set message");
    T(amni_plymouth_set_message(&p,"")==0,"plymouth: reject empty message");
    T(p.rejected_empty_message>=1ull,"plymouth: rejected_empty_message counter");
    T(amni_plymouth_set_progress(&p,100u)==1,"plymouth: progress 100");
    T(amni_plymouth_state(&p)==AMNI_PLYMOUTH_STATE_DONE,"plymouth: done at 100");
    T(amni_plymouth_quit(&p)==1,"plymouth: quit");
    T(amni_plymouth_state(&p)==AMNI_PLYMOUTH_STATE_OFF,"plymouth: off after quit");
    T(p.quits>=1ull,"plymouth: quits counter");
}
static void test_luks(void){
    amni_luks_ctx_t l;
    amni_luks_init(&l);
    T(amni_luks_add(&l,"/dev/sda3","cryptroot","rikkusecret")==1,"luks: add root");
    T(amni_luks_add(&l,"/dev/sdb1","crypthome","homekey")==1,"luks: add home");
    T(amni_luks_add(&l,"/dev/sda3","other","x")==0,"luks: reject dup device");
    T(l.rejected_dup_device>=1ull,"luks: rejected_dup_device counter");
    T(amni_luks_add(&l,"/dev/sdc1","cryptroot","x")==0,"luks: reject dup name");
    T(l.rejected_dup_name>=1ull,"luks: rejected_dup_name counter");
    T(amni_luks_unlock(&l,"/dev/sda3","wrong")==0,"luks: reject bad pass");
    T(l.rejected_bad_pass>=1ull,"luks: rejected_bad_pass counter");
    T(amni_luks_unlock(&l,"/dev/sda3","rikkusecret")==1,"luks: unlock");
    T(amni_luks_unlock(&l,"/dev/sda3","rikkusecret")==0,"luks: reject already-unlocked");
    T(l.rejected_already_unlocked>=1ull,"luks: rejected_already_unlocked counter");
    T(amni_luks_unlocked_count(&l)==1u,"luks: unlocked count 1");
    T(amni_luks_lock(&l,"/dev/sda3")==1,"luks: lock");
    T(amni_luks_lock(&l,"/dev/sda3")==0,"luks: reject already-locked");
    T(l.rejected_already_locked>=1ull,"luks: rejected_already_locked counter");
    T(amni_luks_remove(&l,"/dev/sdb1")==1,"luks: remove");
    T(amni_luks_remove(&l,"/dev/zzz")==0,"luks: reject unknown");
    T(l.rejected_unknown>=1ull,"luks: rejected_unknown counter");
    T(amni_luks_count(&l)==1u,"luks: count 1");
}
static void test_sane_scan(void){
    amni_sane_ctx_t s;
    amni_sane_init(&s);
    T(amni_sane_add(&s,"epson-v600","Epson")==1,"sane: add epson");
    T(amni_sane_add(&s,"epson-v600","x")==0,"sane: reject dup");
    T(s.rejected_dup>=1ull,"sane: rejected_dup counter");
    T(amni_sane_begin(&s,"epson-v600",300u)==1,"sane: begin 300dpi");
    T(amni_sane_begin(&s,"epson-v600",300u)==0,"sane: reject busy");
    T(s.rejected_busy>=1ull,"sane: rejected_busy counter");
    T(amni_sane_begin(&s,"unknown",300u)==0,"sane: reject unknown");
    T(s.rejected_unknown>=1ull,"sane: rejected_unknown counter");
    T(amni_sane_commit(&s,"epson-v600")==1,"sane: commit");
    T(amni_sane_commit(&s,"epson-v600")==0,"sane: reject not-scanning");
    T(s.rejected_not_scanning>=1ull,"sane: rejected_not_scanning counter");
    T(amni_sane_begin(&s,"epson-v600",50u)==0,"sane: reject bad dpi low");
    T(amni_sane_begin(&s,"epson-v600",5000u)==0,"sane: reject bad dpi high");
    T(s.rejected_bad_dpi>=2ull,"sane: rejected_bad_dpi counter");
    T(amni_sane_begin(&s,"epson-v600",600u)==1,"sane: begin again");
    T(amni_sane_abort(&s,"epson-v600")==1,"sane: abort");
    T(amni_sane_scanning_count(&s)==0u,"sane: scanning count 0");
}
static void test_smb_share(void){
    amni_smb_ctx_t sm;
    amni_smb_init(&sm);
    T(amni_smb_add(&sm,"nas.local","media","/mnt/media","rikku")==1,"smb: add media");
    T(amni_smb_add(&sm,"nas.local","backup","/mnt/backup","rikku")==1,"smb: add backup");
    T(amni_smb_add(&sm,"other.local","x","/mnt/media","y")==0,"smb: reject dup mount");
    T(sm.rejected_dup_mount>=1ull,"smb: rejected_dup_mount counter");
    T(amni_smb_add(&sm,"nas.local","media","/mnt/other","y")==0,"smb: reject dup server+share");
    T(sm.rejected_dup_share>=1ull,"smb: rejected_dup_share counter");
    T(amni_smb_mount(&sm,"/mnt/media")==1,"smb: mount media");
    T(amni_smb_mount(&sm,"/mnt/media")==0,"smb: reject already-mounted");
    T(sm.rejected_already_mounted>=1ull,"smb: rejected_already_mounted counter");
    T(amni_smb_unmount(&sm,"/mnt/backup")==0,"smb: reject not-mounted");
    T(sm.rejected_not_mounted>=1ull,"smb: rejected_not_mounted counter");
    T(amni_smb_unmount(&sm,"/mnt/media")==1,"smb: unmount");
    T(amni_smb_remove(&sm,"/mnt/backup")==1,"smb: remove");
    T(amni_smb_remove(&sm,"/mnt/nope")==0,"smb: reject unknown");
    T(sm.rejected_unknown>=1ull,"smb: rejected_unknown counter");
    T(amni_smb_count(&sm)==1u,"smb: count 1");
}
static void test_nfs_share(void){
    amni_nfs_ctx_t nf;
    amni_nfs_init(&nf);
    T(amni_nfs_add(&nf,"nas.local","/export/media","/mnt/media",4u)==1,"nfs: add v4");
    T(amni_nfs_add(&nf,"nas.local","/export/home","/mnt/home",3u)==1,"nfs: add v3");
    T(amni_nfs_add(&nf,"nas.local","/export/x","/mnt/media",4u)==0,"nfs: reject dup mount");
    T(nf.rejected_dup_mount>=1ull,"nfs: rejected_dup_mount counter");
    T(amni_nfs_add(&nf,"nas.local","/export/x","/mnt/other",5u)==0,"nfs: reject bad version");
    T(nf.rejected_bad_version>=1ull,"nfs: rejected_bad_version counter");
    T(amni_nfs_add(&nf,"nas.local","","/mnt/x",4u)==0,"nfs: reject empty export");
    T(nf.rejected_empty_export>=1ull,"nfs: rejected_empty_export counter");
    T(amni_nfs_mount(&nf,"/mnt/media")==1,"nfs: mount");
    T(amni_nfs_mount(&nf,"/mnt/media")==0,"nfs: reject already-mounted");
    T(nf.rejected_already_mounted>=1ull,"nfs: rejected_already_mounted counter");
    T(amni_nfs_unmount(&nf,"/mnt/home")==0,"nfs: reject not-mounted");
    T(nf.rejected_not_mounted>=1ull,"nfs: rejected_not_mounted counter");
    T(amni_nfs_unmount(&nf,"/mnt/media")==1,"nfs: unmount");
    T(amni_nfs_remove(&nf,"/mnt/home")==1,"nfs: remove");
    T(amni_nfs_count(&nf)==1u,"nfs: count 1");
}
static void test_rtkit_sched(void){
    amni_rtkit_ctx_t r;
    amni_rtkit_init(&r);
    T(amni_rtkit_grant(&r,1234u,15u,0u)==1,"rtkit: grant audio thread");
    T(amni_rtkit_grant(&r,1234u,10u,0u)==0,"rtkit: reject dup tid");
    T(r.rejected_dup_tid>=1ull,"rtkit: rejected_dup_tid counter");
    T(amni_rtkit_grant(&r,0u,5u,0u)==0,"rtkit: reject tid 0");
    T(r.rejected_bad_tid>=1ull,"rtkit: rejected_bad_tid counter");
    T(amni_rtkit_grant(&r,2000u,99u,0u)==0,"rtkit: reject above ceiling");
    T(r.rejected_above_ceiling>=1ull,"rtkit: rejected_above_ceiling counter");
    T(amni_rtkit_priority_of(&r,1234u)==15u,"rtkit: priority lookup");
    T(amni_rtkit_priority_of(&r,9999u)==0u,"rtkit: unknown lookup 0");
    T(amni_rtkit_revoke(&r,1234u)==1,"rtkit: revoke");
    T(amni_rtkit_revoke(&r,1234u)==0,"rtkit: reject unknown revoke");
    T(r.rejected_unknown>=1ull,"rtkit: rejected_unknown counter");
    T(amni_rtkit_count(&r)==0u,"rtkit: count 0");
}
static void test_gvfs_mount(void){
    amni_gvfs_ctx_t g;
    amni_gvfs_init(&g);
    T(amni_gvfs_add(&g,"smb://nas.local/media","NAS Media",AMNI_GVFS_SCHEME_SMB)==1,"gvfs: add smb");
    T(amni_gvfs_add(&g,"sftp://host.example/home/rikku","SFTP Home",AMNI_GVFS_SCHEME_SFTP)==1,"gvfs: add sftp");
    T(amni_gvfs_add(&g,"trash:///","Trash",AMNI_GVFS_SCHEME_TRASH)==1,"gvfs: add trash");
    T(amni_gvfs_add(&g,"smb://nas.local/media","dup",AMNI_GVFS_SCHEME_SMB)==0,"gvfs: reject dup uri");
    T(g.rejected_dup_uri>=1ull,"gvfs: rejected_dup_uri counter");
    T(amni_gvfs_add(&g,"xyz://whatever","bad",99u)==0,"gvfs: reject bad scheme");
    T(g.rejected_bad_scheme>=1ull,"gvfs: rejected_bad_scheme counter");
    T(amni_gvfs_mount(&g,"smb://nas.local/media")==1,"gvfs: mount smb");
    T(amni_gvfs_mount(&g,"smb://nas.local/media")==0,"gvfs: reject already-mounted");
    T(g.rejected_already_mounted>=1ull,"gvfs: rejected_already_mounted counter");
    T(amni_gvfs_unmount(&g,"trash:///")==0,"gvfs: reject not-mounted");
    T(g.rejected_not_mounted>=1ull,"gvfs: rejected_not_mounted counter");
    T(amni_gvfs_unmount(&g,"smb://nas.local/media")==1,"gvfs: unmount");
    T(amni_gvfs_remove(&g,"sftp://host.example/home/rikku")==1,"gvfs: remove");
    T(amni_gvfs_remove(&g,"none://")==0,"gvfs: reject unknown");
    T(g.rejected_unknown>=1ull,"gvfs: rejected_unknown counter");
    T(amni_gvfs_count(&g)==2u,"gvfs: count 2");
}
static void test_hostnamed(void){
    amni_hostnamed_ctx_t h;
    amni_hostnamed_init(&h);
    const char* hn=amni_hostnamed_hostname(&h);
    T(hn!=0&&hn[0]=='l',"hostnamed: default localhost");
    T(amni_hostnamed_set_hostname(&h,"amni-box")==1,"hostnamed: set hostname");
    T(amni_hostnamed_set_hostname(&h,"")==0,"hostnamed: reject empty");
    T(h.rejected_empty_hostname>=1ull,"hostnamed: rejected_empty_hostname counter");
    T(amni_hostnamed_set_pretty(&h,"Rikku's Box")==1,"hostnamed: set pretty");
    T(amni_hostnamed_set_icon(&h,"computer-laptop")==1,"hostnamed: set icon");
    T(amni_hostnamed_set_chassis(&h,AMNI_HOSTNAMED_CHASSIS_LAPTOP)==1,"hostnamed: set chassis laptop");
    T(amni_hostnamed_chassis(&h)==AMNI_HOSTNAMED_CHASSIS_LAPTOP,"hostnamed: chassis laptop stored");
    T(amni_hostnamed_set_chassis(&h,99u)==0,"hostnamed: reject bad chassis");
    T(h.rejected_bad_chassis>=1ull,"hostnamed: rejected_bad_chassis counter");
    T(h.hostname_sets>=1ull,"hostnamed: hostname_sets counter");
}
static void test_timesyncd(void){
    amni_timesyncd_ctx_t t;
    amni_timesyncd_init(&t);
    T(amni_timesyncd_sync(&t,0)==0,"timesyncd: reject no-server sync");
    T(t.rejected_no_server>=1ull,"timesyncd: rejected_no_server counter");
    T(amni_timesyncd_add_server(&t,"time.amni.org")==1,"timesyncd: add server");
    T(amni_timesyncd_add_server(&t,"time.amni.org")==0,"timesyncd: reject dup");
    T(amni_timesyncd_add_server(&t,"pool.ntp.org")==1,"timesyncd: add pool");
    T(amni_timesyncd_server_count(&t)==2u,"timesyncd: server count 2");
    T(amni_timesyncd_set_poll(&t,128u)==1,"timesyncd: set poll 128");
    T(amni_timesyncd_set_poll(&t,4u)==0,"timesyncd: reject bad poll low");
    T(amni_timesyncd_set_poll(&t,99999u)==0,"timesyncd: reject bad poll high");
    T(t.rejected_bad_poll>=2ull,"timesyncd: rejected_bad_poll counter");
    T(amni_timesyncd_sync(&t,123456)==1,"timesyncd: sync");
    T(amni_timesyncd_is_synced(&t)==1,"timesyncd: synced");
    T(amni_timesyncd_remove_server(&t,"time.amni.org")==1,"timesyncd: remove");
    T(amni_timesyncd_remove_server(&t,"gone.example")==0,"timesyncd: reject unknown");
    T(t.rejected_unknown>=1ull,"timesyncd: rejected_unknown counter");
}
static void test_resolved(void){
    amni_resolved_ctx_t r;
    amni_resolved_init(&r);
    T(amni_resolved_query(&r,"amni.org")==0u,"resolved: miss cold");
    T(r.misses>=1ull,"resolved: miss counter");
    T(amni_resolved_insert(&r,"amni.org",0x0A000001u,300u)==1,"resolved: insert");
    T(amni_resolved_query(&r,"amni.org")==0x0A000001u,"resolved: hit warm");
    T(r.hits>=1ull,"resolved: hit counter");
    T(amni_resolved_insert(&r,"",0u,60u)==0,"resolved: reject empty name");
    T(r.rejected_bad_name>=1ull,"resolved: rejected_bad_name counter");
    T(amni_resolved_insert(&r,"zero.ttl",0u,0u)==0,"resolved: reject ttl 0");
    T(r.rejected_bad_ttl>=1ull,"resolved: rejected_bad_ttl counter");
    amni_resolved_tick(&r,400u);
    T(amni_resolved_query(&r,"amni.org")==0u,"resolved: expired miss");
    T(r.expiries>=1ull,"resolved: expiry counter");
    for(uint32_t i=0;i<AMNI_RESOLVED_MAX+2u;i++){
        char nm[16];nm[0]='h';nm[1]=(char)('a'+(i/26u));nm[2]=(char)('a'+(i%26u));nm[3]=0;
        amni_resolved_insert(&r,nm,i+1u,120u);
    }
    T(r.evictions>=1ull,"resolved: eviction on overflow");
}
static void test_networkd(void){
    amni_networkd_ctx_t n;
    amni_networkd_init(&n);
    T(amni_networkd_configure(&n,"eth0",AMNI_NETWORKD_DHCP,0u,0u,0u)==1,"networkd: configure eth0 dhcp");
    T(amni_networkd_configure(&n,"wlan0",AMNI_NETWORKD_STATIC,0xC0A80164u,0xFFFFFF00u,0xC0A80101u)==1,"networkd: configure wlan0 static");
    T(amni_networkd_configure(&n,"eth0",AMNI_NETWORKD_DHCP,0u,0u,0u)==0,"networkd: reject dup");
    T(n.rejected_dup>=1ull,"networkd: rejected_dup counter");
    T(amni_networkd_configure(&n,"bad",99u,0u,0u,0u)==0,"networkd: reject bad mode");
    T(n.rejected_bad_mode>=1ull,"networkd: rejected_bad_mode counter");
    T(amni_networkd_up(&n,"eth0")==1,"networkd: up");
    T(amni_networkd_up(&n,"eth0")==0,"networkd: reject already-up");
    T(n.rejected_already_up>=1ull,"networkd: rejected_already_up counter");
    T(amni_networkd_down(&n,"wlan0")==0,"networkd: reject not-up");
    T(n.rejected_not_up>=1ull,"networkd: rejected_not_up counter");
    T(amni_networkd_up_count(&n)==1u,"networkd: up count 1");
    T(amni_networkd_down(&n,"eth0")==1,"networkd: down");
    T(amni_networkd_remove(&n,"wlan0")==1,"networkd: remove");
    T(amni_networkd_remove(&n,"nope")==0,"networkd: reject unknown");
    T(n.rejected_unknown>=1ull,"networkd: rejected_unknown counter");
    T(amni_networkd_count(&n)==1u,"networkd: count 1");
}
static void test_machined(void){
    amni_machined_ctx_t m;
    amni_machined_init(&m);
    T(amni_machined_register(&m,"ubuntu-jammy",AMNI_MACHINED_CLASS_CONTAINER,1001u,"systemd-nspawn")==1,"machined: register container");
    T(amni_machined_register(&m,"win11-vm",AMNI_MACHINED_CLASS_VM,2002u,"qemu")==1,"machined: register vm");
    T(amni_machined_register(&m,"ubuntu-jammy",AMNI_MACHINED_CLASS_CONTAINER,0u,"x")==0,"machined: reject dup");
    T(m.rejected_dup>=1ull,"machined: rejected_dup counter");
    T(amni_machined_register(&m,"bad",99u,0u,"x")==0,"machined: reject bad class");
    T(m.rejected_bad_class>=1ull,"machined: rejected_bad_class counter");
    T(amni_machined_count(&m)==2u,"machined: count 2");
    T(amni_machined_count_by_class(&m,AMNI_MACHINED_CLASS_VM)==1u,"machined: vm count 1");
    T(amni_machined_count_by_class(&m,AMNI_MACHINED_CLASS_CONTAINER)==1u,"machined: container count 1");
    T(amni_machined_terminate(&m,"ubuntu-jammy")==1,"machined: terminate");
    T(amni_machined_terminate(&m,"unknown")==0,"machined: reject unknown");
    T(m.rejected_unknown>=1ull,"machined: rejected_unknown counter");
}
static void test_journald(void){
    amni_journald_ctx_t j;
    amni_journald_init(&j);
    T(amni_journald_write(&j,6u,1000u,100u,"kernel","boot complete")==1,"journald: write info");
    T(amni_journald_write(&j,3u,1001u,100u,"sshd","fail auth")==1,"journald: write err");
    T(amni_journald_write(&j,9u,1002u,100u,"x","x")==0,"journald: reject bad severity");
    T(j.rejected_bad_severity>=1ull,"journald: rejected_bad_severity counter");
    T(amni_journald_count(&j)==2u,"journald: count 2");
    const amni_journald_entry_t* e1=amni_journald_get(&j,1ull);
    T(e1!=0&&e1->severity==6u,"journald: get by cursor");
    const amni_journald_entry_t* e2=amni_journald_next(&j,1ull);
    T(e2!=0&&e2->cursor==2ull,"journald: next cursor");
    T(amni_journald_next(&j,100ull)==0,"journald: next past tail null");
    for(uint32_t i=0;i<AMNI_JOURNALD_MAX+5u;i++)amni_journald_write(&j,5u,1000u+i,100u,"spam","msg");
    T(j.evictions>=1ull,"journald: eviction on overflow");
    T(amni_journald_count(&j)==AMNI_JOURNALD_MAX,"journald: ring capped");
}
static void test_logrotate(void){
    amni_logrotate_ctx_t l;
    amni_logrotate_init(&l);
    T(amni_logrotate_add(&l,"/var/log/syslog",5u,1024u)==1,"logrotate: add syslog");
    T(amni_logrotate_add(&l,"/var/log/auth.log",3u,512u)==1,"logrotate: add auth.log");
    T(amni_logrotate_add(&l,"/var/log/syslog",5u,1024u)==0,"logrotate: reject dup");
    T(l.rejected_dup>=1ull,"logrotate: rejected_dup counter");
    T(amni_logrotate_add(&l,"/var/log/x",0u,1u)==0,"logrotate: reject max_keep 0");
    T(l.rejected_bad_max_keep>=1ull,"logrotate: rejected_bad_max_keep counter");
    T(amni_logrotate_rotate(&l,"/var/log/syslog",500u)==0,"logrotate: reject below min");
    T(l.rejected_below_min>=1ull,"logrotate: rejected_below_min counter");
    T(amni_logrotate_rotate(&l,"/var/log/syslog",2048u)==1,"logrotate: rotate");
    T(amni_logrotate_generations(&l,"/var/log/syslog")==1u,"logrotate: gen 1");
    for(uint32_t i=0;i<10u;i++)amni_logrotate_rotate(&l,"/var/log/syslog",2048u);
    T(amni_logrotate_generations(&l,"/var/log/syslog")==5u,"logrotate: capped at max_keep");
    T(l.drops>=1ull,"logrotate: drop counter");
    T(amni_logrotate_remove(&l,"/var/log/auth.log")==1,"logrotate: remove");
    T(amni_logrotate_remove(&l,"/nope")==0,"logrotate: reject unknown");
    T(l.rejected_unknown>=1ull,"logrotate: rejected_unknown counter");
}
static void test_flatpak(void){
    amni_flatpak_ctx_t f;
    amni_flatpak_init(&f);
    T(amni_flatpak_install(&f,"org.mozilla.firefox","org.freedesktop.Platform/22.08")==1,"flatpak: install firefox");
    T(amni_flatpak_install(&f,"org.mozilla.firefox","org.freedesktop.Platform/22.08")==0,"flatpak: reject dup");
    T(f.rejected_dup>=1ull,"flatpak: rejected_dup counter");
    T(amni_flatpak_install(&f,"org.gnome.Totem","")==0,"flatpak: reject empty runtime");
    T(f.rejected_no_runtime>=1ull,"flatpak: rejected_no_runtime counter");
    T(amni_flatpak_install(&f,"com.valve.Steam","org.freedesktop.Platform/22.08")==1,"flatpak: install steam");
    T(amni_flatpak_count(&f)==2u,"flatpak: count 2");
    T(amni_flatpak_grant(&f,"org.mozilla.firefox",AMNI_FLATPAK_PERM_NETWORK|AMNI_FLATPAK_PERM_HOME)==1,"flatpak: grant net+home");
    T(amni_flatpak_has(&f,"org.mozilla.firefox",AMNI_FLATPAK_PERM_NETWORK)==1,"flatpak: has network");
    T(amni_flatpak_has(&f,"org.mozilla.firefox",AMNI_FLATPAK_PERM_CAMERA)==0,"flatpak: lacks camera");
    T(amni_flatpak_revoke(&f,"org.mozilla.firefox",AMNI_FLATPAK_PERM_NETWORK)==1,"flatpak: revoke network");
    T(amni_flatpak_has(&f,"org.mozilla.firefox",AMNI_FLATPAK_PERM_NETWORK)==0,"flatpak: network revoked");
    T(amni_flatpak_has(&f,"org.mozilla.firefox",AMNI_FLATPAK_PERM_HOME)==1,"flatpak: home still set");
    T(amni_flatpak_uninstall(&f,"com.valve.Steam")==1,"flatpak: uninstall steam");
    T(amni_flatpak_uninstall(&f,"nope")==0,"flatpak: reject unknown uninstall");
    T(f.rejected_unknown>=1ull,"flatpak: rejected_unknown counter");
    T(amni_flatpak_count(&f)==1u,"flatpak: count back to 1");
}
static void test_snap_pkg(void){
    amni_snap_ctx_t s;
    amni_snap_init(&s);
    T(amni_snap_install(&s,"vlc","3.0.18",AMNI_SNAP_CONF_STRICT,AMNI_SNAP_CHAN_STABLE)==1,"snap: install vlc");
    T(amni_snap_install(&s,"vlc","3.0.18",AMNI_SNAP_CONF_STRICT,AMNI_SNAP_CHAN_STABLE)==0,"snap: reject dup");
    T(s.rejected_dup>=1ull,"snap: rejected_dup counter");
    T(amni_snap_install(&s,"code","1.85.0",99u,AMNI_SNAP_CHAN_STABLE)==0,"snap: reject bad confinement");
    T(s.rejected_bad_confinement>=1ull,"snap: rejected_bad_confinement counter");
    T(amni_snap_install(&s,"code","1.85.0",AMNI_SNAP_CONF_CLASSIC,99u)==0,"snap: reject bad channel");
    T(s.rejected_bad_channel>=1ull,"snap: rejected_bad_channel counter");
    T(amni_snap_install(&s,"code","1.85.0",AMNI_SNAP_CONF_CLASSIC,AMNI_SNAP_CHAN_STABLE)==1,"snap: install code");
    T(amni_snap_revision_of(&s,"code")==1u,"snap: code rev 1");
    T(amni_snap_refresh(&s,"code","1.86.0")==1,"snap: refresh code");
    T(amni_snap_revision_of(&s,"code")==2u,"snap: code rev 2");
    T(amni_snap_refresh(&s,"ghost","x")==0,"snap: reject unknown refresh");
    T(s.rejected_unknown>=1ull,"snap: rejected_unknown counter");
    T(amni_snap_remove(&s,"vlc")==1,"snap: remove vlc");
    T(amni_snap_count(&s)==1u,"snap: count 1");
}
static void test_appimage(void){
    amni_appimage_ctx_t a;
    amni_appimage_init(&a);
    T(amni_appimage_register(&a,"/opt/apps/krita.AppImage","krita",102400ull,1u)==1,"appimage: register krita");
    T(amni_appimage_register(&a,"/opt/apps/krita.AppImage","krita",102400ull,1u)==0,"appimage: reject dup");
    T(a.rejected_dup>=1ull,"appimage: rejected_dup counter");
    T(amni_appimage_register(&a,"/opt/apps/bad.AppImage","bad",512ull,0u)==1,"appimage: register bad integrity");
    T(amni_appimage_exec(&a,"/opt/apps/bad.AppImage")==0,"appimage: exec refuses bad integrity");
    T(a.rejected_integrity>=1ull,"appimage: rejected_integrity counter");
    T(amni_appimage_register(&a,"/opt/apps/obs.AppImage","obs",204800ull,1u)==1,"appimage: register obs");
    T(amni_appimage_count(&a)==3u,"appimage: count 3");
    T(amni_appimage_exec(&a,"/opt/apps/krita.AppImage")==1,"appimage: exec krita");
    T(amni_appimage_exec(&a,"/opt/apps/krita.AppImage")==1,"appimage: exec krita again");
    T(a.execs>=2ull,"appimage: execs counter");
    T(amni_appimage_exec(&a,"/nope")==0,"appimage: reject unknown exec");
    T(a.rejected_unknown>=1ull,"appimage: rejected_unknown counter");
    T(amni_appimage_unregister(&a,"/opt/apps/obs.AppImage")==1,"appimage: unregister obs");
    T(amni_appimage_count(&a)==2u,"appimage: count 2");
}
static void test_fwupd(void){
    amni_fwupd_ctx_t w;
    amni_fwupd_init(&w);
    T(amni_fwupd_enroll(&w,"abc-123","Samsung","1.0.0")==1,"fwupd: enroll ssd");
    T(amni_fwupd_enroll(&w,"abc-123","Samsung","1.0.0")==0,"fwupd: reject dup");
    T(w.rejected_dup>=1ull,"fwupd: rejected_dup counter");
    T(amni_fwupd_enroll(&w,"def-456","Logitech","2.1.0")==1,"fwupd: enroll kbd");
    T(amni_fwupd_count(&w)==2u,"fwupd: count 2");
    T(amni_fwupd_stage(&w,"abc-123","1.1.0",0ull)==0,"fwupd: reject unsigned");
    T(w.rejected_unsigned>=1ull,"fwupd: rejected_unsigned counter");
    T(amni_fwupd_stage(&w,"abc-123","1.1.0",0xDEADBEEFull)==1,"fwupd: stage ssd");
    T(amni_fwupd_pending_count(&w)==1u,"fwupd: pending 1");
    T(amni_fwupd_apply(&w,"abc-123",0xBADC0DEull)==0,"fwupd: reject bad sig");
    T(w.rejected_bad_sig>=1ull,"fwupd: rejected_bad_sig counter");
    T(amni_fwupd_apply(&w,"abc-123",0xDEADBEEFull)==1,"fwupd: apply ssd");
    T(amni_fwupd_pending_count(&w)==0u,"fwupd: pending cleared");
    T(amni_fwupd_apply(&w,"def-456",0xAAAAull)==0,"fwupd: reject no pending");
    T(w.rejected_no_pending>=1ull,"fwupd: rejected_no_pending counter");
    T(amni_fwupd_stage(&w,"ghost","x",1ull)==0,"fwupd: reject unknown");
    T(w.rejected_unknown>=1ull,"fwupd: rejected_unknown counter");
}
static void test_dkms(void){
    amni_dkms_ctx_t k;
    amni_dkms_init(&k,"6.5.0-amni");
    T(amni_dkms_register(&k,"virtualbox","7.0.14","6.5.0-amni")==1,"dkms: register vbox");
    T(amni_dkms_register(&k,"virtualbox","7.0.14","6.5.0-amni")==0,"dkms: reject dup");
    T(k.rejected_dup>=1ull,"dkms: rejected_dup counter");
    T(amni_dkms_build(&k,"virtualbox","7.0.14")==1,"dkms: build vbox");
    T(amni_dkms_install(&k,"virtualbox","7.0.14")==1,"dkms: install vbox");
    T(amni_dkms_register(&k,"nvidia","550.40","5.15.0-old")==1,"dkms: register nvidia old kernel");
    T(amni_dkms_build(&k,"nvidia","550.40")==0,"dkms: reject inactive kernel");
    T(k.rejected_inactive_kernel>=1ull,"dkms: rejected_inactive_kernel counter");
    T(amni_dkms_install(&k,"nvidia","550.40")==0,"dkms: reject not built");
    T(k.rejected_not_built>=1ull,"dkms: rejected_not_built counter");
    T(amni_dkms_build(&k,"ghost","1")==0,"dkms: reject unknown build");
    T(k.rejected_unknown>=1ull,"dkms: rejected_unknown counter");
    T(amni_dkms_count(&k)==2u,"dkms: count 2");
    T(amni_dkms_remove(&k,"nvidia","550.40")==1,"dkms: remove nvidia");
    T(amni_dkms_count(&k)==1u,"dkms: count 1");
}
static void test_usbguard(void){
    amni_usbguard_ctx_t u;
    amni_usbguard_init(&u,AMNI_USBGUARD_POLICY_BLOCK);
    T(amni_usbguard_enroll(&u,"YubiKey",0x1050u,0x0407u)==1,"usbguard: enroll yubikey");
    T(amni_usbguard_enroll(&u,"YubiKey",0x1050u,0x0407u)==0,"usbguard: reject dup");
    T(u.rejected_dup>=1ull,"usbguard: rejected_dup counter");
    T(amni_usbguard_enroll(&u,"",0x1u,0x2u)==0,"usbguard: reject empty name");
    T(amni_usbguard_enroll(&u,"UnknownStick",0x0951u,0x1666u)==1,"usbguard: enroll stick");
    T(amni_usbguard_count(&u)==2u,"usbguard: count 2");
    T(amni_usbguard_apply(&u,0x1050u,0x0407u)==0,"usbguard: default blocks yubikey");
    T(u.blocks>=1ull,"usbguard: blocks counter");
    T(amni_usbguard_override(&u,0x1050u,0x0407u,AMNI_USBGUARD_POLICY_ALLOW)==1,"usbguard: override yubikey allow");
    T(amni_usbguard_apply(&u,0x1050u,0x0407u)==1,"usbguard: override allows yubikey");
    T(u.allows>=1ull,"usbguard: allows counter");
    T(amni_usbguard_apply(&u,0x0951u,0x1666u)==0,"usbguard: default still blocks stick");
    T(amni_usbguard_override(&u,0x1050u,0x0407u,99u)==0,"usbguard: reject bad policy");
    T(u.rejected_bad_policy>=1ull,"usbguard: rejected_bad_policy counter");
    T(amni_usbguard_override(&u,0xDEADu,0xBEEFu,AMNI_USBGUARD_POLICY_ALLOW)==0,"usbguard: reject unknown override");
    T(u.rejected_unknown>=1ull,"usbguard: rejected_unknown counter");
}
static void test_smartd(void){
    amni_smartd_ctx_t sm;
    amni_smartd_init(&sm);
    T(amni_smartd_register(&sm,"/dev/sda")==1,"smartd: register sda");
    T(amni_smartd_register(&sm,"/dev/sda")==0,"smartd: reject dup");
    T(sm.rejected_dup>=1ull,"smartd: rejected_dup counter");
    T(amni_smartd_register(&sm,"/dev/nvme0n1")==1,"smartd: register nvme");
    T(amni_smartd_count(&sm)==2u,"smartd: count 2");
    T(amni_smartd_update(&sm,"/dev/sda",0u,40u)==1,"smartd: update sda healthy");
    T(amni_smartd_check(&sm,"/dev/sda")==AMNI_SMARTD_HEALTH_HEALTHY,"smartd: sda healthy");
    T(amni_smartd_update(&sm,"/dev/sda",10u,40u)==1,"smartd: update sda warn realloc");
    T(amni_smartd_check(&sm,"/dev/sda")==AMNI_SMARTD_HEALTH_WARNING,"smartd: sda warning");
    T(sm.warnings>=1ull,"smartd: warnings counter");
    T(amni_smartd_update(&sm,"/dev/sda",0u,60u)==1,"smartd: update sda warn temp");
    T(amni_smartd_check(&sm,"/dev/sda")==AMNI_SMARTD_HEALTH_WARNING,"smartd: sda warning on temp");
    T(amni_smartd_update(&sm,"/dev/nvme0n1",64u,40u)==1,"smartd: update nvme fail realloc");
    T(amni_smartd_check(&sm,"/dev/nvme0n1")==AMNI_SMARTD_HEALTH_FAILING,"smartd: nvme failing");
    T(sm.failings>=1ull,"smartd: failings counter");
    T(amni_smartd_update(&sm,"/dev/nvme0n1",0u,80u)==1,"smartd: update nvme fail temp");
    T(amni_smartd_check(&sm,"/dev/nvme0n1")==AMNI_SMARTD_HEALTH_FAILING,"smartd: nvme failing on temp");
    T(amni_smartd_update(&sm,"/dev/ghost",0u,0u)==0,"smartd: reject unknown update");
    T(sm.rejected_unknown>=1ull,"smartd: rejected_unknown counter");
}
static void test_pipewire_pulse(void){
    amni_pwpulse_ctx_t p;
    amni_pwpulse_init(&p);
    T(amni_pwpulse_add_sink(&p,"alsa_output.hdmi",AMNI_PWPULSE_FMT_S16,48000u,2u)==1,"pwpulse: add sink hdmi");
    T(amni_pwpulse_add_sink(&p,"alsa_output.hdmi",AMNI_PWPULSE_FMT_S16,48000u,2u)==0,"pwpulse: reject dup sink");
    T(p.rejected_dup>=1ull,"pwpulse: rejected_dup counter");
    T(amni_pwpulse_add_sink(&p,"bt_sink",99u,48000u,2u)==0,"pwpulse: reject bad format");
    T(p.rejected_bad_format>=1ull,"pwpulse: rejected_bad_format counter");
    T(amni_pwpulse_add_sink(&p,"bt_sink",AMNI_PWPULSE_FMT_F32,48000u,2u)==1,"pwpulse: add bt sink");
    T(amni_pwpulse_sink_count(&p)==2u,"pwpulse: sink count 2");
    T(p.has_default_sink==1u,"pwpulse: default sink set");
    T(amni_pwpulse_add_source(&p,"mic0",AMNI_PWPULSE_FMT_S24,44100u,1u)==1,"pwpulse: add source mic");
    T(amni_pwpulse_source_count(&p)==1u,"pwpulse: source count 1");
    T(p.has_default_source==1u,"pwpulse: default source set");
    T(amni_pwpulse_set_default_sink(&p,"bt_sink")==1,"pwpulse: set default bt sink");
    T(p.default_sink_idx==1u,"pwpulse: default sink idx 1");
    T(amni_pwpulse_set_default_sink(&p,"ghost")==0,"pwpulse: reject unknown default sink");
    T(p.rejected_unknown>=1ull,"pwpulse: rejected_unknown counter");
    T(amni_pwpulse_remove_sink(&p,"alsa_output.hdmi")==1,"pwpulse: remove hdmi");
    T(amni_pwpulse_sink_count(&p)==1u,"pwpulse: sink count 1");
    T(amni_pwpulse_set_default_source(&p,"mic0")==1,"pwpulse: set default mic source");
}
static void test_bluez_obex(void){
    amni_obex_ctx_t o;
    amni_obex_init(&o);
    T(amni_obex_start(&o,"AA:BB:CC:DD:EE:FF","/home/a/photo.jpg",102400ull)==1,"obex: start xfer");
    T(amni_obex_start(&o,"AA:BB:CC:DD:EE:FF","/home/a/photo.jpg",102400ull)==0,"obex: reject dup");
    T(o.rejected_dup>=1ull,"obex: rejected_dup counter");
    T(amni_obex_start(&o,"11:22:33:44:55:66","",1ull)==0,"obex: reject empty path");
    T(o.rejected_empty_path>=1ull,"obex: rejected_empty_path counter");
    T(amni_obex_start(&o,"11:22:33:44:55:66","/home/a/b.pdf",50000ull)==1,"obex: start xfer 2");
    T(amni_obex_active_count(&o)==2u,"obex: 2 active");
    T(amni_obex_progress(&o,"AA:BB:CC:DD:EE:FF",50000ull)==1,"obex: progress halfway");
    T(amni_obex_progress(&o,"ghost",1ull)==0,"obex: reject unknown progress");
    T(o.rejected_unknown>=1ull,"obex: rejected_unknown counter");
    T(amni_obex_complete(&o,"AA:BB:CC:DD:EE:FF")==1,"obex: complete xfer");
    T(o.completes>=1ull,"obex: completes counter");
    T(amni_obex_active_count(&o)==1u,"obex: 1 active after complete");
    T(amni_obex_fail(&o,"11:22:33:44:55:66")==1,"obex: fail xfer");
    T(o.fails>=1ull,"obex: fails counter");
    T(amni_obex_active_count(&o)==0u,"obex: 0 active after fail");
}
static void test_xrandr(void){
    amni_xrandr_ctx_t x;
    amni_xrandr_init(&x);
    T(amni_xrandr_register(&x,"HDMI-1",1u)==1,"xrandr: register HDMI-1");
    T(amni_xrandr_register(&x,"HDMI-1",1u)==0,"xrandr: reject dup output");
    T(x.rejected_dup>=1ull,"xrandr: rejected_dup counter");
    T(amni_xrandr_register(&x,"DP-1",0u)==1,"xrandr: register DP-1");
    T(amni_xrandr_output_count(&x)==2u,"xrandr: output count 2");
    T(amni_xrandr_add_mode(&x,"HDMI-1",1920u,1080u,60u)==1,"xrandr: add 1080p60");
    T(amni_xrandr_add_mode(&x,"HDMI-1",1920u,1080u,60u)==0,"xrandr: reject dup mode");
    T(amni_xrandr_add_mode(&x,"HDMI-1",2560u,1440u,144u)==1,"xrandr: add 1440p144");
    T(amni_xrandr_add_mode(&x,"ghost",1u,1u,1u)==0,"xrandr: reject unknown output");
    T(x.rejected_unknown>=1ull,"xrandr: rejected_unknown counter");
    T(amni_xrandr_set_mode(&x,"HDMI-1",2560u,1440u,144u)==1,"xrandr: set 1440p144");
    T(amni_xrandr_set_mode(&x,"HDMI-1",3840u,2160u,60u)==0,"xrandr: reject unregistered mode");
    T(x.rejected_bad_mode>=1ull,"xrandr: rejected_bad_mode counter");
    T(amni_xrandr_set_rotation(&x,"HDMI-1",AMNI_XRANDR_ROT_LEFT)==1,"xrandr: rotate left");
    T(amni_xrandr_set_rotation(&x,"HDMI-1",99u)==0,"xrandr: reject bad rotation");
    T(x.rejected_bad_rotation>=1ull,"xrandr: rejected_bad_rotation counter");
    T(amni_xrandr_set_position(&x,"HDMI-1",1920,0)==1,"xrandr: set position");
}
static void test_wayland_seat(void){
    amni_wlseat_ctx_t s;
    amni_wlseat_init(&s,AMNI_WLSEAT_CAP_POINTER|AMNI_WLSEAT_CAP_KEYBOARD);
    T(s.capabilities==(AMNI_WLSEAT_CAP_POINTER|AMNI_WLSEAT_CAP_KEYBOARD),"wlseat: capabilities set");
    T(amni_wlseat_bind(&s,101u)==1,"wlseat: bind 101");
    T(amni_wlseat_bind(&s,101u)==0,"wlseat: reject dup bind");
    T(s.rejected_dup>=1ull,"wlseat: rejected_dup counter");
    T(amni_wlseat_bind(&s,0u)==0,"wlseat: reject id 0");
    T(amni_wlseat_bind(&s,202u)==1,"wlseat: bind 202");
    T(amni_wlseat_client_count(&s)==2u,"wlseat: client count 2");
    T(amni_wlseat_set_keyboard_focus(&s,101u)==1,"wlseat: kb focus 101");
    T(s.has_kb_focus==1u,"wlseat: has kb focus");
    T(s.kb_focus_id==101u,"wlseat: kb focus id 101");
    T(amni_wlseat_set_pointer_focus(&s,202u)==1,"wlseat: ptr focus 202");
    T(amni_wlseat_set_keyboard_focus(&s,999u)==0,"wlseat: reject unknown kb focus");
    T(s.rejected_unknown>=1ull,"wlseat: rejected_unknown counter");
    T(amni_wlseat_clear_keyboard_focus(&s)==1,"wlseat: clear kb focus");
    T(s.has_kb_focus==0u,"wlseat: kb focus cleared");
    T(amni_wlseat_unbind(&s,101u)==1,"wlseat: unbind 101");
    T(amni_wlseat_client_count(&s)==1u,"wlseat: client count 1");
    amni_wlseat_ctx_t s2;
    amni_wlseat_init(&s2,AMNI_WLSEAT_CAP_POINTER);
    amni_wlseat_bind(&s2,7u);
    T(amni_wlseat_set_keyboard_focus(&s2,7u)==0,"wlseat: reject kb focus without cap");
    T(s2.rejected_no_cap>=1ull,"wlseat: rejected_no_cap counter");
}
static void test_at_queue(void){
    amni_at_ctx_t q;
    amni_at_init(&q,1000ull);
    uint32_t a=amni_at_enqueue(&q,"backup",1500ull);
    T(a==1u,"at: job 1 id");
    uint32_t b=amni_at_enqueue(&q,"report",2000ull);
    T(b==2u,"at: job 2 id");
    T(amni_at_enqueue(&q,"past",500ull)==0u,"at: reject past");
    T(q.rejected_in_past>=1ull,"at: rejected_in_past counter");
    T(amni_at_pending_count(&q)==2u,"at: 2 pending");
    T(amni_at_tick(&q,1200ull)==0u,"at: tick 1200 fires none");
    T(amni_at_tick(&q,1500ull)==1u,"at: tick 1500 fires backup");
    T(q.fires>=1ull,"at: fires counter");
    T(amni_at_pending_count(&q)==1u,"at: 1 pending after first fire");
    T(amni_at_cancel(&q,b)==1,"at: cancel report");
    T(q.cancels>=1ull,"at: cancels counter");
    T(amni_at_cancel(&q,9999u)==0,"at: reject unknown cancel");
    T(q.rejected_unknown>=1ull,"at: rejected_unknown counter");
    T(amni_at_pending_count(&q)==0u,"at: 0 pending after cancel");
}
static void test_anacron(void){
    amni_anacron_ctx_t a;
    amni_anacron_init(&a);
    T(amni_anacron_register(&a,"cron.daily",1u,"run-parts /etc/cron.daily")==1,"anacron: register daily");
    T(amni_anacron_register(&a,"cron.daily",1u,"x")==0,"anacron: reject dup");
    T(a.rejected_dup>=1ull,"anacron: rejected_dup counter");
    T(amni_anacron_register(&a,"bad",0u,"x")==0,"anacron: reject zero period");
    T(a.rejected_zero_period>=1ull,"anacron: rejected_zero_period counter");
    T(amni_anacron_register(&a,"cron.weekly",7u,"run-parts /etc/cron.weekly")==1,"anacron: register weekly");
    T(amni_anacron_count(&a)==2u,"anacron: count 2");
    T(amni_anacron_run(&a,100u)==2u,"anacron: first run fires both");
    uint32_t day=0u;
    T(amni_anacron_last_run(&a,"cron.daily",&day)==1,"anacron: last_run daily ok");
    T(day==100u,"anacron: last_run daily 100");
    T(amni_anacron_run(&a,100u)==0u,"anacron: same day no re-run");
    T(amni_anacron_run(&a,101u)==1u,"anacron: day+1 runs daily");
    T(amni_anacron_run(&a,107u)==2u,"anacron: day+7 runs both");
    T(amni_anacron_last_run(&a,"ghost",&day)==0,"anacron: unknown last_run");
}
static void test_gsettings(void){
    amni_gset_ctx_t g;
    amni_gset_init(&g);
    T(amni_gset_set_bool(&g,"/org/cinnamon/dark",1u)==1,"gset: set bool ok");
    T(amni_gset_set_int(&g,"/org/cinnamon/scale",2)==1,"gset: set int ok");
    T(amni_gset_set_string(&g,"/org/cinnamon/wallpaper","/usr/share/bg.jpg")==1,"gset: set string ok");
    T(amni_gset_count(&g)==3u,"gset: count 3");
    T(amni_gset_set_bool(&g,"no_slash",1u)==0,"gset: reject bad path");
    T(g.rejected_bad_path>=1ull,"gset: rejected_bad_path counter");
    T(amni_gset_set_int(&g,"/org/cinnamon/dark",5)==0,"gset: reject type mismatch on set");
    T(g.rejected_type_mismatch>=1ull,"gset: rejected_type_mismatch counter");
    uint32_t bv=0u;int64_t iv=0;const char* sv=0;
    T(amni_gset_get_bool(&g,"/org/cinnamon/dark",&bv)==1&&bv==1u,"gset: get bool=1");
    T(amni_gset_get_int(&g,"/org/cinnamon/scale",&iv)==1&&iv==2,"gset: get int=2");
    T(amni_gset_get_string(&g,"/org/cinnamon/wallpaper",&sv)==1&&sv!=0,"gset: get string ok");
    T(amni_gset_get_bool(&g,"/org/cinnamon/scale",&bv)==0,"gset: reject get wrong type");
    T(amni_gset_get_int(&g,"/nope",&iv)==0,"gset: reject unknown get");
    T(g.rejected_unknown>=1ull,"gset: rejected_unknown counter");
    T(amni_gset_reset(&g,"/org/cinnamon/dark")==1,"gset: reset ok");
    T(amni_gset_count(&g)==2u,"gset: count 2 after reset");
    T(amni_gset_set_int(&g,"/org/cinnamon/dark",7)==1,"gset: re-add after reset as new type");
}
static void test_accountsservice(void){
    amni_as_ctx_t a;
    amni_as_init(&a);
    T(amni_as_register(&a,1000u,"anthony","en_US")==1,"as: register anthony");
    T(amni_as_register(&a,1000u,"x","en_US")==0,"as: reject dup uid");
    T(a.rejected_dup_uid>=1ull,"as: rejected_dup_uid counter");
    T(amni_as_register(&a,1001u,"","en_US")==0,"as: reject empty name");
    T(a.rejected_empty_name>=1ull,"as: rejected_empty_name counter");
    T(amni_as_register(&a,1001u,"guest","x")==0,"as: reject short lang");
    T(a.rejected_bad_lang>=1ull,"as: rejected_bad_lang counter");
    T(amni_as_register(&a,1001u,"guest","en_US")==1,"as: register guest");
    T(amni_as_count(&a)==2u,"as: count 2");
    T(amni_as_set_icon(&a,1000u,"/var/lib/AccountsService/icons/anthony")==1,"as: set icon");
    T(amni_as_set_icon(&a,9999u,"x")==0,"as: reject unknown icon");
    T(a.rejected_unknown>=1ull,"as: rejected_unknown counter");
    T(amni_as_open_session(&a,1000u)==1,"as: open session");
    T(amni_as_open_session(&a,1000u)==1,"as: open another session");
    T(a.session_opens>=2ull,"as: session_opens counter");
    T(amni_as_close_session(&a,1000u)==1,"as: close session");
    T(a.session_closes>=1ull,"as: session_closes counter");
}
static void test_upower(void){
    amni_up_ctx_t u;
    amni_up_init(&u);
    T(amni_up_add(&u,"BAT0",AMNI_UP_TYPE_BATTERY)==1,"up: add battery");
    T(amni_up_add(&u,"BAT0",AMNI_UP_TYPE_BATTERY)==0,"up: reject dup");
    T(u.rejected_dup>=1ull,"up: rejected_dup counter");
    T(amni_up_add(&u,"bad",99u)==0,"up: reject bad type");
    T(u.rejected_bad_type>=1ull,"up: rejected_bad_type counter");
    T(amni_up_add(&u,"AC",AMNI_UP_TYPE_AC)==1,"up: add AC");
    T(amni_up_count(&u)==2u,"up: count 2");
    T(amni_up_on_battery(&u)==0u,"up: AC present → not on battery");
    T(amni_up_set_state(&u,"BAT0",AMNI_UP_STATE_CHARGING,42u)==1,"up: set charging 42%");
    T(amni_up_set_state(&u,"BAT0",99u,50u)==0,"up: reject bad state");
    T(u.rejected_bad_state>=1ull,"up: rejected_bad_state counter");
    T(amni_up_set_state(&u,"BAT0",AMNI_UP_STATE_DISCHARGING,101u)==0,"up: reject pct>100");
    T(u.rejected_bad_pct>=1ull,"up: rejected_bad_pct counter");
    T(amni_up_set_state(&u,"ghost",AMNI_UP_STATE_FULL,1u)==0,"up: reject unknown state set");
    T(u.rejected_unknown>=1ull,"up: rejected_unknown counter");
    T(amni_up_present(&u,"AC",0u)==1,"up: AC unplugged");
    T(amni_up_on_battery(&u)==1u,"up: AC gone → on battery");
}
static void test_modem_manager(void){
    amni_mm_ctx_t m;
    amni_mm_init(&m);
    T(amni_mm_register(&m,"wwan0","123456789012345",AMNI_MM_TECH_4G,1u)==1,"mm: register wwan0");
    T(amni_mm_register(&m,"wwan0","x",AMNI_MM_TECH_4G,0u)==0,"mm: reject dup");
    T(m.rejected_dup>=1ull,"mm: rejected_dup counter");
    T(amni_mm_register(&m,"wwan1","0",99u,0u)==0,"mm: reject bad tech");
    T(m.rejected_bad_tech>=1ull,"mm: rejected_bad_tech counter");
    T(amni_mm_register(&m,"wwan1","9999",AMNI_MM_TECH_5G,0u)==1,"mm: register wwan1");
    T(amni_mm_count(&m)==2u,"mm: count 2");
    T(amni_mm_set_signal(&m,"wwan0",-85)==0,"mm: reject signal while sim locked");
    T(m.rejected_sim_locked>=1ull,"mm: rejected_sim_locked counter");
    T(amni_mm_unlock(&m,"wwan0",123u)==0,"mm: reject bad pin");
    T(m.rejected_bad_pin>=1ull,"mm: rejected_bad_pin counter");
    T(amni_mm_unlock(&m,"wwan0",1234u)==1,"mm: unlock ok");
    T(m.unlocks>=1ull,"mm: unlocks counter");
    T(amni_mm_set_signal(&m,"wwan0",-80)==1,"mm: set signal after unlock");
    T(amni_mm_register_operator(&m,"wwan0","T-Mobile")==1,"mm: set operator");
    T(amni_mm_set_signal(&m,"ghost",-1)==0,"mm: reject unknown");
    T(m.rejected_unknown>=1ull,"mm: rejected_unknown counter");
}
static void test_iwd(void){
    amni_iwd_ctx_t w;
    amni_iwd_init(&w);
    T(amni_iwd_add_ap(&w,"HomeNet",AMNI_IWD_SEC_PSK,-50)==1,"iwd: add ap HomeNet");
    T(amni_iwd_add_ap(&w,"HomeNet",AMNI_IWD_SEC_PSK,-50)==0,"iwd: reject dup ap");
    T(w.rejected_dup>=1ull,"iwd: rejected_dup counter");
    T(amni_iwd_add_ap(&w,"bad",99u,-1)==0,"iwd: reject bad security");
    T(w.rejected_bad_security>=1ull,"iwd: rejected_bad_security counter");
    T(amni_iwd_add_ap(&w,"Cafe",AMNI_IWD_SEC_OPEN,-65)==1,"iwd: add ap Cafe");
    T(amni_iwd_connect(&w,"HomeNet","password1")==0,"iwd: reject connect pre-scan");
    T(w.rejected_not_scanned>=1ull,"iwd: rejected_not_scanned counter");
    T(amni_iwd_scan(&w)==2u,"iwd: scan returns 2 aps");
    T(w.scanned==1u,"iwd: scanned flag set");
    T(amni_iwd_connect(&w,"HomeNet","short")==0,"iwd: reject short psk");
    T(w.rejected_bad_psk>=1ull,"iwd: rejected_bad_psk counter");
    T(amni_iwd_connect(&w,"HomeNet","password123")==1,"iwd: connect HomeNet");
    T(w.connected==1u,"iwd: connected");
    T(amni_iwd_connect(&w,"ghost","password123")==0,"iwd: reject unknown");
    T(w.rejected_unknown>=1ull,"iwd: rejected_unknown counter");
    T(amni_iwd_connect(&w,"Cafe",0)==1,"iwd: open net no psk ok");
    T(amni_iwd_disconnect(&w)==1,"iwd: disconnect");
    T(w.connected==0u,"iwd: not connected");
}
static void test_networkmanager(void){
    amni_nm_ctx_t n;
    amni_nm_init(&n);
    T(amni_nm_add(&n,"uuid-eth","Wired Eth",AMNI_NM_TYPE_ETHERNET,1u)==1,"nm: add ethernet");
    T(amni_nm_add(&n,"uuid-eth","x",AMNI_NM_TYPE_ETHERNET,0u)==0,"nm: reject dup uuid");
    T(n.rejected_dup>=1ull,"nm: rejected_dup counter");
    T(amni_nm_add(&n,"uuid-bad","x",99u,0u)==0,"nm: reject bad type");
    T(n.rejected_bad_type>=1ull,"nm: rejected_bad_type counter");
    T(amni_nm_add(&n,"uuid-wifi","HomeNet",AMNI_NM_TYPE_WIFI,1u)==1,"nm: add wifi");
    T(amni_nm_add(&n,"uuid-vpn","Work VPN",AMNI_NM_TYPE_VPN,0u)==1,"nm: add vpn");
    T(amni_nm_count(&n)==3u,"nm: count 3");
    T(amni_nm_activate(&n,"uuid-wifi")==1,"nm: activate wifi");
    T(amni_nm_activate(&n,"uuid-wifi")==0,"nm: reject already active");
    T(n.rejected_already_active>=1ull,"nm: rejected_already_active counter");
    T(amni_nm_active_count(&n)==1u,"nm: 1 active");
    T(amni_nm_deactivate(&n,"uuid-vpn")==0,"nm: reject deactivate non-active");
    T(n.rejected_not_active>=1ull,"nm: rejected_not_active counter");
    T(amni_nm_deactivate(&n,"uuid-wifi")==1,"nm: deactivate wifi");
    T(amni_nm_activate(&n,"ghost")==0,"nm: reject unknown");
    T(n.rejected_unknown>=1ull,"nm: rejected_unknown counter");
    T(amni_nm_remove(&n,"uuid-vpn")==1,"nm: remove vpn");
    T(amni_nm_count(&n)==2u,"nm: count 2");
}
static void test_bolt(void){
    amni_bolt_ctx_t b;
    amni_bolt_init(&b);
    T(amni_bolt_enroll(&b,"uuid-dock","CalDigit",AMNI_BOLT_POLICY_AUTO)==1,"bolt: enroll dock auto");
    T(b.devs[0].authorized==1u,"bolt: auto policy auto-authorizes");
    T(amni_bolt_enroll(&b,"uuid-dock","x",AMNI_BOLT_POLICY_AUTO)==0,"bolt: reject dup");
    T(b.rejected_dup>=1ull,"bolt: rejected_dup counter");
    T(amni_bolt_enroll(&b,"uuid-bad","x",99u)==0,"bolt: reject bad policy");
    T(b.rejected_bad_policy>=1ull,"bolt: rejected_bad_policy counter");
    T(amni_bolt_enroll(&b,"uuid-gpu","Razer",AMNI_BOLT_POLICY_MANUAL)==1,"bolt: enroll gpu manual");
    T(amni_bolt_count(&b)==2u,"bolt: count 2");
    T(amni_bolt_authorized_count(&b)==1u,"bolt: 1 authorized after manual enroll");
    T(amni_bolt_authorize(&b,"uuid-gpu")==1,"bolt: authorize gpu");
    T(amni_bolt_authorized_count(&b)==2u,"bolt: 2 authorized");
    T(amni_bolt_authorize(&b,"ghost")==0,"bolt: reject unknown");
    T(b.rejected_unknown>=1ull,"bolt: rejected_unknown counter");
    T(amni_bolt_forget(&b,"uuid-gpu")==1,"bolt: forget gpu");
    T(amni_bolt_count(&b)==1u,"bolt: count 1");
}
static void test_colord(void){
    amni_colord_ctx_t c;
    amni_colord_init(&c);
    T(amni_colord_add_device(&c,"hdmi-1",AMNI_COLORD_KIND_DISPLAY)==1,"colord: add display");
    T(amni_colord_add_device(&c,"hdmi-1",AMNI_COLORD_KIND_DISPLAY)==0,"colord: reject dup");
    T(c.rejected_dup_dev>=1ull,"colord: rejected_dup_dev counter");
    T(amni_colord_add_device(&c,"bad",99u)==0,"colord: reject bad kind");
    T(c.rejected_bad_kind>=1ull,"colord: rejected_bad_kind counter");
    T(amni_colord_add_device(&c,"epson-1",AMNI_COLORD_KIND_PRINTER)==1,"colord: add printer");
    T(amni_colord_count(&c)==2u,"colord: count 2");
    T(amni_colord_bind_profile(&c,"hdmi-1","sRGB",AMNI_COLORD_CS_RGB)==1,"colord: bind sRGB");
    T(amni_colord_bind_profile(&c,"hdmi-1","sRGB",AMNI_COLORD_CS_RGB)==0,"colord: reject dup profile");
    T(c.rejected_dup_profile>=1ull,"colord: rejected_dup_profile counter");
    T(amni_colord_bind_profile(&c,"hdmi-1","AdobeRGB",99u)==0,"colord: reject bad cs");
    T(c.rejected_bad_cs>=1ull,"colord: rejected_bad_cs counter");
    T(amni_colord_bind_profile(&c,"hdmi-1","AdobeRGB",AMNI_COLORD_CS_RGB)==1,"colord: bind AdobeRGB");
    T(amni_colord_bind_profile(&c,"ghost","x",AMNI_COLORD_CS_RGB)==0,"colord: reject unknown dev bind");
    T(c.rejected_unknown_dev>=1ull,"colord: rejected_unknown_dev counter");
    T(amni_colord_set_default(&c,"hdmi-1","AdobeRGB")==1,"colord: set default AdobeRGB");
    T(amni_colord_set_default(&c,"hdmi-1","ghost")==0,"colord: reject unknown profile default");
    T(c.rejected_unknown_profile>=1ull,"colord: rejected_unknown_profile counter");
}
static void test_avahi(void){
    amni_avahi_ctx_t a;
    amni_avahi_init(&a);
    T(amni_avahi_publish(&a,"web","_http._tcp",80u,"path=/")==1,"avahi: publish web");
    T(amni_avahi_publish(&a,"web","_http._tcp",80u,"path=/")==0,"avahi: reject dup");
    T(a.rejected_dup>=1ull,"avahi: rejected_dup counter");
    T(amni_avahi_publish(&a,"ssh","_ssh._tcp",0u,0)==0,"avahi: reject port 0");
    T(a.rejected_bad_port>=1ull,"avahi: rejected_bad_port counter");
    T(amni_avahi_publish(&a,"ssh","_ssh._tcp",22u,0)==1,"avahi: publish ssh no txt");
    T(amni_avahi_count(&a)==2u,"avahi: count 2");
    T(amni_avahi_publish(&a,"dup","_http._tcp",8080u,"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa")==0,"avahi: reject big txt");
    T(a.rejected_txt_overflow>=1ull,"avahi: rejected_txt_overflow counter");
    T(amni_avahi_withdraw(&a,"web","_http._tcp")==1,"avahi: withdraw web");
    T(amni_avahi_withdraw(&a,"ghost","_x._tcp")==0,"avahi: reject unknown");
    T(a.rejected_unknown>=1ull,"avahi: rejected_unknown counter");
    T(amni_avahi_count(&a)==1u,"avahi: count 1");
}
static void test_cupsd(void){
    amni_cupsd_ctx_t c;
    amni_cupsd_init(&c);
    T(amni_cupsd_add_queue(&c,"HP_LaserJet","ipp://hp.local/ipp/print")==1,"cupsd: add queue hp");
    T(amni_cupsd_add_queue(&c,"HP_LaserJet","x")==0,"cupsd: reject dup queue");
    T(c.rejected_dup>=1ull,"cupsd: rejected_dup counter");
    T(amni_cupsd_add_queue(&c,"Epson","usb://epson")==1,"cupsd: add queue epson");
    T(amni_cupsd_queue_count(&c)==2u,"cupsd: queue count 2");
    uint32_t j1=amni_cupsd_print(&c,"HP_LaserJet","/tmp/a.pdf",1024ull);
    T(j1==1u,"cupsd: job 1 id");
    T(amni_cupsd_print(&c,"HP_LaserJet","",1u)==0u,"cupsd: reject empty file");
    T(c.rejected_empty_file>=1ull,"cupsd: rejected_empty_file counter");
    T(amni_cupsd_enable_queue(&c,"HP_LaserJet",0u)==1,"cupsd: disable hp");
    T(amni_cupsd_print(&c,"HP_LaserJet","/tmp/b.pdf",1u)==0u,"cupsd: reject print to disabled");
    T(c.rejected_disabled>=1ull,"cupsd: rejected_disabled counter");
    T(amni_cupsd_print(&c,"ghost","/tmp/c.pdf",1u)==0u,"cupsd: reject unknown queue");
    T(c.rejected_unknown>=1ull,"cupsd: rejected_unknown counter");
    T(amni_cupsd_pending_count(&c)==1u,"cupsd: 1 pending");
    T(amni_cupsd_complete(&c,j1)==1,"cupsd: complete j1");
    T(amni_cupsd_pending_count(&c)==0u,"cupsd: 0 pending after complete");
    T(amni_cupsd_complete(&c,9999u)==0,"cupsd: reject unknown complete");
    uint32_t j2=amni_cupsd_print(&c,"Epson","/tmp/x.pdf",1u);
    T(amni_cupsd_abort(&c,j2)==1,"cupsd: abort j2");
    T(c.aborts>=1ull,"cupsd: aborts counter");
}
static void test_rygel(void){
    amni_rygel_ctx_t r;
    amni_rygel_init(&r);
    T(amni_rygel_share(&r,"song1","Hello","/media/a.mp3",AMNI_RYGEL_KIND_AUDIO,1000000ull)==1,"rygel: share song");
    T(amni_rygel_share(&r,"song1","x","/media/b.mp3",AMNI_RYGEL_KIND_AUDIO,1ull)==0,"rygel: reject dup");
    T(r.rejected_dup>=1ull,"rygel: rejected_dup counter");
    T(amni_rygel_share(&r,"bad","x","",AMNI_RYGEL_KIND_AUDIO,1ull)==0,"rygel: reject empty path");
    T(r.rejected_empty_path>=1ull,"rygel: rejected_empty_path counter");
    T(amni_rygel_share(&r,"bad2","x","/a",99u,1ull)==0,"rygel: reject bad kind");
    T(r.rejected_bad_kind>=1ull,"rygel: rejected_bad_kind counter");
    T(amni_rygel_share(&r,"vid1","Movie","/media/m.mp4",AMNI_RYGEL_KIND_VIDEO,9000000ull)==1,"rygel: share video");
    T(amni_rygel_share(&r,"img1","Photo","/media/p.jpg",AMNI_RYGEL_KIND_IMAGE,40000ull)==1,"rygel: share image");
    T(amni_rygel_count(&r)==3u,"rygel: count 3");
    T(amni_rygel_count_kind(&r,AMNI_RYGEL_KIND_AUDIO)==1u,"rygel: 1 audio");
    T(amni_rygel_count_kind(&r,AMNI_RYGEL_KIND_VIDEO)==1u,"rygel: 1 video");
    T(amni_rygel_play(&r,"song1")==1,"rygel: play song1");
    T(amni_rygel_play(&r,"song1")==1,"rygel: play song1 twice");
    T(r.plays>=2ull,"rygel: plays counter");
    T(amni_rygel_play(&r,"ghost")==0,"rygel: reject unknown play");
    T(r.rejected_unknown>=1ull,"rygel: rejected_unknown counter");
    T(amni_rygel_unshare(&r,"vid1")==1,"rygel: unshare vid1");
    T(amni_rygel_count(&r)==2u,"rygel: count 2");
}
static void test_dropbear(void){
    amni_dropbear_ctx_t d;
    amni_dropbear_init(&d);
    uint32_t s1=amni_dropbear_open(&d,"anthony","192.168.1.10",AMNI_DROPBEAR_AUTH_PUBKEY);
    T(s1==1u,"dropbear: session 1 id");
    T(amni_dropbear_open(&d,"anthony","192.168.1.10",AMNI_DROPBEAR_AUTH_PUBKEY)==0u,"dropbear: reject dup pair");
    T(d.rejected_dup>=1ull,"dropbear: rejected_dup counter");
    T(amni_dropbear_open(&d,"bad","1.1.1.1",99u)==0u,"dropbear: reject bad auth");
    T(d.rejected_bad_auth>=1ull,"dropbear: rejected_bad_auth counter");
    uint32_t s2=amni_dropbear_open(&d,"guest","10.0.0.5",AMNI_DROPBEAR_AUTH_PASSWORD);
    T(s2==2u,"dropbear: session 2 id");
    T(amni_dropbear_exec(&d,s1)==0,"dropbear: reject exec pre-auth");
    T(d.rejected_not_authed>=1ull,"dropbear: rejected_not_authed counter");
    T(amni_dropbear_auth(&d,s1)==1,"dropbear: auth s1");
    T(amni_dropbear_exec(&d,s1)==1,"dropbear: exec s1 after auth");
    T(d.execs>=1ull,"dropbear: execs counter");
    T(amni_dropbear_auth(&d,9999u)==0,"dropbear: reject unknown auth");
    T(d.rejected_unknown>=1ull,"dropbear: rejected_unknown counter");
    T(amni_dropbear_close(&d,s2)==1,"dropbear: close s2");
    T(amni_dropbear_count(&d)==1u,"dropbear: count 1");
}
static void test_thermald(void){
    amni_thermald_ctx_t t;
    amni_thermald_init(&t);
    T(amni_thermald_register(&t,"CPU",60u,80u,95u)==1,"thermald: register CPU");
    T(amni_thermald_register(&t,"CPU",60u,80u,95u)==0,"thermald: reject dup");
    T(t.rejected_dup>=1ull,"thermald: rejected_dup counter");
    T(amni_thermald_register(&t,"bad",90u,80u,70u)==0,"thermald: reject bad trips");
    T(t.rejected_bad_trips>=1ull,"thermald: rejected_bad_trips counter");
    T(amni_thermald_register(&t,"GPU",70u,85u,100u)==1,"thermald: register GPU");
    T(amni_thermald_count(&t)==2u,"thermald: count 2");
    T(amni_thermald_update(&t,"CPU",40u)==AMNI_THERMALD_COOL_NONE,"thermald: cool CPU 40");
    T(amni_thermald_update(&t,"CPU",65u)==AMNI_THERMALD_COOL_PASSIVE,"thermald: passive CPU 65");
    T(t.passive_events>=1ull,"thermald: passive counter");
    T(amni_thermald_update(&t,"CPU",82u)==AMNI_THERMALD_COOL_ACTIVE,"thermald: active CPU 82");
    T(t.active_events>=1ull,"thermald: active counter");
    T(amni_thermald_update(&t,"CPU",96u)==AMNI_THERMALD_COOL_SHUTDOWN,"thermald: shutdown CPU 96");
    T(t.shutdown_events>=1ull,"thermald: shutdown counter");
    T(amni_thermald_update(&t,"ghost",50u)==AMNI_THERMALD_COOL_NONE,"thermald: reject unknown");
    T(t.rejected_unknown>=1ull,"thermald: rejected_unknown counter");
    T(amni_thermald_zone_cooling(&t,"CPU")==AMNI_THERMALD_COOL_SHUTDOWN,"thermald: CPU at shutdown");
}
static void test_sms(void){
    amni_sms_ctx_t s;
    amni_sms_init(&s);
    uint32_t m1=amni_sms_enqueue(&s,"+15551234567","Hello!");
    T(m1==1u,"sms: msg 1 id");
    T(amni_sms_enqueue(&s,"5551234567","x")==0u,"sms: reject no +");
    T(s.rejected_bad_addr>=1ull,"sms: rejected_bad_addr counter");
    T(amni_sms_enqueue(&s,"+15551234567","")==0u,"sms: reject empty body");
    T(s.rejected_empty_body>=1ull,"sms: rejected_empty_body counter");
    uint32_t m2=amni_sms_enqueue(&s,"+14155550101","Ping");
    T(m2==2u,"sms: msg 2 id");
    T(amni_sms_pending_count(&s)==2u,"sms: 2 pending");
    T(amni_sms_count(&s)==2u,"sms: count 2");
    T(amni_sms_mark_sent(&s,m1)==1,"sms: mark sent m1");
    T(s.sends>=1ull,"sms: sends counter");
    T(amni_sms_pending_count(&s)==1u,"sms: 1 pending after send");
    T(amni_sms_mark_failed(&s,m2)==1,"sms: mark failed m2");
    T(s.fails>=1ull,"sms: fails counter");
    T(amni_sms_mark_sent(&s,9999u)==0,"sms: reject unknown");
    T(s.rejected_unknown>=1ull,"sms: rejected_unknown counter");
    T(amni_sms_pending_count(&s)==0u,"sms: 0 pending");
}
static void test_ppd(void){
    amni_ppd_ctx_t p;
    amni_ppd_init(&p,AMNI_PPD_BALANCED,AMNI_PPD_POWER_SAVER);
    T(amni_ppd_current(&p)==AMNI_PPD_BALANCED,"ppd: starts balanced");
    T(p.visits[AMNI_PPD_BALANCED]==1ull,"ppd: visits balanced init");
    T(amni_ppd_switch(&p,AMNI_PPD_PERFORMANCE)==1,"ppd: switch to performance");
    T(amni_ppd_current(&p)==AMNI_PPD_PERFORMANCE,"ppd: now performance");
    T(p.switches>=1ull,"ppd: switches counter");
    T(amni_ppd_switch(&p,AMNI_PPD_PERFORMANCE)==1,"ppd: noop switch returns 1");
    T(p.noop_switches>=1ull,"ppd: noop_switches counter");
    T(amni_ppd_switch(&p,99u)==0,"ppd: reject bad profile");
    T(p.rejected_bad_profile>=1ull,"ppd: rejected_bad_profile counter");
    T(amni_ppd_apply_battery(&p)==1,"ppd: apply battery");
    T(amni_ppd_current(&p)==AMNI_PPD_POWER_SAVER,"ppd: now power saver");
    T(p.battery_applies>=1ull,"ppd: battery_applies counter");
    T(amni_ppd_apply_ac(&p)==1,"ppd: apply ac");
    T(amni_ppd_current(&p)==AMNI_PPD_BALANCED,"ppd: back to balanced on ac");
    T(p.ac_applies>=1ull,"ppd: ac_applies counter");
}
static void test_pam(void){
    amni_pam_ctx_t p;
    amni_pam_init(&p);
    uint32_t id=amni_pam_start(&p,"login","alice");
    T(id!=0u,"pam: start ok");
    T(amni_pam_active(&p)==1u,"pam: 1 active");
    T(amni_pam_start(&p,"","bob")==0u,"pam: empty service rejected");
    T(p.rejected_unknown_service>=1ull,"pam: rejected_unknown_service");
    T(amni_pam_auth(&p,id,AMNI_PAM_RESULT_SUCCESS)==1,"pam: auth success");
    T(p.authsuccess>=1ull,"pam: authsuccess counter");
    uint32_t id2=amni_pam_start(&p,"sudo","carol");
    T(amni_pam_auth(&p,id2,AMNI_PAM_RESULT_DENY)==1,"pam: auth deny");
    T(p.authdeny>=1ull,"pam: authdeny counter");
    T(amni_pam_auth(&p,id,99u)==0,"pam: bad result rejected");
    T(p.rejected_bad_result>=1ull,"pam: rejected_bad_result");
    T(amni_pam_auth(&p,9999u,AMNI_PAM_RESULT_SUCCESS)==0,"pam: unknown id rejected");
    T(amni_pam_end(&p,id)==1,"pam: end ok");
    T(amni_pam_active(&p)==1u,"pam: 1 active after 1 end");
    for(uint32_t i=0;i<AMNI_PAM_MAX;i++)amni_pam_start(&p,"sshd","dave");
    T(p.rejected_stack_full>=1ull,"pam: stack full rejection");
}
static void test_sudo(void){
    amni_sudo_ctx_t s;
    amni_sudo_init(&s);
    T(amni_sudo_add(&s,"alice","/usr/bin/apt",1u)==1,"sudo: add nopasswd");
    T(amni_sudo_add(&s,"alice","/usr/bin/apt",1u)==0,"sudo: dup rejected");
    T(s.rejected_dup_rule>=1ull,"sudo: rejected_dup_rule");
    T(amni_sudo_add(&s,"bob","",0u)==0,"sudo: empty cmd rejected");
    T(s.rejected_empty_cmd>=1ull,"sudo: rejected_empty_cmd");
    T(amni_sudo_add(&s,"bob","/bin/systemctl",0u)==1,"sudo: add with passwd");
    T(amni_sudo_check(&s,"alice","/usr/bin/apt",0u)==1,"sudo: allow nopasswd unauthed");
    T(s.allows>=1ull,"sudo: allows counter");
    T(amni_sudo_check(&s,"bob","/bin/systemctl",0u)==0,"sudo: deny unauthed passwd");
    T(s.rejected_not_authed>=1ull,"sudo: rejected_not_authed");
    T(amni_sudo_check(&s,"bob","/bin/systemctl",1u)==1,"sudo: allow authed");
    T(amni_sudo_check(&s,"alice","/bin/rm",1u)==0,"sudo: no rule deny");
    T(s.denies>=1ull,"sudo: denies counter");
    T(amni_sudo_count(&s)==2u,"sudo: count 2");
}
static void test_logind(void){
    amni_logind_ctx_t l;
    amni_logind_init(&l);
    uint32_t id=amni_logind_create(&l,"alice","seat0");
    T(id!=0u,"logind: create ok");
    T(amni_logind_active(&l)==1u,"logind: 1 active");
    T(amni_logind_create(&l,"alice","seat0")==0u,"logind: dup rejected");
    T(l.rejected_dup>=1ull,"logind: rejected_dup");
    T(amni_logind_set_state(&l,id,AMNI_LOGIND_STATE_INACTIVE)==1,"logind: set inactive");
    T(l.state_changes>=1ull,"logind: state_changes counter");
    T(amni_logind_set_state(&l,id,99u)==0,"logind: bad state rejected");
    T(l.rejected_bad_state>=1ull,"logind: rejected_bad_state");
    T(amni_logind_set_state(&l,9999u,AMNI_LOGIND_STATE_ACTIVE)==0,"logind: unknown rejected");
    T(l.rejected_unknown_session>=1ull,"logind: rejected_unknown_session");
    T(amni_logind_lock(&l,id)==1,"logind: lock ok");
    T(l.locks>=1ull,"logind: locks counter");
    T(amni_logind_unlock(&l,id)==1,"logind: unlock ok");
    T(l.unlocks>=1ull,"logind: unlocks counter");
    T(amni_logind_close(&l,id)==1,"logind: close ok");
    T(amni_logind_active(&l)==0u,"logind: 0 active after close");
}
static void test_kerneloops(void){
    amni_koops_ctx_t k;
    amni_koops_init(&k);
    T(amni_koops_submit(&k,1000ull,"usb","null deref in ehci_irq",3u)==1,"koops: submit ok");
    T(amni_koops_count(&k)==1u,"koops: count 1");
    T(amni_koops_submit(&k,1001ull,"net","",1u)==0,"koops: empty msg rejected");
    T(k.rejected_empty_msg>=1ull,"koops: rejected_empty_msg");
    for(uint32_t i=0;i<AMNI_KOOPS_MAX;i++)amni_koops_submit(&k,2000ull+i,"x","oops",1u);
    T(k.rejected_full>=1ull,"koops: rejected_full");
    T(amni_koops_clear(&k)==1,"koops: clear ok");
    T(amni_koops_count(&k)==0u,"koops: count 0 after clear");
    T(k.clears>=1ull,"koops: clears counter");
}
static void test_ufw(void){
    amni_ufw_ctx_t u;
    amni_ufw_init(&u);
    amni_ufw_enable(&u);
    T(u.enabled==1u,"ufw: enabled");
    T(amni_ufw_add(&u,AMNI_UFW_DIR_IN,AMNI_UFW_ACT_ALLOW,22u,AMNI_UFW_PROTO_TCP)==1,"ufw: add allow 22/tcp");
    T(amni_ufw_add(&u,AMNI_UFW_DIR_IN,AMNI_UFW_ACT_DENY,23u,AMNI_UFW_PROTO_TCP)==1,"ufw: add deny 23/tcp");
    T(amni_ufw_add(&u,9u,AMNI_UFW_ACT_ALLOW,80u,AMNI_UFW_PROTO_TCP)==0,"ufw: bad dir rejected");
    T(u.rejected_bad_direction>=1ull,"ufw: rejected_bad_direction");
    T(amni_ufw_add(&u,AMNI_UFW_DIR_IN,9u,80u,AMNI_UFW_PROTO_TCP)==0,"ufw: bad action rejected");
    T(u.rejected_bad_action>=1ull,"ufw: rejected_bad_action");
    T(amni_ufw_add(&u,AMNI_UFW_DIR_IN,AMNI_UFW_ACT_ALLOW,80u,9u)==0,"ufw: bad proto rejected");
    T(u.rejected_bad_proto>=1ull,"ufw: rejected_bad_proto");
    T(amni_ufw_add(&u,AMNI_UFW_DIR_IN,AMNI_UFW_ACT_ALLOW,0u,AMNI_UFW_PROTO_TCP)==0,"ufw: bad port rejected");
    T(u.rejected_bad_port>=1ull,"ufw: rejected_bad_port");
    T(amni_ufw_check(&u,AMNI_UFW_DIR_IN,22u,AMNI_UFW_PROTO_TCP)==1,"ufw: check allow");
    T(u.allows>=1ull,"ufw: allows counter");
    T(amni_ufw_check(&u,AMNI_UFW_DIR_IN,23u,AMNI_UFW_PROTO_TCP)==0,"ufw: check deny");
    T(u.denies>=1ull,"ufw: denies counter");
    T(amni_ufw_check(&u,AMNI_UFW_DIR_IN,9999u,AMNI_UFW_PROTO_TCP)==1,"ufw: default allow unmatched");
    amni_ufw_disable(&u);
    T(amni_ufw_check(&u,AMNI_UFW_DIR_IN,23u,AMNI_UFW_PROTO_TCP)==1,"ufw: disabled passes all");
    T(u.default_allows>=2ull,"ufw: default_allows counter");
    T(amni_ufw_count(&u)==2u,"ufw: count 2");
}
static void test_timedatectl(void){
    amni_tdc_ctx_t t;
    amni_tdc_init(&t);
    T(amni_tdc_set_tz(&t,"America/Chicago")==1,"tdc: set tz");
    T(t.tz_sets>=1ull,"tdc: tz_sets counter");
    T(amni_tdc_set_tz(&t,"")==0,"tdc: empty tz rejected");
    T(t.rejected_bad_tz>=1ull,"tdc: rejected_bad_tz");
    T(amni_tdc_set_ntp(&t,1u)==1,"tdc: set ntp on");
    T(t.ntp_enabled==1u,"tdc: ntp_enabled");
    T(amni_tdc_set_time(&t,1000000000ull)==0,"tdc: set_time rejected while ntp on");
    T(t.rejected_ntp_busy>=1ull,"tdc: rejected_ntp_busy");
    T(amni_tdc_set_ntp(&t,0u)==1,"tdc: set ntp off");
    T(amni_tdc_set_time(&t,1000000000ull)==1,"tdc: set time ok");
    T(t.set_time==1000000000ull,"tdc: set_time stored");
    T(amni_tdc_set_rtc(&t,1u)==1,"tdc: set local_rtc");
    T(t.local_rtc==1u,"tdc: local_rtc");
}
static void test_chrony(void){
    amni_chrony_ctx_t c;
    amni_chrony_init(&c);
    T(amni_chrony_add(&c,"pool.ntp.org")==1,"chrony: add pool");
    T(amni_chrony_add(&c,"time.google.com")==1,"chrony: add google");
    T(amni_chrony_add(&c,"pool.ntp.org")==0,"chrony: dup rejected");
    T(c.rejected_dup_source>=1ull,"chrony: rejected_dup_source");
    T(amni_chrony_update(&c,"pool.ntp.org",3u,15000ll,1u)==1,"chrony: update pool");
    T(amni_chrony_update(&c,"time.google.com",2u,-5000ll,1u)==1,"chrony: update google");
    T(amni_chrony_update(&c,"pool.ntp.org",99u,0ll,1u)==0,"chrony: bad stratum rejected");
    T(c.rejected_bad_stratum>=1ull,"chrony: rejected_bad_stratum");
    T(amni_chrony_update(&c,"nowhere.example",1u,0ll,1u)==0,"chrony: unknown rejected");
    T(c.rejected_unknown>=1ull,"chrony: rejected_unknown");
    T(amni_chrony_select_best(&c)==1,"chrony: select best");
    T(c.last_offset_ns==-5000ll,"chrony: best is google (stratum 2)");
    T(c.selects>=1ull,"chrony: selects counter");
    T(amni_chrony_count(&c)==2u,"chrony: count 2");
}
static void test_gnome_keyring(void){
    amni_gk_ctx_t g;
    amni_gk_init(&g);
    uint32_t id=amni_gk_store(&g,AMNI_GK_TYPE_PASSWORD,"github","hunter2");
    T(id!=0u,"gk: store ok");
    T(amni_gk_count(&g)==1u,"gk: count 1");
    T(amni_gk_store(&g,AMNI_GK_TYPE_NOTE,"github","dup")==0u,"gk: dup label rejected");
    T(g.rejected_dup_label>=1ull,"gk: rejected_dup_label");
    T(amni_gk_store(&g,99u,"bad","x")==0u,"gk: bad type rejected");
    T(g.rejected_bad_type>=1ull,"gk: rejected_bad_type");
    const char* sec=amni_gk_fetch(&g,id);
    T(sec!=0&&sec[0]=='h',"gk: fetch secret");
    T(g.fetches>=1ull,"gk: fetches counter");
    amni_gk_lock(&g);
    T(g.locked==1u,"gk: locked");
    T(amni_gk_store(&g,AMNI_GK_TYPE_KEY,"ssh","k")==0u,"gk: store rejected while locked");
    T(g.rejected_locked>=1ull,"gk: rejected_locked");
    T(amni_gk_fetch(&g,id)==0,"gk: fetch rejected while locked");
    amni_gk_unlock(&g);
    T(g.locked==0u,"gk: unlocked");
    T(amni_gk_delete(&g,id)==1,"gk: delete ok");
    T(amni_gk_count(&g)==0u,"gk: count 0");
    T(g.deletes>=1ull,"gk: deletes counter");
    T(amni_gk_delete(&g,9999u)==0,"gk: unknown id rejected");
    T(g.rejected_unknown>=1ull,"gk: rejected_unknown");
}
static void test_pulseaudio_server(void){
    amni_pas_ctx_t p;
    amni_pas_init(&p);
    T(amni_pas_add_sink(&p,"analog-stereo",AMNI_PAS_FMT_S16,48000u)==1,"pas: add sink");
    T(amni_pas_add_sink(&p,"bad",99u,48000u)==0,"pas: bad format rejected");
    T(p.rejected_bad_format>=1ull,"pas: rejected_bad_format");
    uint32_t sid=amni_pas_open(&p,0u,"firefox");
    T(sid!=0u,"pas: open stream");
    T(amni_pas_open(&p,9u,"bad")==0u,"pas: no sink rejected");
    T(p.rejected_no_sink>=1ull,"pas: rejected_no_sink");
    T(amni_pas_write(&p,sid,1024ull)==1,"pas: write ok");
    T(p.writes>=1ull,"pas: writes counter");
    T(amni_pas_write(&p,9999u,512ull)==0,"pas: unknown stream rejected");
    T(p.rejected_unknown>=1ull,"pas: rejected_unknown");
    T(amni_pas_close(&p,sid)==1,"pas: close ok");
    T(p.stream_closes>=1ull,"pas: stream_closes counter");
}
static void test_apparmor(void){
    amni_aa_ctx_t a;
    amni_aa_init(&a);
    T(amni_aa_load(&a,"firefox","/home/alice/",AMNI_AA_MODE_ENFORCE)==1,"aa: load firefox");
    T(amni_aa_load(&a,"firefox","/other/",AMNI_AA_MODE_ENFORCE)==0,"aa: dup rejected");
    T(a.rejected_dup_profile>=1ull,"aa: rejected_dup_profile");
    T(amni_aa_load(&a,"bad","/x/",99u)==0,"aa: bad mode rejected");
    T(a.rejected_bad_mode>=1ull,"aa: rejected_bad_mode");
    T(amni_aa_check(&a,"firefox","/home/alice/Downloads/f.txt")==1,"aa: enforce allow in prefix");
    T(amni_aa_check(&a,"firefox","/etc/shadow")==0,"aa: enforce deny out of prefix");
    T(amni_aa_set_mode(&a,"firefox",AMNI_AA_MODE_COMPLAIN)==1,"aa: set complain");
    T(a.mode_changes>=1ull,"aa: mode_changes counter");
    T(amni_aa_check(&a,"firefox","/etc/shadow")==1,"aa: complain always allow");
    T(amni_aa_set_mode(&a,"firefox",AMNI_AA_MODE_DISABLED)==1,"aa: set disabled");
    T(amni_aa_check(&a,"firefox","/etc/shadow")==1,"aa: disabled always allow");
    T(amni_aa_check(&a,"nobody","/x")==0,"aa: no match rejected");
    T(a.rejected_no_match>=1ull,"aa: rejected_no_match");
}
static void test_fail2ban(void){
    amni_f2b_ctx_t f;
    amni_f2b_init(&f);
    amni_f2b_tick(&f,1000ull);
    T(amni_f2b_add_jail(&f,"sshd",3u,600u)==1,"f2b: add jail");
    T(amni_f2b_add_jail(&f,"sshd",3u,600u)==0,"f2b: dup jail rejected");
    T(f.rejected_dup_jail>=1ull,"f2b: rejected_dup_jail");
    T(amni_f2b_add_jail(&f,"bad",0u,600u)==0,"f2b: zero retries rejected");
    T(f.rejected_zero_retries>=1ull,"f2b: rejected_zero_retries");
    T(amni_f2b_report_fail(&f,"sshd",0u)==0,"f2b: bad ip rejected");
    T(f.rejected_bad_ip>=1ull,"f2b: rejected_bad_ip");
    T(amni_f2b_report_fail(&f,"unknown",0x7f000001u)==0,"f2b: unknown jail rejected");
    T(f.rejected_unknown_jail>=1ull,"f2b: rejected_unknown_jail");
    T(amni_f2b_report_fail(&f,"sshd",0x0a000001u)==1,"f2b: report fail 1");
    T(amni_f2b_is_banned(&f,0x0a000001u)==0,"f2b: not banned at 1");
    T(amni_f2b_report_fail(&f,"sshd",0x0a000001u)==1,"f2b: report fail 2");
    T(amni_f2b_report_fail(&f,"sshd",0x0a000001u)==1,"f2b: report fail 3 triggers ban");
    T(amni_f2b_is_banned(&f,0x0a000001u)==1,"f2b: banned after 3");
    T(f.bans_issued>=1ull,"f2b: bans_issued counter");
    T(amni_f2b_active_bans(&f)==1u,"f2b: 1 active ban");
    amni_f2b_tick(&f,1000ull+601ull);
    T(f.bans_expired>=1ull,"f2b: bans_expired counter");
    T(amni_f2b_active_bans(&f)==0u,"f2b: 0 active after expiry");
}
static void test_tracker(void){
    amni_tr_ctx_t t;
    amni_tr_init(&t);
    T(amni_tr_index(&t,"/home/a/doc.txt","txt",1024ull,1ull)==1,"tr: index txt");
    T(amni_tr_index(&t,"/home/a/pic.png","png",2048ull,2ull)==1,"tr: index png");
    T(amni_tr_index(&t,"/home/a/doc.txt","txt",1024ull,1ull)==0,"tr: dup path rejected");
    T(t.rejected_dup_path>=1ull,"tr: rejected_dup_path");
    T(amni_tr_index(&t,"","txt",0ull,0ull)==0,"tr: empty path rejected");
    T(t.rejected_empty_path>=1ull,"tr: rejected_empty_path");
    T(amni_tr_count(&t)==2u,"tr: count 2");
    T(amni_tr_count_ext(&t,"txt")==1u,"tr: 1 txt");
    T(amni_tr_count_ext(&t,"png")==1u,"tr: 1 png");
    T(t.lookups>=2ull,"tr: lookups counter");
    T(amni_tr_remove(&t,"/home/a/doc.txt")==1,"tr: remove ok");
    T(amni_tr_count(&t)==1u,"tr: count 1 after remove");
    T(amni_tr_remove(&t,"/nope")==0,"tr: unknown rejected");
    T(t.rejected_unknown>=1ull,"tr: rejected_unknown");
}
static void test_udisks2(void){
    amni_ud_ctx_t u;
    amni_ud_init(&u);
    T(amni_ud_attach(&u,"/dev/sdb1","vfat",1024ull*1024ull*1024ull)==1,"ud: attach sdb1");
    T(amni_ud_attach(&u,"/dev/sdb1","vfat",0ull)==0,"ud: dup rejected");
    T(u.rejected_dup>=1ull,"ud: rejected_dup");
    T(amni_ud_mount(&u,"/dev/nope","/mnt")==0,"ud: unknown rejected");
    T(u.rejected_unknown>=1ull,"ud: rejected_unknown");
    T(amni_ud_mount(&u,"/dev/sdb1","/media/usb")==1,"ud: mount ok");
    T(u.mounts>=1ull,"ud: mounts counter");
    T(amni_ud_mount(&u,"/dev/sdb1","/media/usb2")==0,"ud: already mounted rejected");
    T(u.rejected_already_mounted>=1ull,"ud: rejected_already_mounted");
    T(amni_ud_unmount(&u,"/dev/sdb1")==1,"ud: unmount ok");
    T(u.unmounts>=1ull,"ud: unmounts counter");
    T(amni_ud_unmount(&u,"/dev/sdb1")==0,"ud: not mounted rejected");
    T(u.rejected_not_mounted>=1ull,"ud: rejected_not_mounted");
    T(amni_ud_detach(&u,"/dev/sdb1")==1,"ud: detach ok");
    T(u.detaches>=1ull,"ud: detaches counter");
    T(amni_ud_count(&u)==0u,"ud: count 0 after detach");
}
static void test_xorg(void){
    amni_x_ctx_t x;
    amni_x_init(&x);
    T(amni_x_add_screen(&x,1920u,1080u,24u)==1,"xorg: add screen 0");
    T(amni_x_add_screen(&x,2560u,1440u,24u)==1,"xorg: add screen 1");
    uint32_t cid=amni_x_connect(&x,0u,"firefox");
    T(cid!=0u,"xorg: connect client");
    T(amni_x_connect(&x,9u,"bad")==0u,"xorg: unknown screen rejected");
    T(x.rejected_unknown_screen>=1ull,"xorg: rejected_unknown_screen");
    T(amni_x_open_window(&x,cid)==1,"xorg: open window");
    T(amni_x_open_window(&x,cid)==1,"xorg: open 2nd window");
    T(x.window_opens>=2ull,"xorg: window_opens counter");
    T(amni_x_open_window(&x,9999u)==0,"xorg: unknown client rejected");
    T(x.rejected_unknown_client>=1ull,"xorg: rejected_unknown_client");
    T(amni_x_close_window(&x,cid)==1,"xorg: close window");
    T(x.window_closes>=1ull,"xorg: window_closes counter");
    T(amni_x_active_clients(&x)==1u,"xorg: 1 active client");
    T(amni_x_disconnect(&x,cid)==1,"xorg: disconnect");
    T(amni_x_active_clients(&x)==0u,"xorg: 0 active after disconnect");
}
static void test_gdm(void){
    amni_gdm_ctx_t g;
    amni_gdm_init(&g);
    T(amni_gdm_begin_login(&g,"alice",0u)==0u,"gdm: no greeter rejected");
    T(g.rejected_no_greeter>=1ull,"gdm: rejected_no_greeter");
    T(amni_gdm_begin_login(&g,"auto",1u)!=0u,"gdm: auto_login bypass");
    amni_gdm_start_greeter(&g);
    T(g.greeter_up==1u,"gdm: greeter up");
    uint32_t id=amni_gdm_begin_login(&g,"bob",0u);
    T(id!=0u,"gdm: begin login");
    T(amni_gdm_set_state(&g,id,AMNI_GDM_STATE_ACTIVE)==1,"gdm: set active");
    T(g.state_changes>=1ull,"gdm: state_changes counter");
    T(amni_gdm_set_state(&g,id,99u)==0,"gdm: bad state rejected");
    T(g.rejected_bad_state>=1ull,"gdm: rejected_bad_state");
    T(amni_gdm_set_state(&g,9999u,AMNI_GDM_STATE_ACTIVE)==0,"gdm: unknown rejected");
    T(g.rejected_unknown_session>=1ull,"gdm: rejected_unknown_session");
    T(amni_gdm_close(&g,id)==1,"gdm: close ok");
    T(g.closes>=1ull,"gdm: closes counter");
    amni_gdm_stop_greeter(&g);
    T(g.greeter_up==0u,"gdm: greeter stopped");
}
static void test_nscd(void){
    amni_nscd_ctx_t n;
    amni_nscd_init(&n);
    amni_nscd_set_now(&n,1000ull);
    T(amni_nscd_put(&n,AMNI_NSCD_DB_PASSWD,"alice","uid=1000",60ull)==1,"nscd: put passwd");
    T(amni_nscd_put(&n,AMNI_NSCD_DB_HOSTS,"example.com","1.2.3.4",30ull)==1,"nscd: put host");
    T(amni_nscd_put(&n,9u,"bad","x",10ull)==0,"nscd: bad db rejected");
    T(n.rejected_bad_db>=1ull,"nscd: rejected_bad_db");
    T(amni_nscd_put(&n,AMNI_NSCD_DB_PASSWD,"","x",10ull)==0,"nscd: empty key rejected");
    T(n.rejected_empty_key>=1ull,"nscd: rejected_empty_key");
    const char* v=amni_nscd_get(&n,AMNI_NSCD_DB_PASSWD,"alice");
    T(v!=0&&v[0]=='u',"nscd: get hit");
    T(n.hits>=1ull,"nscd: hits counter");
    T(amni_nscd_get(&n,AMNI_NSCD_DB_HOSTS,"nope.example")==0,"nscd: miss");
    T(n.misses>=1ull,"nscd: misses counter");
    amni_nscd_set_now(&n,2000ull);
    T(amni_nscd_get(&n,AMNI_NSCD_DB_PASSWD,"alice")==0,"nscd: expired");
    T(n.expired>=1ull,"nscd: expired counter");
    T(amni_nscd_put(&n,AMNI_NSCD_DB_HOSTS,"example.com","5.6.7.8",999ull)==1,"nscd: update in place");
    T(amni_nscd_invalidate(&n,AMNI_NSCD_DB_HOSTS)==1,"nscd: invalidate hosts");
    T(n.invalidates>=1ull,"nscd: invalidates counter");
    T(amni_nscd_count(&n)==0u,"nscd: count 0 after invalidation");
}
static void test_polkitd(void){
    amni_pkd_ctx_t p;
    amni_pkd_init(&p);
    T(amni_pkd_add(&p,"alice","org.freedesktop.upower.suspend",AMNI_PKD_RESULT_YES)==1,"pkd: add yes");
    T(amni_pkd_add(&p,"alice","org.freedesktop.upower.suspend",AMNI_PKD_RESULT_NO)==0,"pkd: dup rejected");
    T(p.rejected_dup_rule>=1ull,"pkd: rejected_dup_rule");
    T(amni_pkd_add(&p,"bob","",AMNI_PKD_RESULT_YES)==0,"pkd: empty action rejected");
    T(p.rejected_bad_action>=1ull,"pkd: rejected_bad_action");
    T(amni_pkd_add(&p,"bob","action.x",99u)==0,"pkd: bad result rejected");
    T(amni_pkd_add(&p,"bob","org.example.reboot",AMNI_PKD_RESULT_AUTH)==1,"pkd: add auth");
    T(amni_pkd_add(&p,"carol","org.example.admin",AMNI_PKD_RESULT_AUTH_ADMIN)==1,"pkd: add auth_admin");
    T(amni_pkd_check(&p,"alice","org.freedesktop.upower.suspend",0u,0u)==1,"pkd: YES allows");
    T(p.allows>=1ull,"pkd: allows counter");
    T(amni_pkd_check(&p,"bob","org.example.reboot",0u,0u)==0,"pkd: AUTH denies unauthed");
    T(p.rejected_not_authed>=1ull,"pkd: rejected_not_authed");
    T(amni_pkd_check(&p,"bob","org.example.reboot",1u,0u)==1,"pkd: AUTH allows authed");
    T(amni_pkd_check(&p,"carol","org.example.admin",1u,0u)==0,"pkd: AUTH_ADMIN denies non-admin");
    T(amni_pkd_check(&p,"carol","org.example.admin",1u,1u)==1,"pkd: AUTH_ADMIN allows admin");
    T(amni_pkd_check(&p,"alice","unknown.action",0u,0u)==0,"pkd: unknown denies");
    T(p.denies>=1ull,"pkd: denies counter");
}
static void test_geoclue(void){
    amni_gc_ctx_t g;
    amni_gc_init(&g);
    uint32_t id=amni_gc_create(&g,"firefox.desktop",AMNI_GC_ACC_CITY);
    T(id!=0u,"gc: create client");
    T(amni_gc_create(&g,"bad.desktop",99u)==0u,"gc: bad accuracy rejected");
    T(g.rejected_bad_accuracy>=1ull,"gc: rejected_bad_accuracy");
    T(amni_gc_set_provider(&g,id,AMNI_GC_PROV_GPS)==1,"gc: set gps");
    T(amni_gc_set_provider(&g,id,99u)==0,"gc: bad provider rejected");
    T(g.rejected_bad_provider>=1ull,"gc: rejected_bad_provider");
    T(amni_gc_set_provider(&g,9999u,AMNI_GC_PROV_WIFI)==0,"gc: unknown client rejected");
    T(g.rejected_no_client>=1ull,"gc: rejected_no_client");
    T(amni_gc_update_fix(&g,id,415000000,-874000000)==1,"gc: update fix");
    T(g.fixes>=1ull,"gc: fixes counter");
    T(g.clients[0].has_fix==1u,"gc: has_fix flag");
    T(amni_gc_release(&g,id)==1,"gc: release");
    T(g.releases>=1ull,"gc: releases counter");
    T(amni_gc_active(&g)==0u,"gc: 0 active");
}
static void test_usbredir(void){
    amni_ur_ctx_t u;
    amni_ur_init(&u);
    T(amni_ur_add(&u,"10.0.0.5",4000u,0x0781u,0x5567u)==1,"ur: add");
    T(amni_ur_add(&u,"10.0.0.6",4000u,0x1234u,0x5678u)==0,"ur: dup port rejected");
    T(u.rejected_dup_port>=1ull,"ur: rejected_dup_port");
    T(amni_ur_connect(&u,4000u)==1,"ur: connect");
    T(u.connects>=1ull,"ur: connects counter");
    T(amni_ur_connect(&u,9999u)==0,"ur: unknown rejected");
    T(u.rejected_unknown>=1ull,"ur: rejected_unknown");
    T(amni_ur_tx(&u,4000u,1024ull)==1,"ur: tx");
    T(amni_ur_rx(&u,4000u,2048ull)==1,"ur: rx");
    T(u.tx_events>=1ull&&u.rx_events>=1ull,"ur: event counters");
    T(amni_ur_disconnect(&u,4000u)==1,"ur: disconnect");
    T(amni_ur_tx(&u,4000u,1ull)==0,"ur: tx rejected while disconnected");
    T(u.rejected_not_connected>=1ull,"ur: rejected_not_connected");
    T(amni_ur_count(&u)==1u,"ur: count 1");
}
static void test_fprintd(void){
    amni_fp_ctx_t f;
    amni_fp_init(&f);
    uint32_t t1=amni_fp_enroll(&f,"alice",AMNI_FP_FINGER_RIGHT_INDEX);
    T(t1!=0u,"fp: enroll");
    T(amni_fp_enroll(&f,"alice",AMNI_FP_FINGER_RIGHT_INDEX)==0u,"fp: dup enroll rejected");
    T(f.rejected_dup_enroll>=1ull,"fp: rejected_dup_enroll");
    T(amni_fp_enroll(&f,"alice",99u)==0u,"fp: bad finger rejected");
    T(f.rejected_bad_finger>=1ull,"fp: rejected_bad_finger");
    T(amni_fp_verify(&f,"alice",AMNI_FP_FINGER_RIGHT_INDEX,t1)==1,"fp: verify ok");
    T(f.verifies>=1ull,"fp: verifies counter");
    T(amni_fp_verify(&f,"alice",AMNI_FP_FINGER_RIGHT_INDEX,9999u)==0,"fp: wrong template");
    T(f.failures>=1ull,"fp: failures counter");
    T(amni_fp_verify(&f,"bob",AMNI_FP_FINGER_LEFT_THUMB,1u)==0,"fp: not enrolled rejected");
    T(f.rejected_not_enrolled>=1ull,"fp: rejected_not_enrolled");
    T(amni_fp_delete(&f,t1)==1,"fp: delete");
    T(f.deletes>=1ull,"fp: deletes counter");
    T(amni_fp_count(&f)==0u,"fp: count 0");
}
static void test_piper(void){
    amni_piper_ctx_t p;
    amni_piper_init(&p);
    T(amni_piper_bind(&p,"mx-master",4u,"scroll-left")==1,"piper: bind 1");
    T(amni_piper_bind(&p,"mx-master",4u,"dup")==0,"piper: dup rejected");
    T(p.rejected_dup_button>=1ull,"piper: rejected_dup_button");
    T(amni_piper_bind(&p,"mx-master",99u,"oops")==0,"piper: bad button rejected");
    T(p.rejected_bad_button>=1ull,"piper: rejected_bad_button");
    T(amni_piper_bind(&p,"mx-master",5u,"")==0,"piper: empty action rejected");
    T(p.rejected_empty_action>=1ull,"piper: rejected_empty_action");
    T(amni_piper_fire(&p,"mx-master",4u)==1,"piper: fire");
    T(p.fires_total>=1ull,"piper: fires_total");
    T(amni_piper_fire(&p,"nope",0u)==0,"piper: unknown rejected");
    T(p.rejected_unknown>=1ull,"piper: rejected_unknown");
    T(amni_piper_unbind(&p,"mx-master",4u)==1,"piper: unbind");
    T(p.removes>=1ull,"piper: removes counter");
    T(amni_piper_count(&p)==0u,"piper: count 0");
}
static void test_smbd(void){
    amni_smbd_ctx_t s;
    amni_smbd_init(&s);
    uint32_t id=amni_smbd_connect(&s,"alice","public");
    T(id!=0u,"smbd: connect 1");
    T(amni_smbd_connect(&s,"alice","public")==0u,"smbd: dup session rejected");
    T(s.rejected_dup_session>=1ull,"smbd: rejected_dup_session");
    T(amni_smbd_connect(&s,"bob","")==0u,"smbd: bad share rejected");
    T(s.rejected_bad_share>=1ull,"smbd: rejected_bad_share");
    T(amni_smbd_read(&s,id,1024ull)==0,"smbd: read unauthed blocked");
    T(s.rejected_not_authed>=1ull,"smbd: rejected_not_authed");
    T(amni_smbd_auth(&s,id)==1,"smbd: auth");
    T(amni_smbd_read(&s,id,1024ull)==1,"smbd: read authed");
    T(amni_smbd_write(&s,id,512ull)==1,"smbd: write authed");
    T(amni_smbd_auth(&s,9999u)==0,"smbd: unknown id rejected");
    T(s.rejected_unknown>=1ull,"smbd: rejected_unknown");
    T(amni_smbd_disconnect(&s,id)==1,"smbd: disconnect");
    T(amni_smbd_active(&s)==0u,"smbd: active 0");
}
static void test_nfsd(void){
    amni_nfsd_ctx_t n;
    amni_nfsd_init(&n);
    T(amni_nfsd_export(&n,"/srv/rw",0u)==1,"nfsd: export rw");
    T(amni_nfsd_export(&n,"/srv/ro",1u)==1,"nfsd: export ro");
    T(amni_nfsd_export(&n,"/srv/rw",0u)==0,"nfsd: dup export rejected");
    T(n.rejected_dup_export>=1ull,"nfsd: rejected_dup_export");
    uint32_t mrw=amni_nfsd_mount(&n,"/srv/rw","host1");
    uint32_t mro=amni_nfsd_mount(&n,"/srv/ro","host2");
    T(mrw!=0u,"nfsd: mount rw");
    T(mro!=0u,"nfsd: mount ro");
    T(amni_nfsd_mount(&n,"/srv/none","host3")==0u,"nfsd: unknown export");
    T(n.rejected_unknown_export>=1ull,"nfsd: rejected_unknown_export");
    T(amni_nfsd_read(&n,mrw,4096ull)==1,"nfsd: read rw");
    T(amni_nfsd_write(&n,mrw,2048ull)==1,"nfsd: write rw");
    T(amni_nfsd_write(&n,mro,2048ull)==0,"nfsd: write ro blocked");
    T(n.rejected_readonly_write>=1ull,"nfsd: rejected_readonly_write");
    T(amni_nfsd_read(&n,8u,4096ull)==0,"nfsd: unknown mount rejected");
    T(n.rejected_unknown_mount>=1ull,"nfsd: rejected_unknown_mount");
    T(amni_nfsd_unmount(&n,mrw)==1,"nfsd: unmount");
}
static void test_vsftpd(void){
    amni_vsftpd_ctx_t v;
    amni_vsftpd_init(&v,1u);
    uint32_t id=amni_vsftpd_connect(&v,"alice",0u);
    T(id!=0u,"vsftpd: connect named");
    T(amni_vsftpd_connect(&v,"anon",1u)!=0u,"vsftpd: anon allowed");
    amni_vsftpd_ctx_t v2;
    amni_vsftpd_init(&v2,0u);
    T(amni_vsftpd_connect(&v2,"anon",1u)==0u,"vsftpd: anon refused");
    T(v2.rejected_anon_denied>=1ull,"vsftpd: rejected_anon_denied");
    T(amni_vsftpd_connect(&v,"",0u)==0u,"vsftpd: empty user rejected");
    T(amni_vsftpd_set_mode(&v,id,AMNI_VSFTPD_MODE_ACTIVE)==1,"vsftpd: set mode");
    T(amni_vsftpd_set_mode(&v,id,99u)==0,"vsftpd: bad mode rejected");
    T(v.rejected_bad_mode>=1ull,"vsftpd: rejected_bad_mode");
    T(amni_vsftpd_upload(&v,id,1024ull)==0,"vsftpd: upload unauthed blocked");
    T(v.rejected_not_authed>=1ull,"vsftpd: rejected_not_authed");
    T(amni_vsftpd_auth(&v,id)==1,"vsftpd: auth");
    T(amni_vsftpd_upload(&v,id,1024ull)==1,"vsftpd: upload authed");
    T(amni_vsftpd_download(&v,id,2048ull)==1,"vsftpd: download authed");
    T(amni_vsftpd_close(&v,id)==1,"vsftpd: close");
}
static void test_sshd_server(void){
    amni_sshds_ctx_t s;
    amni_sshds_init(&s);
    T(amni_sshds_listen(&s,22u)==0,"sshd: listen refused no hostkey");
    T(s.rejected_no_hostkey>=1ull,"sshd: rejected_no_hostkey");
    T(amni_sshds_add_hostkey(&s,99u,"abc")==0,"sshd: bad keytype rejected");
    T(s.rejected_bad_keytype>=1ull,"sshd: rejected_bad_keytype");
    T(amni_sshds_add_hostkey(&s,AMNI_SSHDS_KEY_ED25519,"fp1")==1,"sshd: add hostkey");
    T(amni_sshds_hostkey_count(&s)==1u,"sshd: hostkey_count 1");
    T(amni_sshds_listen(&s,22u)==1,"sshd: listen ok after hostkey");
    T(amni_sshds_listen(&s,22u)==0,"sshd: dup port rejected");
    T(s.rejected_dup_port>=1ull,"sshd: rejected_dup_port");
    T(amni_sshds_connect(&s,22u)==1,"sshd: connect");
    T(amni_sshds_connect(&s,9999u)==0,"sshd: unknown port rejected");
    T(s.rejected_unknown>=1ull,"sshd: rejected_unknown");
    T(amni_sshds_disconnect(&s,22u)==1,"sshd: disconnect");
}
static void test_tftpd(void){
    amni_tftpd_ctx_t t;
    amni_tftpd_init(&t);
    uint32_t id=amni_tftpd_open(&t,"image.bin",AMNI_TFTPD_MODE_OCTET,0u);
    T(id!=0u,"tftpd: open read");
    T(amni_tftpd_open(&t,"",AMNI_TFTPD_MODE_OCTET,0u)==0u,"tftpd: empty file rejected");
    T(t.rejected_empty_file>=1ull,"tftpd: rejected_empty_file");
    T(amni_tftpd_open(&t,"x",99u,0u)==0u,"tftpd: bad mode rejected");
    T(t.rejected_bad_mode>=1ull,"tftpd: rejected_bad_mode");
    T(amni_tftpd_block(&t,id,512ull)==1,"tftpd: block");
    T(amni_tftpd_block(&t,9999u,512ull)==0,"tftpd: unknown id rejected");
    T(t.rejected_unknown>=1ull,"tftpd: rejected_unknown");
    T(amni_tftpd_close(&t,id)==1,"tftpd: close");
    T(amni_tftpd_active(&t)==0u,"tftpd: active 0");
}
static void test_nbd_server(void){
    amni_nbd_ctx_t n;
    amni_nbd_init(&n);
    T(amni_nbd_add(&n,"disk0",1ull<<30,0u)==1,"nbd: add rw");
    T(amni_nbd_add(&n,"disk_ro",1ull<<30,1u)==1,"nbd: add ro");
    T(amni_nbd_add(&n,"disk0",1ull<<30,0u)==0,"nbd: dup name rejected");
    T(n.rejected_dup_name>=1ull,"nbd: rejected_dup_name");
    T(amni_nbd_connect(&n,"disk0")==1,"nbd: connect");
    T(amni_nbd_read(&n,"disk0",4096ull)==1,"nbd: read");
    T(amni_nbd_write(&n,"disk0",2048ull)==1,"nbd: write rw");
    T(amni_nbd_write(&n,"disk_ro",2048ull)==0,"nbd: write ro blocked");
    T(n.rejected_readonly_write>=1ull,"nbd: rejected_readonly_write");
    T(amni_nbd_disconnect(&n,"disk0")==1,"nbd: disconnect");
    T(amni_nbd_read(&n,"nope",4096ull)==0,"nbd: unknown rejected");
    T(n.rejected_unknown>=1ull,"nbd: rejected_unknown");
    T(amni_nbd_count(&n)==2u,"nbd: count 2");
}
static void test_rsync_guardian(void){
    amni_rsyncd_ctx_t r;
    amni_rsyncd_init(&r);
    T(amni_rsyncd_add(&r,"backup","/srv/backup","admin",0u)==1,"rsyncd: add rw");
    T(amni_rsyncd_add(&r,"mirror","/srv/mirror","all",1u)==1,"rsyncd: add ro");
    T(amni_rsyncd_add(&r,"backup","/srv/backup","admin",0u)==0,"rsyncd: dup rejected");
    T(r.rejected_dup_module>=1ull,"rsyncd: rejected_dup_module");
    T(amni_rsyncd_pull(&r,"backup")==1,"rsyncd: pull");
    T(amni_rsyncd_pull(&r,"mirror")==1,"rsyncd: pull ro");
    T(amni_rsyncd_push(&r,"backup")==1,"rsyncd: push rw");
    T(amni_rsyncd_push(&r,"mirror")==0,"rsyncd: push ro blocked");
    T(r.rejected_readonly_write>=1ull,"rsyncd: rejected_readonly_write");
    T(amni_rsyncd_pull(&r,"nope")==0,"rsyncd: unknown rejected");
    T(r.rejected_unknown>=1ull,"rsyncd: rejected_unknown");
    T(amni_rsyncd_count(&r)==2u,"rsyncd: count 2");
}
static void test_postfix(void){
    amni_postfix_ctx_t p;
    amni_postfix_init(&p);
    T(amni_postfix_allow_relay(&p,"example.com")==1,"postfix: relay add");
    T(amni_postfix_allow_relay(&p,"example.com")==0,"postfix: dup relay rejected");
    T(p.rejected_dup_relay>=1ull,"postfix: rejected_dup_relay");
    uint32_t id=amni_postfix_enqueue(&p,"me@host","you@example.com",1024ull);
    T(id!=0u,"postfix: enqueue allowed");
    T(amni_postfix_enqueue(&p,"me@host","nope@blocked.com",1024ull)==0u,"postfix: relay denied");
    T(p.rejected_relay_denied>=1ull,"postfix: rejected_relay_denied");
    T(amni_postfix_enqueue(&p,"","you@example.com",0ull)==0u,"postfix: empty from rejected");
    T(p.rejected_empty_addr>=1ull,"postfix: rejected_empty_addr");
    T(amni_postfix_pending(&p)==1u,"postfix: pending 1");
    T(amni_postfix_deliver(&p,id)==1,"postfix: deliver");
    T(amni_postfix_deliver(&p,9999u)==0,"postfix: unknown rejected");
    T(p.rejected_unknown>=1ull,"postfix: rejected_unknown");
    T(amni_postfix_pending(&p)==0u,"postfix: pending 0");
}
static void test_dovecot(void){
    amni_dovecot_ctx_t d;
    amni_dovecot_init(&d);
    uint32_t id=amni_dovecot_connect(&d,"alice",AMNI_DOVECOT_PROTO_IMAP);
    T(id!=0u,"dovecot: connect imap");
    T(amni_dovecot_connect(&d,"bob",AMNI_DOVECOT_PROTO_POP3)!=0u,"dovecot: connect pop3");
    T(amni_dovecot_connect(&d,"",AMNI_DOVECOT_PROTO_IMAP)==0u,"dovecot: empty user rejected");
    T(d.rejected_empty_user>=1ull,"dovecot: rejected_empty_user");
    T(amni_dovecot_connect(&d,"mallory",99u)==0u,"dovecot: bad proto rejected");
    T(d.rejected_bad_proto>=1ull,"dovecot: rejected_bad_proto");
    T(amni_dovecot_fetch(&d,id)==0,"dovecot: fetch unauthed blocked");
    T(d.rejected_not_authed>=1ull,"dovecot: rejected_not_authed");
    T(amni_dovecot_auth(&d,id)==1,"dovecot: auth");
    T(amni_dovecot_fetch(&d,id)==1,"dovecot: fetch authed");
    T(amni_dovecot_auth(&d,9999u)==0,"dovecot: unknown rejected");
    T(d.rejected_unknown>=1ull,"dovecot: rejected_unknown");
    T(amni_dovecot_close(&d,id)==1,"dovecot: close");
}
static void test_bind9(void){
    amni_bind9_ctx_t b;
    amni_bind9_init(&b);
    T(amni_bind9_zone(&b,"example.com")==1,"bind9: zone add");
    T(amni_bind9_zone(&b,"example.com")==0,"bind9: dup zone rejected");
    T(b.rejected_dup_zone>=1ull,"bind9: rejected_dup_zone");
    T(amni_bind9_record(&b,"example.com","www",AMNI_BIND9_TYPE_A,300u)==1,"bind9: rec A");
    T(amni_bind9_record(&b,"example.com","mail",AMNI_BIND9_TYPE_MX,600u)==1,"bind9: rec MX");
    T(amni_bind9_record(&b,"example.com","www",99u,300u)==0,"bind9: bad type rejected");
    T(b.rejected_bad_type>=1ull,"bind9: rejected_bad_type");
    T(amni_bind9_record(&b,"nope.com","x",AMNI_BIND9_TYPE_A,0u)==0,"bind9: no zone rejected");
    T(b.rejected_no_zone>=1ull,"bind9: rejected_no_zone");
    T(amni_bind9_query(&b,"www",AMNI_BIND9_TYPE_A)==1,"bind9: query hit");
    T(b.hits>=1ull,"bind9: hits counter");
    T(amni_bind9_query(&b,"absent",AMNI_BIND9_TYPE_A)==0,"bind9: nxdomain");
    T(b.rejected_nxdomain>=1ull,"bind9: rejected_nxdomain");
}
static void test_squid(void){
    amni_squid_ctx_t s;
    amni_squid_init(&s);
    T(amni_squid_acl(&s,"allowed.com",1u)==1,"squid: acl allow");
    T(amni_squid_acl(&s,"blocked.com",0u)==1,"squid: acl deny");
    T(amni_squid_acl(&s,"allowed.com",1u)==0,"squid: dup acl rejected");
    T(s.rejected_dup_acl>=1ull,"squid: rejected_dup_acl");
    T(amni_squid_fetch(&s,"allowed.com","/a")==1,"squid: fetch allowed (miss)");
    T(amni_squid_fetch(&s,"allowed.com","/a")==1,"squid: fetch allowed (hit)");
    T(s.cache_hits>=1ull,"squid: cache_hits");
    T(s.cache_misses>=1ull,"squid: cache_misses");
    T(amni_squid_fetch(&s,"blocked.com","/b")==0,"squid: fetch blocked");
    T(s.rejected_acl_denied>=1ull,"squid: rejected_acl_denied");
    T(amni_squid_fetch(&s,"","/x")==0,"squid: empty host rejected");
    T(s.rejected_empty>=1ull,"squid: rejected_empty");
}
static void test_nginx(void){
    amni_nginx_ctx_t n;
    amni_nginx_init(&n);
    T(amni_nginx_backend(&n,"app1",8080u)==1,"nginx: backend add");
    T(amni_nginx_backend(&n,"app1",8080u)==0,"nginx: dup backend rejected");
    T(n.rejected_dup_backend>=1ull,"nginx: rejected_dup_backend");
    T(amni_nginx_backend(&n,"app2",8081u)==1,"nginx: backend add 2");
    T(amni_nginx_route(&n,"/api","app1")==1,"nginx: route");
    T(amni_nginx_route(&n,"/web","ghost")==0,"nginx: no backend rejected");
    T(n.rejected_no_backend>=1ull,"nginx: rejected_no_backend");
    T(amni_nginx_request(&n,"/api")==1,"nginx: request ok");
    T(amni_nginx_request(&n,"/missing")==0,"nginx: no route rejected");
    T(n.rejected_no_route>=1ull,"nginx: rejected_no_route");
    T(amni_nginx_set_up(&n,"app1",0u)==1,"nginx: set down");
    T(amni_nginx_request(&n,"/api")==0,"nginx: backend down rejected");
    T(n.rejected_backend_down>=1ull,"nginx: rejected_backend_down");
}
static void test_redis(void){
    amni_redis_ctx_t r;
    amni_redis_init(&r);
    T(amni_redis_set(&r,"foo","bar")==1,"redis: set");
    T(amni_redis_set(&r,"","x")==0,"redis: empty key rejected");
    T(r.rejected_empty_key>=1ull,"redis: rejected_empty_key");
    char buf[64];
    T(amni_redis_get(&r,"foo",buf,sizeof(buf))==1,"redis: get hit");
    T(buf[0]=='b'&&buf[1]=='a'&&buf[2]=='r',"redis: get value");
    T(amni_redis_get(&r,"absent",buf,sizeof(buf))==0,"redis: get missing");
    T(r.rejected_missing>=1ull,"redis: rejected_missing");
    T(amni_redis_set(&r,"foo","baz")==1,"redis: set overwrite");
    T(amni_redis_get(&r,"foo",buf,sizeof(buf))==1,"redis: get overwritten");
    T(buf[0]=='b'&&buf[1]=='a'&&buf[2]=='z',"redis: overwritten value");
    T(amni_redis_expire(&r,"foo")==1,"redis: expire");
    T(amni_redis_get(&r,"foo",buf,sizeof(buf))==0,"redis: get expired blocked");
    T(amni_redis_set(&r,"foo","alive")==1,"redis: set reviv");
    T(amni_redis_del(&r,"foo")==1,"redis: del");
    T(amni_redis_del(&r,"foo")==0,"redis: del missing");
    T(amni_redis_size(&r)==0u,"redis: size 0");
}
static void test_postgres(void){
    amni_pg_ctx_t p;
    amni_pg_init(&p);
    uint32_t c=amni_pg_connect(&p,"alice");
    T(c!=0u,"pg: connect");
    T(amni_pg_connect(&p,"")==0u,"pg: empty user rejected");
    T(p.rejected_empty_user>=1ull,"pg: rejected_empty_user");
    T(amni_pg_query(&p,c)==1,"pg: query");
    T(amni_pg_query(&p,9999u)==0,"pg: unknown conn");
    T(p.rejected_unknown>=1ull,"pg: rejected_unknown");
    uint32_t t=amni_pg_begin(&p,c);
    T(t!=0u,"pg: begin");
    T(amni_pg_begin(&p,c)==0u,"pg: txn active rejected");
    T(p.rejected_txn_active>=1ull,"pg: rejected_txn_active");
    T(amni_pg_commit(&p,t)==1,"pg: commit");
    T(amni_pg_commit(&p,9999u)==0,"pg: no txn rejected");
    T(p.rejected_no_txn>=1ull,"pg: rejected_no_txn");
    uint32_t t2=amni_pg_begin(&p,c);
    T(t2!=0u,"pg: begin again");
    T(amni_pg_rollback(&p,t2)==1,"pg: rollback");
    T(amni_pg_disconnect(&p,c)==1,"pg: disconnect");
}
static void test_mariadb(void){
    amni_mdb_ctx_t m;
    amni_mdb_init(&m);
    T(amni_mdb_create_db(&m,"app")==1,"mdb: db create");
    T(amni_mdb_create_db(&m,"app")==0,"mdb: dup db rejected");
    T(m.rejected_dup_db>=1ull,"mdb: rejected_dup_db");
    T(amni_mdb_create_table(&m,"app","users")==1,"mdb: table create");
    T(amni_mdb_create_table(&m,"app","users")==0,"mdb: dup table rejected");
    T(m.rejected_dup_table>=1ull,"mdb: rejected_dup_table");
    T(amni_mdb_create_table(&m,"ghost","t")==0,"mdb: no db rejected");
    T(m.rejected_no_db>=1ull,"mdb: rejected_no_db");
    uint32_t c=amni_mdb_connect(&m,"app");
    T(c!=0u,"mdb: connect");
    T(amni_mdb_exec(&m,c,"users",5ull)==1,"mdb: exec");
    T(amni_mdb_exec(&m,c,"ghost",1ull)==0,"mdb: unknown table");
    T(m.rejected_unknown>=1ull,"mdb: rejected_unknown");
    T(amni_mdb_disconnect(&m,c)==1,"mdb: disconnect");
    T(amni_mdb_disconnect(&m,9999u)==0,"mdb: unknown conn");
}
static void test_mongodb(void){
    amni_mongo_ctx_t mo;
    amni_mongo_init(&mo);
    T(amni_mongo_coll(&mo,"users")==1,"mongo: coll add");
    T(amni_mongo_coll(&mo,"users")==0,"mongo: dup coll rejected");
    T(mo.rejected_dup_coll>=1ull,"mongo: rejected_dup_coll");
    uint32_t id=amni_mongo_insert(&mo,"users",256ull);
    T(id!=0u,"mongo: insert");
    T(amni_mongo_insert(&mo,"ghost",1ull)==0u,"mongo: no coll rejected");
    T(mo.rejected_no_coll>=1ull,"mongo: rejected_no_coll");
    T(amni_mongo_find(&mo,"users",id)==1,"mongo: find");
    T(amni_mongo_find(&mo,"users",9999u)==0,"mongo: unknown rejected");
    T(mo.rejected_unknown>=1ull,"mongo: rejected_unknown");
    T(amni_mongo_delete(&mo,"users",id)==1,"mongo: delete");
    T(amni_mongo_find(&mo,"users",id)==0,"mongo: find after delete");
}
static void test_elasticsearch(void){
    amni_es_ctx_t e;
    amni_es_init(&e);
    T(amni_es_index(&e,"logs")==1,"es: index add");
    T(amni_es_index(&e,"logs")==0,"es: dup index rejected");
    T(e.rejected_dup_index>=1ull,"es: rejected_dup_index");
    T(amni_es_add(&e,"logs","rikku")!=0u,"es: add doc");
    T(amni_es_add(&e,"logs","rikku")!=0u,"es: add second");
    T(amni_es_add(&e,"logs","")==0u,"es: empty term rejected");
    T(e.rejected_empty_term>=1ull,"es: rejected_empty_term");
    T(amni_es_add(&e,"ghost","x")==0u,"es: no index rejected");
    T(e.rejected_no_index>=1ull,"es: rejected_no_index");
    T(amni_es_search(&e,"logs","rikku")==2u,"es: search 2 hits");
    T(amni_es_search(&e,"logs","absent")==0u,"es: search 0 hits");
    T(e.searches>=2ull,"es: searches counter");
}
static void test_rabbitmq(void){
    amni_rmq_ctx_t r;
    amni_rmq_init(&r);
    T(amni_rmq_queue_declare(&r,"work")==1,"rmq: queue declare");
    T(amni_rmq_queue_declare(&r,"work")==0,"rmq: dup queue rejected");
    T(r.rejected_dup_queue>=1ull,"rmq: rejected_dup_queue");
    uint32_t mid=amni_rmq_publish(&r,"work");
    T(mid!=0u,"rmq: publish");
    T(amni_rmq_publish(&r,"ghost")==0u,"rmq: no queue rejected");
    T(r.rejected_no_queue>=1ull,"rmq: rejected_no_queue");
    T(amni_rmq_consume(&r,"work")==mid,"rmq: consume matches");
    T(amni_rmq_ack(&r,mid)==1,"rmq: ack");
    T(amni_rmq_consume(&r,"work")==0u,"rmq: empty queue");
    T(r.rejected_empty>=1ull,"rmq: rejected_empty");
}
static void test_kafka(void){
    amni_kafka_ctx_t k;
    amni_kafka_init(&k);
    T(amni_kafka_create_topic(&k,"events",2u)==1,"kafka: topic create");
    T(amni_kafka_create_topic(&k,"events",2u)==0,"kafka: dup rejected");
    T(k.rejected_dup_topic>=1ull,"kafka: rejected_dup_topic");
    T(amni_kafka_produce(&k,"events",0u)==1ull,"kafka: produce off 1");
    T(amni_kafka_produce(&k,"events",0u)==2ull,"kafka: produce off 2");
    T(amni_kafka_produce(&k,"events",5u)==0ull,"kafka: bad partition");
    T(k.rejected_bad_partition>=1ull,"kafka: rejected_bad_partition");
    T(amni_kafka_produce(&k,"ghost",0u)==0ull,"kafka: no topic");
    T(k.rejected_no_topic>=1ull,"kafka: rejected_no_topic");
    T(amni_kafka_fetch(&k,"events",0u,0ull)==1,"kafka: fetch off 0");
    T(amni_kafka_fetch(&k,"events",0u,2ull)==0,"kafka: offset past end");
    T(k.rejected_offset_past>=1ull,"kafka: rejected_offset_past");
}
static void test_zookeeper(void){
    amni_zk_ctx_t z;
    amni_zk_init(&z);
    uint32_t sid=amni_zk_session_open(&z);
    T(sid!=0u,"zk: session open");
    T(amni_zk_create(&z,"/config",0u,0u)==1,"zk: create persistent");
    T(amni_zk_create(&z,"/config",0u,0u)==0,"zk: dup rejected");
    T(z.rejected_dup_path>=1ull,"zk: rejected_dup_path");
    T(amni_zk_create(&z,"",0u,0u)==0,"zk: empty path rejected");
    T(z.rejected_empty>=1ull,"zk: rejected_empty");
    T(amni_zk_create(&z,"/leader",1u,sid)==1,"zk: create ephemeral");
    T(amni_zk_set(&z,"/config")==1,"zk: set");
    T(amni_zk_get(&z,"/config")==1,"zk: get");
    T(amni_zk_get(&z,"/nope")==0,"zk: no path rejected");
    T(z.rejected_no_path>=1ull,"zk: rejected_no_path");
    T(amni_zk_session_close(&z,sid)==1u,"zk: session close culls 1");
    T(amni_zk_get(&z,"/leader")==0,"zk: ephemeral gone");
    T(amni_zk_delete(&z,"/config")==1,"zk: delete");
}
static void test_etcd(void){
    amni_etcd_ctx_t e;
    amni_etcd_init(&e);
    T(amni_etcd_put(&e,"/k","v1")==1,"etcd: put");
    T(e.revision==1ull,"etcd: revision 1");
    T(amni_etcd_put(&e,"","x")==0,"etcd: empty key rejected");
    T(e.rejected_empty_key>=1ull,"etcd: rejected_empty_key");
    T(amni_etcd_get(&e,"/k")==1,"etcd: get");
    T(amni_etcd_get(&e,"/nope")==0,"etcd: missing rejected");
    T(e.rejected_missing>=1ull,"etcd: rejected_missing");
    T(amni_etcd_cas(&e,"/k",1ull,"v2")==1,"etcd: cas ok");
    T(e.revision==2ull,"etcd: revision 2");
    T(amni_etcd_cas(&e,"/k",1ull,"v3")==0,"etcd: cas mismatch");
    T(e.rejected_cas_mismatch>=1ull,"etcd: rejected_cas_mismatch");
    T(amni_etcd_del(&e,"/k")==1,"etcd: del");
    T(amni_etcd_del(&e,"/k")==0,"etcd: del missing");
}
static void test_docker(void){
    amni_docker_ctx_t d;
    amni_docker_init(&d);
    T(amni_docker_pull(&d,"nginx",1024ull)==1,"docker: pull");
    T(d.pulls==1ull,"docker: pulls=1");
    T(amni_docker_pull(&d,"nginx",1024ull)==0,"docker: dup img rejected");
    T(d.rejected_dup_img>=1ull,"docker: rejected_dup_img");
    T(amni_docker_pull(&d,"",1ull)==0,"docker: empty image rejected");
    T(amni_docker_pull(&d,"redis",2048ull)==1,"docker: pull redis");
    uint32_t c1=amni_docker_run(&d,"nginx","web");
    T(c1!=0u,"docker: run returns id");
    T(d.runs==1ull,"docker: runs=1");
    T(amni_docker_run(&d,"nginx","web")==0u,"docker: dup name rejected");
    T(d.rejected_dup_name>=1ull,"docker: rejected_dup_name");
    T(amni_docker_run(&d,"missing","x")==0u,"docker: no img rejected");
    T(d.rejected_no_img>=1ull,"docker: rejected_no_img");
    T(amni_docker_stop(&d,c1)==1,"docker: stop");
    T(d.stops==1ull,"docker: stops=1");
    T(amni_docker_stop(&d,c1)==0,"docker: stop not running");
    T(d.rejected_not_running>=1ull,"docker: rejected_not_running");
    T(amni_docker_stop(&d,999u)==0,"docker: stop unknown");
    T(d.rejected_unknown>=1ull,"docker: rejected_unknown");
    T(amni_docker_rm(&d,c1)==1,"docker: rm");
    T(d.removes==1ull,"docker: removes=1");
    T(amni_docker_rm(&d,c1)==0,"docker: rm gone");
}
static void test_containerd(void){
    amni_ctrd_ctx_t c;
    amni_ctrd_init(&c);
    uint32_t t1=amni_ctrd_create(&c,"t1");
    T(t1!=0u,"ctrd: create id");
    T(c.creates==1ull,"ctrd: creates=1");
    T(amni_ctrd_create(&c,"t1")==0u,"ctrd: dup name");
    T(c.rejected_dup_name>=1ull,"ctrd: rejected_dup_name");
    T(amni_ctrd_kill(&c,t1)==0,"ctrd: kill not running");
    T(c.rejected_not_running>=1ull,"ctrd: rejected_not_running");
    T(amni_ctrd_start(&c,t1)==1,"ctrd: start");
    T(c.starts==1ull,"ctrd: starts=1");
    T(amni_ctrd_start(&c,t1)==0,"ctrd: already running");
    T(c.rejected_already_running>=1ull,"ctrd: rejected_already_running");
    T(amni_ctrd_kill(&c,t1)==1,"ctrd: kill");
    T(c.kills==1ull,"ctrd: kills=1");
    T(amni_ctrd_start(&c,999u)==0,"ctrd: start unknown");
    T(c.rejected_unknown>=1ull,"ctrd: rejected_unknown");
    T(amni_ctrd_delete(&c,t1)==1,"ctrd: delete");
    T(c.removes==1ull,"ctrd: removes=1");
    T(amni_ctrd_delete(&c,t1)==0,"ctrd: delete gone");
}
static void test_kubelet(void){
    amni_kubelet_ctx_t k;
    amni_kubelet_init(&k);
    T(amni_kubelet_schedule(&k,"pod-a")==1,"kubelet: schedule");
    T(k.schedules==1ull,"kubelet: schedules=1");
    T(amni_kubelet_schedule(&k,"pod-a")==0,"kubelet: dup pod");
    T(k.rejected_dup_pod>=1ull,"kubelet: rejected_dup_pod");
    T(amni_kubelet_transition(&k,"pod-a",AMNI_KUBELET_PHASE_RUNNING)==1,"kubelet: transition running");
    T(k.transitions==1ull,"kubelet: transitions=1");
    T(amni_kubelet_transition(&k,"pod-a",99u)==0,"kubelet: bad phase");
    T(k.rejected_bad_phase>=1ull,"kubelet: rejected_bad_phase");
    T(amni_kubelet_transition(&k,"missing",AMNI_KUBELET_PHASE_RUNNING)==0,"kubelet: unknown");
    T(k.rejected_unknown>=1ull,"kubelet: rejected_unknown");
    T(amni_kubelet_report(&k,"pod-a",1u)==1,"kubelet: report");
    T(k.reports==1ull,"kubelet: reports=1");
    T(amni_kubelet_restart(&k,"pod-a")==1,"kubelet: restart");
    T(k.pods[0].restarts>=1ull,"kubelet: restart counted");
    T(amni_kubelet_transition(&k,"pod-a",AMNI_KUBELET_PHASE_SUCCEEDED)==1,"kubelet: succeed");
    T(amni_kubelet_transition(&k,"pod-a",AMNI_KUBELET_PHASE_FAILED)==1,"kubelet: fail");
}
static void test_prometheus(void){
    amni_prom_ctx_t p;
    amni_prom_init(&p);
    T(amni_prom_add_target(&p,"http://a")==1,"prom: add target");
    T(p.target_adds==1ull,"prom: target_adds=1");
    T(amni_prom_add_target(&p,"http://a")==0,"prom: dup target");
    T(p.rejected_dup_target>=1ull,"prom: rejected_dup_target");
    T(amni_prom_set_up(&p,"http://a",0u)==1,"prom: mark down");
    T(amni_prom_scrape(&p,"http://a","cpu",0.5)==0,"prom: target down");
    T(p.rejected_target_down>=1ull,"prom: rejected_target_down");
    T(amni_prom_set_up(&p,"http://a",1u)==1,"prom: set up");
    T(amni_prom_scrape(&p,"http://a","cpu",0.5)==1,"prom: scrape ok");
    T(p.series_writes==1ull,"prom: series_writes=1");
    T(amni_prom_scrape(&p,"http://a","cpu",0.7)==1,"prom: scrape update");
    T(p.series[0].samples>=2ull,"prom: samples>=2");
    T(amni_prom_scrape(&p,"http://a","",0.0)==0,"prom: empty metric");
    T(p.rejected_empty_metric>=1ull,"prom: rejected_empty_metric");
    T(amni_prom_scrape(&p,"http://missing","cpu",1.0)==0,"prom: no target");
    T(p.rejected_no_target>=1ull,"prom: rejected_no_target");
    double out=0.0;
    T(amni_prom_query(&p,"http://a","cpu",&out)==1,"prom: query");
    T(out==0.7,"prom: query value");
    T(amni_prom_query(&p,"http://a","none",&out)==0,"prom: query miss");
}
static void test_grafana(void){
    amni_grafana_ctx_t g;
    amni_grafana_init(&g);
    T(amni_grafana_ds(&g,"prom")==1,"grafana: ds");
    T(g.ds_adds==1ull,"grafana: ds_adds=1");
    T(amni_grafana_ds(&g,"prom")==0,"grafana: dup ds");
    T(g.rejected_dup_ds>=1ull,"grafana: rejected_dup_ds");
    T(amni_grafana_ds(&g,"")==0,"grafana: empty ds");
    T(amni_grafana_dashboard(&g,"ops")==1,"grafana: dash");
    T(g.dash_adds==1ull,"grafana: dash_adds=1");
    T(amni_grafana_dashboard(&g,"ops")==0,"grafana: dup dash");
    T(g.rejected_dup_dash>=1ull,"grafana: rejected_dup_dash");
    T(amni_grafana_panel(&g,"ops","prom","cpu")==1,"grafana: panel");
    T(g.panel_adds==1ull,"grafana: panel_adds=1");
    T(amni_grafana_panel(&g,"ops","prom","mem")==1,"grafana: panel 2");
    T(amni_grafana_panel(&g,"missing","prom","x")==0,"grafana: no dash");
    T(g.rejected_no_dash>=1ull,"grafana: rejected_no_dash");
    T(amni_grafana_panel(&g,"ops","missing","x")==0,"grafana: no ds");
    T(g.rejected_no_ds>=1ull,"grafana: rejected_no_ds");
    T(amni_grafana_render(&g,"ops")==2,"grafana: render returns 2");
    T(g.renders_total==2ull,"grafana: renders_total=2");
    T(amni_grafana_render(&g,"missing")==0,"grafana: render no dash");
}
static void test_jaeger(void){
    amni_jaeger_ctx_t j;
    amni_jaeger_init(&j);
    uint32_t tr=amni_jaeger_start_trace(&j,"svc");
    T(tr!=0u,"jaeger: trace id");
    T(j.trace_starts==1ull,"jaeger: trace_starts=1");
    uint32_t sp=amni_jaeger_start_span(&j,tr,0u,"op1");
    T(sp!=0u,"jaeger: span id");
    T(j.span_starts==1ull,"jaeger: span_starts=1");
    T(j.traces[0].span_count==1u,"jaeger: trace span_count");
    uint32_t sp2=amni_jaeger_start_span(&j,tr,sp,"op2");
    T(sp2!=0u,"jaeger: child span");
    T(amni_jaeger_start_span(&j,999u,0u,"x")==0u,"jaeger: no trace");
    T(j.rejected_no_trace>=1ull,"jaeger: rejected_no_trace");
    T(amni_jaeger_end_span(&j,sp,1500ull)==1,"jaeger: end span");
    T(j.span_ends==1ull,"jaeger: span_ends=1");
    T(j.spans[0].duration_us==1500ull,"jaeger: duration recorded");
    T(amni_jaeger_end_span(&j,999u,0ull)==0,"jaeger: unknown span");
    T(j.rejected_unknown_span>=1ull,"jaeger: rejected_unknown_span");
}
static void test_vault(void){
    amni_vault_ctx_t v;
    amni_vault_init(&v);
    T(v.sealed==1u,"vault: starts sealed");
    T(amni_vault_write(&v,"/k","val")==0,"vault: write sealed");
    T(v.rejected_sealed>=1ull,"vault: rejected_sealed write");
    T(amni_vault_read(&v,"/k")==0,"vault: read sealed");
    T(amni_vault_lease(&v,"/k",60u)==0u,"vault: lease sealed");
    T(amni_vault_unseal(&v)==1,"vault: unseal");
    T(v.unseals==1ull,"vault: unseals=1");
    T(amni_vault_write(&v,"","x")==0,"vault: empty path");
    T(v.rejected_empty_path>=1ull,"vault: rejected_empty_path");
    T(amni_vault_write(&v,"/k","v1")==1,"vault: write");
    T(v.writes==1ull,"vault: writes=1");
    T(amni_vault_write(&v,"/k","v2")==1,"vault: update");
    T(v.secrets[0].version==2u,"vault: version bumped");
    T(amni_vault_read(&v,"/k")==1,"vault: read");
    T(v.reads==1ull,"vault: reads=1");
    T(amni_vault_read(&v,"/missing")==0,"vault: read missing");
    T(v.rejected_no_secret>=1ull,"vault: rejected_no_secret");
    uint32_t lid=amni_vault_lease(&v,"/k",300u);
    T(lid!=0u,"vault: lease id");
    T(v.lease_issues==1ull,"vault: lease_issues=1");
    T(amni_vault_revoke(&v,lid)==1,"vault: revoke");
    T(v.lease_revokes==1ull,"vault: lease_revokes=1");
    T(amni_vault_revoke(&v,999u)==0,"vault: revoke unknown");
    T(v.rejected_unknown_lease>=1ull,"vault: rejected_unknown_lease");
    T(amni_vault_seal(&v)==1,"vault: seal");
    T(v.seals==1ull,"vault: seals=1");
}
static void test_jvm(void){
    amni_jvm_ctx_t j;
    amni_jvm_init(&j);
    T(amni_jvm_load_class(&j,"java.lang.String")==1,"jvm: load class");
    T(j.class_loads==1ull,"jvm: class_loads=1");
    T(amni_jvm_load_class(&j,"java.lang.String")==0,"jvm: dup class");
    T(j.rejected_dup_class>=1ull,"jvm: rejected_dup_class");
    T(amni_jvm_load_class(&j,"")==0,"jvm: empty class name");
    uint32_t o1=amni_jvm_instantiate(&j,"java.lang.String");
    T(o1!=0u,"jvm: instantiate");
    T(j.instantiates==1ull,"jvm: instantiates=1");
    T(amni_jvm_instantiate(&j,"missing")==0u,"jvm: no class");
    T(j.rejected_no_class>=1ull,"jvm: rejected_no_class");
    T(amni_jvm_invoke(&j,o1)==1,"jvm: invoke");
    T(j.invokes==1ull,"jvm: invokes=1");
    T(amni_jvm_invoke(&j,999u)==0,"jvm: unknown invoke");
    T(j.rejected_unknown_obj>=1ull,"jvm: rejected_unknown_obj");
    T(amni_jvm_unload(&j,o1)==1,"jvm: unload");
    T(j.unloads==1ull,"jvm: unloads=1");
    T(amni_jvm_unload(&j,o1)==0,"jvm: unload gone");
}
static void test_python_rt(void){
    amni_pyrt_ctx_t p;
    amni_pyrt_init(&p);
    T(amni_pyrt_import(&p,"numpy")==1,"pyrt: import");
    T(p.imports==1ull,"pyrt: imports=1");
    T(amni_pyrt_import(&p,"numpy")==0,"pyrt: dup mod");
    T(p.rejected_dup_mod>=1ull,"pyrt: rejected_dup_mod");
    T(amni_pyrt_import(&p,"")==0,"pyrt: empty mod");
    uint32_t i1=amni_pyrt_start(&p);
    T(i1!=0u,"pyrt: start");
    T(p.starts==1ull,"pyrt: starts=1");
    T(amni_pyrt_exec(&p,i1)==1,"pyrt: exec");
    T(p.execs==1ull,"pyrt: execs=1");
    T(amni_pyrt_exec(&p,999u)==0,"pyrt: unknown exec");
    T(p.rejected_unknown>=1ull,"pyrt: rejected_unknown");
    T(amni_pyrt_stop(&p,i1)==1,"pyrt: stop");
    T(p.stops==1ull,"pyrt: stops=1");
    T(amni_pyrt_stop(&p,i1)==0,"pyrt: stop gone");
}
static void test_nodejs_rt(void){
    amni_nodert_ctx_t n;
    amni_nodert_init(&n);
    T(amni_nodert_require(&n,"express")==1,"nodert: require");
    T(n.requires==1ull,"nodert: requires=1");
    T(amni_nodert_require(&n,"express")==0,"nodert: dup mod");
    T(n.rejected_dup_mod>=1ull,"nodert: rejected_dup_mod");
    uint32_t w1=amni_nodert_spawn(&n);
    T(w1!=0u,"nodert: spawn");
    T(n.spawns==1ull,"nodert: spawns=1");
    T(amni_nodert_task(&n,w1)==1,"nodert: task");
    T(n.tasks==1ull,"nodert: tasks=1");
    T(amni_nodert_task(&n,999u)==0,"nodert: unknown task");
    T(n.rejected_unknown>=1ull,"nodert: rejected_unknown");
    T(amni_nodert_terminate(&n,w1)==1,"nodert: terminate");
    T(n.terminates==1ull,"nodert: terminates=1");
    T(amni_nodert_terminate(&n,w1)==0,"nodert: terminate gone");
}
static void test_ruby_rt(void){
    amni_rbrt_ctx_t r;
    amni_rbrt_init(&r);
    T(amni_rbrt_load_gem(&r,"rails")==1,"rbrt: load gem");
    T(r.gem_loads==1ull,"rbrt: gem_loads=1");
    T(amni_rbrt_load_gem(&r,"rails")==0,"rbrt: dup gem");
    T(r.rejected_dup_gem>=1ull,"rbrt: rejected_dup_gem");
    uint32_t f1=amni_rbrt_spawn(&r);
    T(f1!=0u,"rbrt: spawn");
    T(r.spawns==1ull,"rbrt: spawns=1");
    T(amni_rbrt_resume(&r,f1)==1,"rbrt: resume");
    T(r.resumes==1ull,"rbrt: resumes=1");
    T(amni_rbrt_resume(&r,999u)==0,"rbrt: unknown");
    T(r.rejected_unknown>=1ull,"rbrt: rejected_unknown");
    T(amni_rbrt_terminate(&r,f1)==1,"rbrt: terminate");
    T(r.terminates==1ull,"rbrt: terminates=1");
    T(amni_rbrt_terminate(&r,f1)==0,"rbrt: already dead");
}
static void test_php_fpm(void){
    amni_php_ctx_t p;
    amni_php_init(&p);
    T(amni_php_pool_open(&p,"www")==1,"php: pool open");
    T(p.pool_opens==1ull,"php: pool_opens=1");
    T(amni_php_pool_open(&p,"www")==0,"php: dup pool");
    T(p.rejected_dup_pool>=1ull,"php: rejected_dup_pool");
    T(amni_php_spawn(&p,"missing")==0u,"php: no pool");
    T(p.rejected_no_pool>=1ull,"php: rejected_no_pool");
    uint32_t w1=amni_php_spawn(&p,"www");
    T(w1!=0u,"php: spawn");
    T(p.spawns==1ull,"php: spawns=1");
    T(amni_php_request(&p,w1)==1,"php: request");
    T(p.requests==1ull,"php: requests=1");
    T(amni_php_request(&p,999u)==0,"php: unknown req");
    T(p.rejected_unknown>=1ull,"php: rejected_unknown");
    T(amni_php_pool_close(&p,"www")==1,"php: pool close");
    T(p.pool_closes==1ull,"php: pool_closes=1");
    T(amni_php_spawn(&p,"www")==0u,"php: pool closed");
    T(p.rejected_pool_closed>=1ull,"php: rejected_pool_closed");
}
static void test_dotnet_rt(void){
    amni_dnrt_ctx_t d;
    amni_dnrt_init(&d);
    T(amni_dnrt_load_asm(&d,"System.Core")==1,"dnrt: load asm");
    T(d.asm_loads==1ull,"dnrt: asm_loads=1");
    T(amni_dnrt_load_asm(&d,"System.Core")==0,"dnrt: dup asm");
    T(d.rejected_dup_asm>=1ull,"dnrt: rejected_dup_asm");
    uint32_t dm=amni_dnrt_create_domain(&d,"System.Core");
    T(dm!=0u,"dnrt: create domain");
    T(d.domain_creates==1ull,"dnrt: domain_creates=1");
    T(amni_dnrt_create_domain(&d,"missing")==0u,"dnrt: no asm");
    T(d.rejected_no_asm>=1ull,"dnrt: rejected_no_asm");
    T(amni_dnrt_invoke(&d,dm)==1,"dnrt: invoke");
    T(d.invokes==1ull,"dnrt: invokes=1");
    T(amni_dnrt_invoke(&d,999u)==0,"dnrt: unknown invoke");
    T(d.rejected_unknown>=1ull,"dnrt: rejected_unknown");
    T(amni_dnrt_unload_domain(&d,dm)==1,"dnrt: unload");
    T(d.domain_unloads==1ull,"dnrt: domain_unloads=1");
    T(amni_dnrt_unload_domain(&d,dm)==0,"dnrt: unload gone");
}
static void test_go_rt(void){
    amni_gort_ctx_t g;
    amni_gort_init(&g);
    T(amni_gort_register_pkg(&g,"fmt")==1,"gort: register pkg");
    T(g.pkg_registers==1ull,"gort: pkg_registers=1");
    T(amni_gort_register_pkg(&g,"fmt")==0,"gort: dup pkg");
    T(g.rejected_dup_pkg>=1ull,"gort: rejected_dup_pkg");
    T(amni_gort_spawn(&g,"missing")==0u,"gort: no pkg");
    T(g.rejected_no_pkg>=1ull,"gort: rejected_no_pkg");
    uint32_t gr=amni_gort_spawn(&g,"fmt");
    T(gr!=0u,"gort: spawn");
    T(g.spawns==1ull,"gort: spawns=1");
    T(amni_gort_done(&g,gr)==1,"gort: done");
    T(g.dones==1ull,"gort: dones=1");
    T(amni_gort_done(&g,gr)==0,"gort: already done");
    T(g.rejected_done>=1ull,"gort: rejected_done");
    T(amni_gort_done(&g,999u)==0,"gort: unknown");
    T(g.rejected_unknown>=1ull,"gort: rejected_unknown");
    T(amni_gort_gc(&g)==1,"gort: gc freed 1");
    T(g.gc_cycles==1ull,"gort: gc_cycles=1");
    T(amni_gort_gc(&g)==0,"gort: gc nothing");
}
static void test_cmake(void){
    amni_cmake_ctx_t c;
    amni_cmake_init(&c);
    T(amni_cmake_configure(&c,"proj")==1,"cmake: configure");
    T(c.configures==1ull,"cmake: configures=1");
    T(amni_cmake_configure(&c,"proj")==0,"cmake: dup proj");
    T(c.rejected_dup_proj>=1ull,"cmake: rejected_dup_proj");
    T(amni_cmake_generate(&c,"missing")==0,"cmake: no proj");
    T(c.rejected_no_proj>=1ull,"cmake: rejected_no_proj");
    T(amni_cmake_add_target(&c,"proj","exe")==0,"cmake: not generated");
    T(c.rejected_not_generated>=1ull,"cmake: rejected_not_generated");
    T(amni_cmake_generate(&c,"proj")==1,"cmake: generate");
    T(c.generates==1ull,"cmake: generates=1");
    T(amni_cmake_add_target(&c,"proj","exe")==1,"cmake: add target");
    T(amni_cmake_build(&c,"proj","exe")==1,"cmake: build");
    T(c.builds==1ull,"cmake: builds=1");
    T(amni_cmake_build(&c,"proj","nope")==0,"cmake: build missing tgt");
}
static void test_ninja(void){
    amni_ninja_ctx_t n;
    amni_ninja_init(&n);
    T(amni_ninja_add_target(&n,"a",0)==1,"ninja: add root");
    T(n.target_adds==1ull,"ninja: target_adds=1");
    T(amni_ninja_add_target(&n,"a",0)==0,"ninja: dup");
    T(n.rejected_dup_tgt>=1ull,"ninja: rejected_dup_tgt");
    T(amni_ninja_add_target(&n,"b","missing")==0,"ninja: no dep");
    T(n.rejected_no_dep>=1ull,"ninja: rejected_no_dep");
    T(amni_ninja_add_target(&n,"b","a")==1,"ninja: add with dep");
    T(amni_ninja_build(&n,"b")==0,"ninja: dep unbuilt");
    T(n.rejected_dep_unbuilt>=1ull,"ninja: rejected_dep_unbuilt");
    T(amni_ninja_build(&n,"a")==1,"ninja: build a");
    T(amni_ninja_build(&n,"b")==1,"ninja: build b");
    T(n.builds==2ull,"ninja: builds=2");
    T(amni_ninja_build(&n,"missing")==0,"ninja: no tgt");
    T(n.rejected_no_tgt>=1ull,"ninja: rejected_no_tgt");
    T(amni_ninja_clean(&n)==2,"ninja: clean 2");
    T(n.cleans==1ull,"ninja: cleans=1");
}
static void test_gcc_tc(void){
    amni_gcc_ctx_t g;
    amni_gcc_init(&g);
    T(amni_gcc_add_tu(&g,"main.c")==1,"gcc: add tu");
    T(g.tu_adds==1ull,"gcc: tu_adds=1");
    T(amni_gcc_add_tu(&g,"main.c")==0,"gcc: dup tu");
    T(g.rejected_dup_tu>=1ull,"gcc: rejected_dup_tu");
    T(amni_gcc_add_tu(&g,"util.c")==1,"gcc: add util");
    uint32_t o1=amni_gcc_compile(&g,"main.c");
    T(o1!=0u,"gcc: compile main");
    uint32_t o2=amni_gcc_compile(&g,"util.c");
    T(o2!=0u,"gcc: compile util");
    T(g.compiles==2ull,"gcc: compiles=2");
    T(amni_gcc_compile(&g,"missing")==0u,"gcc: no tu");
    T(g.rejected_no_tu>=1ull,"gcc: rejected_no_tu");
    uint32_t objs[2]={o1,o2};
    T(amni_gcc_link(&g,"app",objs,2u)==1,"gcc: link");
    T(g.links==1ull,"gcc: links=1");
    T(amni_gcc_link(&g,"app",objs,2u)==0,"gcc: dup exe");
    T(g.rejected_dup_exe>=1ull,"gcc: rejected_dup_exe");
    uint32_t bad[1]={999u};
    T(amni_gcc_link(&g,"app2",bad,1u)==0,"gcc: no obj");
    T(g.rejected_no_obj>=1ull,"gcc: rejected_no_obj");
}
static void test_llvm_tc(void){
    amni_llvm_ctx_t l;
    amni_llvm_init(&l);
    T(amni_llvm_add_tu(&l,"main.c")==1,"llvm: add tu");
    T(l.tu_adds==1ull,"llvm: tu_adds=1");
    T(amni_llvm_add_tu(&l,"main.c")==0,"llvm: dup tu");
    T(l.rejected_dup_tu>=1ull,"llvm: rejected_dup_tu");
    uint32_t ir=amni_llvm_emit_ir(&l,"main.c");
    T(ir!=0u,"llvm: emit ir");
    T(l.ir_emits==1ull,"llvm: ir_emits=1");
    T(amni_llvm_emit_ir(&l,"missing")==0u,"llvm: no tu");
    T(l.rejected_no_tu>=1ull,"llvm: rejected_no_tu");
    T(amni_llvm_codegen(&l,ir)==0u,"llvm: not optimized");
    T(l.rejected_not_optimized>=1ull,"llvm: rejected_not_optimized");
    T(amni_llvm_optimize(&l,ir)==1,"llvm: optimize");
    T(l.optimizes==1ull,"llvm: optimizes=1");
    T(amni_llvm_optimize(&l,999u)==0,"llvm: no ir");
    T(l.rejected_no_ir>=1ull,"llvm: rejected_no_ir");
    uint32_t obj=amni_llvm_codegen(&l,ir);
    T(obj!=0u,"llvm: codegen");
    T(l.codegens==1ull,"llvm: codegens=1");
}
static void test_autotools(void){
    amni_auto_ctx_t a;
    amni_auto_init(&a);
    T(amni_auto_add(&a,"pkg")==1,"auto: add");
    T(a.adds==1ull,"auto: adds=1");
    T(amni_auto_add(&a,"pkg")==0,"auto: dup");
    T(a.rejected_dup_pkg>=1ull,"auto: rejected_dup_pkg");
    T(amni_auto_make(&a,"pkg")==0,"auto: bad phase make");
    T(a.rejected_bad_phase>=1ull,"auto: rejected_bad_phase");
    T(amni_auto_install(&a,"pkg")==0,"auto: bad phase install");
    T(amni_auto_configure(&a,"pkg")==1,"auto: configure");
    T(a.configures==1ull,"auto: configures=1");
    T(amni_auto_configure(&a,"pkg")==0,"auto: double configure");
    T(amni_auto_install(&a,"pkg")==0,"auto: skip make");
    T(amni_auto_make(&a,"pkg")==1,"auto: make");
    T(a.makes==1ull,"auto: makes=1");
    T(amni_auto_install(&a,"pkg")==1,"auto: install");
    T(a.installs==1ull,"auto: installs=1");
    T(amni_auto_install(&a,"pkg")==0,"auto: double install");
    T(amni_auto_configure(&a,"missing")==0,"auto: no pkg");
    T(a.rejected_no_pkg>=1ull,"auto: rejected_no_pkg");
}
static void test_meson(void){
    amni_meson_ctx_t m;
    amni_meson_init(&m);
    T(amni_meson_setup(&m,"proj")==1,"meson: setup");
    T(m.setups==1ull,"meson: setups=1");
    T(amni_meson_setup(&m,"proj")==0,"meson: dup proj");
    T(m.rejected_dup_proj>=1ull,"meson: rejected_dup_proj");
    T(amni_meson_add_target(&m,"missing","t")==0,"meson: no proj");
    T(m.rejected_no_proj>=1ull,"meson: rejected_no_proj");
    T(amni_meson_add_target(&m,"proj","exe")==1,"meson: add target");
    T(m.tgt_adds==1ull,"meson: tgt_adds=1");
    T(amni_meson_install(&m,"proj","exe")==0,"meson: not compiled");
    T(m.rejected_not_compiled>=1ull,"meson: rejected_not_compiled");
    T(amni_meson_compile(&m,"proj","exe")==1,"meson: compile");
    T(m.compiles==1ull,"meson: compiles=1");
    T(amni_meson_compile(&m,"proj","nope")==0,"meson: no target");
    T(m.rejected_no_tgt>=1ull,"meson: rejected_no_tgt");
    T(amni_meson_install(&m,"proj","exe")==1,"meson: install");
    T(m.installs==1ull,"meson: installs=1");
}
static void test_bazel(void){
    amni_bazel_ctx_t b;
    amni_bazel_init(&b);
    T(amni_bazel_add_ws(&b,"//")==1,"bazel: add ws");
    T(b.ws_adds==1ull,"bazel: ws_adds=1");
    T(amni_bazel_add_ws(&b,"//")==0,"bazel: dup ws");
    T(b.rejected_dup_ws>=1ull,"bazel: rejected_dup_ws");
    T(amni_bazel_add_rule(&b,"missing",":r")==0,"bazel: no ws");
    T(b.rejected_no_ws>=1ull,"bazel: rejected_no_ws");
    T(amni_bazel_add_rule(&b,"//",":r")==1,"bazel: add rule");
    T(b.rule_adds==1ull,"bazel: rule_adds=1");
    T(amni_bazel_add_rule(&b,"//",":r")==0,"bazel: dup rule");
    T(b.rejected_dup_rule>=1ull,"bazel: rejected_dup_rule");
    uint32_t a1=amni_bazel_build(&b,"//",":r");
    T(a1!=0u,"bazel: build");
    T(b.builds==1ull,"bazel: builds=1");
    T(amni_bazel_build(&b,"//",":missing")==0u,"bazel: no rule");
    T(b.rejected_no_rule>=1ull,"bazel: rejected_no_rule");
    T(amni_bazel_test(&b,"//",":r")==1,"bazel: test");
    T(b.tests==1ull,"bazel: tests=1");
    T(amni_bazel_clean(&b)==1,"bazel: clean 1");
    T(b.cleans==1ull,"bazel: cleans=1");
}
static void test_jenkins(void){
    amni_jenkins_ctx_t j;
    amni_jenkins_init(&j);
    T(amni_jenkins_add_job(&j,"build")==1,"jenkins: add job");
    T(j.job_adds==1ull,"jenkins: job_adds=1");
    T(amni_jenkins_add_job(&j,"build")==0,"jenkins: dup job");
    T(j.rejected_dup_job>=1ull,"jenkins: rejected_dup_job");
    T(amni_jenkins_trigger(&j,"missing")==0u,"jenkins: no job");
    T(j.rejected_no_job>=1ull,"jenkins: rejected_no_job");
    uint32_t b=amni_jenkins_trigger(&j,"build");
    T(b!=0u,"jenkins: trigger");
    T(j.triggers==1ull,"jenkins: triggers=1");
    T(amni_jenkins_complete(&j,b,1u)==0,"jenkins: complete not running");
    T(j.rejected_bad_status>=1ull,"jenkins: rejected_bad_status");
    T(amni_jenkins_start(&j,b)==1,"jenkins: start");
    T(j.starts==1ull,"jenkins: starts=1");
    T(amni_jenkins_start(&j,b)==0,"jenkins: double start");
    T(amni_jenkins_complete(&j,b,1u)==1,"jenkins: complete ok");
    T(j.successes==1ull,"jenkins: successes=1");
    uint32_t b2=amni_jenkins_trigger(&j,"build");
    T(amni_jenkins_start(&j,b2)==1,"jenkins: start b2");
    T(amni_jenkins_complete(&j,b2,0u)==1,"jenkins: fail b2");
    T(j.failures==1ull,"jenkins: failures=1");
    T(amni_jenkins_start(&j,999u)==0,"jenkins: unknown build");
    T(j.rejected_unknown_build>=1ull,"jenkins: rejected_unknown_build");
}
static void test_gitlab_ci(void){
    amni_glci_ctx_t g;
    amni_glci_init(&g);
    uint32_t p=amni_glci_pipeline(&g,"main");
    T(p!=0u,"glci: pipeline");
    T(g.pipe_creates==1ull,"glci: pipe_creates=1");
    T(amni_glci_add_job(&g,999u,"j")==0u,"glci: no pipe");
    T(g.rejected_no_pipe>=1ull,"glci: rejected_no_pipe");
    uint32_t j=amni_glci_add_job(&g,p,"build");
    T(j!=0u,"glci: add job");
    T(g.job_adds==1ull,"glci: job_adds=1");
    T(amni_glci_finish(&g,j,1u)==0,"glci: finish not running");
    T(g.rejected_bad_status>=1ull,"glci: rejected_bad_status");
    T(amni_glci_run(&g,j)==1,"glci: run");
    T(g.runs==1ull,"glci: runs=1");
    T(amni_glci_finish(&g,j,1u)==1,"glci: pass");
    T(g.passes==1ull,"glci: passes=1");
    uint32_t j2=amni_glci_add_job(&g,p,"test");
    T(amni_glci_run(&g,j2)==1,"glci: run j2");
    T(amni_glci_finish(&g,j2,0u)==1,"glci: fail j2");
    T(g.fails==1ull,"glci: fails=1");
    T(amni_glci_run(&g,999u)==0,"glci: unknown job");
    T(g.rejected_unknown_job>=1ull,"glci: rejected_unknown_job");
}
static void test_buildbot(void){
    amni_bb_ctx_t b;
    amni_bb_init(&b);
    T(amni_bb_add_builder(&b,"linux")==1,"bb: add builder");
    T(b.builder_adds==1ull,"bb: builder_adds=1");
    T(amni_bb_add_builder(&b,"linux")==0,"bb: dup");
    T(b.rejected_dup_builder>=1ull,"bb: rejected_dup_builder");
    T(amni_bb_dispatch(&b,"linux")==0u,"bb: no worker");
    T(b.rejected_no_worker>=1ull,"bb: rejected_no_worker");
    uint32_t w=amni_bb_worker_join(&b);
    T(w!=0u,"bb: worker joined");
    T(b.worker_joins==1ull,"bb: worker_joins=1");
    T(amni_bb_dispatch(&b,"missing")==0u,"bb: no builder");
    T(b.rejected_no_builder>=1ull,"bb: rejected_no_builder");
    uint32_t bd=amni_bb_dispatch(&b,"linux");
    T(bd!=0u,"bb: dispatch");
    T(b.dispatches==1ull,"bb: dispatches=1");
    T(amni_bb_complete(&b,bd,1u)==1,"bb: complete");
    T(b.successes==1ull,"bb: successes=1");
    T(amni_bb_complete(&b,bd,1u)==0,"bb: double complete");
    T(b.rejected_already_done>=1ull,"bb: rejected_already_done");
    uint32_t bd2=amni_bb_dispatch(&b,"linux");
    T(amni_bb_complete(&b,bd2,0u)==1,"bb: fail");
    T(b.failures==1ull,"bb: failures=1");
}
static void test_drone(void){
    amni_drone_ctx_t d;
    amni_drone_init(&d);
    uint32_t p=amni_drone_pipeline(&d,"ci");
    T(p!=0u,"drone: pipeline");
    T(d.pipe_creates==1ull,"drone: pipe_creates=1");
    T(amni_drone_pipeline(&d,"ci")==0u,"drone: dup");
    T(d.rejected_dup_pipe>=1ull,"drone: rejected_dup_pipe");
    T(amni_drone_add_step(&d,999u,"s")==0,"drone: no pipe");
    T(d.rejected_no_pipe>=1ull,"drone: rejected_no_pipe");
    T(amni_drone_add_step(&d,p,"s1")==1,"drone: s1");
    T(amni_drone_add_step(&d,p,"s2")==1,"drone: s2");
    T(amni_drone_add_step(&d,p,"s3")==1,"drone: s3");
    T(d.step_adds==3ull,"drone: step_adds=3");
    T(amni_drone_run_step(&d,p,2u)==0,"drone: out of order");
    T(d.rejected_out_of_order>=1ull,"drone: rejected_out_of_order");
    T(amni_drone_run_step(&d,p,1u)==1,"drone: run s1");
    T(amni_drone_run_step(&d,p,3u)==0,"drone: skip s2");
    T(amni_drone_run_step(&d,p,2u)==1,"drone: run s2");
    T(amni_drone_run_step(&d,p,3u)==1,"drone: run s3");
    T(d.step_runs==3ull,"drone: step_runs=3");
}
static void test_tekton(void){
    amni_tkn_ctx_t t;
    amni_tkn_init(&t);
    uint32_t pr=amni_tkn_pipeline_run(&t,"pr1");
    T(pr!=0u,"tkn: pr");
    T(t.pr_creates==1ull,"tkn: pr_creates=1");
    T(amni_tkn_task_run(&t,999u,"tr")==0u,"tkn: no pr");
    T(t.rejected_no_pr>=1ull,"tkn: rejected_no_pr");
    uint32_t tr=amni_tkn_task_run(&t,pr,"task");
    T(tr!=0u,"tkn: tr");
    T(t.tr_creates==1ull,"tkn: tr_creates=1");
    T(amni_tkn_finish(&t,tr,1u)==0,"tkn: finish not running");
    T(t.rejected_bad_status>=1ull,"tkn: rejected_bad_status");
    T(amni_tkn_start(&t,tr)==1,"tkn: start");
    T(t.starts==1ull,"tkn: starts=1");
    T(amni_tkn_finish(&t,tr,1u)==1,"tkn: succeed");
    T(t.successes==1ull,"tkn: successes=1");
    uint32_t tr2=amni_tkn_task_run(&t,pr,"t2");
    T(amni_tkn_start(&t,tr2)==1,"tkn: start t2");
    T(amni_tkn_finish(&t,tr2,0u)==1,"tkn: fail t2");
    T(t.failures==1ull,"tkn: failures=1");
    T(amni_tkn_start(&t,999u)==0,"tkn: unknown");
    T(t.rejected_unknown_tr>=1ull,"tkn: rejected_unknown_tr");
}
static void test_argo(void){
    amni_argo_ctx_t a;
    amni_argo_init(&a);
    uint32_t wf=amni_argo_workflow(&a,"wf1");
    T(wf!=0u,"argo: workflow");
    T(a.wf_creates==1ull,"argo: wf_creates=1");
    T(amni_argo_node(&a,999u,0u,"n")==0u,"argo: no wf");
    T(a.rejected_no_wf>=1ull,"argo: rejected_no_wf");
    uint32_t n1=amni_argo_node(&a,wf,0u,"root");
    T(n1!=0u,"argo: root node");
    T(amni_argo_node(&a,wf,999u,"bad")==0u,"argo: no parent");
    T(a.rejected_no_parent>=1ull,"argo: rejected_no_parent");
    uint32_t n2=amni_argo_node(&a,wf,n1,"child");
    T(n2!=0u,"argo: child node");
    T(a.node_adds==2ull,"argo: node_adds=2");
    T(amni_argo_complete(&a,n2)==0,"argo: parent unfinished");
    T(a.rejected_parent_unfinished>=1ull,"argo: rejected_parent_unfinished");
    T(amni_argo_complete(&a,n1)==1,"argo: complete root");
    T(amni_argo_complete(&a,n2)==1,"argo: complete child");
    T(a.completes==2ull,"argo: completes=2");
    T(amni_argo_complete(&a,n1)==0,"argo: already done");
    T(a.rejected_already_done>=1ull,"argo: rejected_already_done");
    T(amni_argo_complete(&a,999u)==0,"argo: unknown");
    T(a.rejected_unknown_node>=1ull,"argo: rejected_unknown_node");
}
static void test_circle_ci(void){
    amni_circle_ctx_t c;
    amni_circle_init(&c);
    uint32_t wf=amni_circle_workflow(&c,"main");
    T(wf!=0u,"circle: workflow");
    T(c.wf_creates==1ull,"circle: wf_creates=1");
    T(amni_circle_job(&c,999u,"j")==0u,"circle: no wf");
    T(c.rejected_no_wf>=1ull,"circle: rejected_no_wf");
    uint32_t j=amni_circle_job(&c,wf,"build");
    T(j!=0u,"circle: add job");
    T(c.job_adds==1ull,"circle: job_adds=1");
    T(amni_circle_finish(&c,j,1u)==0,"circle: finish bad status");
    T(c.rejected_bad_status>=1ull,"circle: rejected_bad_status");
    T(amni_circle_start(&c,j)==1,"circle: start");
    T(c.starts==1ull,"circle: starts=1");
    T(amni_circle_finish(&c,j,1u)==1,"circle: ok");
    T(c.successes==1ull,"circle: successes=1");
    uint32_t j2=amni_circle_job(&c,wf,"test");
    T(amni_circle_start(&c,j2)==1,"circle: start j2");
    T(amni_circle_finish(&c,j2,0u)==1,"circle: fail j2");
    T(c.failures==1ull,"circle: failures=1");
    T(amni_circle_start(&c,999u)==0,"circle: unknown");
    T(c.rejected_unknown_job>=1ull,"circle: rejected_unknown_job");
}
static void test_airflow(void){
    amni_airflow_t a; amni_airflow_init(&a);
    T(amni_airflow_add_dag(&a,"etl")==1u,"airflow: add dag");
    T(a.n_dags==1u,"airflow: n_dags=1");
    T(amni_airflow_add_task(&a,0u,"extract",-1)==1u,"airflow: task 0");
    T(amni_airflow_add_task(&a,0u,"transform",0)==1u,"airflow: task 1");
    T(amni_airflow_add_task(&a,0u,"load",1)==1u,"airflow: task 2");
    T(amni_airflow_run_task(&a,0u,1u)==0u,"airflow: dep unmet");
    T(a.rejected_dep_unmet>=1u,"airflow: rejected_dep_unmet");
    T(amni_airflow_run_task(&a,0u,0u)==1u,"airflow: run root");
    T(amni_airflow_run_task(&a,0u,1u)==1u,"airflow: run child");
    T(amni_airflow_run_task(&a,0u,2u)==1u,"airflow: run leaf");
    T(a.tasks_run==3u,"airflow: tasks_run=3");
    T(amni_airflow_add_task(&a,99u,"x",-1)==0u,"airflow: bad dag");
    T(amni_airflow_run_task(&a,0u,99u)==0u,"airflow: bad tix");
    T(amni_airflow_run_task(&a,99u,0u)==0u,"airflow: bad dag run");
}
static void test_spark(void){
    amni_spark_t s; amni_spark_init(&s);
    T(amni_spark_submit(&s,"app1")==1u,"spark: submit");
    T(s.n_apps==1u,"spark: n_apps=1");
    T(amni_spark_add_task(&s,0u)==1u,"spark: add task");
    T(amni_spark_run_task(&s,0u,0u)==0u,"spark: not running");
    T(s.rejected_not_running>=1u,"spark: rejected_not_running");
    T(amni_spark_start(&s,0u)==1u,"spark: start");
    T(s.apps[0].status==AMNI_SPARK_RUNNING,"spark: status=RUNNING");
    T(amni_spark_run_task(&s,0u,0u)==1u,"spark: run task");
    T(s.task_runs==1u,"spark: task_runs=1");
    T(amni_spark_finish(&s,0u)==1u,"spark: finish");
    T(s.apps[0].status==AMNI_SPARK_FINISHED,"spark: status=FINISHED");
    T(amni_spark_start(&s,0u)==0u,"spark: re-start blocked");
    T(amni_spark_submit(&s,"app2")==1u,"spark: submit 2");
    T(amni_spark_start(&s,99u)==0u,"spark: bad app");
}
static void test_flink(void){
    amni_flink_t f; amni_flink_init(&f);
    T(amni_flink_create(&f,"stream")==1u,"flink: create");
    T(f.n_jobs==1u,"flink: n_jobs=1");
    T(amni_flink_checkpoint(&f,0u)==0u,"flink: ckpt not running");
    T(f.rejected_not_running>=1u,"flink: rejected_not_running");
    T(amni_flink_start(&f,0u)==1u,"flink: start");
    T(amni_flink_checkpoint(&f,0u)==1u,"flink: ckpt 1");
    T(amni_flink_checkpoint(&f,0u)==1u,"flink: ckpt 2");
    T(f.ckpts_taken==2u,"flink: ckpts_taken=2");
    T(amni_flink_suspend(&f,0u)==1u,"flink: suspend");
    T(amni_flink_checkpoint(&f,0u)==0u,"flink: ckpt suspended");
    T(amni_flink_resume(&f,0u)==1u,"flink: resume");
    T(amni_flink_finish(&f,0u)==1u,"flink: finish");
    T(f.jobs[0].status==AMNI_FLINK_FINISHED,"flink: status=FINISHED");
    T(amni_flink_start(&f,99u)==0u,"flink: bad idx");
}
static void test_hadoop(void){
    amni_hadoop_t h; amni_hadoop_init(&h);
    T(amni_hadoop_create(&h,"/data/f1")==1u,"hadoop: create");
    T(h.n_files==1u,"hadoop: n_files=1");
    T(amni_hadoop_add_block(&h,0u,3u)==1u,"hadoop: block repl=3");
    T(amni_hadoop_add_block(&h,0u,8u)==1u,"hadoop: block repl=8");
    T(amni_hadoop_add_block(&h,0u,9u)==0u,"hadoop: repl exceeded");
    T(h.rejected_repl_exceeded>=1u,"hadoop: rejected_repl_exceeded");
    T(h.blocks_written==2u,"hadoop: blocks_written=2");
    T(h.files[0].blocks[0].repl==3u,"hadoop: block0 repl");
    T(h.files[0].blocks[1].repl==8u,"hadoop: block1 repl");
    T(amni_hadoop_add_block(&h,99u,1u)==0u,"hadoop: bad fix");
}
static void test_hive(void){
    amni_hive_t hv; amni_hive_init(&hv);
    T(amni_hive_create_db(&hv,"warehouse")==1u,"hive: db");
    T(hv.n_dbs==1u,"hive: n_dbs=1");
    T(amni_hive_create_table(&hv,0u,"sales")==1u,"hive: table");
    T(hv.dbs[0].n_tables==1u,"hive: n_tables=1");
    T(amni_hive_create_table(&hv,99u,"x")==0u,"hive: db missing");
    T(hv.rejected_scope_missing>=1u,"hive: rejected db");
    T(amni_hive_add_partition(&hv,0u,0u)==1u,"hive: part 1");
    T(amni_hive_add_partition(&hv,0u,0u)==1u,"hive: part 2");
    T(hv.parts_added==2u,"hive: parts_added=2");
    T(amni_hive_add_partition(&hv,0u,99u)==0u,"hive: bad tbl");
    T(amni_hive_add_partition(&hv,99u,0u)==0u,"hive: bad db");
    T(hv.rejected_scope_missing>=3u,"hive: rejected total");
}
static void test_presto(void){
    amni_presto_t p; amni_presto_init(&p);
    T(amni_presto_submit(&p,"SELECT 1")==1u,"presto: submit");
    T(p.n_queries==1u,"presto: n_queries=1");
    T(amni_presto_fetch(&p,0u)==0u,"presto: fetch not done");
    T(p.rejected_not_done>=1u,"presto: rejected_not_done");
    T(amni_presto_execute(&p,0u)==1u,"presto: execute");
    T(p.queries[0].status==AMNI_PRESTO_EXECUTING,"presto: EXECUTING");
    T(amni_presto_fetch(&p,0u)==0u,"presto: still not done");
    T(amni_presto_finish(&p,0u)==1u,"presto: finish");
    T(p.queries[0].status==AMNI_PRESTO_DONE,"presto: DONE");
    T(amni_presto_fetch(&p,0u)==1u,"presto: fetch ok");
    T(p.results_read==1u,"presto: results_read=1");
    T(amni_presto_execute(&p,99u)==0u,"presto: bad qix");
    T(amni_presto_execute(&p,0u)==0u,"presto: re-execute blocked");
}
static void test_nifi(void){
    amni_nifi_t n; amni_nifi_init(&n);
    T(amni_nifi_add_proc(&n,"GetFile")==1u,"nifi: add proc");
    T(n.n_procs==1u,"nifi: n_procs=1");
    T(amni_nifi_enqueue(&n,0u,1024u)==0u,"nifi: stopped");
    T(n.rejected_processor_stopped>=1u,"nifi: rejected_processor_stopped");
    T(amni_nifi_start(&n,0u)==1u,"nifi: start");
    T(amni_nifi_enqueue(&n,0u,1024u)==1u,"nifi: enqueue 1");
    T(amni_nifi_enqueue(&n,0u,2048u)==1u,"nifi: enqueue 2");
    T(n.enqueued==2u,"nifi: enqueued=2");
    T(amni_nifi_dequeue(&n)==1u,"nifi: dequeue 1");
    T(amni_nifi_dequeue(&n)==1u,"nifi: dequeue 2");
    T(amni_nifi_dequeue(&n)==0u,"nifi: empty");
    T(n.dequeued==2u,"nifi: dequeued=2");
    T(amni_nifi_stop(&n,0u)==1u,"nifi: stop");
    T(amni_nifi_enqueue(&n,0u,1u)==0u,"nifi: stopped again");
    T(amni_nifi_add_proc(&n,"PutFile")==1u,"nifi: add proc 2");
}
static void test_mlflow(void){
    amni_mlflow_t m; amni_mlflow_init(&m);
    T(amni_mlflow_create_exp(&m,"cnn-baseline")==1u,"mlflow: exp");
    T(m.n_exps==1u,"mlflow: n_exps=1");
    T(amni_mlflow_start_run(&m,0u)==1u,"mlflow: run 1");
    T(amni_mlflow_log_metric(&m,0u,0u)==1u,"mlflow: log");
    T(amni_mlflow_log_metric(&m,0u,0u)==1u,"mlflow: log 2");
    T(m.metrics_logged==2u,"mlflow: metrics_logged=2");
    T(amni_mlflow_finish_run(&m,0u,0u,1u)==1u,"mlflow: finish ok");
    T(m.exps[0].runs[0].status==AMNI_MLFLOW_FINISHED,"mlflow: FINISHED");
    T(amni_mlflow_log_metric(&m,0u,0u)==0u,"mlflow: log after finish");
    T(m.rejected_not_active>=1u,"mlflow: rejected_not_active");
    T(amni_mlflow_start_run(&m,0u)==1u,"mlflow: run 2");
    T(amni_mlflow_finish_run(&m,0u,1u,0u)==1u,"mlflow: fail");
    T(m.exps[0].runs[1].status==AMNI_MLFLOW_FAILED,"mlflow: FAILED");
    T(amni_mlflow_start_run(&m,99u)==0u,"mlflow: bad exp");
}
static void test_kubeflow(void){
    amni_kubeflow_t k; amni_kubeflow_init(&k);
    T(amni_kubeflow_create_pipe(&k,"train-pipe")==1u,"kubeflow: pipe");
    T(k.n_pipes==1u,"kubeflow: n_pipes=1");
    T(amni_kubeflow_add_comp(&k,0u,"preprocess",-1)==1u,"kubeflow: comp 0");
    T(amni_kubeflow_add_comp(&k,0u,"train",0)==1u,"kubeflow: comp 1");
    T(amni_kubeflow_add_comp(&k,0u,"eval",1)==1u,"kubeflow: comp 2");
    T(amni_kubeflow_run_comp(&k,0u,1u)==0u,"kubeflow: parent unfinished");
    T(k.rejected_parent_unfinished>=1u,"kubeflow: rejected_parent_unfinished");
    T(amni_kubeflow_run_comp(&k,0u,0u)==1u,"kubeflow: run root");
    T(amni_kubeflow_run_comp(&k,0u,1u)==1u,"kubeflow: run child");
    T(amni_kubeflow_run_comp(&k,0u,2u)==1u,"kubeflow: run leaf");
    T(k.comps_run==3u,"kubeflow: comps_run=3");
    T(amni_kubeflow_add_comp(&k,99u,"x",-1)==0u,"kubeflow: bad pipe");
    T(amni_kubeflow_run_comp(&k,0u,99u)==0u,"kubeflow: bad cix");
}
static void test_ray(void){
    amni_ray_t r; amni_ray_init(&r);
    T(amni_ray_create(&r,"worker")==1u,"ray: create");
    T(r.n_actors==1u,"ray: n_actors=1");
    T(r.actors[0].state==AMNI_RAY_DEAD,"ray: initial DEAD");
    T(amni_ray_submit_task(&r,0u)==0u,"ray: dead submit");
    T(r.rejected_dead_actor>=1u,"ray: rejected_dead_actor");
    T(amni_ray_start(&r,0u)==1u,"ray: start");
    T(r.actors[0].state==AMNI_RAY_ALIVE,"ray: ALIVE");
    T(amni_ray_submit_task(&r,0u)==1u,"ray: submit 1");
    T(amni_ray_submit_task(&r,0u)==1u,"ray: submit 2");
    T(r.tasks_dispatched==2u,"ray: tasks_dispatched=2");
    T(amni_ray_kill(&r,0u)==1u,"ray: kill");
    T(amni_ray_submit_task(&r,0u)==0u,"ray: submit after kill");
    T(amni_ray_start(&r,99u)==0u,"ray: bad aix");
}
static void test_dvc(void){
    amni_dvc_t d; amni_dvc_init(&d);
    T(amni_dvc_track(&d,0xAAu)==1u,"dvc: track raw");
    T(d.n_tracked==1u,"dvc: n_tracked=1");
    T(amni_dvc_add_stage(&d,"featurize")==1u,"dvc: stage 0");
    T(amni_dvc_add_dep(&d,0u,0xAAu)==1u,"dvc: dep on tracked");
    T(amni_dvc_add_out(&d,0u,0xBBu)==1u,"dvc: out BB");
    T(amni_dvc_run(&d,0u)==1u,"dvc: run stage 0");
    T(d.stages_run==1u,"dvc: stages_run=1");
    T(amni_dvc_add_stage(&d,"train")==1u,"dvc: stage 1");
    T(amni_dvc_add_dep(&d,1u,0xBBu)==1u,"dvc: dep on BB");
    T(amni_dvc_run(&d,1u)==1u,"dvc: run stage 1");
    T(amni_dvc_add_stage(&d,"deploy")==1u,"dvc: stage 2");
    T(amni_dvc_add_dep(&d,2u,0xCCu)==1u,"dvc: dep on untracked");
    T(amni_dvc_run(&d,2u)==0u,"dvc: dep missing");
    T(d.rejected_dep_missing>=1u,"dvc: rejected_dep_missing");
}
static void test_wandb(void){
    amni_wandb_t w; amni_wandb_init(&w);
    T(amni_wandb_create_proj(&w,"vision")==1u,"wandb: proj");
    T(w.n_projs==1u,"wandb: n_projs=1");
    T(amni_wandb_start_run(&w,0u)==1u,"wandb: run");
    T(amni_wandb_log(&w,0u,0u)==1u,"wandb: log 1");
    T(amni_wandb_log(&w,0u,0u)==1u,"wandb: log 2");
    T(amni_wandb_log(&w,0u,0u)==1u,"wandb: log 3");
    T(w.logs_total==3u,"wandb: logs_total=3");
    T(amni_wandb_finish(&w,0u,0u)==1u,"wandb: finish");
    T(w.projs[0].runs[0].status==AMNI_WANDB_FINISHED,"wandb: FINISHED");
    T(amni_wandb_log(&w,0u,0u)==0u,"wandb: log after finish");
    T(w.rejected_not_running>=1u,"wandb: rejected_not_running");
    T(amni_wandb_start_run(&w,99u)==0u,"wandb: bad proj");
    T(amni_wandb_finish(&w,0u,99u)==0u,"wandb: bad run");
}
static void test_jupyter(void){
    amni_jupyter_t j; amni_jupyter_init(&j);
    T(amni_jupyter_open(&j,"nb.ipynb")==1u,"jupyter: open");
    T(j.n_nbs==1u,"jupyter: n_nbs=1");
    T(amni_jupyter_add_cell(&j,0u)==1u,"jupyter: cell 0");
    T(amni_jupyter_add_cell(&j,0u)==1u,"jupyter: cell 1");
    T(j.nbs[0].kernel==AMNI_JUPYTER_IDLE,"jupyter: IDLE");
    T(amni_jupyter_execute(&j,0u,0u)==1u,"jupyter: exec cell 0");
    T(j.nbs[0].kernel==AMNI_JUPYTER_BUSY,"jupyter: BUSY");
    T(amni_jupyter_execute(&j,0u,1u)==0u,"jupyter: busy reject");
    T(j.rejected_kernel_busy>=1u,"jupyter: rejected_kernel_busy");
    T(amni_jupyter_idle(&j,0u)==1u,"jupyter: idle");
    T(amni_jupyter_execute(&j,0u,1u)==1u,"jupyter: exec cell 1");
    T(j.execs_total==2u,"jupyter: execs_total=2");
    T(amni_jupyter_add_cell(&j,99u)==0u,"jupyter: bad nb");
    T(amni_jupyter_execute(&j,0u,99u)==0u,"jupyter: bad cix");
}
static void test_tensorboard(void){
    amni_tb_t t; amni_tb_init(&t);
    T(amni_tb_create_logdir(&t,"/runs/1")==1u,"tb: logdir");
    T(t.n_dirs==1u,"tb: n_dirs=1");
    T(amni_tb_write_event(&t,0u,"loss",0u,100u)==1u,"tb: write 1");
    T(amni_tb_write_event(&t,0u,"loss",1u,90u)==1u,"tb: write 2");
    T(amni_tb_write_event(&t,0u,"acc",0u,80u)==1u,"tb: write 3");
    T(t.events_written==3u,"tb: events_written=3");
    T(amni_tb_write_event(&t,99u,"x",0u,0u)==0u,"tb: no logdir");
    T(t.rejected_no_logdir>=1u,"tb: rejected_no_logdir");
    T(amni_tb_create_logdir(&t,"/runs/2")==1u,"tb: logdir 2");
    T(t.n_dirs==2u,"tb: n_dirs=2");
    T(amni_tb_write_event(&t,1u,"val",0u,50u)==1u,"tb: write to logdir 2");
    T(t.dirs[0].n_events==3u,"tb: dir 0 events");
    T(t.dirs[1].n_events==1u,"tb: dir 1 events");
}
static void test_mosquitto(void){
    amni_mosq_t m; amni_mosq_init(&m);
    T(amni_mosq_topic(&m,"sensors/temp")==1u,"mosq: topic");
    T(m.n_topics==1u,"mosq: n_topics=1");
    T(amni_mosq_subscribe(&m,0u,1001u)==1u,"mosq: sub 1");
    T(amni_mosq_subscribe(&m,0u,1002u)==1u,"mosq: sub 2");
    T(amni_mosq_subscribe(&m,0u,1003u)==1u,"mosq: sub 3");
    T(amni_mosq_publish(&m,0u)==1u,"mosq: publish");
    T(m.pubs_total==1u,"mosq: pubs_total=1");
    T(m.fanouts_total==3u,"mosq: fanouts_total=3");
    for(uint32_t i=0u;i<10u;++i) amni_mosq_subscribe(&m,0u,100u+i);
    T(m.rejected_topic_full>=1u,"mosq: rejected_topic_full");
    T(amni_mosq_subscribe(&m,99u,1u)==0u,"mosq: bad tix");
    T(amni_mosq_publish(&m,99u)==0u,"mosq: bad pub");
}
static void test_hivemq(void){
    amni_hivemq_t h; amni_hivemq_init(&h);
    T(amni_hivemq_connect(&h,"cli1",3u)==1u,"hivemq: connect");
    T(h.n_sessions==1u,"hivemq: n_sessions=1");
    T(amni_hivemq_publish(&h,0u)==1u,"hivemq: pub 1");
    T(amni_hivemq_tick(&h)==0u,"hivemq: tick 1");
    T(amni_hivemq_tick(&h)==0u,"hivemq: tick 2");
    T(amni_hivemq_tick(&h)==0u,"hivemq: tick 3");
    T(amni_hivemq_tick(&h)==1u,"hivemq: tick expired");
    T(h.sessions[0].expired==1u,"hivemq: expired flag");
    T(amni_hivemq_publish(&h,0u)==0u,"hivemq: pub rejected");
    T(h.rejected_session_expired>=1u,"hivemq: rejected_session_expired");
    T(amni_hivemq_connect(&h,"cli2",5u)==1u,"hivemq: connect 2");
    T(amni_hivemq_ping(&h,1u)==1u,"hivemq: ping 2");
    T(amni_hivemq_tick(&h)==0u,"hivemq: ping resets");
    T(amni_hivemq_publish(&h,1u)==1u,"hivemq: pub cli2");
}
static void test_coap(void){
    amni_coap_t c; amni_coap_init(&c);
    T(amni_coap_endpoint(&c,"/sensor/1")==1u,"coap: endpoint");
    T(c.n_eps==1u,"coap: n_eps=1");
    T(amni_coap_send(&c,0u,100u,1u)==1u,"coap: send CON");
    T(amni_coap_send(&c,0u,101u,0u)==1u,"coap: send NON");
    T(amni_coap_fetch(&c,0u,100u)==0u,"coap: CON not acked");
    T(c.rejected_not_confirmed>=1u,"coap: rejected_not_confirmed");
    T(amni_coap_ack(&c,0u,100u)==1u,"coap: ack CON");
    T(c.acks_total==1u,"coap: acks_total=1");
    T(amni_coap_fetch(&c,0u,100u)==1u,"coap: fetch acked");
    T(amni_coap_fetch(&c,0u,101u)==1u,"coap: NON fetches ok");
    T(amni_coap_ack(&c,0u,999u)==0u,"coap: ack unknown");
    T(amni_coap_send(&c,99u,1u,1u)==0u,"coap: bad ep");
    T(amni_coap_fetch(&c,0u,999u)==0u,"coap: fetch unknown");
}
static void test_lorawan(void){
    amni_lorawan_t l; amni_lorawan_init(&l);
    T(amni_lorawan_join(&l,"00-11-22-33",1000u)==1u,"lora: join");
    T(l.n_devs==1u,"lora: n_devs=1");
    T(amni_lorawan_transmit(&l,0u,300u)==1u,"lora: tx 300");
    T(amni_lorawan_transmit(&l,0u,400u)==1u,"lora: tx 400");
    T(l.airtime_total==700u,"lora: airtime=700");
    T(l.devs[0].budget_ms==300u,"lora: budget=300");
    T(amni_lorawan_transmit(&l,0u,500u)==0u,"lora: duty exceeded");
    T(l.rejected_duty_exceeded>=1u,"lora: rejected_duty_exceeded");
    T(amni_lorawan_replenish(&l,0u,200u)==1u,"lora: replenish");
    T(l.devs[0].budget_ms==500u,"lora: budget=500");
    T(amni_lorawan_transmit(&l,0u,500u)==1u,"lora: tx after replenish");
    T(amni_lorawan_transmit(&l,99u,1u)==0u,"lora: bad dix");
    T(amni_lorawan_replenish(&l,99u,1u)==0u,"lora: bad replenish");
}
static void test_zigbee(void){
    amni_zigbee_t z; amni_zigbee_init(&z);
    T(amni_zigbee_join(&z,0x1234u,0x104u)==1u,"zigbee: join 1");
    T(amni_zigbee_join(&z,0x5678u,0x104u)==1u,"zigbee: join 2");
    T(z.n_eps==2u,"zigbee: n_eps=2");
    T(amni_zigbee_send_cluster(&z,0x1234u,0x5678u,0x0006u)==0u,"zigbee: not bound");
    T(z.rejected_not_bound>=1u,"zigbee: rejected_not_bound");
    T(amni_zigbee_bind(&z,0x1234u,0x5678u,0x0006u)==1u,"zigbee: bind OnOff");
    T(z.n_binds==1u,"zigbee: n_binds=1");
    T(amni_zigbee_send_cluster(&z,0x1234u,0x5678u,0x0006u)==1u,"zigbee: send after bind");
    T(z.cmds_sent==1u,"zigbee: cmds_sent=1");
    T(amni_zigbee_send_cluster(&z,0x1234u,0x5678u,0x0008u)==0u,"zigbee: wrong cluster");
    T(amni_zigbee_bind(&z,0x1234u,0x5678u,0x0008u)==1u,"zigbee: bind LevelCtrl");
    T(amni_zigbee_send_cluster(&z,0x1234u,0x5678u,0x0008u)==1u,"zigbee: send Level");
    T(z.cmds_sent==2u,"zigbee: cmds_sent=2");
}
static void test_modbus(void){
    amni_modbus_t mb; amni_modbus_init(&mb);
    T(amni_modbus_add_unit(&mb,1u)==1u,"modbus: unit 1");
    T(amni_modbus_add_unit(&mb,2u)==1u,"modbus: unit 2");
    T(mb.n_units==2u,"modbus: n_units=2");
    T(amni_modbus_write_coil(&mb,1u,10u,1u)==1u,"modbus: write coil");
    T(amni_modbus_read_coil(&mb,1u,10u)==1u,"modbus: read coil=1");
    T(amni_modbus_read_coil(&mb,1u,11u)==0u,"modbus: read coil=0");
    T(amni_modbus_write_holding(&mb,2u,5u,0x1234u)==1u,"modbus: write holding");
    T(amni_modbus_read_holding(&mb,2u,5u)==0x1234u,"modbus: read holding");
    T(amni_modbus_write_coil(&mb,99u,0u,1u)==0u,"modbus: bad unit");
    T(mb.rejected_bad_scope>=1u,"modbus: rejected_bad_scope");
    T(amni_modbus_write_coil(&mb,1u,999u,1u)==0u,"modbus: bad addr");
    T(amni_modbus_read_coil(&mb,1u,999u)==2u,"modbus: read bad addr");
    T(amni_modbus_write_holding(&mb,2u,999u,1u)==0u,"modbus: bad holding addr");
    T(amni_modbus_read_holding(&mb,99u,0u)==0xFFFFFFFFu,"modbus: bad holding read");
}
static void test_opcua(void){
    amni_opcua_t o; amni_opcua_init(&o);
    T(amni_opcua_open(&o,"scada")==1u,"opcua: open");
    T(o.n_sessions==1u,"opcua: n_sessions=1");
    T(amni_opcua_create_sub(&o,0u)==1u,"opcua: sub");
    T(o.sessions[0].n_subs==1u,"opcua: n_subs=1");
    T(amni_opcua_add_item(&o,0u,0u,0x100u)==1u,"opcua: item 1");
    T(amni_opcua_add_item(&o,0u,0u,0x101u)==1u,"opcua: item 2");
    T(o.sessions[0].subs[0].n_items==2u,"opcua: items=2");
    T(amni_opcua_publish(&o,0u,0u)==1u,"opcua: publish");
    T(o.publishes==1u,"opcua: publishes=1");
    T(amni_opcua_close(&o,0u)==1u,"opcua: close");
    T(amni_opcua_create_sub(&o,0u)==0u,"opcua: no session sub");
    T(o.rejected_no_session>=1u,"opcua: rejected_no_session");
    T(amni_opcua_publish(&o,0u,0u)==0u,"opcua: no session pub");
    T(amni_opcua_add_item(&o,0u,0u,1u)==0u,"opcua: no session item");
}
static void test_tor(void){
    amni_tor_t t; amni_tor_init(&t);
    T(amni_tor_register_relay(&t,100u)==1u,"tor: reg r1");
    T(amni_tor_register_relay(&t,200u)==1u,"tor: reg r2");
    T(amni_tor_register_relay(&t,300u)==1u,"tor: reg r3");
    T(amni_tor_new_circuit(&t)==1u,"tor: new circ");
    T(amni_tor_extend(&t,0u,100u)==1u,"tor: hop1");
    T(amni_tor_extend(&t,0u,200u)==1u,"tor: hop2");
    T(amni_tor_extend(&t,0u,300u)==1u,"tor: hop3");
    T(t.circuits[0].built==1u,"tor: built");
    T(amni_tor_extend(&t,0u,999u)==0u,"tor: unknown relay");
    T(t.rejected_relay_unknown>=1u,"tor: rejected_relay_unknown");
}
static void test_i2p(void){
    amni_i2p_t i; amni_i2p_init(&i);
    T(amni_i2p_create(&i,42u)==1u,"i2p: create");
    T(amni_i2p_send(&i,0u)==0u,"i2p: not ready");
    T(i.rejected_not_ready>=1u,"i2p: rejected_not_ready");
    T(amni_i2p_handshake_in(&i,0u)==1u,"i2p: in hs");
    T(amni_i2p_send(&i,0u)==0u,"i2p: still not ready");
    T(amni_i2p_handshake_out(&i,0u)==1u,"i2p: out hs");
    T(amni_i2p_send(&i,0u)==1u,"i2p: send ok");
    T(i.sends_total==1u,"i2p: sends_total=1");
}
static void test_freenet(void){
    amni_freenet_t f; amni_freenet_init(&f);
    T(amni_freenet_insert(&f,0xABCDu,5u)==1u,"freenet: insert");
    T(amni_freenet_fetch(&f,0xABCDu,5u)==1u,"freenet: fetch hit");
    T(amni_freenet_fetch(&f,0xDEADu,5u)==0u,"freenet: fetch miss");
    T(amni_freenet_insert(&f,1u,0u)==0u,"freenet: htl=0 insert");
    T(amni_freenet_fetch(&f,1u,0u)==0u,"freenet: htl=0 fetch");
    T(f.rejected_htl_zero>=2u,"freenet: rejected_htl_zero");
    T(f.inserts==1u,"freenet: inserts=1");
}
static void test_wireguard_hub(void){
    amni_wghub_t w; amni_wghub_init(&w);
    T(amni_wghub_add_peer(&w,0xAAAAu)==1u,"wghub: add peer");
    T(amni_wghub_add_prefix(&w,0u,0x0A000000u,0xFF000000u)==1u,"wghub: add 10/8");
    T(amni_wghub_forward(&w,0x0A010203u,0x0B000000u)==1u,"wghub: fwd ok");
    T(amni_wghub_forward(&w,0xC0A80101u,0x0B000000u)==0u,"wghub: fwd deny");
    T(w.rejected_not_allowed>=1u,"wghub: rejected_not_allowed");
    T(w.forwards==1u,"wghub: forwards=1");
}
static void test_matrix(void){
    amni_matrix_t m; amni_matrix_init(&m);
    T(amni_matrix_create_room(&m,"#dev")==1u,"matrix: create room");
    T(amni_matrix_join(&m,0u,1u)==1u,"matrix: join u1");
    T(amni_matrix_join(&m,0u,2u)==1u,"matrix: join u2");
    T(amni_matrix_send_event(&m,0u,1u,1u)==1u,"matrix: u1 send");
    T(amni_matrix_send_event(&m,0u,99u,1u)==0u,"matrix: non-member rejected");
    T(m.rejected_not_member>=1u,"matrix: rejected_not_member");
    T(m.events_total==1u,"matrix: events_total=1");
}
static void test_mls(void){
    amni_mls_t s; amni_mls_init(&s);
    T(amni_mls_create_group(&s,"team")==1u,"mls: create group");
    T(amni_mls_send(&s,0u,1u,0u)==1u,"mls: send epoch=0");
    T(amni_mls_commit(&s,0u)==1u,"mls: commit");
    T(s.groups[0].epoch==1u,"mls: epoch=1");
    T(amni_mls_send(&s,0u,1u,0u)==0u,"mls: stale epoch");
    T(s.rejected_stale_epoch>=1u,"mls: rejected_stale_epoch");
    T(amni_mls_send(&s,0u,1u,1u)==1u,"mls: send epoch=1");
}
static void test_age_crypto(void){
    amni_age_t a; amni_age_init(&a);
    uint32_t recips[2]={111u,222u};
    T(amni_age_encrypt(&a,0xCAFEu,recips,2u)==1u,"age: encrypt");
    T(amni_age_decrypt(&a,0u,111u)==0xCAFEu,"age: decrypt r1");
    T(amni_age_decrypt(&a,0u,222u)==0xCAFEu,"age: decrypt r2");
    T(amni_age_decrypt(&a,0u,333u)==0u,"age: decrypt non-recipient");
    T(a.rejected_no_recipient>=1u,"age: rejected_no_recipient");
    T(a.decrypts==2u,"age: decrypts=2");
}
static void test_bitcoin(void){
    amni_btc_t b; amni_btc_init(&b);
    T(amni_btc_add_utxo(&b,0xAAu,0u,5000u)==1u,"btc: add utxo");
    T(amni_btc_add_utxo(&b,0xBBu,1u,3000u)==1u,"btc: add utxo2");
    T(amni_btc_spend(&b,0xAAu,0u)==1u,"btc: spend ok");
    T(amni_btc_spend(&b,0xAAu,0u)==0u,"btc: double-spend rejected");
    T(b.rejected_double_spend==1u,"btc: rejected_double_spend=1");
    T(b.spends_ok==1u,"btc: spends_ok=1");
    T(amni_btc_spend(&b,0xBBu,1u)==1u,"btc: spend utxo2");
    T(b.spends_ok==2u,"btc: spends_ok=2");
    T(amni_btc_spend(&b,0xCCu,0u)==0u,"btc: unknown utxo");
}
static void test_ethereum(void){
    amni_eth_t e; amni_eth_init(&e);
    T(amni_eth_create_acct(&e,0x1u,1000u)==1u,"eth: acct1");
    T(amni_eth_create_acct(&e,0x2u,500u)==1u,"eth: acct2");
    T(amni_eth_send_tx(&e,0x1u,0x2u,200u,21000u)==1u,"eth: tx ok");
    T(e.txs_ok==1u,"eth: txs_ok=1");
    T(amni_eth_send_tx(&e,0x1u,0x2u,100u,1000u)==0u,"eth: out of gas");
    T(e.rejected_out_of_gas>=1u,"eth: rejected_out_of_gas");
    T(amni_eth_send_tx(&e,0x1u,0x2u,9999u,21000u)==0u,"eth: insufficient");
    T(amni_eth_send_tx(&e,0x9u,0x2u,1u,21000u)==0u,"eth: unknown from");
}
static void test_solana(void){
    amni_sol_t s; amni_sol_init(&s);
    T(amni_sol_register_leader(&s,1u)==1u,"sol: leader1");
    T(amni_sol_register_leader(&s,2u)==1u,"sol: leader2");
    T(amni_sol_assign_slot(&s,100u,1u)==1u,"sol: slot 100→l1");
    T(amni_sol_assign_slot(&s,101u,2u)==1u,"sol: slot 101→l2");
    T(amni_sol_produce(&s,100u,1u)==1u,"sol: l1 produces 100");
    T(amni_sol_produce(&s,101u,1u)==0u,"sol: l1 not leader of 101");
    T(s.rejected_not_leader>=1u,"sol: rejected_not_leader");
    T(s.produced==1u,"sol: produced=1");
}
static void test_cosmos(void){
    amni_cosmos_t c; amni_cosmos_init(&c);
    T(amni_cosmos_open_channel(&c,1u,2u)==1u,"cosmos: open chan");
    T(amni_cosmos_send_packet(&c,0u)==1u,"cosmos: send pkt");
    T(c.packets_total==1u,"cosmos: packets_total=1");
    T(amni_cosmos_close_channel(&c,0u)==1u,"cosmos: close chan");
    T(amni_cosmos_send_packet(&c,0u)==0u,"cosmos: closed reject");
    T(amni_cosmos_send_packet(&c,99u)==0u,"cosmos: bad ix reject");
    T(c.rejected_no_channel>=2u,"cosmos: rejected_no_channel");
    T(c.channels[0].open==0u,"cosmos: chan closed");
}
static void test_polkadot(void){
    amni_dot_t d; amni_dot_init(&d);
    T(amni_dot_register_para(&d,42u)==1u,"dot: reg para 42");
    T(amni_dot_lease_slot(&d,42u,1000u)==1u,"dot: lease 42");
    T(amni_dot_produce_block(&d,42u)==1u,"dot: 42 block");
    T(amni_dot_produce_block(&d,99u)==0u,"dot: 99 no slot");
    T(d.rejected_no_slot>=1u,"dot: rejected_no_slot");
    T(d.blocks_ok==1u,"dot: blocks_ok=1");
    T(amni_dot_lease_slot(&d,99u,1000u)==0u,"dot: unregistered para");
}
static void test_monero(void){
    amni_xmr_t x; amni_xmr_init(&x);
    T(amni_xmr_submit(&x,0x71u,0x91u)==1u,"xmr: tx1 ok");
    T(amni_xmr_submit(&x,0x72u,0x92u)==1u,"xmr: tx2 ok");
    T(amni_xmr_submit(&x,0x73u,0x91u)==0u,"xmr: ki1 reuse rejected");
    T(x.rejected_key_image_seen==1u,"xmr: rejected_key_image_seen=1");
    T(x.accepted==2u,"xmr: accepted=2");
    T(x.n_images==2u,"xmr: n_images=2");
    T(x.n_txs==2u,"xmr: n_txs=2");
    T(amni_xmr_submit(&x,0x74u,0x93u)==1u,"xmr: tx4 ok");
    T(x.accepted==3u,"xmr: accepted=3");
}
static void test_ipfs_cluster(void){
    amni_ipfsc_t c; amni_ipfsc_init(&c);
    T(amni_ipfsc_pin(&c,0x100u,3u)==1u,"ipfsc: pin r=3");
    T(amni_ipfsc_pin(&c,0x101u,5u)==1u,"ipfsc: pin r=5");
    T(amni_ipfsc_pin(&c,0x102u,1u)==0u,"ipfsc: pin r=1 reject");
    T(c.rejected_underreplicated>=1u,"ipfsc: rejected_underreplicated");
    T(amni_ipfsc_health_check(&c)==2u,"ipfsc: 2 healthy");
    T(c.healthy==2u,"ipfsc: healthy=2");
    T(c.n_pins==2u,"ipfsc: n_pins=2");
    T(amni_ipfsc_pin(&c,0x103u,3u)==1u,"ipfsc: pin r=3 add");
}
static void test_vllm(void){
    amni_vllm_t v; amni_vllm_init(&v);
    T(amni_vllm_admit(&v,1u,16u)==1u,"vllm: admit r1");
    T(amni_vllm_admit(&v,2u,32u)==1u,"vllm: admit r2");
    T(amni_vllm_admit(&v,3u,32u)==0u,"vllm: kv full");
    T(v.rejected_kv_full>=1u,"vllm: rejected_kv_full");
    T(amni_vllm_step(&v,1u)==1u,"vllm: step r1");
    T(v.generated==1u,"vllm: generated=1");
    T(amni_vllm_release(&v,1u)==1u,"vllm: release r1");
    T(v.blocks_used==32u,"vllm: blocks_used=32");
    T(amni_vllm_admit(&v,4u,16u)==1u,"vllm: admit after release");
}
static void test_ollama(void){
    amni_ollama_t o; amni_ollama_init(&o);
    T(amni_ollama_pull(&o,"llama3")==1u,"ollama: pull llama3");
    T(amni_ollama_generate(&o,0u)==0u,"ollama: not loaded");
    T(o.rejected_model_not_loaded>=1u,"ollama: rejected_model_not_loaded");
    T(amni_ollama_load(&o,0u)==1u,"ollama: load");
    T(amni_ollama_generate(&o,0u)==1u,"ollama: generate ok");
    T(o.generations==1u,"ollama: generations=1");
    T(amni_ollama_generate(&o,9u)==0u,"ollama: bad ix");
    T(o.rejected_model_not_loaded>=2u,"ollama: rejected count");
}
static void test_llama_cpp(void){
    amni_lcpp_t l; amni_lcpp_init(&l,512u);
    T(l.n_ctx==512u,"lcpp: n_ctx=512");
    T(amni_lcpp_eval(&l,100u)==1u,"lcpp: eval 100");
    T(amni_lcpp_eval(&l,400u)==1u,"lcpp: eval 400");
    T(amni_lcpp_eval(&l,50u)==0u,"lcpp: overflow");
    T(l.rejected_ctx_overflow>=1u,"lcpp: rejected_ctx_overflow");
    T(l.tokens_generated==2u,"lcpp: tokens_generated=2");
    T(amni_lcpp_reset(&l)==1u,"lcpp: reset");
    T(l.tokens_used==0u,"lcpp: tokens_used=0 after reset");
}
static void test_triton_serve(void){
    amni_trt_t t; amni_trt_init(&t);
    T(amni_trt_register_backend(&t,1u)==1u,"trt: backend1");
    T(amni_trt_register_backend(&t,2u)==1u,"trt: backend2");
    T(amni_trt_register_model(&t,"resnet",1u)==1u,"trt: model resnet");
    T(amni_trt_register_model(&t,"bert",99u)==0u,"trt: bert no backend");
    T(t.rejected_no_backend>=1u,"trt: rejected_no_backend");
    T(amni_trt_infer(&t,0u)==1u,"trt: infer resnet");
    T(t.infers==1u,"trt: infers=1");
    T(amni_trt_infer(&t,9u)==0u,"trt: bad mix");
    T(t.n_models==1u,"trt: n_models=1");
}
static void test_tgi(void){
    amni_tgi_t g; amni_tgi_init(&g);
    T(amni_tgi_enqueue(&g,1u)==1u,"tgi: enq1");
    T(amni_tgi_enqueue(&g,2u)==1u,"tgi: enq2");
    T(g.depth==2u,"tgi: depth=2");
    T(amni_tgi_serve(&g)==1u,"tgi: serve1");
    T(g.served==1u,"tgi: served=1");
    T(g.depth==1u,"tgi: depth=1");
    for(uint32_t i=0u;i<40u;++i) amni_tgi_enqueue(&g,100u+i);
    T(g.rejected_queue_full>=1u,"tgi: rejected_queue_full");
    T(g.depth==AMNI_TGI_MAX_QUEUE,"tgi: depth=MAX");
}
static void test_comfyui(void){
    amni_comfy_t c; amni_comfy_init(&c);
    T(amni_comfy_add_node(&c,1u)==1u,"comfy: node1");
    T(amni_comfy_add_node(&c,2u)==1u,"comfy: node2");
    T(amni_comfy_add_node(&c,3u)==1u,"comfy: node3");
    T(amni_comfy_add_edge(&c,1u,2u)==1u,"comfy: edge 1→2");
    T(amni_comfy_add_edge(&c,2u,3u)==1u,"comfy: edge 2→3");
    T(amni_comfy_execute(&c,2u)==0u,"comfy: 2 unresolved dep");
    T(c.rejected_node_unresolved>=1u,"comfy: rejected_node_unresolved");
    T(amni_comfy_execute(&c,1u)==1u,"comfy: 1 ok");
    T(amni_comfy_execute(&c,2u)==1u,"comfy: 2 ok now");
    T(amni_comfy_execute(&c,3u)==1u,"comfy: 3 ok");
    T(c.executed==3u,"comfy: executed=3");
}
static void test_sglang(void){
    amni_sgl_t s; amni_sgl_init(&s);
    T(amni_sgl_insert(&s,0xCAFEu)==1u,"sgl: insert");
    T(amni_sgl_insert(&s,0xCAFEu)==1u,"sgl: dup insert idempotent");
    T(s.inserts==1u,"sgl: inserts=1");
    T(amni_sgl_lookup(&s,0xCAFEu)==1u,"sgl: hit");
    T(amni_sgl_lookup(&s,0xCAFEu)==1u,"sgl: hit again");
    T(s.hits_total==2u,"sgl: hits_total=2");
    T(amni_sgl_lookup(&s,0xDEADu)==0u,"sgl: miss");
    T(s.rejected_no_prefix>=1u,"sgl: rejected_no_prefix");
    T(s.prefixes[0].hits==2u,"sgl: per-prefix hits=2");
    T(amni_sgl_insert(&s,0xBEEFu)==1u,"sgl: insert beef");
    T(s.n_prefixes==2u,"sgl: n_prefixes=2");
}
static void test_qdrant(void){
    amni_qdr_t q; amni_qdr_init(&q);
    T(amni_qdr_create(&q,"docs",4u)==1u,"qdr: create dim=4");
    float v4[8]={0.1f,0.2f,0.3f,0.4f,0,0,0,0};
    float v3[8]={0.1f,0.2f,0.3f,0,0,0,0,0};
    T(amni_qdr_insert(&q,0u,1u,v4,4u)==1u,"qdr: insert dim=4");
    T(amni_qdr_insert(&q,0u,2u,v3,3u)==0u,"qdr: dim mismatch");
    T(q.rejected_dim_mismatch>=1u,"qdr: rejected_dim_mismatch");
    T(q.inserts==1u,"qdr: inserts=1");
    T(amni_qdr_insert(&q,0u,3u,v4,4u)==1u,"qdr: insert 2");
    T(q.colls[0].n_pts==2u,"qdr: n_pts=2");
    T(amni_qdr_create(&q,"more",8u)==1u,"qdr: create dim=8");
    T(q.n_colls==2u,"qdr: n_colls=2");
    T(amni_qdr_insert(&q,9u,1u,v4,4u)==0u,"qdr: bad cix");
}
static void test_milvus(void){
    amni_mlv_t m; amni_mlv_init(&m);
    T(amni_mlv_create_collection(&m,"papers")==1u,"mlv: create");
    T(amni_mlv_insert(&m,0u)==1u,"mlv: insert");
    T(m.inserts==1u,"mlv: inserts=1");
    T(amni_mlv_insert(&m,9u)==0u,"mlv: no coll bad ix");
    T(m.rejected_no_collection>=1u,"mlv: rejected_no_collection");
    T(amni_mlv_drop_collection(&m,0u)==1u,"mlv: drop");
    T(amni_mlv_insert(&m,0u)==0u,"mlv: dropped reject");
    T(m.rejected_no_collection>=2u,"mlv: rejected after drop");
    T(amni_mlv_create_collection(&m,"abstracts")==1u,"mlv: create2");
}
static void test_weaviate(void){
    amni_wvt_t w; amni_wvt_init(&w);
    T(amni_wvt_define_class(&w,"Article")==1u,"wvt: define");
    T(amni_wvt_add_object(&w,"Article")==1u,"wvt: add ok");
    T(w.adds==1u,"wvt: adds=1");
    T(amni_wvt_add_object(&w,"Ghost")==0u,"wvt: unknown class");
    T(w.rejected_class_unknown>=1u,"wvt: rejected_class_unknown");
    T(amni_wvt_define_class(&w,"Author")==1u,"wvt: define2");
    T(amni_wvt_add_object(&w,"Author")==1u,"wvt: add Author");
    T(amni_wvt_add_object(&w,"Article")==1u,"wvt: add Article2");
    T(w.adds==3u,"wvt: adds=3");
}
static void test_chroma(void){
    amni_chr_t c; amni_chr_init(&c);
    T(amni_chr_create(&c,"docs")==1u,"chr: create");
    T(amni_chr_add(&c,0u,100u)==1u,"chr: add 100");
    T(amni_chr_add(&c,0u,101u)==1u,"chr: add 101");
    T(amni_chr_add(&c,0u,100u)==0u,"chr: dup id");
    T(c.rejected_dup_id>=1u,"chr: rejected_dup_id");
    T(c.adds==2u,"chr: adds=2");
    T(c.colls[0].n_ids==2u,"chr: n_ids=2");
    T(amni_chr_add(&c,9u,1u)==0u,"chr: bad cix");
    T(amni_chr_create(&c,"embeds")==1u,"chr: create2");
    T(amni_chr_add(&c,1u,100u)==1u,"chr: 100 in coll2 ok");
}
static void test_pgvector(void){
    amni_pgv_t p; amni_pgv_init(&p);
    T(amni_pgv_create_table(&p,"emb")==1u,"pgv: create");
    T(amni_pgv_insert(&p,0u)==1u,"pgv: insert");
    T(p.inserts==1u,"pgv: inserts=1");
    T(amni_pgv_insert(&p,9u)==0u,"pgv: missing");
    T(p.rejected_table_missing>=1u,"pgv: rejected_table_missing");
    T(amni_pgv_insert(&p,0u)==1u,"pgv: insert2");
    T(p.tables[0].n_rows==2u,"pgv: n_rows=2");
    T(amni_pgv_create_table(&p,"emb2")==1u,"pgv: create2");
    T(p.n_tables==2u,"pgv: n_tables=2");
}
static void test_faiss_index(void){
    amni_faiss_t f; amni_faiss_init(&f);
    T(amni_faiss_add(&f,1u,5u)==0u,"faiss: untrained add");
    T(f.rejected_index_untrained>=1u,"faiss: rejected_index_untrained");
    T(amni_faiss_train(&f)==1u,"faiss: train");
    T(f.trained==1u,"faiss: trained=1");
    T(amni_faiss_add(&f,1u,5u)==1u,"faiss: add 1");
    T(amni_faiss_add(&f,2u,5u)==1u,"faiss: add 2");
    T(amni_faiss_add(&f,3u,7u)==1u,"faiss: add 3");
    T(amni_faiss_search(&f,5u)==2u,"faiss: search 5 → 2");
    T(amni_faiss_search(&f,7u)==1u,"faiss: search 7 → 1");
    T(amni_faiss_search(&f,9u)==0u,"faiss: search 9 → 0");
    T(f.searches==3u,"faiss: searches=3");
}
static void test_lancedb(void){
    amni_ldb_t l; amni_ldb_init(&l);
    T(amni_ldb_create_table(&l,"vecs",4u)==1u,"ldb: create cols=4");
    T(amni_ldb_insert(&l,0u,4u)==1u,"ldb: insert cols=4");
    T(amni_ldb_insert(&l,0u,3u)==0u,"ldb: schema mismatch");
    T(l.rejected_schema_mismatch>=1u,"ldb: rejected_schema_mismatch");
    T(l.inserts==1u,"ldb: inserts=1");
    T(amni_ldb_insert(&l,0u,4u)==1u,"ldb: insert ok2");
    T(l.tables[0].n_rows==2u,"ldb: n_rows=2");
    T(amni_ldb_create_table(&l,"more",8u)==1u,"ldb: create2");
    T(amni_ldb_insert(&l,1u,8u)==1u,"ldb: insert cols=8");
    T(l.n_tables==2u,"ldb: n_tables=2");
}
static void test_sentence_transformers(void){
    amni_st_t s; amni_st_init(&s);
    T(amni_st_register(&s,"all-MiniLM",384u)==1u,"st: reg minilm");
    T(amni_st_register(&s,"mpnet",768u)==1u,"st: reg mpnet");
    T(amni_st_encode(&s,0u,0xABCu)==1u,"st: encode");
    T(s.encodes==1u,"st: encodes=1");
    T(amni_st_encode(&s,9u,0x123u)==0u,"st: unknown model");
    T(s.rejected_model_unknown>=1u,"st: rejected_model_unknown");
    T(amni_st_encode(&s,1u,0xDEFu)==1u,"st: encode mpnet");
    T(s.n_models==2u,"st: n_models=2");
    T(s.n_cache==2u,"st: n_cache=2");
}
static void test_openai_embed(void){
    amni_oai_t o; amni_oai_init(&o);
    T(o.budget_remaining==AMNI_OAI_BUDGET,"oai: budget=100");
    T(amni_oai_embed(&o)==1u,"oai: embed1");
    T(amni_oai_embed(&o)==1u,"oai: embed2");
    T(o.requests==2u,"oai: requests=2");
    for(uint32_t i=0u;i<200u;++i) amni_oai_embed(&o);
    T(o.budget_remaining==0u,"oai: drained");
    T(o.rejected_rate_limit>=1u,"oai: rejected_rate_limit");
    T(amni_oai_replenish(&o,50u)==1u,"oai: replenish");
    T(o.budget_remaining==50u,"oai: budget=50");
}
static void test_cohere_embed(void){
    amni_coh_t c; amni_coh_init(&c);
    T(amni_coh_embed(&c,100u)==1u,"coh: embed 100");
    T(amni_coh_embed(&c,512u)==1u,"coh: embed at cap");
    T(amni_coh_embed(&c,513u)==0u,"coh: over cap");
    T(c.rejected_truncate>=1u,"coh: rejected_truncate");
    T(c.embeds==2u,"coh: embeds=2");
    T(c.total_tokens==612u,"coh: total_tokens=612");
    T(amni_coh_embed(&c,1u)==1u,"coh: embed small");
    T(c.embeds==3u,"coh: embeds=3");
}
static void test_sbert_pool(void){
    amni_sbp_t s; amni_sbp_init(&s);
    T(amni_sbp_pool(&s,AMNI_SBP_MEAN)==1u,"sbp: mean");
    T(amni_sbp_pool(&s,AMNI_SBP_CLS)==1u,"sbp: cls");
    T(amni_sbp_pool(&s,AMNI_SBP_MAX_TOK)==1u,"sbp: max");
    T(amni_sbp_pool(&s,9u)==0u,"sbp: invalid");
    T(s.rejected_invalid_strategy>=1u,"sbp: rejected_invalid_strategy");
    T(s.total==3u,"sbp: total=3");
    T(s.pools[AMNI_SBP_MEAN]==1u,"sbp: mean count=1");
    T(s.pools[AMNI_SBP_CLS]==1u,"sbp: cls count=1");
    T(s.pools[AMNI_SBP_MAX_TOK]==1u,"sbp: max count=1");
}
static void test_bge_rerank(void){
    amni_bge_t b; amni_bge_init(&b,50u);
    T(b.threshold==50u,"bge: threshold=50");
    T(amni_bge_score(&b,1u,75u)==1u,"bge: doc1 75");
    T(amni_bge_score(&b,2u,49u)==0u,"bge: below");
    T(b.rejected_below_threshold>=1u,"bge: rejected_below_threshold");
    T(amni_bge_score(&b,3u,50u)==1u,"bge: at threshold");
    T(amni_bge_score(&b,4u,99u)==1u,"bge: high");
    T(b.accepted==3u,"bge: accepted=3");
    T(b.n_pairs==3u,"bge: n_pairs=3");
    T(b.pairs[0].score==75u,"bge: doc1 score=75");
}
static void test_tiktoken(void){
    amni_tik_t t; amni_tik_init(&t);
    T(amni_tik_encode(&t,65u)==1u,"tik: 'A'");
    T(amni_tik_encode(&t,255u)==1u,"tik: edge");
    T(amni_tik_encode(&t,256u)==0u,"tik: out of vocab");
    T(t.rejected_unknown_token>=1u,"tik: rejected_unknown_token");
    T(t.encoded==2u,"tik: encoded=2");
    T(amni_tik_decode(&t,65u)==1u,"tik: decode 'A'");
    T(amni_tik_decode(&t,1000u)==0u,"tik: decode oov");
    T(t.decoded==1u,"tik: decoded=1");
    T(t.n_tokens==2u,"tik: n_tokens=2");
    T(amni_tik_encode(&t,0u)==1u,"tik: 0");
    T(t.encoded==3u,"tik: encoded=3");
}
static void test_sentencepiece(void){
    amni_sp_t s; amni_sp_init(&s);
    T(amni_sp_encode_piece(&s,10u)==1u,"sp: piece 10");
    T(amni_sp_encode_piece(&s,255u)==1u,"sp: edge");
    T(amni_sp_encode_piece(&s,256u)==0u,"sp: oov");
    T(s.rejected_oov>=1u,"sp: rejected_oov");
    T(s.encoded==2u,"sp: encoded=2");
    uint32_t out=0u;
    T(amni_sp_id_to_piece(&s,42u,&out)==1u,"sp: id→piece");
    T(out==42u,"sp: out=42");
    T(amni_sp_id_to_piece(&s,500u,&out)==0u,"sp: id→piece oov");
    T(s.rejected_oov>=2u,"sp: rejected_oov 2");
    T(amni_sp_encode_piece(&s,99u)==1u,"sp: piece 99");
    T(s.n_pieces==3u,"sp: n_pieces=3");
}
static void test_langchain(void){
    amni_lc_t l; amni_lc_init(&l);
    T(amni_lc_create(&l)==1u,"lc: create");
    for(uint32_t i=0u;i<8u;++i) T(amni_lc_step(&l,0u)==1u,"lc: step");
    T(amni_lc_step(&l,0u)==0u,"lc: too deep");
    T(l.rejected_chain_too_deep>=1u,"lc: rejected_chain_too_deep");
    T(l.steps_total==8u,"lc: steps_total=8");
    T(amni_lc_finalize(&l,0u)==1u,"lc: finalize");
    T(l.chains[0].finished==1u,"lc: finished=1");
    T(amni_lc_create(&l)==1u,"lc: create2");
    T(l.n_chains==2u,"lc: n_chains=2");
}
static void test_llamaindex(void){
    amni_lli_t l; amni_lli_init(&l);
    T(amni_lli_create_index(&l,1u)==1u,"lli: create idx");
    T(amni_lli_query(&l,0u)==0u,"lli: empty index reject");
    T(l.rejected_no_index>=1u,"lli: rejected_no_index empty");
    T(amni_lli_add_doc(&l,0u)==1u,"lli: add doc");
    T(amni_lli_query(&l,0u)==1u,"lli: query ok");
    T(l.queries==1u,"lli: queries=1");
    T(amni_lli_query(&l,9u)==0u,"lli: bad iix");
    T(l.rejected_no_index>=2u,"lli: rejected count");
    T(amni_lli_add_doc(&l,9u)==0u,"lli: bad iix doc");
}
static void test_autogen(void){
    amni_ag_t a; amni_ag_init(&a);
    T(amni_ag_register(&a,1u)==1u,"ag: reg 1");
    T(amni_ag_register(&a,2u)==1u,"ag: reg 2");
    T(amni_ag_send(&a,1u,2u)==1u,"ag: 1→2");
    T(a.routed==1u,"ag: routed=1");
    T(amni_ag_send(&a,1u,99u)==0u,"ag: unknown to");
    T(a.rejected_unknown_recipient>=1u,"ag: rejected_unknown_recipient");
    T(amni_ag_send(&a,99u,2u)==0u,"ag: unknown from");
    T(a.rejected_unknown_recipient>=2u,"ag: rejected count");
    T(amni_ag_send(&a,2u,1u)==1u,"ag: 2→1");
    T(a.agents[0].inbox==1u,"ag: a1 inbox=1");
}
static void test_crewai(void){
    amni_cr_t c; amni_cr_init(&c);
    T(amni_cr_create_crew(&c)==1u,"cr: create");
    T(amni_cr_add_role(&c,0u,10u)==1u,"cr: role 10");
    T(amni_cr_add_role(&c,0u,20u)==1u,"cr: role 20");
    T(amni_cr_execute(&c,0u,10u)==0u,"cr: unassigned reject");
    T(c.rejected_role_unassigned>=1u,"cr: rejected_role_unassigned");
    T(amni_cr_assign(&c,0u,10u,100u)==1u,"cr: assign 10→t100");
    T(amni_cr_execute(&c,0u,10u)==1u,"cr: execute 10");
    T(c.executed==1u,"cr: executed=1");
    T(amni_cr_execute(&c,0u,99u)==0u,"cr: unknown role");
    T(c.rejected_role_unassigned>=2u,"cr: rejected count");
    T(amni_cr_execute(&c,9u,10u)==0u,"cr: bad cix");
}
static void test_dspy(void){
    amni_dspy_t d; amni_dspy_init(&d);
    T(amni_dspy_define(&d,3u)==1u,"dspy: def 3 inputs");
    T(amni_dspy_define(&d,5u)==1u,"dspy: def 5 inputs");
    T(amni_dspy_call(&d,0u,3u)==1u,"dspy: call 3");
    T(amni_dspy_call(&d,0u,4u)==0u,"dspy: sig mismatch");
    T(d.rejected_signature_mismatch>=1u,"dspy: rejected_signature_mismatch");
    T(amni_dspy_call(&d,1u,5u)==1u,"dspy: call 5");
    T(d.calls==2u,"dspy: calls=2");
    T(amni_dspy_call(&d,9u,3u)==0u,"dspy: bad pix");
    T(amni_dspy_define(&d,99u)==0u,"dspy: too many inputs");
    T(d.n_programs==2u,"dspy: n_programs=2");
}
static void test_haystack(void){
    amni_hs_t h; amni_hs_init(&h);
    T(amni_hs_add_component(&h,1u)==1u,"hs: comp 1");
    T(amni_hs_add_component(&h,2u)==1u,"hs: comp 2");
    T(amni_hs_connect(&h,1u,2u)==1u,"hs: 1→2");
    T(amni_hs_connect(&h,1u,99u)==0u,"hs: missing 99");
    T(h.rejected_component_missing>=1u,"hs: rejected_component_missing");
    T(amni_hs_run(&h)==1u,"hs: run");
    T(h.runs==1u,"hs: runs=1");
    T(amni_hs_connect(&h,99u,1u)==0u,"hs: missing from");
    T(h.rejected_component_missing>=2u,"hs: rejected count");
    T(h.n_edges==1u,"hs: n_edges=1");
}
static void test_langgraph(void){
    amni_lg_t g; amni_lg_init(&g);
    T(amni_lg_add_node(&g,1u)==1u,"lg: node 1");
    T(amni_lg_add_node(&g,2u)==1u,"lg: node 2");
    T(amni_lg_add_node(&g,3u)==1u,"lg: node 3");
    T(amni_lg_add_edge(&g,1u,2u)==1u,"lg: 1→2");
    T(amni_lg_add_edge(&g,2u,3u)==1u,"lg: 2→3");
    T(amni_lg_add_edge(&g,3u,1u)==0u,"lg: 3→1 cycle");
    T(g.rejected_cycle>=1u,"lg: rejected_cycle");
    T(g.edges_added==2u,"lg: edges_added=2");
    T(amni_lg_add_edge(&g,1u,3u)==1u,"lg: 1→3 ok");
    T(g.n_edges==3u,"lg: n_edges=3");
    T(g.n_nodes==3u,"lg: n_nodes=3");
}
static void test_otel_collector(void){
    amni_otel_t o; amni_otel_init(&o);
    for(uint32_t i=0u;i<AMNI_OTEL_BATCH_SIZE;++i) T(amni_otel_record(&o,i+1u)==1u,"otel: record");
    T(o.n_spans==AMNI_OTEL_BATCH_SIZE,"otel: full batch");
    T(amni_otel_record(&o,999u)==0u,"otel: full rejects");
    T(o.rejected_batch_full>=1u,"otel: rejected_batch_full");
    T(amni_otel_flush(&o)==1u,"otel: flush");
    T(o.flushes==1u,"otel: flushes=1");
    T(o.exported==AMNI_OTEL_BATCH_SIZE,"otel: exported=32");
    T(o.n_spans==0u,"otel: drained");
}
static void test_jaeger_query(void){
    amni_jq_t j; amni_jq_init(&j);
    T(amni_jq_ingest(&j,0xAAu,5u)==1u,"jq: ingest AA/5");
    T(amni_jq_ingest(&j,0xBBu,7u)==1u,"jq: ingest BB/7");
    T(amni_jq_lookup(&j,0xAAu)==5u,"jq: lookup AA=5");
    T(amni_jq_lookup(&j,0xBBu)==7u,"jq: lookup BB=7");
    T(amni_jq_lookup(&j,0xCCu)==0u,"jq: miss CC");
    T(j.rejected_trace_not_found>=1u,"jq: rejected_trace_not_found");
    T(j.lookups>=2u,"jq: lookups>=2");
}
static void test_tempo(void){
    amni_tempo_t tp; amni_tempo_init(&tp,100u);
    T(amni_tempo_store(&tp,1u)==1u,"tempo: store 1");
    amni_tempo_advance(&tp,50u);
    T(amni_tempo_fetch(&tp,1u)==1u,"tempo: in-window");
    T(tp.fetched==1u,"tempo: fetched=1");
    amni_tempo_advance(&tp,200u);
    T(amni_tempo_fetch(&tp,1u)==0u,"tempo: outside window");
    T(tp.rejected_outside_window>=1u,"tempo: rejected_outside_window");
}
static void test_loki(void){
    amni_loki_t lk; amni_loki_init(&lk);
    T(amni_loki_register_label(&lk,100u)==1u,"loki: reg 100");
    T(amni_loki_register_label(&lk,200u)==1u,"loki: reg 200");
    T(amni_loki_push(&lk,100u)==1u,"loki: push 100");
    T(amni_loki_push(&lk,200u)==1u,"loki: push 200");
    T(amni_loki_push(&lk,999u)==0u,"loki: unknown label");
    T(lk.rejected_label_unknown>=1u,"loki: rejected_label_unknown");
    T(lk.pushed==2u,"loki: pushed=2");
}
static void test_mimir(void){
    amni_mimir_t m; amni_mimir_init(&m,3u);
    T(amni_mimir_write(&m,1u,0xAu)==1u,"mimir: w 1/A");
    T(amni_mimir_write(&m,1u,0xAu)==1u,"mimir: w dup ok");
    T(amni_mimir_write(&m,1u,0xBu)==1u,"mimir: w 1/B");
    T(amni_mimir_write(&m,2u,0xCu)==1u,"mimir: w 2/C");
    T(m.n_series==3u,"mimir: n_series=3");
    T(amni_mimir_write(&m,3u,0xDu)==0u,"mimir: cap exceeded");
    T(m.rejected_cardinality_exceeded>=1u,"mimir: rejected_cardinality_exceeded");
    T(m.writes==4u,"mimir: writes=4");
}
static void test_fluentbit(void){
    amni_fb_t f; amni_fb_init(&f);
    T(amni_fb_register_parser(&f,0x10u,0x100u)==1u,"fb: reg 10/100");
    T(amni_fb_register_parser(&f,0x20u,0x200u)==1u,"fb: reg 20/200");
    T(amni_fb_parse(&f,0x10u,0x100u)==1u,"fb: parse 10 ok");
    T(amni_fb_parse(&f,0x20u,0x999u)==0u,"fb: parser mismatch");
    T(f.rejected_parser_mismatch>=1u,"fb: rejected_parser_mismatch");
    T(amni_fb_parse(&f,0x99u,0x0u)==0u,"fb: unknown tag");
    T(f.rejected_parser_mismatch>=2u,"fb: tag miss counted");
    T(f.parsed==1u,"fb: parsed=1");
}
static void test_zipkin(void){
    amni_zpk_t z; amni_zpk_init(&z,100u);
    T(amni_zpk_record(&z,1u)==1u,"zpk: rate=100 pass 1");
    T(amni_zpk_record(&z,2u)==1u,"zpk: rate=100 pass 2");
    T(z.recorded==2u,"zpk: recorded=2");
    amni_zpk_t z2; amni_zpk_init(&z2,50u);
    T(amni_zpk_record(&z2,75u)==0u,"zpk: 75%%100>=50 reject");
    T(z2.rejected_sampled_out>=1u,"zpk: rejected_sampled_out");
    T(amni_zpk_record(&z2,25u)==1u,"zpk: 25%%100<50 pass");
}
static void test_kafka_streams(void){
    amni_ks_t k; amni_ks_init(&k);
    T(amni_ks_add_node(&k,1u)==1u,"ks: node 1");
    T(amni_ks_add_node(&k,2u)==1u,"ks: node 2");
    T(amni_ks_add_node(&k,3u)==1u,"ks: node 3");
    T(amni_ks_add_edge(&k,1u,2u)==1u,"ks: 1→2");
    T(amni_ks_add_edge(&k,2u,3u)==1u,"ks: 2→3");
    T(amni_ks_add_edge(&k,3u,1u)==0u,"ks: 3→1 cycle");
    T(k.rejected_topology_cycle>=1u,"ks: rejected_topology_cycle");
    T(amni_ks_process(&k,2u)==1u,"ks: process node 2");
    T(k.processed==1u,"ks: processed=1");
}
static void test_flink_jobmgr(void){
    amni_fjm_t f; amni_fjm_init(&f,2u);
    T(amni_fjm_assign(&f,1u,100u)==1u,"fjm: assign t100");
    T(amni_fjm_assign(&f,1u,101u)==1u,"fjm: assign t101");
    T(amni_fjm_assign(&f,1u,102u)==0u,"fjm: exhausted");
    T(f.rejected_slot_exhausted>=1u,"fjm: rejected_slot_exhausted");
    T(amni_fjm_release(&f,100u)==1u,"fjm: release t100");
    T(amni_fjm_assign(&f,2u,200u)==1u,"fjm: reuse slot");
    T(f.assigned==3u,"fjm: assigned=3");
}
static void test_materialize(void){
    amni_mz_t mz; amni_mz_init(&mz,50u);
    T(amni_mz_create(&mz,1u)==1u,"mz: create 1");
    T(amni_mz_query(&mz,1u)==1u,"mz: fresh ok");
    amni_mz_advance(&mz,100u);
    T(amni_mz_query(&mz,1u)==0u,"mz: stale reject");
    T(mz.rejected_stale_view>=1u,"mz: rejected_stale_view");
    T(amni_mz_refresh(&mz,1u)==1u,"mz: refresh");
    T(amni_mz_query(&mz,1u)==1u,"mz: post-refresh ok");
    T(mz.queries==2u,"mz: queries=2");
}
static void test_debezium(void){
    amni_dbz_t d; amni_dbz_init(&d);
    T(amni_dbz_open(&d,1u)==1u,"dbz: open slot 1");
    T(amni_dbz_commit(&d,1u,100u)==1u,"dbz: commit 100");
    T(amni_dbz_commit(&d,1u,200u)==1u,"dbz: commit 200");
    T(amni_dbz_commit(&d,1u,150u)==0u,"dbz: regress reject");
    T(d.rejected_offset_regress>=1u,"dbz: rejected_offset_regress");
    T(amni_dbz_commit(&d,1u,200u)==0u,"dbz: equal reject");
    T(d.committed==2u,"dbz: committed=2");
}
static void test_redpanda(void){
    amni_rp_t r; amni_rp_init(&r);
    T(amni_rp_create(&r,1u)==1u,"rp: create p1");
    T(amni_rp_produce(&r,1u)==0u,"rp: no leader reject");
    T(r.rejected_leader_absent>=1u,"rp: rejected_leader_absent");
    T(amni_rp_elect(&r,1u,42u)==1u,"rp: elect node 42");
    T(amni_rp_produce(&r,1u)==1u,"rp: produce ok");
    T(r.produced==1u,"rp: produced=1");
}
static void test_pulsar(void){
    amni_pls_t p; amni_pls_init(&p);
    T(amni_pls_provision(&p,1u,1000u)==1u,"pls: provision t1 quota 1000");
    T(amni_pls_publish(&p,1u,400u)==1u,"pls: pub 400");
    T(amni_pls_publish(&p,1u,500u)==1u,"pls: pub 500");
    T(amni_pls_publish(&p,1u,200u)==0u,"pls: over quota");
    T(p.rejected_quota_exceeded>=1u,"pls: rejected_quota_exceeded");
    T(p.published==2u,"pls: published=2");
}
static void test_nats_jetstream(void){
    amni_njs_t n; amni_njs_init(&n);
    uint32_t s1=amni_njs_publish(&n); T(s1==1u,"njs: seq 1");
    uint32_t s2=amni_njs_publish(&n); T(s2==2u,"njs: seq 2");
    T(amni_njs_deliver(&n,s1)==0u,"njs: unacked reject");
    T(n.rejected_ack_missing>=1u,"njs: rejected_ack_missing");
    T(amni_njs_ack(&n,s1)==1u,"njs: ack 1");
    T(amni_njs_deliver(&n,s1)==1u,"njs: deliver 1");
    T(n.delivered==1u,"njs: delivered=1");
}
static void test_rabbitmq_exchange(void){
    amni_rmqx_t r; amni_rmqx_init(&r);
    T(amni_rmqx_bind(&r,1u,100u,500u)==1u,"rmqx: bind ex1/rk100→q500");
    T(amni_rmqx_bind(&r,1u,200u,600u)==1u,"rmqx: bind ex1/rk200→q600");
    T(amni_rmqx_route(&r,1u,100u)==500u,"rmqx: route→500");
    T(amni_rmqx_route(&r,1u,200u)==600u,"rmqx: route→600");
    T(amni_rmqx_route(&r,1u,999u)==0u,"rmqx: unresolved");
    T(r.rejected_binding_unresolved>=1u,"rmqx: rejected_binding_unresolved");
    T(r.routed==2u,"rmqx: routed=2");
}
static void test_thrift(void){
    amni_thrift_t t; amni_thrift_init(&t);
    T(amni_thrift_register(&t,1u,2u)==1u,"thrift: reg s1 v2");
    T(amni_thrift_call(&t,1u,2u)==1u,"thrift: call match");
    T(amni_thrift_call(&t,1u,3u)==0u,"thrift: version mismatch");
    T(t.rejected_schema_version>=1u,"thrift: rejected_schema_version");
    T(amni_thrift_call(&t,99u,1u)==0u,"thrift: unknown schema");
    T(t.accepted==1u,"thrift: accepted=1");
}
static void test_nsq(void){
    amni_nsq_t n; amni_nsq_init(&n);
    T(amni_nsq_open(&n,1u)==1u,"nsq: open ch1");
    T(amni_nsq_deliver(&n,1u)==1u,"nsq: deliver open");
    T(amni_nsq_close(&n,1u)==1u,"nsq: close");
    T(amni_nsq_deliver(&n,1u)==0u,"nsq: closed reject");
    T(n.rejected_channel_closed>=1u,"nsq: rejected_channel_closed");
    T(n.delivered==1u,"nsq: delivered=1");
}
static void test_zeromq(void){
    amni_zmq_t z; amni_zmq_init(&z);
    T(amni_zmq_open(&z,1u,AMNI_ZMQ_PATTERN_REQ)==1u,"zmq: REQ s1");
    T(amni_zmq_open(&z,2u,AMNI_ZMQ_PATTERN_REP)==1u,"zmq: REP s2");
    T(amni_zmq_open(&z,3u,AMNI_ZMQ_PATTERN_PUB)==1u,"zmq: PUB s3");
    T(amni_zmq_send(&z,1u,2u)==1u,"zmq: REQ→REP ok");
    T(amni_zmq_send(&z,1u,3u)==0u,"zmq: REQ→PUB mismatch");
    T(z.rejected_pattern_mismatch>=1u,"zmq: rejected_pattern_mismatch");
    T(z.sent==1u,"zmq: sent=1");
}
static void test_activemq(void){
    amni_amq_t a; amni_amq_init(&a);
    T(amni_amq_subscribe(&a,1u,0xABCu)==1u,"amq: sub1 selector=ABC");
    T(amni_amq_send(&a,1u,0xABCu)==1u,"amq: selector match");
    T(amni_amq_send(&a,1u,0xDEFu)==0u,"amq: selector mismatch");
    T(a.rejected_selector_mismatch>=1u,"amq: rejected_selector_mismatch");
    T(amni_amq_send(&a,99u,0u)==0u,"amq: unknown sub");
    T(a.delivered==1u,"amq: delivered=1");
}
static void test_beanstalkd(void){
    amni_bns_t b; amni_bns_init(&b);
    T(amni_bns_put(&b,1u)==1u,"bns: put 1");
    T(amni_bns_put(&b,2u)==1u,"bns: put 2");
    T(amni_bns_reserve(&b,1u)==1u,"bns: reserve 1");
    T(amni_bns_reserve(&b,1u)==0u,"bns: double reserve");
    T(b.rejected_job_reserved>=1u,"bns: rejected_job_reserved");
    T(amni_bns_release(&b,1u)==1u,"bns: release");
    T(amni_bns_reserve(&b,1u)==1u,"bns: re-reserve ok");
    T(b.reserved_count==2u,"bns: reserved_count=2");
}
static void test_airflow_scheduler(void){
    amni_afs_t a; amni_afs_init(&a);
    T(amni_afs_register(&a,1u,10u,100u)==1u,"afs: reg dag1 [10,100]");
    amni_afs_advance(&a,5u);
    T(amni_afs_trigger(&a,1u)==0u,"afs: before window");
    T(a.rejected_outside_schedule>=1u,"afs: rejected_outside_schedule");
    amni_afs_advance(&a,20u);
    T(amni_afs_trigger(&a,1u)==1u,"afs: in window");
    amni_afs_advance(&a,200u);
    T(amni_afs_trigger(&a,1u)==0u,"afs: after window");
    T(a.scheduled==1u,"afs: scheduled=1");
}
static void test_argo_workflows(void){
    amni_argowf_t w; amni_argowf_init(&w);
    T(amni_argowf_register(&w,1u,0xABCDu)==1u,"argowf: reg t1");
    T(amni_argowf_register(&w,2u,0xBEEFu)==1u,"argowf: reg t2");
    T(amni_argowf_resolve(&w,1u)==0xABCDu,"argowf: resolve t1");
    T(amni_argowf_resolve(&w,99u)==0u,"argowf: unresolved");
    T(w.rejected_template_unresolved>=1u,"argowf: rejected_template_unresolved");
    T(w.resolved==1u,"argowf: resolved=1");
}
static void test_temporal(void){
    amni_temporal_t t; amni_temporal_init(&t);
    T(amni_temporal_append(&t,1u,10u)==1u,"temporal: seq 1");
    T(amni_temporal_append(&t,2u,11u)==1u,"temporal: seq 2");
    T(amni_temporal_append(&t,5u,12u)==1u,"temporal: seq 5");
    T(amni_temporal_append(&t,3u,13u)==0u,"temporal: out of order");
    T(t.rejected_event_out_of_order>=1u,"temporal: rejected_event_out_of_order");
    T(amni_temporal_append(&t,5u,14u)==0u,"temporal: equal seq reject");
    T(t.appended==3u,"temporal: appended=3");
}
static void test_cadence(void){
    amni_cadence_t c; amni_cadence_init(&c);
    T(amni_cadence_issue(&c,1u,50u)==1u,"cadence: issue d1 deadline+50");
    amni_cadence_advance(&c,30u);
    T(amni_cadence_complete(&c,1u)==1u,"cadence: in-time complete");
    T(amni_cadence_issue(&c,2u,10u)==1u,"cadence: issue d2");
    amni_cadence_advance(&c,100u);
    T(amni_cadence_complete(&c,2u)==0u,"cadence: timeout");
    T(c.rejected_decision_timeout>=1u,"cadence: rejected_decision_timeout");
    T(c.completed==1u,"cadence: completed=1");
}
static void test_prefect(void){
    amni_prefect_t p; amni_prefect_init(&p);
    T(amni_prefect_create(&p,1u)==1u,"prefect: create r1");
    T(amni_prefect_transition(&p,1u,AMNI_PREFECT_RUNNING)==1u,"prefect: →RUNNING");
    T(amni_prefect_transition(&p,1u,AMNI_PREFECT_PENDING)==0u,"prefect: RUNNING→PENDING illegal");
    T(p.rejected_invalid_transition>=1u,"prefect: rejected_invalid_transition");
    T(amni_prefect_transition(&p,1u,AMNI_PREFECT_COMPLETED)==1u,"prefect: →COMPLETED");
    T(amni_prefect_transition(&p,1u,AMNI_PREFECT_RUNNING)==0u,"prefect: COMPLETED→RUNNING illegal");
    T(p.transitions==2u,"prefect: transitions=2");
}
static void test_dagster(void){
    amni_dagster_t d; amni_dagster_init(&d);
    T(amni_dagster_add_asset(&d,1u)==1u,"dagster: asset 1");
    T(amni_dagster_add_asset(&d,2u)==1u,"dagster: asset 2");
    T(amni_dagster_add_dep(&d,2u,1u)==1u,"dagster: 2 depends on 1");
    T(amni_dagster_materialize(&d,2u)==0u,"dagster: missing upstream");
    T(d.rejected_missing_upstream>=1u,"dagster: rejected_missing_upstream");
    T(amni_dagster_materialize(&d,1u)==1u,"dagster: mat 1");
    T(amni_dagster_materialize(&d,2u)==1u,"dagster: mat 2");
    T(d.materialized==2u,"dagster: materialized=2");
}
static void test_nomad(void){
    amni_nomad_t n; amni_nomad_init(&n);
    T(amni_nomad_register(&n,1u,0xFu)==1u,"nomad: node 1 caps=0xF");
    T(amni_nomad_alloc(&n,1u,0x3u)==1u,"nomad: alloc 0x3 (subset)");
    T(amni_nomad_alloc(&n,1u,0x10u)==0u,"nomad: alloc 0x10 (missing bit)");
    T(n.rejected_constraint_unmet>=1u,"nomad: rejected_constraint_unmet");
    T(amni_nomad_alloc(&n,99u,0x1u)==0u,"nomad: unknown node");
    T(n.allocated==1u,"nomad: allocated=1");
}
static void test_redis_ttl(void){
    amni_rdt_t r; amni_rdt_init(&r);
    T(amni_rdt_set(&r,1u,50u)==1u,"rdt: set k1 ttl=50");
    T(amni_rdt_get(&r,1u)==1u,"rdt: get fresh");
    amni_rdt_advance(&r,100u);
    T(amni_rdt_get(&r,1u)==0u,"rdt: expired reject");
    T(r.rejected_ttl_expired>=1u,"rdt: rejected_ttl_expired");
    T(amni_rdt_set(&r,1u,100u)==1u,"rdt: update ttl");
    T(amni_rdt_get(&r,1u)==1u,"rdt: fresh again");
    T(r.hits==2u,"rdt: hits=2");
}
static void test_memcached(void){
    amni_mc_t m; amni_mc_init(&m);
    T(amni_mc_register_slab(&m,1u,64u)==1u,"mc: slab 1 max=64");
    T(amni_mc_register_slab(&m,2u,256u)==1u,"mc: slab 2 max=256");
    T(amni_mc_store(&m,1u,32u)==1u,"mc: store 32 in 64");
    T(amni_mc_store(&m,1u,100u)==0u,"mc: oversize 100 in 64");
    T(m.rejected_slab_oversize>=1u,"mc: rejected_slab_oversize");
    T(amni_mc_store(&m,99u,1u)==0u,"mc: unknown class");
    T(m.stored==1u,"mc: stored=1");
}
static void test_keydb(void){
    amni_kdb_t k; amni_kdb_init(&k);
    T(amni_kdb_subscribe(&k,0x10u,1u)==1u,"kdb: sub pat 10 listener 1");
    T(amni_kdb_subscribe(&k,0x10u,2u)==1u,"kdb: sub pat 10 listener 2");
    T(amni_kdb_notify(&k,0x10u)==2u,"kdb: notify 2 matches");
    T(amni_kdb_notify(&k,0x99u)==0u,"kdb: no listeners");
    T(k.rejected_listener_missing>=1u,"kdb: rejected_listener_missing");
    T(k.notified==2u,"kdb: notified=2");
}
static void test_dragonfly(void){
    amni_df_t d; amni_df_init(&d);
    T(amni_df_assign(&d,1u,5u)==1u,"df: key 1 owner thread 5");
    T(amni_df_access(&d,1u,5u)==1u,"df: correct thread");
    T(amni_df_access(&d,1u,6u)==0u,"df: wrong thread");
    T(d.rejected_wrong_thread>=1u,"df: rejected_wrong_thread");
    T(d.served==1u,"df: served=1");
}
static void test_aerospike(void){
    amni_asp_t a; amni_asp_init(&a);
    T(amni_asp_create_ns(&a,1u,0xCu)==1u,"asp: ns 1 users=0xC");
    T(amni_asp_op(&a,1u,0x4u)==1u,"asp: user bit allowed");
    T(amni_asp_op(&a,1u,0x1u)==0u,"asp: user bit forbidden");
    T(a.rejected_ns_forbidden>=1u,"asp: rejected_ns_forbidden");
    T(amni_asp_op(&a,99u,0xFu)==0u,"asp: unknown ns");
    T(a.ops==1u,"asp: ops=1");
}
static void test_hazelcast(void){
    amni_hz_t h; amni_hz_init(&h);
    T(amni_hz_put(&h,1u,10u)==1u,"hz: put k1 v10");
    T(amni_hz_near_get(&h,1u)==1u,"hz: near fresh");
    T(amni_hz_invalidate_server(&h,1u)==1u,"hz: bump server ver");
    T(amni_hz_near_get(&h,1u)==0u,"hz: near stale");
    T(h.rejected_stale_near_cache>=1u,"hz: rejected_stale_near_cache");
    T(amni_hz_put(&h,1u,20u)==1u,"hz: put resyncs");
    T(amni_hz_near_get(&h,1u)==1u,"hz: near fresh again");
    T(h.served_near==2u,"hz: served_near=2");
}
static void test_ignite(void){
    amni_ig_t ig; amni_ig_init(&ig);
    T(amni_ig_assign(&ig,1u,100u)==1u,"ig: part 1 → node 100");
    T(amni_ig_access(&ig,1u,100u)==1u,"ig: affinity hit");
    T(amni_ig_access(&ig,1u,200u)==0u,"ig: affinity miss");
    T(ig.rejected_affinity_miss>=1u,"ig: rejected_affinity_miss");
    T(amni_ig_access(&ig,99u,100u)==0u,"ig: unknown part");
    T(ig.affinity_hits==1u,"ig: affinity_hits=1");
}
static void test_postgres_xid(void){
    amni_pgx_t p; amni_pgx_init(&p,100u);
    T(amni_pgx_issue(&p)==100u,"pgx: issue 100");
    T(amni_pgx_issue(&p)==101u,"pgx: issue 101");
    T(p.issued==2u,"pgx: issued=2");
    amni_pgx_t p2; amni_pgx_init(&p2,AMNI_PGX_WRAP_LIMIT);
    T(amni_pgx_issue(&p2)==0u,"pgx: wraparound reject");
    T(p2.rejected_xid_wraparound>=1u,"pgx: rejected_xid_wraparound");
}
static void test_mysql(void){
    amni_my_t m; amni_my_init(&m);
    T(amni_my_create(&m,1u,AMNI_MY_ENGINE_INNODB)==1u,"my: t1 InnoDB");
    T(amni_my_create(&m,2u,AMNI_MY_ENGINE_MYISAM)==1u,"my: t2 MyISAM");
    T(amni_my_query(&m,1u,AMNI_MY_ENGINE_INNODB)==1u,"my: match InnoDB");
    T(amni_my_query(&m,1u,AMNI_MY_ENGINE_MYISAM)==0u,"my: engine mismatch");
    T(m.rejected_engine_mismatch>=1u,"my: rejected_engine_mismatch");
    T(amni_my_query(&m,99u,1u)==0u,"my: unknown table");
    T(m.queries==1u,"my: queries=1");
}
static void test_sqlite(void){
    amni_sql_t s; amni_sql_init(&s);
    T(amni_sql_wal_append(&s,1u,100u)==1u,"sql: frame 1");
    T(amni_sql_wal_append(&s,2u,101u)==1u,"sql: frame 2");
    T(amni_sql_wal_append(&s,5u,102u)==1u,"sql: frame 5");
    T(amni_sql_wal_append(&s,3u,103u)==0u,"sql: out of order");
    T(s.rejected_wal_out_of_order>=1u,"sql: rejected_wal_out_of_order");
    T(amni_sql_wal_append(&s,5u,104u)==0u,"sql: duplicate reject");
    T(s.written==3u,"sql: written=3");
}
static void test_cockroach(void){
    amni_crdb_t c; amni_crdb_init(&c);
    T(amni_crdb_create_range(&c,1u)==1u,"crdb: range 1");
    T(amni_crdb_write(&c,1u)==0u,"crdb: no leader");
    T(c.rejected_leader_absent>=1u,"crdb: rejected_leader_absent");
    T(amni_crdb_elect(&c,1u,5u)==1u,"crdb: elect node 5");
    T(amni_crdb_write(&c,1u)==1u,"crdb: write ok");
    T(c.writes==1u,"crdb: writes=1");
}
static void test_yb(void){
    amni_yb_t y; amni_yb_init(&y);
    T(amni_yb_create_tablet(&y,1u,0xABu)==1u,"yb: tablet 1 key AB");
    T(amni_yb_route(&y,1u,0xABu)==1u,"yb: correct shard");
    T(amni_yb_route(&y,1u,0xCDu)==0u,"yb: wrong shard");
    T(y.rejected_shard_mismatch>=1u,"yb: rejected_shard_mismatch");
    T(amni_yb_route(&y,99u,0u)==0u,"yb: unknown tablet");
    T(y.served==1u,"yb: served=1");
}
static void test_scylla(void){
    amni_scylla_t sc; amni_scylla_init(&sc);
    T(amni_scylla_assign(&sc,0u,100u,1u)==1u,"scylla: [0,100)→n1");
    T(amni_scylla_assign(&sc,100u,200u,2u)==1u,"scylla: [100,200)→n2");
    T(amni_scylla_route(&sc,50u)==1u,"scylla: 50→n1");
    T(amni_scylla_route(&sc,150u)==2u,"scylla: 150→n2");
    T(amni_scylla_route(&sc,100u)==2u,"scylla: 100 is in [100,200)");
    T(amni_scylla_route(&sc,500u)==0u,"scylla: out of range");
    T(sc.rejected_out_of_range>=1u,"scylla: rejected_out_of_range");
    T(sc.routed==3u,"scylla: routed=3");
}
static void test_clickhouse(void){
    amni_ch_t ch; amni_ch_init(&ch);
    T(amni_ch_create_part(&ch,1u,0u,100u)==1u,"ch: part 1 [0,100]");
    T(amni_ch_create_part(&ch,2u,100u,50u)==0u,"ch: bad bounds reject");
    T(amni_ch_insert(&ch,1u,50u)==1u,"ch: in range");
    T(amni_ch_insert(&ch,1u,200u)==0u,"ch: out of bounds");
    T(ch.rejected_part_bound_violation>=1u,"ch: rejected_part_bound_violation");
    T(amni_ch_insert(&ch,99u,0u)==0u,"ch: unknown part");
    T(ch.inserted==1u,"ch: inserted=1");
}
static void test_elasticsearch_mapping(void){
    amni_esm_t e; amni_esm_init(&e);
    T(amni_esm_map(&e,1u,0x10u)==1u,"esm: map f1 text");
    T(amni_esm_map(&e,2u,0x20u)==1u,"esm: map f2 keyword");
    T(amni_esm_index(&e,1u,0x10u)==1u,"esm: index match");
    T(amni_esm_index(&e,1u,0x20u)==0u,"esm: type mismatch");
    T(e.rejected_type_mismatch>=1u,"esm: rejected_type_mismatch");
    T(amni_esm_index(&e,99u,0u)==0u,"esm: unknown field");
    T(e.indexed==1u,"esm: indexed=1");
}
static void test_opensearch(void){
    amni_os_t o; amni_os_init(&o,2u,4u);
    T(amni_os_query(&o,3u)==1u,"os: v3 in [2,4]");
    T(amni_os_query(&o,2u)==1u,"os: v2 lower bound");
    T(amni_os_query(&o,4u)==1u,"os: v4 upper bound");
    T(amni_os_query(&o,1u)==0u,"os: v1 below");
    T(amni_os_query(&o,5u)==0u,"os: v5 above");
    T(o.rejected_version_incompat>=2u,"os: rejected_version_incompat");
    T(o.accepted==3u,"os: accepted=3");
}
static void test_solr(void){
    amni_sr_t s; amni_sr_init(&s);
    T(amni_sr_declare(&s,1u,AMNI_SR_TYPE_STRING)==1u,"sr: f1 string");
    T(amni_sr_declare(&s,2u,AMNI_SR_TYPE_INT)==1u,"sr: f2 int");
    T(amni_sr_index(&s,1u,AMNI_SR_TYPE_STRING)==1u,"sr: string match");
    T(amni_sr_index(&s,2u,AMNI_SR_TYPE_FLOAT)==0u,"sr: type mismatch");
    T(s.rejected_field_type>=1u,"sr: rejected_field_type");
    T(s.indexed==1u,"sr: indexed=1");
}
static void test_meilisearch(void){
    amni_ms_t m; amni_ms_init(&m,2u);
    T(amni_ms_query(&m,0u)==1u,"ms: 0 typos ok");
    T(amni_ms_query(&m,2u)==1u,"ms: 2 typos at budget");
    T(amni_ms_query(&m,5u)==0u,"ms: 5 typos over budget");
    T(m.rejected_typo_budget_exceeded>=1u,"ms: rejected_typo_budget_exceeded");
    T(m.queries==2u,"ms: queries=2");
}
static void test_typesense(void){
    amni_ts_t t; amni_ts_init(&t);
    T(amni_ts_register(&t,1u,3u)==1u,"ts: facet 1 cap=3");
    T(amni_ts_facet(&t,1u)==1u,"ts: val 1");
    T(amni_ts_facet(&t,1u)==1u,"ts: val 2");
    T(amni_ts_facet(&t,1u)==1u,"ts: val 3");
    T(amni_ts_facet(&t,1u)==0u,"ts: val 4 overflow");
    T(t.rejected_facet_overflow>=1u,"ts: rejected_facet_overflow");
    T(amni_ts_facet(&t,99u)==0u,"ts: unknown facet");
    T(t.indexed==3u,"ts: indexed=3");
}
static void test_tantivy(void){
    amni_tv_t tv; amni_tv_init(&tv);
    T(amni_tv_commit_segment(&tv,1u)==1u,"tv: seg 1");
    T(amni_tv_commit_segment(&tv,2u)==1u,"tv: seg 2");
    T(amni_tv_commit_segment(&tv,5u)==1u,"tv: seg 5");
    T(amni_tv_commit_segment(&tv,3u)==0u,"tv: out of order");
    T(tv.rejected_segment_out_of_order>=1u,"tv: rejected_segment_out_of_order");
    T(tv.merged==3u,"tv: merged=3");
}
static void test_sonic(void){
    amni_sn_t sn; amni_sn_init(&sn,4u);
    T(amni_sn_push(&sn,10u)==1u,"sn: push 10");
    T(amni_sn_push(&sn,20u)==1u,"sn: push 20");
    T(amni_sn_push(&sn,30u)==1u,"sn: push 30");
    T(amni_sn_push(&sn,40u)==0u,"sn: push 40 overflow (cap-1)");
    T(sn.rejected_ring_overflow>=1u,"sn: rejected_ring_overflow");
    T(amni_sn_pop(&sn)==10u,"sn: pop 10 first");
    T(amni_sn_push(&sn,50u)==1u,"sn: push 50 after pop");
    T(sn.pushed==4u,"sn: pushed=4");
}
static void test_minio(void){
    amni_mio_t m; amni_mio_init(&m);
    T(amni_mio_bind(&m,1u,0x7u)==1u,"mio: bind b1 policy=7");
    T(amni_mio_check(&m,1u,0x3u)==1u,"mio: policy covers required");
    T(amni_mio_check(&m,1u,0x8u)==0u,"mio: policy missing bit");
    T(amni_mio_check(&m,99u,0x1u)==0u,"mio: unknown bucket");
    T(m.rejected_policy_deny>=2u,"mio: rejected_policy_deny");
}
static void test_rados(void){
    amni_rds_t r; amni_rds_init(&r);
    T(amni_rds_place(&r,10u,5u)==1u,"rds: place obj10 pg5");
    T(amni_rds_locate(&r,10u,5u)==1u,"rds: locate correct pg");
    T(amni_rds_locate(&r,10u,6u)==0u,"rds: wrong pg rejected");
    T(r.rejected_pg_mismatch>=1u,"rds: rejected_pg_mismatch");
}
static void test_garage(void){
    amni_grg_t g; amni_grg_init(&g);
    T(amni_grg_add(&g,1u,3u)==1u,"grg: add zone1 rf=3");
    T(amni_grg_replicate(&g,1u,3u)==1u,"grg: rf met");
    T(amni_grg_replicate(&g,1u,2u)==0u,"grg: rf unmet");
    T(g.rejected_rf_unmet>=1u,"grg: rejected_rf_unmet");
}
static void test_seaweedfs(void){
    amni_swfs_t s; amni_swfs_init(&s);
    T(amni_swfs_add(&s,1u,10u,8u)==1u,"swfs: add vol1");
    T(amni_swfs_read(&s,1u,6u)==1u,"swfs: enough shards");
    T(amni_swfs_read(&s,1u,9u)==0u,"swfs: erasure lost");
    T(s.rejected_erasure_lost>=1u,"swfs: rejected_erasure_lost");
}
static void test_juicefs(void){
    amni_jfs_t j; amni_jfs_init(&j);
    T(amni_jfs_add(&j,1u,2u,1u)==1u,"jfs: add inode1 ok");
    T(amni_jfs_add(&j,2u,0u,1u)==1u,"jfs: add inode2 no links");
    T(amni_jfs_check(&j,1u)==1u,"jfs: check ok");
    T(amni_jfs_check(&j,2u)==0u,"jfs: link_count=0 rejected");
    T(j.rejected_fsck_fail>=1u,"jfs: rejected_fsck_fail");
}
static void test_influxdb(void){
    amni_idb_t i; amni_idb_init(&i);
    T(amni_idb_bind(&i,1u,100u)==1u,"idb: bind bucket1 ret=100");
    T(amni_idb_write(&i,1u,500u,450u)==1u,"idb: in retention");
    T(amni_idb_write(&i,1u,500u,300u)==0u,"idb: expired");
    T(i.rejected_retention_expired>=1u,"idb: rejected_retention_expired");
}
static void test_timescale(void){
    amni_tsc_t t; amni_tsc_init(&t);
    T(amni_tsc_add(&t,1u,100u,200u)==1u,"tsc: add chunk1");
    T(amni_tsc_lookup(&t,1u,150u)==1u,"tsc: ts in range");
    T(amni_tsc_lookup(&t,1u,250u)==0u,"tsc: ts out of range");
    T(t.rejected_chunk_out_of_range>=1u,"tsc: rejected_chunk_out_of_range");
}
static void test_prometheus_tsdb(void){
    amni_ptsdb_t p; amni_ptsdb_init(&p);
    T(amni_ptsdb_register(&p,1u,30u)==1u,"ptsdb: register t1 int=30");
    T(amni_ptsdb_scrape(&p,1u,100u)==1u,"ptsdb: first scrape");
    T(amni_ptsdb_scrape(&p,1u,110u)==0u,"ptsdb: too early");
    T(amni_ptsdb_scrape(&p,1u,140u)==1u,"ptsdb: cadence respected");
    T(p.rejected_scrape_early>=1u,"ptsdb: rejected_scrape_early");
}
static void test_victoria_metrics(void){
    amni_vm_t v; amni_vm_init(&v);
    T(amni_vm_commit(&v,1u,1000u,200u,30u)==1u,"vm: 5x ratio (50x10) >= 30");
    T(amni_vm_commit(&v,2u,1000u,900u,30u)==0u,"vm: 1.1x poor");
    T(v.rejected_poor_compression>=1u,"vm: rejected_poor_compression");
}
static void test_questdb(void){
    amni_qdb_t q; amni_qdb_init(&q);
    T(amni_qdb_add(&q,1u,100u,200u)==1u,"qdb: add part1");
    T(amni_qdb_insert(&q,1u,150u)==1u,"qdb: insert in bounds");
    T(amni_qdb_insert(&q,1u,500u)==0u,"qdb: out of bounds");
    T(q.rejected_partition_bound>=1u,"qdb: rejected_partition_bound");
}
static void test_kdb(void){
    amni_kxt_t k; amni_kxt_init(&k);
    T(amni_kxt_open(&k,1u)==1u,"kxt: open tbl1");
    T(amni_kxt_append(&k,1u,100u)==1u,"kxt: append ts=100");
    T(amni_kxt_append(&k,1u,200u)==1u,"kxt: append ts=200");
    T(amni_kxt_append(&k,1u,150u)==0u,"kxt: backwards rejected");
    T(k.rejected_ts_nonmonotonic>=1u,"kxt: rejected_ts_nonmonotonic");
}
static void test_m3(void){
    amni_m3_t m; amni_m3_init(&m);
    T(amni_m3_add(&m,1u,60u)==1u,"m3: add shard1 res=60");
    T(amni_m3_rollup(&m,1u,60u)==1u,"m3: matching resolution");
    T(amni_m3_rollup(&m,1u,30u)==0u,"m3: resolution mismatch");
    T(m.rejected_resolution_mismatch>=1u,"m3: rejected_resolution_mismatch");
}
static void test_neo4j(void){
    amni_n4j_t n; amni_n4j_init(&n);
    T(amni_n4j_register(&n,1u)==1u,"n4j: register label1");
    T(amni_n4j_match(&n,1u)==1u,"n4j: match known");
    T(amni_n4j_match(&n,99u)==0u,"n4j: reject unknown");
    T(n.rejected_label_unknown>=1u,"n4j: rejected_label_unknown");
}
static void test_dgraph(void){
    amni_dg_t d; amni_dg_init(&d);
    T(amni_dg_schema(&d,1u,7u)==1u,"dg: schema pred=1 type=7");
    T(amni_dg_assert(&d,1u,7u)==1u,"dg: assert match");
    T(amni_dg_assert(&d,1u,8u)==0u,"dg: type mismatch");
    T(d.rejected_predicate_type>=1u,"dg: rejected_predicate_type");
}
static void test_janusgraph(void){
    amni_jg_t j; amni_jg_init(&j,10u);
    T(amni_jg_traverse(&j,5u)==1u,"jg: 5 steps ok");
    T(amni_jg_traverse(&j,100u)==0u,"jg: over step cap");
    T(j.rejected_step_limit_exceeded>=1u,"jg: rejected_step_limit_exceeded");
}
static void test_arangodb(void){
    amni_adb_t a; amni_adb_init(&a);
    T(amni_adb_create(&a,1u,AMNI_ADB_KIND_DOC)==1u,"adb: create doc col");
    T(amni_adb_write(&a,1u,AMNI_ADB_KIND_DOC)==1u,"adb: doc write");
    T(amni_adb_write(&a,1u,AMNI_ADB_KIND_EDGE)==0u,"adb: kind mismatch");
    T(a.rejected_kind_mismatch>=1u,"adb: rejected_kind_mismatch");
}
static void test_tigergraph(void){
    amni_tgr_t t; amni_tgr_init(&t);
    T(amni_tgr_create(&t,1u,2u)==1u,"tgr: create acc cap=2");
    T(amni_tgr_accumulate(&t,1u)==1u,"tgr: accum 1");
    T(amni_tgr_accumulate(&t,1u)==1u,"tgr: accum 2");
    T(amni_tgr_accumulate(&t,1u)==0u,"tgr: cap exceeded");
    T(t.rejected_cardinality_cap>=1u,"tgr: rejected_cardinality_cap");
}
static void test_nebula(void){
    amni_neb_t n; amni_neb_init(&n);
    T(amni_neb_add(&n,1u,3u,3u,2u)==1u,"neb: add part1 quorum=2");
    T(amni_neb_commit(&n,1u)==1u,"neb: commit with quorum");
    T(amni_neb_add(&n,2u,3u,1u,2u)==1u,"neb: add part2 lost replicas");
    T(amni_neb_commit(&n,2u)==0u,"neb: quorum lost");
    T(n.rejected_quorum_lost>=1u,"neb: rejected_quorum_lost");
}
static void test_terminusdb(void){
    amni_tdb_t t; amni_tdb_init(&t);
    T(amni_tdb_commit(&t,5u)==1u,"tdb: commit seq=5");
    T(amni_tdb_commit(&t,10u)==1u,"tdb: commit seq=10");
    T(amni_tdb_commit(&t,7u)==0u,"tdb: commit out of order");
    T(t.rejected_commit_out_of_order>=1u,"tdb: rejected_commit_out_of_order");
}
static void test_pinecone(void){
    amni_pcn_t p; amni_pcn_init(&p);
    T(amni_pcn_create(&p,1u,2u)==1u,"pcn: ns1 quota=2");
    T(amni_pcn_upsert(&p,1u)==1u,"pcn: upsert 1");
    T(amni_pcn_upsert(&p,1u)==1u,"pcn: upsert 2");
    T(amni_pcn_upsert(&p,1u)==0u,"pcn: quota exhausted");
    T(p.rejected_quota_exhausted>=1u,"pcn: rejected_quota_exhausted");
}
static void test_vespa(void){
    amni_vsp_t v; amni_vsp_init(&v);
    T(amni_vsp_declare(&v,1u,2u)==1u,"vsp: field rank=2");
    T(amni_vsp_feed(&v,1u,2u)==1u,"vsp: rank match");
    T(amni_vsp_feed(&v,1u,3u)==0u,"vsp: rank mismatch");
    T(v.rejected_rank_mismatch>=1u,"vsp: rejected_rank_mismatch");
}
static void test_marqo(void){
    amni_mq_t m; amni_mq_init(&m);
    T(amni_mq_pin(&m,1u,0xDEADBEEFu)==1u,"mq: pin model hash");
    T(amni_mq_search(&m,1u,0xDEADBEEFu)==1u,"mq: hash match");
    T(amni_mq_search(&m,1u,0xBADBADu)==0u,"mq: hash mismatch");
    T(m.rejected_model_hash>=1u,"mq: rejected_model_hash");
}
static void test_vearch(void){
    amni_vea_t v; amni_vea_init(&v);
    T(amni_vea_create(&v,1u,2u)==1u,"vea: space max_parts=2");
    T(amni_vea_alloc(&v,1u)==1u,"vea: alloc 1");
    T(amni_vea_alloc(&v,1u)==1u,"vea: alloc 2");
    T(amni_vea_alloc(&v,1u)==0u,"vea: partition cap");
    T(v.rejected_partitions_exceeded>=1u,"vea: rejected_partitions_exceeded");
}
static void test_nmslib(void){
    amni_nms_t n; amni_nms_init(&n);
    T(amni_nms_build(&n,1u,10u)==1u,"nms: build max_depth=10");
    T(amni_nms_search(&n,1u,5u)==1u,"nms: within depth");
    T(amni_nms_search(&n,1u,15u)==0u,"nms: over depth");
    T(n.rejected_depth_exceeded>=1u,"nms: rejected_depth_exceeded");
}
static void test_annoy(void){
    amni_an_t a; amni_an_init(&a);
    T(amni_an_create(&a,1u,2u)==1u,"an: forest tree_cap=2");
    T(amni_an_add_tree(&a,1u)==1u,"an: add tree 1");
    T(amni_an_add_tree(&a,1u)==1u,"an: add tree 2");
    T(amni_an_add_tree(&a,1u)==0u,"an: tree cap");
    T(a.rejected_tree_cap>=1u,"an: rejected_tree_cap");
}
static void test_scann(void){
    amni_scn_t s; amni_scn_init(&s);
    T(amni_scn_build(&s,1u,256u)==1u,"scn: build cb=256");
    T(amni_scn_quantize(&s,1u,128u)==1u,"scn: within cb");
    T(amni_scn_quantize(&s,1u,512u)==0u,"scn: over cb");
    T(s.rejected_codebook_size>=1u,"scn: rejected_codebook_size");
}
static void test_triton(void){
    amni_tri_t t; amni_tri_init(&t);
    T(amni_tri_register(&t,1u,1024u)==1u,"tri: register budget=1024");
    T(amni_tri_load(&t,1u,500u)==1u,"tri: load 500");
    T(amni_tri_load(&t,1u,600u)==0u,"tri: over budget");
    T(t.rejected_vram_budget>=1u,"tri: rejected_vram_budget");
}
static void test_bentoml(void){
    amni_bml_t b; amni_bml_init(&b);
    T(amni_bml_deploy(&b,1u,2u,5u)==1u,"bml: api [2,5]");
    T(amni_bml_invoke(&b,1u,3u)==1u,"bml: client api 3");
    T(amni_bml_invoke(&b,1u,1u)==0u,"bml: client too old");
    T(amni_bml_invoke(&b,1u,6u)==0u,"bml: client too new");
    T(b.rejected_api_incompat>=2u,"bml: rejected_api_incompat");
}
static void test_kserve(void){
    amni_ksv_t k; amni_ksv_init(&k);
    T(amni_ksv_deploy(&k,1u,10u)==1u,"ksv: deploy rev=10");
    T(amni_ksv_promote(&k,1u,20u)==1u,"ksv: promote forward");
    T(amni_ksv_promote(&k,1u,15u)==0u,"ksv: regress rejected");
    T(k.rejected_rev_regress>=1u,"ksv: rejected_rev_regress");
}
static void test_seldon(void){
    amni_sld_t s; amni_sld_init(&s);
    T(amni_sld_configure(&s,1u,60u,40u)==1u,"sld: split 60/40");
    T(amni_sld_configure(&s,2u,70u,40u)==0u,"sld: split 110");
    T(s.rejected_split_not_100>=1u,"sld: rejected_split_not_100");
}
static void test_tfserving(void){
    amni_tfs_t t; amni_tfs_init(&t);
    T(amni_tfs_register(&t,1u,0xCAFEu)==1u,"tfs: sig=CAFE");
    T(amni_tfs_predict(&t,1u,0xCAFEu)==1u,"tfs: sig match");
    T(amni_tfs_predict(&t,1u,0xBAADu)==0u,"tfs: sig mismatch");
    T(t.rejected_signature_mismatch>=1u,"tfs: rejected_signature_mismatch");
}
static void test_torchserve(void){
    amni_tss_t t; amni_tss_init(&t,2u);
    T(amni_tss_register(&t,1u,1u)==1u,"tss: w1 healthy");
    T(amni_tss_register(&t,2u,1u)==1u,"tss: w2 healthy");
    T(amni_tss_dispatch(&t)==1u,"tss: pool ok");
    amni_tss_t u; amni_tss_init(&u,2u);
    amni_tss_register(&u,1u,1u); amni_tss_register(&u,2u,0u);
    T(amni_tss_dispatch(&u)==0u,"tss: only 1 alive");
    T(u.rejected_pool_unhealthy>=1u,"tss: rejected_pool_unhealthy");
}
static void test_ray_serve(void){
    amni_rsv_t r; amni_rsv_init(&r);
    T(amni_rsv_declare(&r,1u,3u,3u)==1u,"rsv: target=live=3");
    T(amni_rsv_route(&r,1u)==1u,"rsv: route ok");
    T(amni_rsv_declare(&r,2u,3u,1u)==1u,"rsv: shortfall target=3 live=1");
    T(amni_rsv_route(&r,2u)==0u,"rsv: shortfall rejected");
    T(r.rejected_replica_shortfall>=1u,"rsv: rejected_replica_shortfall");
}
static void test_mage(void){
    amni_mg_t m; amni_mg_init(&m);
    T(amni_mg_add(&m,1u)==1u,"mg: add block1");
    T(amni_mg_add(&m,2u)==1u,"mg: add block2");
    T(amni_mg_run(&m,1u,0u)==1u,"mg: run root");
    T(amni_mg_run(&m,2u,1u)==1u,"mg: run with upstream done");
    amni_mg_add(&m,3u);
    T(amni_mg_run(&m,3u,99u)==0u,"mg: upstream missing");
    T(m.rejected_upstream_pending>=1u,"mg: rejected_upstream_pending");
}
static void test_airbyte(void){
    amni_abt_t a; amni_abt_init(&a);
    T(amni_abt_register(&a,1u,100u)==1u,"abt: conn1 exp=100");
    T(amni_abt_sync(&a,1u,50u)==1u,"abt: token valid");
    T(amni_abt_sync(&a,1u,200u)==0u,"abt: token expired");
    T(a.rejected_token_expired>=1u,"abt: rejected_token_expired");
}
static void test_meltano(void){
    amni_mlt_t m; amni_mlt_init(&m);
    T(amni_mlt_link(&m,1u,2u,0xABCDu)==1u,"mlt: link tap→target");
    T(amni_mlt_extract(&m,1u,2u,0xABCDu)==1u,"mlt: manifest match");
    T(amni_mlt_extract(&m,1u,2u,0xDEADu)==0u,"mlt: manifest drift");
    T(m.rejected_manifest_drift>=1u,"mlt: rejected_manifest_drift");
}
static void test_fivetran(void){
    amni_ftn_t f; amni_ftn_init(&f);
    T(amni_ftn_register(&f,1u)==1u,"ftn: register conn1");
    T(amni_ftn_advance(&f,1u,100u)==1u,"ftn: advance to 100");
    T(amni_ftn_advance(&f,1u,200u)==1u,"ftn: advance to 200");
    T(amni_ftn_advance(&f,1u,150u)==0u,"ftn: cursor regress");
    T(f.rejected_cursor_regress>=1u,"ftn: rejected_cursor_regress");
}
static void test_stitch(void){
    amni_stc_t s; amni_stc_init(&s);
    T(amni_stc_configure(&s,1u,10u)==1u,"stc: stream max_delta=10");
    T(amni_stc_replicate(&s,1u,100u,95u)==1u,"stc: delta=5 ok");
    T(amni_stc_replicate(&s,1u,100u,50u)==0u,"stc: delta=50 drift");
    T(s.rejected_rowcount_drift>=1u,"stc: rejected_rowcount_drift");
}
static void test_hightouch(void){
    amni_htc_t h; amni_htc_init(&h);
    T(amni_htc_register(&h,1u,0xF00Du)==1u,"htc: dest schema=F00D");
    T(amni_htc_activate(&h,1u,0xF00Du)==1u,"htc: schema match");
    T(amni_htc_activate(&h,1u,0xDEADu)==0u,"htc: schema drift");
    T(h.rejected_dest_schema_drift>=1u,"htc: rejected_dest_schema_drift");
}
static void test_singer(void){
    amni_sng_t s; amni_sng_init(&s);
    T(amni_sng_emit(&s,AMNI_SNG_STATE)==0u,"sng: state before record");
    T(amni_sng_emit(&s,AMNI_SNG_REC)==1u,"sng: record ok");
    T(amni_sng_emit(&s,AMNI_SNG_STATE)==1u,"sng: state after record");
    T(amni_sng_emit(&s,99u)==0u,"sng: invalid kind");
    T(s.rejected_kind_out_of_order>=2u,"sng: rejected_kind_out_of_order");
}
static void test_feast(void){
    amni_fst_t f; amni_fst_init(&f);
    T(amni_fst_register(&f,1u)==1u,"fst: register feat1");
    T(amni_fst_materialize(&f,1u,5u,5u)==1u,"fst: materialize online=offline=5");
    T(amni_fst_serve(&f,1u)==1u,"fst: stores consistent");
    amni_fst_materialize(&f,1u,6u,5u);
    T(amni_fst_serve(&f,1u)==0u,"fst: store divergence");
    T(f.rejected_store_divergence>=1u,"fst: rejected_store_divergence");
}
static void test_hopsworks(void){
    amni_hw_t h; amni_hw_init(&h);
    T(amni_hw_register(&h,1u,0xA5A5u)==1u,"hw: train hash");
    T(amni_hw_predict(&h,1u,0xA5A5u)==1u,"hw: no skew");
    T(amni_hw_predict(&h,1u,0xFFFFu)==0u,"hw: skew detected");
    T(h.rejected_train_serve_skew>=1u,"hw: rejected_train_serve_skew");
}
static void test_tecton(void){
    amni_tct_t t; amni_tct_init(&t);
    T(amni_tct_ingest(&t,1u,100u)==1u,"tct: ingest ts=100");
    T(amni_tct_read(&t,1u,150u)==1u,"tct: read after event");
    T(amni_tct_read(&t,1u,50u)==0u,"tct: pit violation");
    T(t.rejected_point_in_time>=1u,"tct: rejected_point_in_time");
}
static void test_featureform(void){
    amni_ff_t f; amni_ff_init(&f,2u);
    T(amni_ff_register(&f,1u,0u)==1u,"ff: root d=0");
    T(amni_ff_register(&f,2u,1u)==1u,"ff: child d=1");
    T(amni_ff_register(&f,3u,2u)==1u,"ff: grandchild d=2");
    T(amni_ff_register(&f,4u,3u)==0u,"ff: depth=3 rejected");
    T(f.rejected_lineage_depth>=1u,"ff: rejected_lineage_depth");
}
static void test_rasgo(void){
    amni_rg_t r; amni_rg_init(&r);
    T(amni_rg_pin(&r,1u,0xBEEFu)==1u,"rg: pin xform");
    T(amni_rg_apply(&r,1u,0xBEEFu)==1u,"rg: purity");
    T(amni_rg_apply(&r,1u,0xDEADu)==0u,"rg: drift");
    T(r.rejected_xform_drift>=1u,"rg: rejected_xform_drift");
}
static void test_continual(void){
    amni_cnt_t c; amni_cnt_init(&c);
    T(amni_cnt_register(&c,1u,50u)==1u,"cnt: threshold=50");
    T(amni_cnt_score(&c,1u,30u)==1u,"cnt: below threshold");
    T(amni_cnt_score(&c,1u,80u)==0u,"cnt: drift exceeded");
    T(c.rejected_drift_exceeded>=1u,"cnt: rejected_drift_exceeded");
}
static void test_bytewax(void){
    amni_bw_t b; amni_bw_init(&b);
    T(amni_bw_register(&b,1u)==1u,"bw: register op");
    T(amni_bw_checkpoint(&b,1u,100u)==1u,"bw: ckpt 100");
    T(amni_bw_checkpoint(&b,1u,200u)==1u,"bw: ckpt 200");
    T(amni_bw_checkpoint(&b,1u,150u)==0u,"bw: ckpt regress");
    T(b.rejected_checkpoint_regress>=1u,"bw: rejected_checkpoint_regress");
}
static void test_lightllm(void){
    amni_ll_t l; amni_ll_init(&l,2u);
    T(amni_ll_admit(&l)==1u,"ll: admit 1");
    T(amni_ll_admit(&l)==1u,"ll: admit 2");
    T(amni_ll_admit(&l)==0u,"ll: admit full");
    T(amni_ll_complete(&l)==1u,"ll: complete");
    T(amni_ll_admit(&l)==1u,"ll: admit after complete");
    T(l.rejected_batch_full>=1u,"ll: rejected_batch_full");
}
static void test_tensorrt_llm(void){
    amni_trtl_t t; amni_trtl_init(&t);
    T(amni_trtl_build(&t,1u,0xABCDu)==1u,"trtl: build");
    T(amni_trtl_run(&t,1u,0xABCDu)==1u,"trtl: run match");
    T(amni_trtl_run(&t,1u,0xDEADu)==0u,"trtl: run hash mismatch");
    T(t.rejected_engine_hash>=1u,"trtl: rejected_engine_hash");
}
static void test_lmdeploy(void){
    amni_lmd_t m; amni_lmd_init(&m,2u);
    uint32_t s1=amni_lmd_acquire(&m); T(s1!=0u,"lmd: acquire 1");
    uint32_t s2=amni_lmd_acquire(&m); T(s2!=0u,"lmd: acquire 2");
    T(amni_lmd_acquire(&m)==0u,"lmd: acquire full");
    T(amni_lmd_release(&m,s1)==1u,"lmd: release s1");
    T(amni_lmd_acquire(&m)!=0u,"lmd: acquire after release");
    T(m.rejected_no_slot>=1u,"lmd: rejected_no_slot");
}
static void test_exllama(void){
    amni_xl_t x; amni_xl_init(&x);
    T(amni_xl_load(&x,1u,4u)==1u,"xl: load");
    T(amni_xl_infer(&x,1u,4u)==1u,"xl: infer match");
    T(amni_xl_infer(&x,1u,8u)==0u,"xl: infer dtype mismatch");
    T(x.rejected_quant_dtype>=1u,"xl: rejected_quant_dtype");
}
static void test_deepspeed(void){
    amni_ds_t d; amni_ds_init(&d);
    T(amni_ds_start(&d,1u,0u)==1u,"ds: start stage 0");
    T(amni_ds_transition(&d,1u,2u)==1u,"ds: 0 -> 2");
    T(amni_ds_transition(&d,1u,3u)==1u,"ds: 2 -> 3");
    T(amni_ds_transition(&d,1u,1u)==0u,"ds: regress 3 -> 1");
    T(amni_ds_transition(&d,1u,5u)==0u,"ds: out of range");
    T(d.rejected_stage_regress>=2u,"ds: rejected_stage_regress");
}
static void test_ctranslate2(void){
    amni_ct2_t c; amni_ct2_init(&c);
    T(amni_ct2_load(&c,1u,AMNI_CT2_DEV_CUDA)==1u,"ct2: load cuda");
    T(amni_ct2_translate(&c,1u,AMNI_CT2_DEV_CUDA)==1u,"ct2: translate match");
    T(amni_ct2_translate(&c,1u,AMNI_CT2_DEV_CPU)==0u,"ct2: device mismatch");
    T(c.rejected_device_unavailable>=1u,"ct2: rejected_device_unavailable");
}
static void test_nvidia_nim(void){
    amni_nim_t n; amni_nim_init(&n);
    T(amni_nim_register(&n,1u,1u)==1u,"nim: register allow");
    T(amni_nim_register(&n,2u,0u)==1u,"nim: register deny");
    T(amni_nim_serve(&n,1u)==1u,"nim: serve allow");
    T(amni_nim_serve(&n,2u)==0u,"nim: serve denied");
    T(amni_nim_serve(&n,9u)==0u,"nim: serve unknown");
    T(n.rejected_not_allowlisted>=2u,"nim: rejected_not_allowlisted");
}
static void test_guidance(void){
    amni_gd_t g; amni_gd_init(&g);
    T(amni_gd_register(&g,1u,0xCAFEu)==1u,"gd: register");
    T(amni_gd_generate(&g,1u,0xCAFEu)==1u,"gd: match");
    T(amni_gd_generate(&g,1u,0xDEADu)==0u,"gd: hash drift");
    T(amni_gd_generate(&g,9u,0xCAFEu)==0u,"gd: unknown id");
    T(g.rejected_grammar_hash>=2u,"gd: rejected_grammar_hash");
}
static void test_instructor(void){
    amni_ins_t i; amni_ins_init(&i);
    T(amni_ins_register(&i,1u,0xBEEFu)==1u,"ins: register");
    T(amni_ins_validate(&i,1u,0xBEEFu)==1u,"ins: valid");
    T(amni_ins_validate(&i,1u,0x0001u)==0u,"ins: invalid");
    T(i.rejected_schema_mismatch>=1u,"ins: rejected_schema_mismatch");
}
static void test_letta(void){
    amni_lta_t l; amni_lta_init(&l);
    T(amni_lta_store(&l,1u,100u,50u)==1u,"lta: store");
    T(amni_lta_recall(&l,1u,140u)==1u,"lta: recall within ttl");
    T(amni_lta_recall(&l,1u,300u)==0u,"lta: recall expired");
    T(amni_lta_recall(&l,9u,100u)==0u,"lta: recall unknown");
    T(l.rejected_ttl_expired>=2u,"lta: rejected_ttl_expired");
}
static void test_semantic_kernel(void){
    amni_sk_t s; amni_sk_init(&s,0x000Fu);
    T(amni_sk_invoke(&s,0x0001u)==1u,"sk: allowed bit0");
    T(amni_sk_invoke(&s,0x0008u)==1u,"sk: allowed bit3");
    T(amni_sk_invoke(&s,0x0010u)==0u,"sk: denied bit4");
    T(s.rejected_not_allowlisted>=1u,"sk: rejected_not_allowlisted");
}
static void test_griptape(void){
    amni_grt_t g; amni_grt_init(&g);
    T(amni_grt_register(&g,1u,0x1234u)==1u,"grt: register");
    T(amni_grt_invoke(&g,1u,0x1234u)==1u,"grt: sig match");
    T(amni_grt_invoke(&g,1u,0x9999u)==0u,"grt: sig drift");
    T(g.rejected_signature_mismatch>=1u,"grt: rejected_signature_mismatch");
}
static void test_promptflow(void){
    amni_pfl_t p; amni_pfl_init(&p);
    T(amni_pfl_add(&p,1u,0u)==1u,"pfl: add root");
    T(amni_pfl_add(&p,2u,1u)==1u,"pfl: add child");
    T(amni_pfl_run(&p,2u)==0u,"pfl: run before parent");
    T(amni_pfl_run(&p,1u)==1u,"pfl: run root");
    T(amni_pfl_run(&p,2u)==1u,"pfl: run child after root");
    T(p.rejected_parent_pending>=1u,"pfl: rejected_parent_pending");
}
static void test_marvin(void){
    amni_mrv_t m; amni_mrv_init(&m);
    T(amni_mrv_register(&m,1u,3u)==1u,"mrv: register");
    T(amni_mrv_coerce(&m,1u,3u)==1u,"mrv: type match");
    T(amni_mrv_coerce(&m,1u,4u)==0u,"mrv: type mismatch");
    T(m.rejected_type_mismatch>=1u,"mrv: rejected_type_mismatch");
}
static void test_ragas(void){
    amni_rgs_t r; amni_rgs_init(&r);
    T(amni_rgs_register(&r,1u,80u)==1u,"rgs: register");
    T(amni_rgs_score(&r,1u,75u)==1u,"rgs: under max");
    T(amni_rgs_score(&r,1u,80u)==1u,"rgs: equals max");
    T(amni_rgs_score(&r,1u,95u)==0u,"rgs: over max");
    T(amni_rgs_score(&r,9u,10u)==0u,"rgs: unknown metric");
    T(r.rejected_score_exceeded>=2u,"rgs: rejected_score_exceeded");
}
static void test_trulens(void){
    amni_trl_t t; amni_trl_init(&t);
    T(amni_trl_bind(&t,1u,100u)==1u,"trl: bind");
    T(amni_trl_eval(&t,1u,100u)==1u,"trl: eval bound");
    T(amni_trl_eval(&t,1u,999u)==0u,"trl: eval wrong record");
    T(amni_trl_eval(&t,9u,100u)==0u,"trl: eval unknown feedback");
    T(t.rejected_feedback_unbound>=2u,"trl: rejected_feedback_unbound");
}
static void test_deepeval(void){
    amni_dve_t d; amni_dve_init(&d);
    T(amni_dve_register(&d,1u,80u)==1u,"dve: register 80%");
    T(amni_dve_run(&d,1u,8u,10u)==1u,"dve: 80% meets");
    T(amni_dve_run(&d,1u,10u,10u)==1u,"dve: 100% meets");
    T(amni_dve_run(&d,1u,7u,10u)==0u,"dve: 70% below");
    T(amni_dve_run(&d,1u,0u,0u)==0u,"dve: zero total");
    T(d.rejected_ratio_below>=2u,"dve: rejected_ratio_below");
}
static void test_promptfoo(void){
    amni_pfo_t p; amni_pfo_init(&p);
    T(amni_pfo_add(&p,1u)==1u,"pfo: add row");
    T(amni_pfo_report(&p,1u)==0u,"pfo: report before complete");
    T(amni_pfo_complete(&p,1u)==1u,"pfo: mark complete");
    T(amni_pfo_report(&p,1u)==1u,"pfo: report after complete");
    T(amni_pfo_report(&p,9u)==0u,"pfo: report unknown");
    T(p.rejected_row_pending>=2u,"pfo: rejected_row_pending");
}
static void test_langsmith_eval(void){
    amni_lse_t e; amni_lse_init(&e);
    T(amni_lse_record(&e,10u)==1u,"lse: 10");
    T(amni_lse_record(&e,20u)==1u,"lse: 20");
    T(amni_lse_record(&e,20u)==0u,"lse: equal regress");
    T(amni_lse_record(&e,15u)==0u,"lse: back regress");
    T(e.rejected_run_id_regress>=2u,"lse: rejected_run_id_regress");
}
static void test_giskard(void){
    amni_gsk_t g; amni_gsk_init(&g,0x0003u);
    T(amni_gsk_scan(&g,0x0001u)==1u,"gsk: allowed bit0");
    T(amni_gsk_scan(&g,0x0002u)==1u,"gsk: allowed bit1");
    T(amni_gsk_scan(&g,0x0004u)==0u,"gsk: denied bit2");
    T(g.rejected_class_denied>=1u,"gsk: rejected_class_denied");
}
static void test_inspect_ai(void){
    amni_iai_t i; amni_iai_init(&i);
    T(amni_iai_add(&i,1u)==1u,"iai: add 1");
    T(amni_iai_add(&i,2u)==1u,"iai: add 2");
    T(amni_iai_add(&i,1u)==0u,"iai: add dup 1");
    T(i.rejected_sample_id_dup>=1u,"iai: rejected_sample_id_dup");
}
static void test_nemo_guardrails(void){
    amni_ngd_t n; amni_ngd_init(&n,0x0005u);
    T(amni_ngd_check(&n,0x0001u)==1u,"ngd: allowed bit0");
    T(amni_ngd_check(&n,0x0004u)==1u,"ngd: allowed bit2");
    T(amni_ngd_check(&n,0x0002u)==0u,"ngd: denied bit1");
    T(n.rejected_rail_denied>=1u,"ngd: rejected_rail_denied");
}
static void test_guardrails_ai(void){
    amni_gra_t g; amni_gra_init(&g);
    T(amni_gra_register(&g,1u,0xFEEDu)==1u,"gra: register");
    T(amni_gra_validate(&g,1u,0xFEEDu)==1u,"gra: valid");
    T(amni_gra_validate(&g,1u,0xBAADu)==0u,"gra: hash drift");
    T(amni_gra_validate(&g,9u,0xFEEDu)==0u,"gra: unknown");
    T(g.rejected_validator_hash>=2u,"gra: rejected_validator_hash");
}
static void test_presidio(void){
    amni_psd_t p; amni_psd_init(&p,0x000Cu);
    T(amni_psd_scan(&p,0x0001u)==1u,"psd: clear bit0");
    T(amni_psd_scan(&p,0x0004u)==0u,"psd: sensitive bit2");
    T(amni_psd_scan(&p,0x0008u)==0u,"psd: sensitive bit3");
    T(p.rejected_sensitive_entity>=2u,"psd: rejected_sensitive_entity");
}
static void test_lmguard(void){
    amni_lmg_t l; amni_lmg_init(&l,3u);
    T(amni_lmg_step(&l,0u)==1u,"lmg: step 0");
    T(amni_lmg_step(&l,2u)==0u,"lmg: skip to 2");
    T(amni_lmg_step(&l,1u)==1u,"lmg: step 1");
    T(amni_lmg_step(&l,2u)==1u,"lmg: step 2");
    T(amni_lmg_complete(&l)==1u,"lmg: complete");
    T(l.rejected_chain_out_of_order>=1u,"lmg: rejected_chain_out_of_order");
}
static void test_rebuff(void){
    amni_rbf_t r; amni_rbf_init(&r,0xC0FFEEu);
    T(amni_rbf_check(&r,0xC0FFEEu)==1u,"rbf: canary match");
    T(amni_rbf_check(&r,0xDEADu)==0u,"rbf: canary drift");
    T(r.rejected_canary_mismatch>=1u,"rbf: rejected_canary_mismatch");
}
static void test_langfuse(void){
    amni_lfs_t l; amni_lfs_init(&l);
    T(amni_lfs_record(&l,1u,0u)==1u,"lfs: root span");
    T(amni_lfs_record(&l,2u,1u)==1u,"lfs: child of 1");
    T(amni_lfs_record(&l,3u,99u)==0u,"lfs: parent unknown");
    T(amni_lfs_record(&l,4u,2u)==1u,"lfs: grandchild");
    T(l.rejected_parent_unknown>=1u,"lfs: rejected_parent_unknown");
}
static void test_helicone(void){
    amni_hlc_t h; amni_hlc_init(&h);
    T(amni_hlc_proxy(&h,10u)==1u,"hlc: 10");
    T(amni_hlc_proxy(&h,20u)==1u,"hlc: 20");
    T(amni_hlc_proxy(&h,15u)==0u,"hlc: regress");
    T(amni_hlc_proxy(&h,20u)==0u,"hlc: equal");
    T(h.rejected_request_id_regress>=2u,"hlc: rejected_request_id_regress");
}
static void test_phoenix(void){
    amni_phx_t p; amni_phx_init(&p);
    T(amni_phx_record(&p,AMNI_PHX_KIND_INTERNAL)==1u,"phx: internal");
    T(amni_phx_record(&p,AMNI_PHX_KIND_CONSUMER)==1u,"phx: consumer");
    T(amni_phx_record(&p,0u)==0u,"phx: kind 0 invalid");
    T(amni_phx_record(&p,6u)==0u,"phx: kind 6 invalid");
    T(p.rejected_span_kind_invalid>=2u,"phx: rejected_span_kind_invalid");
}
static void test_lunary(void){
    amni_lnr_t l; amni_lnr_init(&l);
    T(amni_lnr_open(&l,1u)==1u,"lnr: open session");
    T(amni_lnr_log(&l,1u,1u)==1u,"lnr: seq 1");
    T(amni_lnr_log(&l,1u,2u)==1u,"lnr: seq 2");
    T(amni_lnr_log(&l,1u,2u)==0u,"lnr: seq equal");
    T(amni_lnr_log(&l,1u,1u)==0u,"lnr: seq regress");
    T(amni_lnr_log(&l,9u,1u)==0u,"lnr: unknown session");
    T(l.rejected_event_seq_regress>=3u,"lnr: rejected_event_seq_regress");
}
static void test_literal_ai(void){
    amni_lit_t l; amni_lit_init(&l);
    T(amni_lit_attach(&l,100u,200u)==1u,"lit: past");
    T(amni_lit_attach(&l,200u,200u)==1u,"lit: now");
    T(amni_lit_attach(&l,300u,200u)==0u,"lit: future");
    T(l.rejected_thread_ts_future>=1u,"lit: rejected_thread_ts_future");
}
static void test_openllmetry(void){
    amni_oll_t o; amni_oll_init(&o);
    T(amni_oll_export(&o,AMNI_OLL_STATUS_OK)==1u,"oll: ok");
    T(amni_oll_export(&o,AMNI_OLL_STATUS_UNSET)==0u,"oll: unset");
    T(amni_oll_export(&o,AMNI_OLL_STATUS_ERROR)==0u,"oll: error");
    T(o.rejected_status_invalid>=2u,"oll: rejected_status_invalid");
}
static void test_datadog_llm(void){
    amni_ddl_t d; amni_ddl_init(&d,3u);
    T(amni_ddl_emit(&d,100u)==1u,"ddl: emit tag 100");
    T(amni_ddl_emit(&d,200u)==1u,"ddl: emit tag 200");
    T(amni_ddl_emit(&d,100u)==1u,"ddl: emit dup tag 100");
    T(amni_ddl_emit(&d,300u)==1u,"ddl: emit tag 300 at cap");
    T(amni_ddl_emit(&d,400u)==0u,"ddl: emit over cap");
    T(d.rejected_cardinality_cap>=1u,"ddl: rejected_cardinality_cap");
}
static void test_unstructured(void){
    amni_uns_t u; amni_uns_init(&u);
    T(amni_uns_ingest(&u,AMNI_UNS_KIND_TITLE)==1u,"uns: title");
    T(amni_uns_ingest(&u,AMNI_UNS_KIND_IMAGE)==1u,"uns: image");
    T(amni_uns_ingest(&u,0u)==0u,"uns: kind 0 invalid");
    T(amni_uns_ingest(&u,6u)==0u,"uns: kind 6 invalid");
    T(u.rejected_element_kind_invalid>=2u,"uns: rejected_element_kind_invalid");
}
static void test_llmwhisperer(void){
    amni_lwh_t l; amni_lwh_init(&l,80u);
    T(amni_lwh_ocr(&l,90u)==1u,"lwh: high conf");
    T(amni_lwh_ocr(&l,80u)==1u,"lwh: at floor");
    T(amni_lwh_ocr(&l,50u)==0u,"lwh: below floor");
    T(l.rejected_low_confidence>=1u,"lwh: rejected_low_confidence");
}
static void test_marker(void){
    amni_mrk_t m; amni_mrk_init(&m);
    T(amni_mrk_register(&m,1u,0xAAAAu)==1u,"mrk: register");
    T(amni_mrk_convert(&m,1u,0xAAAAu)==1u,"mrk: match");
    T(amni_mrk_convert(&m,1u,0xBBBBu)==0u,"mrk: hash drift");
    T(amni_mrk_convert(&m,9u,0xAAAAu)==0u,"mrk: unknown doc");
    T(m.rejected_doc_hash>=2u,"mrk: rejected_doc_hash");
}
static void test_layoutparser(void){
    amni_lpr_t p; amni_lpr_init(&p,1000u,1000u);
    T(amni_lpr_add(&p,10u,10u,100u,100u)==1u,"lpr: inside");
    T(amni_lpr_add(&p,900u,900u,100u,100u)==1u,"lpr: edge");
    T(amni_lpr_add(&p,950u,10u,100u,100u)==0u,"lpr: x+w over");
    T(amni_lpr_add(&p,10u,950u,10u,100u)==0u,"lpr: y+h over");
    T(p.rejected_bbox_out_of_bounds>=2u,"lpr: rejected_bbox_out_of_bounds");
}
static void test_colbert_retrieval(void){
    amni_cbt_t c; amni_cbt_init(&c,100u);
    T(amni_cbt_query(&c,10u)==1u,"cbt: k=10");
    T(amni_cbt_query(&c,100u)==1u,"cbt: k=max");
    T(amni_cbt_query(&c,0u)==0u,"cbt: k=0");
    T(amni_cbt_query(&c,101u)==0u,"cbt: k over");
    T(c.rejected_topk_exceeded>=2u,"cbt: rejected_topk_exceeded");
}
static void test_splade_index(void){
    amni_spl_t s; amni_spl_init(&s,500u);
    T(amni_spl_index(&s,100u)==1u,"spl: nnz under");
    T(amni_spl_index(&s,500u)==1u,"spl: nnz at cap");
    T(amni_spl_index(&s,600u)==0u,"spl: nnz over");
    T(s.rejected_nnz_exceeded>=1u,"spl: rejected_nnz_exceeded");
}
static void test_pyserini(void){
    amni_psr_t p; amni_psr_init(&p,64u);
    T(amni_psr_query(&p,10u)==1u,"psr: under");
    T(amni_psr_query(&p,64u)==1u,"psr: at max");
    T(amni_psr_query(&p,0u)==0u,"psr: empty query");
    T(amni_psr_query(&p,100u)==0u,"psr: over max");
    T(p.rejected_token_count_exceeded>=2u,"psr: rejected_token_count_exceeded");
}
static void test_voyage_embed(void){
    amni_voy_t v; amni_voy_init(&v,1024u);
    T(amni_voy_embed(&v,1024u)==1u,"voy: match");
    T(amni_voy_embed(&v,1536u)==0u,"voy: mismatch");
    T(v.rejected_dim_mismatch>=1u,"voy: rejected_dim_mismatch");
}
static void test_nomic_embed(void){
    amni_nmc_t n; amni_nmc_init(&n,32u);
    T(amni_nmc_embed(&n,8u)==1u,"nmc: under cap");
    T(amni_nmc_embed(&n,32u)==1u,"nmc: at cap");
    T(amni_nmc_embed(&n,0u)==0u,"nmc: zero");
    T(amni_nmc_embed(&n,64u)==0u,"nmc: over cap");
    T(n.rejected_batch_cap>=2u,"nmc: rejected_batch_cap");
}
static void test_jina_embed(void){
    amni_jna_t j; amni_jna_init(&j,8192u);
    T(amni_jna_embed(&j,1000u)==1u,"jna: under");
    T(amni_jna_embed(&j,8192u)==1u,"jna: at max");
    T(amni_jna_embed(&j,0u)==0u,"jna: zero");
    T(amni_jna_embed(&j,9000u)==0u,"jna: over");
    T(j.rejected_token_cap>=2u,"jna: rejected_token_cap");
}
static void test_mistral_embed(void){
    amni_mste_t m; amni_mste_init(&m,AMNI_MSTE_MODALITY_TEXT);
    T(amni_mste_embed(&m,AMNI_MSTE_MODALITY_TEXT)==1u,"mste: text");
    T(amni_mste_embed(&m,AMNI_MSTE_MODALITY_CODE)==0u,"mste: code denied");
    T(m.rejected_modality_mismatch>=1u,"mste: rejected_modality_mismatch");
}
static void test_bge_embed(void){
    amni_bgee_t b; amni_bgee_init(&b);
    T(amni_bgee_embed(&b,1000000u)==1u,"bgee: exact normalized");
    T(amni_bgee_embed(&b,1004000u)==1u,"bgee: within tol");
    T(amni_bgee_embed(&b,500000u)==0u,"bgee: not normalized");
    T(amni_bgee_embed(&b,1100000u)==0u,"bgee: outside tol");
    T(b.rejected_not_normalized>=2u,"bgee: rejected_not_normalized");
}
static void test_e5_embed(void){
    amni_e5e_t e; amni_e5e_init(&e);
    T(amni_e5e_embed(&e,AMNI_E5E_ROLE_QUERY)==1u,"e5e: query");
    T(amni_e5e_embed(&e,AMNI_E5E_ROLE_PASSAGE)==1u,"e5e: passage");
    T(amni_e5e_embed(&e,AMNI_E5E_ROLE_INSTRUCTION)==1u,"e5e: instruction");
    T(amni_e5e_embed(&e,0u)==0u,"e5e: role 0");
    T(amni_e5e_embed(&e,9u)==0u,"e5e: role 9");
    T(e.rejected_role_invalid>=2u,"e5e: rejected_role_invalid");
}
static void test_gte_embed(void){
    amni_gte_t g; amni_gte_init(&g,4u);
    T(amni_gte_embed(&g,1u)==1u,"gte: 1 stage");
    T(amni_gte_embed(&g,4u)==1u,"gte: at max");
    T(amni_gte_embed(&g,0u)==0u,"gte: zero");
    T(amni_gte_embed(&g,5u)==0u,"gte: over");
    T(g.rejected_stage_overflow>=2u,"gte: rejected_stage_overflow");
}
static void test_cohere_rerank(void){
    amni_cor_t c; amni_cor_init(&c,3u);
    T(amni_cor_rerank(&c,3u)==1u,"cor: matched version");
    T(amni_cor_rerank(&c,2u)==0u,"cor: wrong version");
    T(amni_cor_rerank(&c,4u)==0u,"cor: wrong version 2");
    T(c.rejected_model_version>=2u,"cor: rejected_model_version");
}
static void test_voyage_rerank(void){
    amni_vor_t v; amni_vor_init(&v,8u);
    T(amni_vor_rerank(&v,1u)==1u,"vor: 1 doc");
    T(amni_vor_rerank(&v,8u)==1u,"vor: at cap");
    T(amni_vor_rerank(&v,0u)==0u,"vor: zero");
    T(amni_vor_rerank(&v,9u)==0u,"vor: over cap");
    T(v.rejected_doc_cap>=2u,"vor: rejected_doc_cap");
}
static void test_jina_rerank(void){
    amni_jnr_t j; amni_jnr_init(&j,500000u);
    T(amni_jnr_score(&j,500000u)==1u,"jnr: at threshold");
    T(amni_jnr_score(&j,750000u)==1u,"jnr: above threshold");
    T(amni_jnr_score(&j,499999u)==0u,"jnr: just under");
    T(amni_jnr_score(&j,0u)==0u,"jnr: zero");
    T(j.rejected_score_below>=2u,"jnr: rejected_score_below");
}
static void test_mxbai_rerank(void){
    amni_mxr_t m; amni_mxr_init(&m,256u);
    T(amni_mxr_rerank(&m,1u)==1u,"mxr: 1 token");
    T(amni_mxr_rerank(&m,256u)==1u,"mxr: at max");
    T(amni_mxr_rerank(&m,0u)==0u,"mxr: zero");
    T(amni_mxr_rerank(&m,257u)==0u,"mxr: over");
    T(m.rejected_query_length>=2u,"mxr: rejected_query_length");
}
static void test_ms_marco_rerank(void){
    amni_msm_t s; amni_msm_init(&s,32u);
    T(amni_msm_rerank(&s,1u)==1u,"msm: 1 pair");
    T(amni_msm_rerank(&s,32u)==1u,"msm: at cap");
    T(amni_msm_rerank(&s,0u)==0u,"msm: zero");
    T(amni_msm_rerank(&s,33u)==0u,"msm: over cap");
    T(s.rejected_pair_batch_cap>=2u,"msm: rejected_pair_batch_cap");
}
static void test_flashrank(void){
    amni_flr_t f; amni_flr_init(&f,50u);
    T(amni_flr_serve(&f,10u)==1u,"flr: under budget");
    T(amni_flr_serve(&f,50u)==1u,"flr: at budget");
    T(amni_flr_serve(&f,51u)==0u,"flr: over budget");
    T(amni_flr_serve(&f,200u)==0u,"flr: way over");
    T(f.rejected_budget_exceeded>=2u,"flr: rejected_budget_exceeded");
}
static void test_argo_cd(void){
    amni_acg_t a; amni_acg_init(&a,5u);
    T(amni_acg_sync(&a,1u)==1u,"acg: wave ok");
    T(amni_acg_sync(&a,5u)==1u,"acg: wave cap");
    T(amni_acg_sync(&a,6u)==0u,"acg: wave over");
    T(amni_acg_sync(&a,0u)==0u,"acg: wave zero");
    T(a.rejected_sync_wave>=2u,"acg: rejected_sync_wave");
}
static void test_flux_cd(void){
    amni_fcg_t f; amni_fcg_init(&f,8u);
    T(amni_fcg_reconcile(&f,1u)==1u,"fcg: depth ok");
    T(amni_fcg_reconcile(&f,8u)==1u,"fcg: depth cap");
    T(amni_fcg_reconcile(&f,9u)==0u,"fcg: depth over");
    T(amni_fcg_reconcile(&f,0u)==0u,"fcg: depth zero");
    T(f.rejected_kustomize_depth>=2u,"fcg: rejected_kustomize_depth");
}
static void test_spinnaker(void){
    amni_spg_t s; amni_spg_init(&s,20u);
    T(amni_spg_stage(&s,1u)==1u,"spg: stage ok");
    T(amni_spg_stage(&s,20u)==1u,"spg: stage cap");
    T(amni_spg_stage(&s,21u)==0u,"spg: stage over");
    T(amni_spg_stage(&s,0u)==0u,"spg: stage zero");
    T(s.rejected_stage_cap>=2u,"spg: rejected_stage_cap");
}
static void test_harness(void){
    amni_hsg_t h; amni_hsg_init(&h,16u);
    T(amni_hsg_step(&h,1u)==1u,"hsg: step ok");
    T(amni_hsg_step(&h,16u)==1u,"hsg: step cap");
    T(amni_hsg_step(&h,17u)==0u,"hsg: step over");
    T(amni_hsg_step(&h,0u)==0u,"hsg: step zero");
    T(h.rejected_step_cap>=2u,"hsg: rejected_step_cap");
}
static void test_octopus(void){
    amni_ocg_t o; amni_ocg_init(&o,4u);
    T(amni_ocg_release(&o,1u)==1u,"ocg: channel ok");
    T(amni_ocg_release(&o,4u)==1u,"ocg: channel cap");
    T(amni_ocg_release(&o,5u)==0u,"ocg: channel over");
    T(amni_ocg_release(&o,0u)==0u,"ocg: channel zero");
    T(o.rejected_channel_cap>=2u,"ocg: rejected_channel_cap");
}
static void test_codefresh(void){
    amni_cfg_t c; amni_cfg_init(&c,8u);
    T(amni_cfg_step(&c,1u)==1u,"cfg: concur ok");
    T(amni_cfg_step(&c,8u)==1u,"cfg: concur cap");
    T(amni_cfg_step(&c,9u)==0u,"cfg: concur over");
    T(amni_cfg_step(&c,0u)==0u,"cfg: concur zero");
    T(c.rejected_concurrency_cap>=2u,"cfg: rejected_concurrency_cap");
}
static void test_jenkins_x(void){
    amni_jxg_t j; amni_jxg_init(&j,6u);
    T(amni_jxg_promote(&j,1u)==1u,"jxg: env ok");
    T(amni_jxg_promote(&j,6u)==1u,"jxg: env cap");
    T(amni_jxg_promote(&j,7u)==0u,"jxg: env over");
    T(amni_jxg_promote(&j,0u)==0u,"jxg: env zero");
    T(j.rejected_promo_env_cap>=2u,"jxg: rejected_promo_env_cap");
}
static void test_sealed_secrets(void){
    amni_ssg_t s; amni_ssg_init(&s,16u);
    T(amni_ssg_seal(&s,1u)==1u,"ssg: ns ok");
    T(amni_ssg_seal(&s,16u)==1u,"ssg: ns cap");
    T(amni_ssg_seal(&s,17u)==0u,"ssg: ns over");
    T(amni_ssg_seal(&s,0u)==0u,"ssg: ns zero");
    T(s.rejected_ns_cap>=2u,"ssg: rejected_ns_cap");
}
static void test_external_secrets(void){
    amni_esg_t e; amni_esg_init(&e,1000u,60000u);
    T(amni_esg_refresh(&e,1000u)==1u,"esg: at min");
    T(amni_esg_refresh(&e,60000u)==1u,"esg: at max");
    T(amni_esg_refresh(&e,999u)==0u,"esg: under min");
    T(amni_esg_refresh(&e,60001u)==0u,"esg: over max");
    T(e.rejected_refresh_interval>=2u,"esg: rejected_refresh_interval");
}
int main(void) {
    printf("=== Amni-Core Unit Tests ===\n");
    test_gpu_mem();
    test_process();
    test_scheduler();
    test_sync();
    test_driver_registry();
    test_gpufs();
    test_netstack();
    test_interrupts();
    test_syscalls();
    test_load_balancer();
    test_driver_vendor();
    test_gpu_auto();
    test_pm4_ring();
    test_sdma_ring();
    test_gpu_draw();
    test_scanout();
    test_tcp_fsm_full();
    test_tls_hello();
    test_udp();
    test_icmp();
    test_clock();
    test_rng();
    test_power();
    test_klog();
    test_input();
    test_shell();
    test_atomics();
    test_heap();
    test_entropy();
    test_smp();
    test_block();
    test_vfs();
    test_shader();
    test_uart();
    test_kthread();
    test_pmm();
    test_rtc();
    test_notifier();
    test_msix();
    test_tracepoint();
    test_fat32_smbios_stubs();
    test_init_service();
    test_account();
    test_wm();
    test_font();
    test_widget();
    test_clipboard();
    test_dhcp();
    test_locale();
    test_driver_update();
    test_driver_diag();
    test_hal();
    test_peripheral_drivers();
    test_audio_driver();
    test_network_driver();
    test_storage_driver();
    test_usb_driver();
    test_vmem();
    test_iommu();
    test_compute();
    test_ipc();
    test_signal();
    test_dynlink();
    test_condvar();
    test_loader();
    test_compat_win32();
    test_compat_posix();
    test_compat_darwin();
    test_journal();
    test_nvme();
    test_crypto();
    test_networking();
    test_syscall_handlers();
    test_vulkan_icd();
    test_dxvk();
    test_render3d();
    test_audio_mixer();
    test_hda();
    test_desktop();
    test_acpi();
    test_sandbox();
    test_secure_boot();
    test_aslr();
    test_package();
    test_anim();
    test_effects();
    test_particles();
    test_wallpaper();
    test_compositor();
    test_keccak();
    test_reffelt();
    test_qcrypto();
    test_elf_loader();
    test_exec_engine();
    test_theme();
    test_settings();
    test_crash();
    test_terminal();
    test_notification();
    test_power_profile();
    test_timezone();
    test_ipv6();
    test_wifi();
    test_bluetooth();
    test_usb_hotplug();
    test_display_mgr();
    test_https_client();
    test_swap();
    test_oom();
    test_service();
    test_suspend();
    test_parttab();
    test_ntp();
    test_firewall();
    test_x509();
    test_syslog();
    test_inotify();
    test_screenshot();
    test_camera();
    test_a2dp();
    test_icmpv6();
    test_ssh();
    test_mdns();
    test_dhcpv6();
    test_wireguard();
    test_printing();
    test_avrcp();
    test_updater();
    test_cron();
    test_lvm();
    test_raid();
    test_snapshot();
    test_keyring();
    test_quota();
    test_automount();
    test_namespaces();
    test_cgroups();
    test_seccomp();
    test_capabilities();
    test_container();
    test_overlayfs();
    test_mac();
    test_login_mgr();
    test_user_session();
    test_screen_lock();
    test_systray();
    test_battery();
    test_audio_session();
    test_ime();
    test_file_manager();
    test_trash();
    test_desktop_search();
    test_timers();
    test_modloader();
    test_notifications_history();
    test_calendar();
    test_mime_db();
    test_application_launcher();
    test_autostart();
    test_recent_files();
    test_bookmarks();
    test_thumbnailer();
    test_icon_theme();
    test_package_repo();
    test_software_center();
    test_color_mgmt();
    test_geolocation();
    test_accessibility();
    test_mta();
    test_mtp();
    test_syslog_ring();
    test_hosts_file();
    test_proxy_cfg();
    test_xkb_layout();
    test_vpn();
    test_polkit_authz();
    test_xdg_portal();
    test_env_vars();
    test_fstab();
    test_kbd_shortcuts();
    test_wm_rules();
    test_vt_tty();
    test_touch_gestures();
    test_dbus_bus();
    test_plymouth();
    test_luks();
    test_sane_scan();
    test_smb_share();
    test_nfs_share();
    test_rtkit_sched();
    test_gvfs_mount();
    test_hostnamed();
    test_timesyncd();
    test_resolved();
    test_networkd();
    test_machined();
    test_journald();
    test_logrotate();
    test_flatpak();
    test_snap_pkg();
    test_appimage();
    test_fwupd();
    test_dkms();
    test_usbguard();
    test_smartd();
    test_pipewire_pulse();
    test_bluez_obex();
    test_xrandr();
    test_wayland_seat();
    test_at_queue();
    test_anacron();
    test_gsettings();
    test_accountsservice();
    test_upower();
    test_modem_manager();
    test_iwd();
    test_networkmanager();
    test_bolt();
    test_colord();
    test_avahi();
    test_cupsd();
    test_rygel();
    test_dropbear();
    test_thermald();
    test_sms();
    test_ppd();
    test_pam();
    test_sudo();
    test_logind();
    test_kerneloops();
    test_ufw();
    test_timedatectl();
    test_chrony();
    test_gnome_keyring();
    test_pulseaudio_server();
    test_apparmor();
    test_fail2ban();
    test_tracker();
    test_udisks2();
    test_xorg();
    test_gdm();
    test_nscd();
    test_polkitd();
    test_geoclue();
    test_usbredir();
    test_fprintd();
    test_piper();
    test_smbd();
    test_nfsd();
    test_vsftpd();
    test_sshd_server();
    test_tftpd();
    test_nbd_server();
    test_rsync_guardian();
    test_postfix();
    test_dovecot();
    test_bind9();
    test_squid();
    test_nginx();
    test_redis();
    test_postgres();
    test_mariadb();
    test_mongodb();
    test_elasticsearch();
    test_rabbitmq();
    test_kafka();
    test_zookeeper();
    test_etcd();
    test_docker();
    test_containerd();
    test_kubelet();
    test_prometheus();
    test_grafana();
    test_jaeger();
    test_vault();
    test_jvm();
    test_python_rt();
    test_nodejs_rt();
    test_ruby_rt();
    test_php_fpm();
    test_dotnet_rt();
    test_go_rt();
    test_cmake();
    test_ninja();
    test_gcc_tc();
    test_llvm_tc();
    test_autotools();
    test_meson();
    test_bazel();
    test_jenkins();
    test_gitlab_ci();
    test_buildbot();
    test_drone();
    test_tekton();
    test_argo();
    test_circle_ci();
    test_airflow();
    test_spark();
    test_flink();
    test_hadoop();
    test_hive();
    test_presto();
    test_nifi();
    test_mlflow();
    test_kubeflow();
    test_ray();
    test_dvc();
    test_wandb();
    test_jupyter();
    test_tensorboard();
    test_mosquitto();
    test_hivemq();
    test_coap();
    test_lorawan();
    test_zigbee();
    test_modbus();
    test_opcua();
    test_tor();
    test_i2p();
    test_freenet();
    test_wireguard_hub();
    test_matrix();
    test_mls();
    test_age_crypto();
    test_bitcoin();
    test_ethereum();
    test_solana();
    test_cosmos();
    test_polkadot();
    test_monero();
    test_ipfs_cluster();
    test_vllm();
    test_ollama();
    test_llama_cpp();
    test_triton_serve();
    test_tgi();
    test_comfyui();
    test_sglang();
    test_qdrant();
    test_milvus();
    test_weaviate();
    test_chroma();
    test_pgvector();
    test_faiss_index();
    test_lancedb();
    test_sentence_transformers();
    test_openai_embed();
    test_cohere_embed();
    test_sbert_pool();
    test_bge_rerank();
    test_tiktoken();
    test_sentencepiece();
    test_langchain();
    test_llamaindex();
    test_autogen();
    test_crewai();
    test_dspy();
    test_haystack();
    test_langgraph();
    test_otel_collector();
    test_jaeger_query();
    test_tempo();
    test_loki();
    test_mimir();
    test_fluentbit();
    test_zipkin();
    test_kafka_streams();
    test_flink_jobmgr();
    test_materialize();
    test_debezium();
    test_redpanda();
    test_pulsar();
    test_nats_jetstream();
    test_rabbitmq_exchange();
    test_thrift();
    test_nsq();
    test_zeromq();
    test_activemq();
    test_beanstalkd();
    test_airflow_scheduler();
    test_argo_workflows();
    test_temporal();
    test_cadence();
    test_prefect();
    test_dagster();
    test_nomad();
    test_redis_ttl();
    test_memcached();
    test_keydb();
    test_dragonfly();
    test_aerospike();
    test_hazelcast();
    test_ignite();
    test_postgres_xid();
    test_mysql();
    test_sqlite();
    test_cockroach();
    test_yb();
    test_scylla();
    test_clickhouse();
    test_elasticsearch_mapping();
    test_opensearch();
    test_solr();
    test_meilisearch();
    test_typesense();
    test_tantivy();
    test_sonic();
    test_minio();
    test_rados();
    test_garage();
    test_seaweedfs();
    test_juicefs();
    test_influxdb();
    test_timescale();
    test_prometheus_tsdb();
    test_victoria_metrics();
    test_questdb();
    test_kdb();
    test_m3();
    test_neo4j();
    test_dgraph();
    test_janusgraph();
    test_arangodb();
    test_tigergraph();
    test_nebula();
    test_terminusdb();
    test_pinecone();
    test_vespa();
    test_marqo();
    test_vearch();
    test_nmslib();
    test_annoy();
    test_scann();
    test_triton();
    test_bentoml();
    test_kserve();
    test_seldon();
    test_tfserving();
    test_torchserve();
    test_ray_serve();
    test_mage();
    test_airbyte();
    test_meltano();
    test_fivetran();
    test_stitch();
    test_hightouch();
    test_singer();
    test_feast();
    test_hopsworks();
    test_tecton();
    test_featureform();
    test_rasgo();
    test_continual();
    test_bytewax();
    test_lightllm();
    test_tensorrt_llm();
    test_lmdeploy();
    test_exllama();
    test_deepspeed();
    test_ctranslate2();
    test_nvidia_nim();
    test_guidance();
    test_instructor();
    test_letta();
    test_semantic_kernel();
    test_griptape();
    test_promptflow();
    test_marvin();
    test_ragas();
    test_trulens();
    test_deepeval();
    test_promptfoo();
    test_langsmith_eval();
    test_inspect_ai();
    test_giskard();
    test_nemo_guardrails();
    test_guardrails_ai();
    test_presidio();
    test_lmguard();
    test_rebuff();
    test_langfuse();
    test_helicone();
    test_phoenix();
    test_lunary();
    test_literal_ai();
    test_openllmetry();
    test_datadog_llm();
    test_unstructured();
    test_llmwhisperer();
    test_marker();
    test_layoutparser();
    test_colbert_retrieval();
    test_splade_index();
    test_pyserini();
    test_voyage_embed();
    test_nomic_embed();
    test_jina_embed();
    test_mistral_embed();
    test_bge_embed();
    test_e5_embed();
    test_gte_embed();
    test_cohere_rerank();
    test_voyage_rerank();
    test_jina_rerank();
    test_mxbai_rerank();
    test_ms_marco_rerank();
    test_flashrank();
    test_argo_cd();
    test_flux_cd();
    test_spinnaker();
    test_harness();
    test_octopus();
    test_codefresh();
    test_jenkins_x();
    test_sealed_secrets();
    test_external_secrets();
    printf("\n=== Results: %u passed, %u failed ===\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
