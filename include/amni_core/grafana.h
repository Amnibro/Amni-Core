#ifndef AMNI_CORE_GRAFANA_H
#define AMNI_CORE_GRAFANA_H
#include <stdint.h>
#define AMNI_GRAFANA_DASH_MAX 8
#define AMNI_GRAFANA_PANEL_MAX 32
#define AMNI_GRAFANA_DS_MAX 4
#define AMNI_GRAFANA_NAME_MAX 32
typedef struct{
    uint32_t in_use;
    char name[AMNI_GRAFANA_NAME_MAX];
}amni_grafana_ds_t;
typedef struct{
    uint32_t in_use;
    char title[AMNI_GRAFANA_NAME_MAX];
    uint32_t panel_count;
}amni_grafana_dash_t;
typedef struct{
    uint32_t in_use;
    uint32_t dash_idx;
    uint32_t ds_idx;
    char title[AMNI_GRAFANA_NAME_MAX];
    uint64_t renders;
}amni_grafana_panel_t;
typedef struct{
    amni_grafana_ds_t sources[AMNI_GRAFANA_DS_MAX];
    amni_grafana_dash_t dashboards[AMNI_GRAFANA_DASH_MAX];
    amni_grafana_panel_t panels[AMNI_GRAFANA_PANEL_MAX];
    uint64_t ds_adds;
    uint64_t dash_adds;
    uint64_t panel_adds;
    uint64_t renders_total;
    uint64_t rejected_dup_ds;
    uint64_t rejected_dup_dash;
    uint64_t rejected_no_dash;
    uint64_t rejected_no_ds;
    uint64_t rejected_full;
}amni_grafana_ctx_t;
void amni_grafana_init(amni_grafana_ctx_t* ctx);
int amni_grafana_ds(amni_grafana_ctx_t* ctx, const char* name);
int amni_grafana_dashboard(amni_grafana_ctx_t* ctx, const char* title);
int amni_grafana_panel(amni_grafana_ctx_t* ctx, const char* dash, const char* ds, const char* title);
int amni_grafana_render(amni_grafana_ctx_t* ctx, const char* dash);
#endif
