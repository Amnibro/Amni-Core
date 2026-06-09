#include <string.h>
#include "amni_core/dbus_bus.h"
static int amni_dbus_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_dbus_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static void amni_dbus_gen_unique(char* out, uint32_t id){
    out[0]=':';out[1]='1';out[2]='.';
    uint32_t n=id;char buf[10];uint32_t k=0;
    if(n==0){buf[k++]='0';}else{while(n){buf[k++]=(char)('0'+(n%10u));n/=10u;}}
    uint32_t p=3;while(k){out[p++]=buf[--k];}out[p]=0;
}
void amni_dbus_init(amni_dbus_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_serial=1u;
    ctx->next_unique=1u;
}
static amni_dbus_obj_t* amni_dbus_find_wk_mut(amni_dbus_ctx_t* ctx, const char* well_known){
    if(!ctx||!well_known)return 0;
    for(uint32_t i=0;i<AMNI_DBUS_OBJ_MAX;i++)if(ctx->objs[i].in_use&&amni_dbus_streq(ctx->objs[i].well_known,well_known))return &ctx->objs[i];
    return 0;
}
int amni_dbus_register(amni_dbus_ctx_t* ctx, const char* well_known, const char* path){
    if(!ctx||!well_known||!path||!well_known[0])return 0;
    if(amni_dbus_find_wk_mut(ctx,well_known)){ctx->rejected_dup_wellknown++;return 0;}
    for(uint32_t i=0;i<AMNI_DBUS_OBJ_MAX;i++){
        if(!ctx->objs[i].in_use){
            amni_dbus_obj_t* o=&ctx->objs[i];
            memset(o,0,sizeof(*o));
            o->in_use=1u;
            amni_dbus_gen_unique(o->unique_name,ctx->next_unique++);
            amni_dbus_strcpy(o->well_known,well_known,AMNI_DBUS_NAME_MAX);
            amni_dbus_strcpy(o->path,path,AMNI_DBUS_PATH_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full_obj++;
    return 0;
}
const amni_dbus_obj_t* amni_dbus_find_wellknown(const amni_dbus_ctx_t* ctx, const char* well_known){
    if(!ctx||!well_known)return 0;
    for(uint32_t i=0;i<AMNI_DBUS_OBJ_MAX;i++)if(ctx->objs[i].in_use&&amni_dbus_streq(ctx->objs[i].well_known,well_known))return &ctx->objs[i];
    return 0;
}
static amni_dbus_msg_t* amni_dbus_alloc_msg(amni_dbus_ctx_t* ctx){
    for(uint32_t i=0;i<AMNI_DBUS_MSG_MAX;i++)if(!ctx->msgs[i].in_use)return &ctx->msgs[i];
    return 0;
}
uint32_t amni_dbus_call(amni_dbus_ctx_t* ctx, const char* dest, const char* iface, const char* member, const char* body){
    if(!ctx||!dest||!iface||!member||!body)return 0u;
    if(!amni_dbus_find_wellknown(ctx,dest)){ctx->rejected_unknown_dest++;return 0u;}
    amni_dbus_msg_t* m=amni_dbus_alloc_msg(ctx);
    if(!m){ctx->rejected_full_msg++;return 0u;}
    memset(m,0,sizeof(*m));
    m->in_use=1u;
    m->type=AMNI_DBUS_MSG_CALL;
    m->serial=ctx->next_serial++;
    m->reply_serial=0u;
    amni_dbus_strcpy(m->dest,dest,AMNI_DBUS_NAME_MAX);
    amni_dbus_strcpy(m->iface,iface,AMNI_DBUS_IFACE_MAX);
    amni_dbus_strcpy(m->member,member,AMNI_DBUS_MEMBER_MAX);
    amni_dbus_strcpy(m->body,body,AMNI_DBUS_BODY_MAX);
    ctx->sends++;
    return m->serial;
}
static amni_dbus_msg_t* amni_dbus_find_call_by_serial(amni_dbus_ctx_t* ctx, uint32_t serial){
    for(uint32_t i=0;i<AMNI_DBUS_MSG_MAX;i++)if(ctx->msgs[i].in_use&&ctx->msgs[i].type==AMNI_DBUS_MSG_CALL&&ctx->msgs[i].serial==serial)return &ctx->msgs[i];
    return 0;
}
int amni_dbus_reply(amni_dbus_ctx_t* ctx, uint32_t call_serial, const char* dest, const char* body){
    if(!ctx||!dest||!body||call_serial==0u)return 0;
    if(!amni_dbus_find_call_by_serial(ctx,call_serial)){ctx->rejected_bad_reply++;return 0;}
    amni_dbus_msg_t* m=amni_dbus_alloc_msg(ctx);
    if(!m){ctx->rejected_full_msg++;return 0;}
    memset(m,0,sizeof(*m));
    m->in_use=1u;
    m->type=AMNI_DBUS_MSG_RETURN;
    m->serial=ctx->next_serial++;
    m->reply_serial=call_serial;
    amni_dbus_strcpy(m->dest,dest,AMNI_DBUS_NAME_MAX);
    amni_dbus_strcpy(m->body,body,AMNI_DBUS_BODY_MAX);
    ctx->replies++;
    return 1;
}
int amni_dbus_signal(amni_dbus_ctx_t* ctx, const char* iface, const char* member, const char* body){
    if(!ctx||!iface||!member||!body)return 0;
    amni_dbus_msg_t* m=amni_dbus_alloc_msg(ctx);
    if(!m){ctx->rejected_full_msg++;return 0;}
    memset(m,0,sizeof(*m));
    m->in_use=1u;
    m->type=AMNI_DBUS_MSG_SIGNAL;
    m->serial=ctx->next_serial++;
    amni_dbus_strcpy(m->iface,iface,AMNI_DBUS_IFACE_MAX);
    amni_dbus_strcpy(m->member,member,AMNI_DBUS_MEMBER_MAX);
    amni_dbus_strcpy(m->body,body,AMNI_DBUS_BODY_MAX);
    ctx->signals++;
    return 1;
}
uint32_t amni_dbus_obj_count(const amni_dbus_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_DBUS_OBJ_MAX;i++)if(ctx->objs[i].in_use)n++;
    return n;
}
uint32_t amni_dbus_msg_count(const amni_dbus_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_DBUS_MSG_MAX;i++)if(ctx->msgs[i].in_use)n++;
    return n;
}
