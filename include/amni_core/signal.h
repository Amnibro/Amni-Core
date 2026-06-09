#ifndef AMNI_CORE_SIGNAL_H
#define AMNI_CORE_SIGNAL_H
#include <stdint.h>

#define AMNI_SIG_MAX        32u
#define AMNI_SIG_QUEUE_DEPTH 16u

/* Signal numbers */
#define AMNI_SIGTERM    1u
#define AMNI_SIGKILL    2u
#define AMNI_SIGINT     3u
#define AMNI_SIGUSR1    4u
#define AMNI_SIGUSR2    5u
#define AMNI_SIGCHLD    6u
#define AMNI_SIGSTOP    7u
#define AMNI_SIGCONT    8u
#define AMNI_SIGALRM    9u
#define AMNI_SIGPIPE    10u
#define AMNI_SIGSEGV    11u
#define AMNI_SIGFPE     12u
#define AMNI_SIGBUS     13u

/* Signal disposition */
typedef enum {
    AMNI_SIG_DFL = 0,   /* default action */
    AMNI_SIG_IGN,       /* ignore */
    AMNI_SIG_HANDLE     /* user handler */
} amni_sig_action_t;

/* Queued signal entry */
typedef struct {
    uint32_t signum;
    uint32_t sender_pid;
    uint64_t timestamp;
} amni_sig_entry_t;

/* Per-process signal state */
typedef struct {
    amni_sig_action_t actions[AMNI_SIG_MAX];
    uint32_t handler_addrs[AMNI_SIG_MAX]; /* VRAM addr of handler */
    uint64_t mask;                         /* blocked signals bitmask */
    uint64_t pending;                      /* pending signals bitmask */
    amni_sig_entry_t queue[AMNI_SIG_QUEUE_DEPTH];
    uint32_t queue_head;
    uint32_t queue_tail;
    uint32_t queue_count;
} amni_signal_state_t;

void amni_signal_init(amni_signal_state_t* ss);
int amni_signal_set_action(amni_signal_state_t* ss, uint32_t signum,
                           amni_sig_action_t action, uint32_t handler_addr);
int amni_signal_send(amni_signal_state_t* ss, uint32_t signum,
                     uint32_t sender_pid, uint64_t timestamp);
int amni_signal_dequeue(amni_signal_state_t* ss, amni_sig_entry_t* out);
int amni_signal_is_pending(const amni_signal_state_t* ss, uint32_t signum);
void amni_signal_mask(amni_signal_state_t* ss, uint32_t signum);
void amni_signal_unmask(amni_signal_state_t* ss, uint32_t signum);

#endif
