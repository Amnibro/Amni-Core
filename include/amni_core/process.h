#ifndef AMNI_CORE_PROCESS_H
#define AMNI_CORE_PROCESS_H
#include <stdint.h>
#define AMNI_MAX_PROCS 64u
#define AMNI_PROC_NAME_LEN 32u
#define AMNI_PROC_INVALID_PID 0u
#define AMNI_PROC_MAX_IPC_HANDLES 16u

/* Forward declarations — full types in respective headers */
struct amni_addr_space;
struct amni_signal_state;
struct amni_sandbox_policy;

typedef enum {
    AMNI_PROC_FREE = 0,
    AMNI_PROC_READY,
    AMNI_PROC_RUNNING,
    AMNI_PROC_BLOCKED,
    AMNI_PROC_ZOMBIE
} amni_proc_state_t;
typedef struct {
    uint32_t pid;
    uint32_t parent_pid;
    amni_proc_state_t state;
    uint32_t vram_base;
    uint32_t vram_size;
    uint32_t priority;
    uint64_t ticks;
    uint32_t exit_code;
    char name[AMNI_PROC_NAME_LEN];
    struct amni_addr_space* addr_space;
    uint64_t page_fault_count;
    uint32_t ipc_handles[AMNI_PROC_MAX_IPC_HANDLES]; /* pipe/msgq/shm IDs */
    uint32_t ipc_handle_count;
    uint64_t signal_mask;     /* blocked signals bitmask */
    uint32_t capability_mask; /* permitted capabilities bitmask */
    struct amni_sandbox_policy* sandbox; /* sandbox policy, NULL = unrestricted */
} amni_pcb_t;
typedef struct {
    amni_pcb_t procs[AMNI_MAX_PROCS];
    uint32_t count;
    uint32_t next_pid;
} amni_proc_table_t;
void amni_proc_table_init(amni_proc_table_t* t);
uint32_t amni_proc_create(amni_proc_table_t* t, const char* name, uint32_t parent_pid, uint32_t vram_base, uint32_t vram_size, uint32_t priority);
int amni_proc_terminate(amni_proc_table_t* t, uint32_t pid, uint32_t exit_code);
amni_pcb_t* amni_proc_get(amni_proc_table_t* t, uint32_t pid);
int amni_proc_set_state(amni_proc_table_t* t, uint32_t pid, amni_proc_state_t state);
int amni_proc_block(amni_proc_table_t* t, uint32_t pid);
int amni_proc_unblock(amni_proc_table_t* t, uint32_t pid);
uint32_t amni_proc_count(const amni_proc_table_t* t);
void amni_proc_reap_zombies(amni_proc_table_t* t);
#endif
