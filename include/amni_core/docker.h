#ifndef AMNI_CORE_DOCKER_H
#define AMNI_CORE_DOCKER_H
#include <stdint.h>
#define AMNI_DOCKER_IMG_MAX 8
#define AMNI_DOCKER_CT_MAX 16
#define AMNI_DOCKER_NAME_MAX 32
typedef struct{
    uint32_t in_use;
    char name[AMNI_DOCKER_NAME_MAX];
    uint64_t size_bytes;
}amni_docker_img_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t img_idx;
    char name[AMNI_DOCKER_NAME_MAX];
    uint32_t running;
}amni_docker_ct_t;
typedef struct{
    amni_docker_img_t imgs[AMNI_DOCKER_IMG_MAX];
    amni_docker_ct_t cts[AMNI_DOCKER_CT_MAX];
    uint32_t next_id;
    uint64_t pulls;
    uint64_t runs;
    uint64_t stops;
    uint64_t removes;
    uint64_t rejected_dup_img;
    uint64_t rejected_dup_name;
    uint64_t rejected_no_img;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_not_running;
}amni_docker_ctx_t;
void amni_docker_init(amni_docker_ctx_t* ctx);
int amni_docker_pull(amni_docker_ctx_t* ctx, const char* image, uint64_t size_bytes);
uint32_t amni_docker_run(amni_docker_ctx_t* ctx, const char* image, const char* name);
int amni_docker_stop(amni_docker_ctx_t* ctx, uint32_t id);
int amni_docker_rm(amni_docker_ctx_t* ctx, uint32_t id);
#endif
