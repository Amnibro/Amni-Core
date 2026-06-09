#include <string.h>
#include "amni_core/signal.h"

void amni_signal_init(amni_signal_state_t* ss) {
    memset(ss, 0, sizeof(*ss));
}

int amni_signal_set_action(amni_signal_state_t* ss, uint32_t signum,
                           amni_sig_action_t action, uint32_t handler_addr) {
    if (!ss || signum == 0 || signum >= AMNI_SIG_MAX) return 0;
    /* SIGKILL cannot be caught or ignored */
    if (signum == AMNI_SIGKILL && action != AMNI_SIG_DFL) return 0;
    ss->actions[signum] = action;
    ss->handler_addrs[signum] = handler_addr;
    return 1;
}

int amni_signal_send(amni_signal_state_t* ss, uint32_t signum,
                     uint32_t sender_pid, uint64_t timestamp) {
    if (!ss || signum == 0 || signum >= AMNI_SIG_MAX) return 0;

    /* Check if signal is ignored (except SIGKILL) */
    if (signum != AMNI_SIGKILL && ss->actions[signum] == AMNI_SIG_IGN) return 1;

    /* Set pending bit */
    ss->pending |= (1ull << signum);

    /* Enqueue if space available */
    if (ss->queue_count >= AMNI_SIG_QUEUE_DEPTH) return 0;
    amni_sig_entry_t* e = &ss->queue[ss->queue_tail];
    e->signum = signum;
    e->sender_pid = sender_pid;
    e->timestamp = timestamp;
    ss->queue_tail = (ss->queue_tail + 1) % AMNI_SIG_QUEUE_DEPTH;
    ss->queue_count++;
    return 1;
}

int amni_signal_dequeue(amni_signal_state_t* ss, amni_sig_entry_t* out) {
    if (!ss || !out || ss->queue_count == 0) return 0;

    /* Find first unmasked signal in the queue */
    for (uint32_t i = 0; i < ss->queue_count; i++) {
        uint32_t idx = (ss->queue_head + i) % AMNI_SIG_QUEUE_DEPTH;
        uint32_t sig = ss->queue[idx].signum;

        /* SIGKILL is never masked */
        if (sig != AMNI_SIGKILL && (ss->mask & (1ull << sig))) continue;

        *out = ss->queue[idx];

        /* Remove from queue by shifting remaining entries */
        for (uint32_t j = i; j < ss->queue_count - 1; j++) {
            uint32_t cur = (ss->queue_head + j) % AMNI_SIG_QUEUE_DEPTH;
            uint32_t nxt = (ss->queue_head + j + 1) % AMNI_SIG_QUEUE_DEPTH;
            ss->queue[cur] = ss->queue[nxt];
        }
        ss->queue_count--;
        if (ss->queue_count == 0) {
            ss->queue_head = 0;
            ss->queue_tail = 0;
        } else {
            ss->queue_tail = (ss->queue_head + ss->queue_count) % AMNI_SIG_QUEUE_DEPTH;
        }

        /* Clear pending bit if no more of this signal queued */
        int still_pending = 0;
        for (uint32_t k = 0; k < ss->queue_count; k++) {
            uint32_t ki = (ss->queue_head + k) % AMNI_SIG_QUEUE_DEPTH;
            if (ss->queue[ki].signum == sig) { still_pending = 1; break; }
        }
        if (!still_pending) ss->pending &= ~(1ull << sig);

        return 1;
    }
    return 0; /* all queued signals are masked */
}

int amni_signal_is_pending(const amni_signal_state_t* ss, uint32_t signum) {
    if (!ss || signum == 0 || signum >= AMNI_SIG_MAX) return 0;
    return (ss->pending & (1ull << signum)) ? 1 : 0;
}

void amni_signal_mask(amni_signal_state_t* ss, uint32_t signum) {
    if (!ss || signum == 0 || signum >= AMNI_SIG_MAX) return;
    /* SIGKILL cannot be masked */
    if (signum == AMNI_SIGKILL) return;
    ss->mask |= (1ull << signum);
}

void amni_signal_unmask(amni_signal_state_t* ss, uint32_t signum) {
    if (!ss || signum == 0 || signum >= AMNI_SIG_MAX) return;
    ss->mask &= ~(1ull << signum);
}
