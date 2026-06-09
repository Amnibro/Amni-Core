#ifndef AMNI_CORE_CRASH_H
#define AMNI_CORE_CRASH_H
#include <stdint.h>
#define AMNI_CRASH_MAX 64u
#define AMNI_CRASH_NAME_MAX 32u
#define AMNI_CRASH_STACK_MAX 16u
#define AMNI_CRASH_REASON_MAX 64u
#define AMNI_CRASH_SIG_NONE  0u
#define AMNI_CRASH_SIG_SEGV  1u
#define AMNI_CRASH_SIG_ILL   2u
#define AMNI_CRASH_SIG_FPE   3u
#define AMNI_CRASH_SIG_BUS   4u
#define AMNI_CRASH_SIG_ABRT  5u
#define AMNI_CRASH_SIG_TRAP  6u
#define AMNI_CRASH_SIG_PANIC 7u
typedef struct{
    uint32_t id;
    uint32_t in_use;
    uint32_t pid;
    uint32_t signal;
    uint64_t fault_addr;
    uint64_t pc;
    uint64_t sp;
    uint64_t timestamp_ms;
    uint64_t generation;
    char proc_name[AMNI_CRASH_NAME_MAX];
    char reason[AMNI_CRASH_REASON_MAX];
    uint64_t stack[AMNI_CRASH_STACK_MAX];
    uint32_t stack_depth;
}amni_crash_record_t;
typedef struct{
    amni_crash_record_t records[AMNI_CRASH_MAX];
    uint32_t head;
    uint32_t count;
    uint32_t next_id;
    uint64_t generation_seq;
    uint64_t now_ms;
    uint64_t total_recorded;
    uint64_t segv_count;
    uint64_t panic_count;
    uint64_t ack_count;
}amni_crash_ctx_t;
void amni_crash_init(amni_crash_ctx_t* ctx);
uint32_t amni_crash_record(amni_crash_ctx_t* ctx, uint32_t pid, const char* proc_name, uint32_t signal, uint64_t fault_addr, uint64_t pc, uint64_t sp, const char* reason, const uint64_t* stack, uint32_t stack_depth);
amni_crash_record_t* amni_crash_find(amni_crash_ctx_t* ctx, uint32_t id);
uint32_t amni_crash_recent_for_pid(amni_crash_ctx_t* ctx, uint32_t pid, amni_crash_record_t** out, uint32_t max);
int amni_crash_ack(amni_crash_ctx_t* ctx, uint32_t id);
void amni_crash_advance(amni_crash_ctx_t* ctx, uint64_t delta_ms);
#endif
