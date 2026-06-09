#include "amni_core/weaviate.h"
static void amwvt_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
static uint32_t amwvt_streq(const char* a, const char* b){ uint32_t i=0u; for(;a[i]&&b[i]&&a[i]==b[i];++i); return a[i]==b[i]; }
static amni_wvt_class_t* amwvt_find(amni_wvt_t* w, const char* name){ for(uint32_t i=0u;i<w->n_classes;++i) if(amwvt_streq(w->classes[i].name,name)) return &w->classes[i]; return 0; }
void amni_wvt_init(amni_wvt_t* w){ w->n_classes=0u; w->adds=0u; w->rejected_class_unknown=0u; }
uint32_t amni_wvt_define_class(amni_wvt_t* w, const char* name){
  if(w->n_classes>=AMNI_WVT_MAX_CLASSES) return 0u;
  amni_wvt_class_t* c=&w->classes[w->n_classes++]; amwvt_cp(c->name,name,32u); c->n_objs=0u; return 1u;
}
uint32_t amni_wvt_add_object(amni_wvt_t* w, const char* class_name){
  amni_wvt_class_t* c=amwvt_find(w,class_name);
  if(!c){ ++w->rejected_class_unknown; return 0u; }
  if(c->n_objs>=AMNI_WVT_MAX_OBJS) return 0u;
  ++c->n_objs; ++w->adds; return 1u;
}
