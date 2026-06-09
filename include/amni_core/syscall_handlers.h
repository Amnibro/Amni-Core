#ifndef AMNI_CORE_SYSCALL_HANDLERS_H
#define AMNI_CORE_SYSCALL_HANDLERS_H

#include "amni_core/process.h"
#include "amni_core/gpu_mem.h"
#include "amni_core/gpufs.h"
#include "amni_core/netstack.h"
#include "amni_core/ipc.h"
#include "amni_core/dynlink.h"
#include "amni_core/compute.h"
#include "amni_core/vmem.h"
#include "amni_core/hal.h"

/* Bind kernel subsystem pointers for syscall handlers */
void amni_syscall_bind(amni_proc_table_t* pt, amni_vram_pool_t* vram,
                       gpufs_t* fs, netstack_t* net, amni_ipc_ctx_t* ipc,
                       amni_dynlink_ctx_t* dl, amni_compute_ctx_t* comp,
                       amni_frame_alloc_t* frames, amni_hal_device_t* hal);

/* Register all native syscall handlers (call after bind) */
void amni_syscall_register_all(void);

#endif
