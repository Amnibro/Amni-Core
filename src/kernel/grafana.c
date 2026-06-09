#include <string.h>
#include "amni_core/grafana.h"
static void amni_grafana_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_grafana_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_grafana_init(amni_grafana_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
static int amni_grafana_find_ds(const amni_grafana_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_GRAFANA_DS_MAX;i++)if(ctx->sources[i].in_use&&amni_grafana_eq(ctx->sources[i].name,name))return (int)i;
    return -1;
}
static int amni_grafana_find_dash(const amni_grafana_ctx_t* ctx, const char* title){
    for(uint32_t i=0;i<AMNI_GRAFANA_DASH_MAX;i++)if(ctx->dashboards[i].in_use&&amni_grafana_eq(ctx->dashboards[i].title,title))return (int)i;
    return -1;
}
int amni_grafana_ds(amni_grafana_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_grafana_find_ds(ctx,name)>=0){ctx->rejected_dup_ds++;return 0;}
    for(uint32_t i=0;i<AMNI_GRAFANA_DS_MAX;i++){
        if(!ctx->sources[i].in_use){
            ctx->sources[i].in_use=1u;
            amni_grafana_cpy(ctx->sources[i].name,name,AMNI_GRAFANA_NAME_MAX);
            ctx->ds_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_grafana_dashboard(amni_grafana_ctx_t* ctx, const char* title){
    if(!ctx||!title||!title[0])return 0;
    if(amni_grafana_find_dash(ctx,title)>=0){ctx->rejected_dup_dash++;return 0;}
    for(uint32_t i=0;i<AMNI_GRAFANA_DASH_MAX;i++){
        if(!ctx->dashboards[i].in_use){
            amni_grafana_dash_t* d=&ctx->dashboards[i];
            memset(d,0,sizeof(*d));
            d->in_use=1u;
            amni_grafana_cpy(d->title,title,AMNI_GRAFANA_NAME_MAX);
            ctx->dash_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_grafana_panel(amni_grafana_ctx_t* ctx, const char* dash, const char* ds, const char* title){
    if(!ctx||!dash||!ds||!title)return 0;
    int di=amni_grafana_find_dash(ctx,dash);
    if(di<0){ctx->rejected_no_dash++;return 0;}
    int si=amni_grafana_find_ds(ctx,ds);
    if(si<0){ctx->rejected_no_ds++;return 0;}
    for(uint32_t i=0;i<AMNI_GRAFANA_PANEL_MAX;i++){
        if(!ctx->panels[i].in_use){
            amni_grafana_panel_t* p=&ctx->panels[i];
            memset(p,0,sizeof(*p));
            p->in_use=1u;p->dash_idx=(uint32_t)di;p->ds_idx=(uint32_t)si;
            amni_grafana_cpy(p->title,title,AMNI_GRAFANA_NAME_MAX);
            ctx->dashboards[di].panel_count++;
            ctx->panel_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_grafana_render(amni_grafana_ctx_t* ctx, const char* dash){
    if(!ctx||!dash)return 0;
    int di=amni_grafana_find_dash(ctx,dash);
    if(di<0){ctx->rejected_no_dash++;return 0;}
    uint32_t rendered=0u;
    for(uint32_t i=0;i<AMNI_GRAFANA_PANEL_MAX;i++){
        if(ctx->panels[i].in_use&&ctx->panels[i].dash_idx==(uint32_t)di){
            ctx->panels[i].renders++;ctx->renders_total++;rendered++;
        }
    }
    return (int)rendered;
}
