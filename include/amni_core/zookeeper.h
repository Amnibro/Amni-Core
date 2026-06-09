#ifndef AMNI_CORE_ZOOKEEPER_H
#define AMNI_CORE_ZOOKEEPER_H
#include <stdint.h>
#define AMNI_ZK_NODE_MAX 32
#define AMNI_ZK_PATH_MAX 48
typedef struct{
    uint32_t in_use;
    char path[AMNI_ZK_PATH_MAX];
    uint32_t ephemeral;
    uint32_t version;
    uint32_t session_id;
}amni_zk_node_t;
typedef struct{
    amni_zk_node_t nodes[AMNI_ZK_NODE_MAX];
    uint32_t next_session;
    uint64_t creates;
    uint64_t deletes;
    uint64_t sets;
    uint64_t gets;
    uint64_t session_expires;
    uint64_t rejected_dup_path;
    uint64_t rejected_no_path;
    uint64_t rejected_full;
    uint64_t rejected_empty;
}amni_zk_ctx_t;
void amni_zk_init(amni_zk_ctx_t* ctx);
uint32_t amni_zk_session_open(amni_zk_ctx_t* ctx);
int amni_zk_create(amni_zk_ctx_t* ctx, const char* path, uint32_t ephemeral, uint32_t session_id);
int amni_zk_set(amni_zk_ctx_t* ctx, const char* path);
int amni_zk_get(amni_zk_ctx_t* ctx, const char* path);
int amni_zk_delete(amni_zk_ctx_t* ctx, const char* path);
uint32_t amni_zk_session_close(amni_zk_ctx_t* ctx, uint32_t session_id);
#endif
