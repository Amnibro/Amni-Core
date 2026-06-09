#include <string.h>
#include "amni_core/fprintd.h"
static void amni_fp_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_fp_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
static int amni_fp_valid(uint32_t f){return f<=AMNI_FP_FINGER_RIGHT_INDEX;}
void amni_fp_init(amni_fp_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_template=1u;}}
uint32_t amni_fp_enroll(amni_fp_ctx_t* ctx, const char* user, uint32_t finger){
    if(!ctx||!user||!user[0])return 0u;
    if(!amni_fp_valid(finger)){ctx->rejected_bad_finger++;return 0u;}
    for(uint32_t i=0;i<AMNI_FP_MAX;i++)
        if(ctx->enrolls[i].in_use&&amni_fp_eq(ctx->enrolls[i].user,user)&&ctx->enrolls[i].finger==finger){ctx->rejected_dup_enroll++;return 0u;}
    for(uint32_t i=0;i<AMNI_FP_MAX;i++){
        if(!ctx->enrolls[i].in_use){
            amni_fp_enroll_t* e=&ctx->enrolls[i];
            memset(e,0,sizeof(*e));
            e->in_use=1u;e->finger=finger;e->template_id=ctx->next_template++;
            amni_fp_cpy(e->user,user,AMNI_FP_USER_MAX);
            ctx->enrolls_total++;
            return e->template_id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_fp_verify(amni_fp_ctx_t* ctx, const char* user, uint32_t finger, uint32_t template_id){
    if(!ctx||!user)return 0;
    for(uint32_t i=0;i<AMNI_FP_MAX;i++){
        amni_fp_enroll_t* e=&ctx->enrolls[i];
        if(!e->in_use)continue;
        if(!amni_fp_eq(e->user,user)||e->finger!=finger)continue;
        if(e->template_id==template_id){e->verifies++;ctx->verifies++;return 1;}
        e->failures++;ctx->failures++;
        return 0;
    }
    ctx->rejected_not_enrolled++;
    return 0;
}
int amni_fp_delete(amni_fp_ctx_t* ctx, uint32_t template_id){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_FP_MAX;i++){
        if(ctx->enrolls[i].in_use&&ctx->enrolls[i].template_id==template_id){
            ctx->enrolls[i].in_use=0u;ctx->deletes++;return 1;
        }
    }
    ctx->rejected_not_enrolled++;
    return 0;
}
uint32_t amni_fp_count(const amni_fp_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_FP_MAX;i++)if(ctx->enrolls[i].in_use)n++;
    return n;
}
