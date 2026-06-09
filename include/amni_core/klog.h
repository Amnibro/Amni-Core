#ifndef AMNI_CORE_KLOG_H
#define AMNI_CORE_KLOG_H
#include <stdint.h>
#define AMNI_KLOG_MAX_ENTRIES 256u
#define AMNI_KLOG_MSG_BYTES 120u
typedef enum{
    AMNI_KLOG_DEBUG=0,
    AMNI_KLOG_INFO,
    AMNI_KLOG_WARN,
    AMNI_KLOG_ERROR,
    AMNI_KLOG_PANIC
}amni_klog_severity_t;
typedef struct{
    uint64_t time_ms;
    amni_klog_severity_t severity;
    uint16_t subsys;
    char msg[AMNI_KLOG_MSG_BYTES];
}amni_klog_entry_t;
typedef struct{
    amni_klog_entry_t ring[AMNI_KLOG_MAX_ENTRIES];
    uint32_t head;
    uint32_t count;
    uint64_t total_writes;
    uint64_t drops;
    amni_klog_severity_t threshold;
}amni_klog_ctx_t;
void amni_klog_init(amni_klog_ctx_t* ctx, amni_klog_severity_t threshold);
void amni_klog_set_threshold(amni_klog_ctx_t* ctx, amni_klog_severity_t t);
int amni_klog_write(amni_klog_ctx_t* ctx, uint64_t time_ms, amni_klog_severity_t sev, uint16_t subsys, const char* msg);
uint32_t amni_klog_read(const amni_klog_ctx_t* ctx, uint32_t start, uint32_t max, amni_klog_entry_t* out);
const char* amni_klog_severity_name(amni_klog_severity_t s);
#endif
