/*
 * Amni-Core OS -- Phase 16: Process Sandbox Policy
 *
 * Capability-based sandboxing with syscall filtering and resource limits.
 */

#ifndef AMNI_CORE_SANDBOX_H
#define AMNI_CORE_SANDBOX_H

#include <stdint.h>

/* ------------------------------------------------------------------ */
/*  Capability flags                                                   */
/* ------------------------------------------------------------------ */

#define AMNI_CAP_FS_READ      (1u << 0)
#define AMNI_CAP_FS_WRITE     (1u << 1)
#define AMNI_CAP_NET_CONNECT  (1u << 2)
#define AMNI_CAP_NET_LISTEN   (1u << 3)
#define AMNI_CAP_GPU_COMPUTE  (1u << 4)
#define AMNI_CAP_GPU_GRAPHICS (1u << 5)
#define AMNI_CAP_IPC          (1u << 6)
#define AMNI_CAP_FORK         (1u << 7)
#define AMNI_CAP_SYS_ADMIN    (1u << 8)
#define AMNI_CAP_MMIO         (1u << 9)

#define AMNI_CAP_ALL          0x3FFu  /* all 10 caps */

/* Maximum syscall number that the filter table can represent. */
#define AMNI_SANDBOX_MAX_SYSCALL 512u

/* ------------------------------------------------------------------ */
/*  Sandbox policy structure                                           */
/* ------------------------------------------------------------------ */

typedef struct amni_sandbox_policy {
    uint32_t capabilities;        /* bitmask of AMNI_CAP_* flags      */
    uint32_t allowed_syscall_min; /* lowest allowed syscall number     */
    uint32_t allowed_syscall_max; /* highest allowed syscall number    */
    uint32_t max_memory_bytes;    /* per-process memory ceiling        */
    uint32_t max_open_files;      /* file-descriptor limit             */
    uint32_t max_sockets;         /* socket limit                      */
    uint32_t max_child_procs;     /* child-process limit               */
    uint8_t  allow_ptrace;        /* whether ptrace is permitted       */
} amni_sandbox_policy_t;

/* ------------------------------------------------------------------ */
/*  API                                                                */
/* ------------------------------------------------------------------ */

/*
 * Populate *policy with the default (permissive) sandbox settings.
 * All capabilities enabled, generous resource limits.
 */
void amni_sandbox_default_policy(amni_sandbox_policy_t* policy);

/*
 * Populate *policy with a highly restricted sandbox.
 * Only filesystem read and GPU compute; tight resource ceilings.
 */
void amni_sandbox_restricted_policy(amni_sandbox_policy_t* policy);

/*
 * Return 1 if the given capability bit is granted by the policy, 0 otherwise.
 * A NULL policy is treated as unrestricted (returns 1 for any cap).
 */
int amni_sandbox_check_cap(const amni_sandbox_policy_t* policy, uint32_t cap);

/*
 * Return 1 if syscall_num falls within the allowed range, 0 otherwise.
 * A NULL policy is treated as unrestricted (returns 1 for any syscall).
 */
int amni_sandbox_check_syscall(const amni_sandbox_policy_t* policy,
                               uint32_t syscall_num);

#endif /* AMNI_CORE_SANDBOX_H */
