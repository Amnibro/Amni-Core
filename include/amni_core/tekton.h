#ifndef AMNI_CORE_TEKTON_H
#define AMNI_CORE_TEKTON_H
#include <stdint.h>
#define AMNI_TKN_PR_MAX 16
#define AMNI_TKN_TR_MAX 32
#define AMNI_TKN_NAME_MAX 48
#define AMNI_TKN_ST_CREATED 0u
#define AMNI_TKN_ST_RUNNING 1u
#define AMNI_TKN_ST_SUCCEEDED 2u
#define AMNI_TKN_ST_FAILED 3u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_TKN_NAME_MAX];
    uint32_t tr_count;
}amni_tkn_pr_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t pr_idx;
    char name[AMNI_TKN_NAME_MAX];
    uint32_t status;
}amni_tkn_tr_t;
typedef struct{
    amni_tkn_pr_t prs[AMNI_TKN_PR_MAX];
    amni_tkn_tr_t trs[AMNI_TKN_TR_MAX];
    uint32_t next_id;
    uint64_t pr_creates;
    uint64_t tr_creates;
    uint64_t starts;
    uint64_t successes;
    uint64_t failures;
    uint64_t rejected_no_pr;
    uint64_t rejected_unknown_tr;
    uint64_t rejected_bad_status;
    uint64_t rejected_full;
}amni_tkn_ctx_t;
void amni_tkn_init(amni_tkn_ctx_t* ctx);
uint32_t amni_tkn_pipeline_run(amni_tkn_ctx_t* ctx, const char* name);
uint32_t amni_tkn_task_run(amni_tkn_ctx_t* ctx, uint32_t pr_id, const char* name);
int amni_tkn_start(amni_tkn_ctx_t* ctx, uint32_t tr_id);
int amni_tkn_finish(amni_tkn_ctx_t* ctx, uint32_t tr_id, uint32_t ok);
#endif
