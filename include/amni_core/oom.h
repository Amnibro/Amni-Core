#ifndef AMNI_CORE_OOM_H
#define AMNI_CORE_OOM_H
#include <stdint.h>
#define AMNI_OOM_PROC_MAX 256u
#define AMNI_OOM_ADJ_MIN -1000
#define AMNI_OOM_ADJ_MAX 1000
#define AMNI_OOM_ADJ_NEVER -1001
typedef struct{
    uint32_t pid;
    uint32_t in_use;
    uint32_t is_kernel;
    uint64_t rss_bytes;
    int32_t nice;
    int32_t oom_score_adj;
    uint64_t created_ms;
}amni_oom_proc_t;
typedef struct{
    amni_oom_proc_t procs[AMNI_OOM_PROC_MAX];
    uint64_t now_ms;
    uint64_t kills;
    uint64_t protects;
    uint64_t no_victim;
}amni_oom_ctx_t;
void amni_oom_init(amni_oom_ctx_t* ctx);
int amni_oom_track(amni_oom_ctx_t* ctx, uint32_t pid, uint64_t rss_bytes, int32_t nice, int32_t adj, uint32_t is_kernel);
int amni_oom_update_rss(amni_oom_ctx_t* ctx, uint32_t pid, uint64_t rss_bytes);
int amni_oom_untrack(amni_oom_ctx_t* ctx, uint32_t pid);
int64_t amni_oom_score(const amni_oom_proc_t* p);
uint32_t amni_oom_select_victim(const amni_oom_ctx_t* ctx);
uint32_t amni_oom_kill_worst(amni_oom_ctx_t* ctx);
void amni_oom_advance(amni_oom_ctx_t* ctx, uint64_t delta_ms);
#endif
