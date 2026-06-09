#include <string.h>
#include "amni_core/networkd.h"
static int amni_networkd_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_networkd_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_networkd_init(amni_networkd_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_networkd_iface_t* amni_networkd_find(amni_networkd_ctx_t* ctx, const char* ifname){
    if(!ctx||!ifname)return 0;
    for(uint32_t i=0;i<AMNI_NETWORKD_MAX;i++)if(ctx->ifaces[i].in_use&&amni_networkd_streq(ctx->ifaces[i].ifname,ifname))return &ctx->ifaces[i];
    return 0;
}
int amni_networkd_configure(amni_networkd_ctx_t* ctx, const char* ifname, uint32_t mode, uint32_t ipv4, uint32_t netmask, uint32_t gateway){
    if(!ctx||!ifname||!ifname[0])return 0;
    if(mode!=AMNI_NETWORKD_DHCP&&mode!=AMNI_NETWORKD_STATIC){ctx->rejected_bad_mode++;return 0;}
    if(amni_networkd_find(ctx,ifname)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_NETWORKD_MAX;i++){
        if(!ctx->ifaces[i].in_use){
            amni_networkd_iface_t* f=&ctx->ifaces[i];
            memset(f,0,sizeof(*f));
            f->in_use=1u;
            f->mode=mode;
            f->ipv4=ipv4;
            f->netmask=netmask;
            f->gateway=gateway;
            amni_networkd_strcpy(f->ifname,ifname,AMNI_NETWORKD_IFNAME_MAX);
            ctx->configures++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_networkd_up(amni_networkd_ctx_t* ctx, const char* ifname){
    amni_networkd_iface_t* f=amni_networkd_find(ctx,ifname);
    if(!f){if(ctx)ctx->rejected_unknown++;return 0;}
    if(f->up){ctx->rejected_already_up++;return 0;}
    f->up=1u;
    ctx->ups++;
    return 1;
}
int amni_networkd_down(amni_networkd_ctx_t* ctx, const char* ifname){
    amni_networkd_iface_t* f=amni_networkd_find(ctx,ifname);
    if(!f){if(ctx)ctx->rejected_unknown++;return 0;}
    if(!f->up){ctx->rejected_not_up++;return 0;}
    f->up=0u;
    ctx->downs++;
    return 1;
}
int amni_networkd_remove(amni_networkd_ctx_t* ctx, const char* ifname){
    amni_networkd_iface_t* f=amni_networkd_find(ctx,ifname);
    if(!f){if(ctx)ctx->rejected_unknown++;return 0;}
    memset(f,0,sizeof(*f));
    return 1;
}
uint32_t amni_networkd_count(const amni_networkd_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_NETWORKD_MAX;i++)if(ctx->ifaces[i].in_use)n++;
    return n;
}
uint32_t amni_networkd_up_count(const amni_networkd_ctx_t* ctx){
    if(!ctx)return 0u;
    uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_NETWORKD_MAX;i++)if(ctx->ifaces[i].in_use&&ctx->ifaces[i].up)n++;
    return n;
}
