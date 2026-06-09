#ifndef AMNI_CORE_JOURNALD_H
#define AMNI_CORE_JOURNALD_H
#include <stdint.h>
#define AMNI_JOURNALD_MAX 128u
#define AMNI_JOURNALD_MSG_MAX 96u
#define AMNI_JOURNALD_UNIT_MAX 32u
typedef struct{
    uint32_t in_use;
    uint32_t severity;
    uint64_t cursor;
    uint64_t timestamp;
    uint32_t pid;
    char unit[AMNI_JOURNALD_UNIT_MAX];
    char message[AMNI_JOURNALD_MSG_MAX];
}amni_journald_entry_t;
typedef struct{
    amni_journald_entry_t ring[AMNI_JOURNALD_MAX];
    uint32_t head;
    uint32_t tail;
    uint32_t size;
    uint64_t next_cursor;
    uint64_t writes;
    uint64_t evictions;
    uint64_t rejected_bad_severity;
    uint64_t rejected_bad_cursor;
}amni_journald_ctx_t;
void amni_journald_init(amni_journald_ctx_t* ctx);
int amni_journald_write(amni_journald_ctx_t* ctx, uint32_t severity, uint64_t timestamp, uint32_t pid, const char* unit, const char* message);
const amni_journald_entry_t* amni_journald_get(const amni_journald_ctx_t* ctx, uint64_t cursor);
const amni_journald_entry_t* amni_journald_next(amni_journald_ctx_t* ctx, uint64_t cursor);
uint32_t amni_journald_count(const amni_journald_ctx_t* ctx);
uint64_t amni_journald_head_cursor(const amni_journald_ctx_t* ctx);
#endif
