#include <string.h>
#include "amni_core/driver_diag.h"
void amni_drv_diag_init(amni_drv_diag_log_t* log) {
    if (!log) return;
    memset(log, 0, sizeof(*log));
}
int amni_drv_diag_push(amni_drv_diag_log_t* log, amni_drv_diag_event_t event) {
    if (!log) return 0;
    if (log->count == AMNI_DRV_DIAG_CAPACITY) {
        log->dropped++;
        return 0;
    }
    log->events[log->tail] = event;
    log->tail = (log->tail + 1u) % AMNI_DRV_DIAG_CAPACITY;
    log->count++;
    return 1;
}
int amni_drv_diag_pop(amni_drv_diag_log_t* log, amni_drv_diag_event_t* out_event) {
    if (!log || !out_event || log->count == 0u) return 0;
    *out_event = log->events[log->head];
    log->head = (log->head + 1u) % AMNI_DRV_DIAG_CAPACITY;
    log->count--;
    return 1;
}
uint32_t amni_drv_diag_count(const amni_drv_diag_log_t* log) {
    return log ? log->count : 0u;
}
uint32_t amni_drv_diag_dropped(const amni_drv_diag_log_t* log) {
    return log ? log->dropped : 0u;
}