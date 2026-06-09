#ifndef AMNI_CORE_ARGO_H
#define AMNI_CORE_ARGO_H
#include <stdint.h>
#define AMNI_ARGO_WF_MAX 16
#define AMNI_ARGO_NODE_MAX 32
#define AMNI_ARGO_NAME_MAX 48
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_ARGO_NAME_MAX];
    uint32_t node_count;
}amni_argo_wf_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t wf_idx;
    uint32_t parent_id;
    char name[AMNI_ARGO_NAME_MAX];
    uint32_t finished;
}amni_argo_node_t;
typedef struct{
    amni_argo_wf_t wfs[AMNI_ARGO_WF_MAX];
    amni_argo_node_t nodes[AMNI_ARGO_NODE_MAX];
    uint32_t next_id;
    uint64_t wf_creates;
    uint64_t node_adds;
    uint64_t completes;
    uint64_t rejected_no_wf;
    uint64_t rejected_no_parent;
    uint64_t rejected_parent_unfinished;
    uint64_t rejected_unknown_node;
    uint64_t rejected_already_done;
    uint64_t rejected_full;
}amni_argo_ctx_t;
void amni_argo_init(amni_argo_ctx_t* ctx);
uint32_t amni_argo_workflow(amni_argo_ctx_t* ctx, const char* name);
uint32_t amni_argo_node(amni_argo_ctx_t* ctx, uint32_t wf_id, uint32_t parent_id, const char* name);
int amni_argo_complete(amni_argo_ctx_t* ctx, uint32_t node_id);
#endif
