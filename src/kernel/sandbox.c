/*
 * Amni-Core OS -- Phase 16: Process Sandbox Policy (implementation)
 */

#include "amni_core/sandbox.h"
#include <string.h>

/* ------------------------------------------------------------------ */
/*  Default (permissive) policy                                        */
/* ------------------------------------------------------------------ */

void amni_sandbox_default_policy(amni_sandbox_policy_t* policy)
{
    if (!policy) {
        return;
    }

    memset(policy, 0, sizeof(*policy));

    policy->capabilities        = AMNI_CAP_ALL;
    policy->allowed_syscall_min = 0;
    policy->allowed_syscall_max = AMNI_SANDBOX_MAX_SYSCALL - 1; /* 0 .. 511 */
    policy->max_memory_bytes    = 256u * 1024u * 1024u;         /* 256 MiB   */
    policy->max_open_files      = 256;
    policy->max_sockets         = 64;
    policy->max_child_procs     = 32;
    policy->allow_ptrace        = 1;
}

/* ------------------------------------------------------------------ */
/*  Restricted policy                                                  */
/* ------------------------------------------------------------------ */

void amni_sandbox_restricted_policy(amni_sandbox_policy_t* policy)
{
    if (!policy) {
        return;
    }

    memset(policy, 0, sizeof(*policy));

    policy->capabilities        = AMNI_CAP_FS_READ | AMNI_CAP_GPU_COMPUTE;
    policy->allowed_syscall_min = 0;
    policy->allowed_syscall_max = 31;
    policy->max_memory_bytes    = 16u * 1024u * 1024u;  /* 16 MiB */
    policy->max_open_files      = 8;
    policy->max_sockets         = 0;
    policy->max_child_procs     = 0;
    policy->allow_ptrace        = 0;
}

/* ------------------------------------------------------------------ */
/*  Capability check                                                   */
/* ------------------------------------------------------------------ */

int amni_sandbox_check_cap(const amni_sandbox_policy_t* policy, uint32_t cap)
{
    /* NULL policy → unrestricted */
    if (!policy) {
        return 1;
    }

    return (policy->capabilities & cap) != 0 ? 1 : 0;
}

/* ------------------------------------------------------------------ */
/*  Syscall-range check                                                */
/* ------------------------------------------------------------------ */

int amni_sandbox_check_syscall(const amni_sandbox_policy_t* policy,
                               uint32_t syscall_num)
{
    /* NULL policy → unrestricted */
    if (!policy) {
        return 1;
    }

    return (syscall_num >= policy->allowed_syscall_min &&
            syscall_num <= policy->allowed_syscall_max) ? 1 : 0;
}
