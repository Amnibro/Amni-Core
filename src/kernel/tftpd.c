#include <string.h>
#include "amni_core/tftpd.h"
static void amni_tftpd_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_tftpd_valid(uint32_t m){return m<=AMNI_TFTPD_MODE_OCTET;}
void amni_tftpd_init(amni_tftpd_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_id=1u;}}
uint32_t amni_tftpd_open(amni_tftpd_ctx_t* ctx, const char* file, uint32_t mode, uint32_t is_write){
    if(!ctx||!file)return 0u;
    if(!file[0]){ctx->rejected_empty_file++;return 0u;}
    if(!amni_tftpd_valid(mode)){ctx->rejected_bad_mode++;return 0u;}
    for(uint32_t i=0;i<AMNI_TFTPD_MAX;i++){
        if(!ctx->sess[i].in_use){
            amni_tftpd_sess_t* s=&ctx->sess[i];
            memset(s,0,sizeof(*s));
            s->in_use=1u;s->id=ctx->next_id++;s->mode=mode;s->is_write=is_write?1u:0u;
            amni_tftpd_cpy(s->file,file,AMNI_TFTPD_FILE_MAX);
            if(s->is_write)ctx->writes++;else ctx->reads++;
            return s->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_tftpd_sess_t* amni_tftpd_find(amni_tftpd_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_TFTPD_MAX;i++)if(ctx->sess[i].in_use&&ctx->sess[i].id==id)return &ctx->sess[i];
    return 0;
}
int amni_tftpd_block(amni_tftpd_ctx_t* ctx, uint32_t id, uint64_t bytes){
    if(!ctx)return 0;
    amni_tftpd_sess_t* s=amni_tftpd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->bytes+=bytes;ctx->blocks++;return 1;
}
int amni_tftpd_close(amni_tftpd_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_tftpd_sess_t* s=amni_tftpd_find(ctx,id);
    if(!s){ctx->rejected_unknown++;return 0;}
    s->in_use=0u;ctx->closes++;return 1;
}
uint32_t amni_tftpd_active(const amni_tftpd_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_TFTPD_MAX;i++)if(ctx->sess[i].in_use)n++;
    return n;
}
