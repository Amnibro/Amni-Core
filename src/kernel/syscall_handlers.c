#include <string.h>
#include "amni_core/syscalls.h"
#include "amni_core/syscall_nums.h"
#include "amni_core/process.h"
#include "amni_core/gpu_mem.h"
#include "amni_core/gpufs.h"
#include "amni_core/netstack.h"
#include "amni_core/ipc.h"
#include "amni_core/signal.h"
#include "amni_core/dynlink.h"
#include "amni_core/compute.h"
#include "amni_core/vmem.h"
#include "amni_core/hal.h"

/* ============================================================
 * Kernel-side context pointers (set via amni_syscall_bind)
 * ============================================================ */
static amni_proc_table_t*   g_ptable;
static amni_vram_pool_t*    g_vram;
static gpufs_t*             g_fs;
static netstack_t*          g_net;
static amni_ipc_ctx_t*      g_ipc;
static amni_dynlink_ctx_t*  g_dynlink;
static amni_compute_ctx_t*  g_compute;
static amni_frame_alloc_t*  g_frames;
static amni_hal_device_t*   g_hal;

/* Per-process signal state (indexed by pid, simplified) */
static amni_signal_state_t  g_signal_states[AMNI_MAX_PROCS];

/* Global tick for timestamps */
static uint64_t g_sys_tick;

void amni_syscall_bind(amni_proc_table_t* pt, amni_vram_pool_t* vram,
                       gpufs_t* fs, netstack_t* net, amni_ipc_ctx_t* ipc,
                       amni_dynlink_ctx_t* dl, amni_compute_ctx_t* comp,
                       amni_frame_alloc_t* frames, amni_hal_device_t* hal) {
    g_ptable = pt;
    g_vram = vram;
    g_fs = fs;
    g_net = net;
    g_ipc = ipc;
    g_dynlink = dl;
    g_compute = comp;
    g_frames = frames;
    g_hal = hal;
    g_sys_tick = 0;
    memset(g_signal_states, 0, sizeof(g_signal_states));
}

/* ============================================================
 * Process syscalls
 * ============================================================ */

/* SYS_EXIT: a1=exit_code */
static uint64_t sys_exit(uint64_t a1, uint64_t a2, uint64_t a3,
                         uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    /* Caller PID would come from thread-local; simplified here */
    return 0; /* would terminate current process with exit code a1 */
    (void)a1;
}

/* SYS_GETPID: returns current pid (simplified: a1 = pid hint) */
static uint64_t sys_getpid(uint64_t a1, uint64_t a2, uint64_t a3,
                           uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    return a1; /* in real impl, derived from thread context */
}

/* SYS_KILL: a1=target_pid, a2=signum, a3=sender_pid */
static uint64_t sys_kill(uint64_t a1, uint64_t a2, uint64_t a3,
                         uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    uint32_t target = (uint32_t)a1;
    uint32_t signum = (uint32_t)a2;
    uint32_t sender = (uint32_t)a3;
    if (!g_ptable || target == 0 || target >= AMNI_MAX_PROCS) return (uint64_t)-1;
    amni_pcb_t* pcb = amni_proc_get(g_ptable, target);
    if (!pcb) return (uint64_t)-1;
    return amni_signal_send(&g_signal_states[target % AMNI_MAX_PROCS],
                            signum, sender, ++g_sys_tick) ? 0 : (uint64_t)-1;
}

/* SYS_YIELD: no args */
static uint64_t sys_yield(uint64_t a1, uint64_t a2, uint64_t a3,
                          uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a1; (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    return 0; /* scheduler hook */
}

/* ============================================================
 * Memory syscalls
 * ============================================================ */

/* SYS_MMAP: a1=pid, a2=vaddr, a3=page_count, a4=flags */
static uint64_t sys_mmap(uint64_t a1, uint64_t a2, uint64_t a3,
                         uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a5; (void)a6;
    if (!g_ptable || !g_frames) return (uint64_t)-1;
    amni_pcb_t* pcb = amni_proc_get(g_ptable, (uint32_t)a1);
    if (!pcb || !pcb->addr_space) return (uint64_t)-1;
    return amni_vmem_map(pcb->addr_space, g_frames, (uint64_t)a2,
                         (uint32_t)a3, (uint32_t)a4) ? a2 : (uint64_t)-1;
}

/* SYS_MUNMAP: a1=pid, a2=vaddr, a3=page_count */
static uint64_t sys_munmap(uint64_t a1, uint64_t a2, uint64_t a3,
                           uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    if (!g_ptable || !g_frames) return (uint64_t)-1;
    amni_pcb_t* pcb = amni_proc_get(g_ptable, (uint32_t)a1);
    if (!pcb || !pcb->addr_space) return (uint64_t)-1;
    return amni_vmem_unmap(pcb->addr_space, g_frames, (uint64_t)a2, (uint32_t)a3) ? 0 : (uint64_t)-1;
}

/* SYS_MPROTECT: a1=pid, a2=vaddr, a3=page_count, a4=new_flags */
static uint64_t sys_mprotect(uint64_t a1, uint64_t a2, uint64_t a3,
                             uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a5; (void)a6;
    if (!g_ptable) return (uint64_t)-1;
    amni_pcb_t* pcb = amni_proc_get(g_ptable, (uint32_t)a1);
    if (!pcb || !pcb->addr_space) return (uint64_t)-1;
    return amni_vmem_protect(pcb->addr_space, (uint64_t)a2, (uint32_t)a3, (uint32_t)a4) ? 0 : (uint64_t)-1;
}

/* SYS_VRAM_ALLOC: a1=size, a2=alignment */
static uint64_t sys_vram_alloc(uint64_t a1, uint64_t a2, uint64_t a3,
                               uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_vram) return (uint64_t)AMNI_VRAM_INVALID;
    return amni_vram_alloc(g_vram, (uint32_t)a1, (uint32_t)a2);
}

/* SYS_VRAM_FREE: a1=addr */
static uint64_t sys_vram_free(uint64_t a1, uint64_t a2, uint64_t a3,
                              uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_vram) return 0;
    return amni_vram_free(g_vram, (uint32_t)a1) ? 1 : 0;
}

/* ============================================================
 * File I/O syscalls
 * ============================================================ */

/* SYS_OPEN: a1=node_id, a2=writable */
static uint64_t sys_open(uint64_t a1, uint64_t a2, uint64_t a3,
                         uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_fs) return (uint64_t)GPUFS_INVALID_FD;
    return gpufs_open(g_fs, (uint32_t)a1, (uint8_t)a2);
}

/* SYS_CLOSE: a1=fd */
static uint64_t sys_close(uint64_t a1, uint64_t a2, uint64_t a3,
                          uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_fs) return 0;
    gpufs_close(g_fs, (uint32_t)a1);
    return 0;
}

/* SYS_READ: a1=fd, a2=buf_ptr (cast), a3=len */
static uint64_t sys_read(uint64_t a1, uint64_t a2, uint64_t a3,
                         uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    if (!g_fs) return 0;
    return (uint64_t)gpufs_read(g_fs, (uint32_t)a1, (uint8_t*)(uintptr_t)a2, (uint32_t)a3);
}

/* SYS_WRITE: a1=fd, a2=buf_ptr (cast), a3=len */
static uint64_t sys_write(uint64_t a1, uint64_t a2, uint64_t a3,
                          uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    if (!g_fs) return 0;
    return (uint64_t)gpufs_write(g_fs, (uint32_t)a1, (const uint8_t*)(uintptr_t)a2, (uint32_t)a3);
}

/* SYS_SEEK: a1=fd, a2=offset */
static uint64_t sys_seek(uint64_t a1, uint64_t a2, uint64_t a3,
                         uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_fs) return 0;
    return gpufs_seek(g_fs, (uint32_t)a1, (uint32_t)a2) ? 1 : 0;
}

/* SYS_MKDIR: a1=parent_id, a2=name_ptr */
static uint64_t sys_mkdir(uint64_t a1, uint64_t a2, uint64_t a3,
                          uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_fs) return (uint64_t)GPUFS_INVALID_FD;
    return gpufs_mkdir(g_fs, (uint32_t)a1, (const char*)(uintptr_t)a2);
}

/* SYS_DELETE: a1=node_id */
static uint64_t sys_delete(uint64_t a1, uint64_t a2, uint64_t a3,
                           uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_fs) return 0;
    return gpufs_delete(g_fs, (uint32_t)a1) ? 1 : 0;
}

/* ============================================================
 * Networking syscalls
 * ============================================================ */

/* SYS_SOCKET: a1=proto */
static uint64_t sys_socket(uint64_t a1, uint64_t a2, uint64_t a3,
                           uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_net) return (uint64_t)NETSTACK_INVALID_SOCK;
    return netstack_socket(g_net, (uint8_t)a1);
}

/* SYS_BIND: a1=sock_id, a2=addr, a3=port */
static uint64_t sys_bind(uint64_t a1, uint64_t a2, uint64_t a3,
                         uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    if (!g_net) return 0;
    return netstack_bind(g_net, (uint32_t)a1, (uint32_t)a2, (uint16_t)a3) ? 1 : 0;
}

/* SYS_CONNECT: a1=sock_id, a2=remote_addr, a3=remote_port */
static uint64_t sys_connect(uint64_t a1, uint64_t a2, uint64_t a3,
                            uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    if (!g_net) return 0;
    return netstack_connect(g_net, (uint32_t)a1, (uint32_t)a2, (uint16_t)a3) ? 1 : 0;
}

/* SYS_SEND: a1=sock_id, a2=buf_ptr, a3=len */
static uint64_t sys_send(uint64_t a1, uint64_t a2, uint64_t a3,
                         uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    if (!g_net) return 0;
    return (uint64_t)netstack_send(g_net, (uint32_t)a1, (const uint8_t*)(uintptr_t)a2, (uint32_t)a3);
}

/* SYS_CLOSE_SOCK: a1=sock_id */
static uint64_t sys_close_sock(uint64_t a1, uint64_t a2, uint64_t a3,
                               uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_net) return 0;
    netstack_close(g_net, (uint32_t)a1);
    return 0;
}

/* ============================================================
 * IPC syscalls
 * ============================================================ */

/* SYS_PIPE_CREATE: a1=reader_pid, a2=writer_pid */
static uint64_t sys_pipe_create(uint64_t a1, uint64_t a2, uint64_t a3,
                                uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_ipc) return AMNI_IPC_INVALID_ID;
    return amni_pipe_create(g_ipc, (uint32_t)a1, (uint32_t)a2);
}

/* SYS_SHM_CREATE: a1=name_ptr, a2=size, a3=owner_pid, a4=vram_offset */
static uint64_t sys_shm_create(uint64_t a1, uint64_t a2, uint64_t a3,
                               uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a5; (void)a6;
    if (!g_ipc) return AMNI_IPC_INVALID_ID;
    return amni_shm_create(g_ipc, (const char*)(uintptr_t)a1, (uint32_t)a2,
                           (uint32_t)a3, (uint32_t)a4);
}

/* SYS_SHM_ATTACH: a1=shm_id */
static uint64_t sys_shm_attach(uint64_t a1, uint64_t a2, uint64_t a3,
                               uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_ipc) return 0;
    return amni_shm_attach(g_ipc, (uint32_t)a1) ? 1 : 0;
}

/* SYS_SHM_DETACH: a1=shm_id */
static uint64_t sys_shm_detach(uint64_t a1, uint64_t a2, uint64_t a3,
                               uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_ipc) return 0;
    return amni_shm_detach(g_ipc, (uint32_t)a1) ? 1 : 0;
}

/* SYS_MSGQ_CREATE: a1=owner_pid */
static uint64_t sys_msgq_create(uint64_t a1, uint64_t a2, uint64_t a3,
                                uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_ipc) return AMNI_IPC_INVALID_ID;
    return amni_msgq_create(g_ipc, (uint32_t)a1);
}

/* SYS_MSGQ_SEND: a1=msgq_id, a2=src_pid, a3=msg_type, a4=data_ptr, a5=len */
static uint64_t sys_msgq_send(uint64_t a1, uint64_t a2, uint64_t a3,
                              uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a6;
    if (!g_ipc) return 0;
    return amni_msgq_send(g_ipc, (uint32_t)a1, (uint32_t)a2, (uint32_t)a3,
                          (const uint8_t*)(uintptr_t)a4, (uint32_t)a5, ++g_sys_tick) ? 1 : 0;
}

/* SYS_MSGQ_DESTROY: a1=msgq_id */
static uint64_t sys_msgq_destroy(uint64_t a1, uint64_t a2, uint64_t a3,
                                 uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_ipc) return 0;
    return amni_msgq_destroy(g_ipc, (uint32_t)a1) ? 1 : 0;
}

/* SYS_SIGNAL_SEND: a1=target_pid, a2=signum, a3=sender_pid */
static uint64_t sys_signal_send(uint64_t a1, uint64_t a2, uint64_t a3,
                                uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    uint32_t target = (uint32_t)a1;
    if (target >= AMNI_MAX_PROCS) return (uint64_t)-1;
    return amni_signal_send(&g_signal_states[target], (uint32_t)a2,
                            (uint32_t)a3, ++g_sys_tick) ? 0 : (uint64_t)-1;
}

/* SYS_SIGNAL_ACTION: a1=pid, a2=signum, a3=action, a4=handler_addr */
static uint64_t sys_signal_action(uint64_t a1, uint64_t a2, uint64_t a3,
                                  uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a5; (void)a6;
    uint32_t pid = (uint32_t)a1;
    if (pid >= AMNI_MAX_PROCS) return (uint64_t)-1;
    return amni_signal_set_action(&g_signal_states[pid], (uint32_t)a2,
                                  (amni_sig_action_t)(uint32_t)a3, (uint32_t)a4) ? 0 : (uint64_t)-1;
}

/* ============================================================
 * GPU syscalls
 * ============================================================ */

/* SYS_GPU_ALLOC: a1=size, a2=alignment */
static uint64_t sys_gpu_alloc(uint64_t a1, uint64_t a2, uint64_t a3,
                              uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_hal) return AMNI_HAL_INVALID_ADDR;
    return amni_hal_mem_alloc(g_hal, (uint32_t)a1, (uint32_t)a2);
}

/* SYS_GPU_LOAD_KERN: a1=name_ptr, a2=code_vram, a3=code_size, a4=sgpr, a5=vgpr, a6=wf_size */
static uint64_t sys_gpu_load_kern(uint64_t a1, uint64_t a2, uint64_t a3,
                                  uint64_t a4, uint64_t a5, uint64_t a6) {
    if (!g_compute) return 0;
    return amni_compute_load_kernel(g_compute, (const char*)(uintptr_t)a1,
        (uint32_t)a2, (uint32_t)a3, (uint32_t)a4, (uint32_t)a5, 0, (uint32_t)a6);
}

/* SYS_GPU_DISPATCH: a1=kernel_id, a2=grid_x, a3=grid_y, a4=grid_z, a5=block_x, a6=owner_pid */
static uint64_t sys_gpu_dispatch(uint64_t a1, uint64_t a2, uint64_t a3,
                                 uint64_t a4, uint64_t a5, uint64_t a6) {
    if (!g_compute) return 0;
    amni_hal_dim3_t grid = { (uint32_t)a2, (uint32_t)a3, (uint32_t)a4 };
    amni_hal_dim3_t block = { (uint32_t)a5, 1, 1 };
    return amni_compute_dispatch(g_compute, (uint32_t)a1, grid, block,
                                 0, 0, (uint32_t)a6, ++g_sys_tick);
}

/* SYS_GPU_PRESENT: a1=fb_addr, a2=width, a3=height, a4=format */
static uint64_t sys_gpu_present(uint64_t a1, uint64_t a2, uint64_t a3,
                                uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a5; (void)a6;
    if (!g_hal) return 0;
    return amni_hal_graphics_present(g_hal, (uint32_t)a1, (uint32_t)a2,
                                     (uint32_t)a3, (uint32_t)a4) ? 1 : 0;
}

/* ============================================================
 * Dynamic linking syscalls
 * ============================================================ */

/* SYS_DLOPEN: a1=name_ptr, a2=vram_base, a3=size */
static uint64_t sys_dlopen(uint64_t a1, uint64_t a2, uint64_t a3,
                           uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a4; (void)a5; (void)a6;
    if (!g_dynlink) return AMNI_DYNLINK_INVALID_ID;
    return amni_dynlink_load(g_dynlink, (const char*)(uintptr_t)a1,
                             (uint32_t)a2, (uint32_t)a3);
}

/* SYS_DLCLOSE: a1=lib_id */
static uint64_t sys_dlclose(uint64_t a1, uint64_t a2, uint64_t a3,
                            uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_dynlink) return 0;
    return amni_dynlink_unload(g_dynlink, (uint32_t)a1) ? 1 : 0;
}

/* SYS_DLSYM: a1=name_ptr */
static uint64_t sys_dlsym(uint64_t a1, uint64_t a2, uint64_t a3,
                          uint64_t a4, uint64_t a5, uint64_t a6) {
    (void)a2; (void)a3; (void)a4; (void)a5; (void)a6;
    if (!g_dynlink) return 0;
    return amni_dynlink_resolve(g_dynlink, (const char*)(uintptr_t)a1);
}

/* ============================================================
 * Registration: call after amni_sys_init + amni_syscall_bind
 * ============================================================ */
void amni_syscall_register_all(void) {
    /* Process */
    amni_sys_register(AMNI_SYS_EXIT, sys_exit);
    amni_sys_register(AMNI_SYS_GETPID, sys_getpid);
    amni_sys_register(AMNI_SYS_KILL, sys_kill);
    amni_sys_register(AMNI_SYS_YIELD, sys_yield);

    /* Memory */
    amni_sys_register(AMNI_SYS_MMAP, sys_mmap);
    amni_sys_register(AMNI_SYS_MUNMAP, sys_munmap);
    amni_sys_register(AMNI_SYS_MPROTECT, sys_mprotect);
    amni_sys_register(AMNI_SYS_VRAM_ALLOC, sys_vram_alloc);
    amni_sys_register(AMNI_SYS_VRAM_FREE, sys_vram_free);

    /* File I/O */
    amni_sys_register(AMNI_SYS_OPEN, sys_open);
    amni_sys_register(AMNI_SYS_CLOSE, sys_close);
    amni_sys_register(AMNI_SYS_READ, sys_read);
    amni_sys_register(AMNI_SYS_WRITE, sys_write);
    amni_sys_register(AMNI_SYS_SEEK, sys_seek);
    amni_sys_register(AMNI_SYS_MKDIR, sys_mkdir);
    amni_sys_register(AMNI_SYS_DELETE, sys_delete);

    /* Networking */
    amni_sys_register(AMNI_SYS_SOCKET, sys_socket);
    amni_sys_register(AMNI_SYS_BIND, sys_bind);
    amni_sys_register(AMNI_SYS_CONNECT, sys_connect);
    amni_sys_register(AMNI_SYS_SEND, sys_send);
    amni_sys_register(AMNI_SYS_CLOSE_SOCK, sys_close_sock);

    /* IPC */
    amni_sys_register(AMNI_SYS_PIPE_CREATE, sys_pipe_create);
    amni_sys_register(AMNI_SYS_SHM_CREATE, sys_shm_create);
    amni_sys_register(AMNI_SYS_SHM_ATTACH, sys_shm_attach);
    amni_sys_register(AMNI_SYS_SHM_DETACH, sys_shm_detach);
    amni_sys_register(AMNI_SYS_MSGQ_CREATE, sys_msgq_create);
    amni_sys_register(AMNI_SYS_MSGQ_SEND, sys_msgq_send);
    amni_sys_register(AMNI_SYS_MSGQ_DESTROY, sys_msgq_destroy);
    amni_sys_register(AMNI_SYS_SIGNAL_SEND, sys_signal_send);
    amni_sys_register(AMNI_SYS_SIGNAL_ACTION, sys_signal_action);

    /* GPU */
    amni_sys_register(AMNI_SYS_GPU_ALLOC, sys_gpu_alloc);
    amni_sys_register(AMNI_SYS_GPU_LOAD_KERN, sys_gpu_load_kern);
    amni_sys_register(AMNI_SYS_GPU_DISPATCH, sys_gpu_dispatch);
    amni_sys_register(AMNI_SYS_GPU_PRESENT, sys_gpu_present);

    /* Dynamic Linking */
    amni_sys_register(AMNI_SYS_DLOPEN, sys_dlopen);
    amni_sys_register(AMNI_SYS_DLCLOSE, sys_dlclose);
    amni_sys_register(AMNI_SYS_DLSYM, sys_dlsym);
}
