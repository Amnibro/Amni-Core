#ifndef AMNI_CORE_DRIVER_DIAG_H
#define AMNI_CORE_DRIVER_DIAG_H
#include <stdint.h>
#define AMNI_DRV_DIAG_CAPACITY 128u
typedef enum {
    AMNI_DRV_DIAG_INFO = 0,
    AMNI_DRV_DIAG_WARN,
    AMNI_DRV_DIAG_ERROR
} amni_drv_diag_level_t;
typedef struct {
    uint64_t tick;
    uint32_t driver_slot;
    amni_drv_diag_level_t level;
    uint32_t code;
} amni_drv_diag_event_t;
typedef struct {
    amni_drv_diag_event_t events[AMNI_DRV_DIAG_CAPACITY];
    uint32_t head;
    uint32_t tail;
    uint32_t count;
    uint32_t dropped;
} amni_drv_diag_log_t;
void amni_drv_diag_init(amni_drv_diag_log_t* log);
int amni_drv_diag_push(amni_drv_diag_log_t* log, amni_drv_diag_event_t event);
int amni_drv_diag_pop(amni_drv_diag_log_t* log, amni_drv_diag_event_t* out_event);
uint32_t amni_drv_diag_count(const amni_drv_diag_log_t* log);
uint32_t amni_drv_diag_dropped(const amni_drv_diag_log_t* log);
#endif