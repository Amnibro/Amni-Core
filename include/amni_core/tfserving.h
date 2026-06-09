#ifndef AMNI_CORE_TFSERVING_H
#define AMNI_CORE_TFSERVING_H
#include <stdint.h>
#define AMNI_TFS_MAX 16u
typedef struct { uint32_t model_id; uint32_t signature_hash; } amni_tfs_model_t;
typedef struct { amni_tfs_model_t m[AMNI_TFS_MAX]; uint32_t n; uint32_t served; uint32_t rejected_signature_mismatch; } amni_tfs_t;
void amni_tfs_init(amni_tfs_t* t);
uint32_t amni_tfs_register(amni_tfs_t* t, uint32_t model_id, uint32_t signature_hash);
uint32_t amni_tfs_predict(amni_tfs_t* t, uint32_t model_id, uint32_t input_sig);
#endif
