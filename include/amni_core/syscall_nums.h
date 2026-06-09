#ifndef AMNI_CORE_SYSCALL_NUMS_H
#define AMNI_CORE_SYSCALL_NUMS_H

/* ============================================================
 * Amni-Core Native Syscall Numbers
 * Organized by category with reserved ranges.
 * Each syscall takes up to 6 uint64_t args via amni_sys_dispatch.
 * ============================================================ */

/* --- Process (0-31) --- */
#define AMNI_SYS_EXIT           0u
#define AMNI_SYS_FORK           1u
#define AMNI_SYS_EXEC           2u
#define AMNI_SYS_WAITPID        3u
#define AMNI_SYS_GETPID         4u
#define AMNI_SYS_GETPPID        5u
#define AMNI_SYS_KILL           6u
#define AMNI_SYS_YIELD          7u
#define AMNI_SYS_SETPRIORITY    8u
#define AMNI_SYS_GETPRIORITY    9u
#define AMNI_SYS_PROCINFO       10u

/* --- Memory (32-63) --- */
#define AMNI_SYS_MMAP           32u
#define AMNI_SYS_MUNMAP         33u
#define AMNI_SYS_MPROTECT       34u
#define AMNI_SYS_BRK            35u
#define AMNI_SYS_VRAM_ALLOC     36u
#define AMNI_SYS_VRAM_FREE      37u

/* --- File I/O (64-127) --- */
#define AMNI_SYS_OPEN           64u
#define AMNI_SYS_CLOSE          65u
#define AMNI_SYS_READ           66u
#define AMNI_SYS_WRITE          67u
#define AMNI_SYS_SEEK           68u
#define AMNI_SYS_STAT           69u
#define AMNI_SYS_MKDIR          70u
#define AMNI_SYS_DELETE         71u
#define AMNI_SYS_PIPE           72u
#define AMNI_SYS_IOCTL          73u
#define AMNI_SYS_DUP            74u
#define AMNI_SYS_READDIR        75u

/* --- Networking (128-191) --- */
#define AMNI_SYS_SOCKET         128u
#define AMNI_SYS_BIND           129u
#define AMNI_SYS_LISTEN         130u
#define AMNI_SYS_ACCEPT         131u
#define AMNI_SYS_CONNECT        132u
#define AMNI_SYS_SEND           133u
#define AMNI_SYS_RECV           134u
#define AMNI_SYS_CLOSE_SOCK     135u
#define AMNI_SYS_SETSOCKOPT     136u
#define AMNI_SYS_GETSOCKOPT     137u

/* --- Sync (192-223) --- */
#define AMNI_SYS_MUTEX_CREATE   192u
#define AMNI_SYS_MUTEX_LOCK     193u
#define AMNI_SYS_MUTEX_UNLOCK   194u
#define AMNI_SYS_MUTEX_TRYLOCK  195u
#define AMNI_SYS_SEM_CREATE     196u
#define AMNI_SYS_SEM_WAIT       197u
#define AMNI_SYS_SEM_POST       198u
#define AMNI_SYS_FUTEX          199u
#define AMNI_SYS_CONDVAR_SIGNAL 200u
#define AMNI_SYS_CONDVAR_WAIT   201u

/* --- IPC (224-255) --- */
#define AMNI_SYS_SHM_CREATE     224u
#define AMNI_SYS_SHM_ATTACH     225u
#define AMNI_SYS_SHM_DETACH     226u
#define AMNI_SYS_SHM_FIND       227u
#define AMNI_SYS_MSGQ_CREATE    228u
#define AMNI_SYS_MSGQ_SEND      229u
#define AMNI_SYS_MSGQ_RECV      230u
#define AMNI_SYS_MSGQ_DESTROY   231u
#define AMNI_SYS_SIGNAL_SEND    232u
#define AMNI_SYS_SIGNAL_ACTION  233u
#define AMNI_SYS_SIGNAL_MASK    234u
#define AMNI_SYS_SIGNAL_UNMASK  235u
#define AMNI_SYS_PIPE_CREATE    236u
#define AMNI_SYS_PIPE_CLOSE     237u

/* --- GPU (256-287) --- */
#define AMNI_SYS_GPU_ALLOC      256u
#define AMNI_SYS_GPU_FREE       257u
#define AMNI_SYS_GPU_DISPATCH   258u
#define AMNI_SYS_GPU_WAIT       259u
#define AMNI_SYS_GPU_MAP        260u
#define AMNI_SYS_GPU_LOAD_KERN  261u
#define AMNI_SYS_GPU_UNLOAD_KERN 262u
#define AMNI_SYS_GPU_PRESENT    263u

/* --- Time (288-303) --- */
#define AMNI_SYS_CLOCK_GETTIME  288u
#define AMNI_SYS_NANOSLEEP      289u
#define AMNI_SYS_TIMER_CREATE   290u
#define AMNI_SYS_TIMER_DELETE   291u
#define AMNI_SYS_UPTIME         292u

/* --- Dynamic Linking (304-319) --- */
#define AMNI_SYS_DLOPEN         304u
#define AMNI_SYS_DLCLOSE        305u
#define AMNI_SYS_DLSYM          306u

#endif
