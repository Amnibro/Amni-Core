#include "wasm_engine.h"
#ifndef WASM_KERNEL
#include <stdlib.h>
#include <string.h>
#include <math.h>
#endif
/* ---- injectable primitives (host build backs these with libc) ---- */
static wasm_env_t g_env;
static void* xalloc(size_t n){ return g_env.alloc?g_env.alloc(n,g_env.ud):0; }
static void  xfree(void* p){ if(p&&g_env.freep) g_env.freep(p,g_env.ud); }
static void* xmcpy(void* d,const void* s,size_t n){ return g_env.mcpy?g_env.mcpy(d,s,n):0; }
static void* xmset(void* d,int c,size_t n){ return g_env.mset?g_env.mset(d,c,n):0; }
static void  xlog(const char* s){ if(g_env.logf) g_env.logf(g_env.ud,s); }
/* libm-style helpers; kernel will supply __builtin_* equivalents. On host we use libm. */
#ifndef WASM_KERNEL
static double wsqrtd(double x){return sqrt(x);} static float wsqrtf(float x){return sqrtf(x);}
static double wfloord(double x){return floor(x);} static float wfloorf(float x){return floorf(x);}
static double wceild(double x){return ceil(x);}  static float wceilf(float x){return ceilf(x);}
static double wtruncd(double x){return trunc(x);} static float wtruncf(float x){return truncf(x);}
static double wnearestd(double x){return rint(x);} static float wnearestf(float x){return rintf(x);}
static double wfabsd(double x){return fabs(x);}    static float wfabsf(float x){return fabsf(x);}
static int  wisnand(double x){return isnan(x);}    static int  wisnanf(float x){return isnan(x);}
#else
extern double wsqrtd(double); extern float wsqrtf(float);
extern double wfloord(double); extern float wfloorf(float);
extern double wceild(double); extern float wceilf(float);
extern double wtruncd(double); extern float wtruncf(float);
extern double wnearestd(double); extern float wnearestf(float);
extern double wfabsd(double); extern float wfabsf(float);
extern int wisnand(double); extern int wisnanf(float);
#endif
/* ---- module data structures ---- */
typedef struct { uint8_t* params; uint32_t nparams; uint8_t* results; uint32_t nresults; } functype_t;
typedef struct { char* mod; char* name; uint8_t kind; uint32_t type; } import_t; /* kind 0=func,1=table,2=mem,3=global */
typedef struct { const uint8_t* code; const uint8_t* code_end; uint32_t nlocals; uint8_t* localtypes; uint32_t typeidx; } funcbody_t;
typedef struct { char* name; uint8_t kind; uint32_t index; } export_t;
typedef struct { uint8_t type; uint8_t mutable_; const uint8_t* init; } global_t;
typedef struct { uint32_t mode; uint32_t tableidx; const uint8_t* offset_expr; uint32_t nfuncs; const uint32_t* funcs; } elemseg_t;
typedef struct { uint32_t mode; uint32_t memidx; const uint8_t* offset_expr; const uint8_t* data; uint32_t len; } dataseg_t;
struct wasm_module {
  const uint8_t* bytes; size_t len;
  functype_t* types; uint32_t ntypes;
  import_t* imports; uint32_t nimports; uint32_t nimport_funcs;
  uint32_t* functypes; uint32_t nfuncs;        /* type index for each DEFINED func */
  funcbody_t* bodies; uint32_t nbodies;
  export_t* exports; uint32_t nexports;
  global_t* globals; uint32_t nglobals; uint32_t nimport_globals;
  elemseg_t* elems; uint32_t nelems;
  dataseg_t* datas; uint32_t ndatas;
  uint32_t mem_min, mem_max; int has_mem;
  uint32_t table_min, table_max; int has_table; uint8_t table_elemtype;
  uint32_t start_func; int has_start;
  uint32_t* parsed_elem_funcs; /* backing storage for element func index arrays */
};
typedef struct { wasm_host_fn_t fn; void* user; int bound; } importbind_t;
struct wasm_instance {
  wasm_module_t* m;
  uint8_t* mem; uint32_t mem_pages; uint32_t mem_max_pages;
  wasm_val_t* globals; uint32_t nglobals;
  uint32_t* table; uint32_t table_size; /* stores function indices (~0u = null) */
  importbind_t* binds; /* one per import (nimports) */
  int exited; int32_t exit_code;
  wasm_status_t status;
};
/* ---- LEB readers ---- */
static uint32_t rdu32(const uint8_t** p){ uint32_t r=0; int s=0; uint8_t b; do{ b=**p; (*p)++; r|=(uint32_t)(b&0x7f)<<s; s+=7; }while(b&0x80); return r; }
static int32_t rds32(const uint8_t** p){ int32_t r=0; int s=0; uint8_t b; do{ b=**p; (*p)++; r|=(int32_t)(b&0x7f)<<s; s+=7; }while(b&0x80); if(s<32&&(b&0x40)) r|=(int32_t)(~0u<<s); return r; }
static int64_t rds64(const uint8_t** p){ int64_t r=0; int s=0; uint8_t b; do{ b=**p; (*p)++; r|=(int64_t)(b&0x7f)<<s; s+=7; }while(b&0x80); if(s<64&&(b&0x40)) r|=(int64_t)(~0ull<<s); return r; }
static const uint8_t* skip_leb(const uint8_t* p){ while(*p&0x80)p++; return p+1; }
static int str_eq(const char* a, const char* b){ if(!a||!b)return 0; while(*a&&*b){ if(*a!=*b)return 0; a++; b++; } return *a==*b; }
static char* dupstr(const uint8_t* s, uint32_t n){ char* d=(char*)xalloc(n+1); if(!d)return 0; for(uint32_t i=0;i<n;i++)d[i]=(char)s[i]; d[n]=0; return d; }
/* ---- skip a constant init expr (returns ptr past the 0x0b end) ---- */
static const uint8_t* skip_const_expr(const uint8_t* p){
  for(;;){ uint8_t op=*p++;
    if(op==0x0b) return p;
    else if(op==0x41) rds32(&p);
    else if(op==0x42) rds64(&p);
    else if(op==0x43) p+=4;
    else if(op==0x44) p+=8;
    else if(op==0x23) rdu32(&p);            /* global.get */
    else if(op==0xd0) rdu32(&p);            /* ref.null */
    else if(op==0xd2) rdu32(&p);            /* ref.func */
    else { /* unknown; bail to next end */ while(*p!=0x0b)p++; return p+1; }
  }
}
/* evaluate a constant init expr to a value (used for globals + offsets) */
static wasm_val_t eval_const_expr(wasm_instance_t* inst, const uint8_t* p){
  wasm_val_t v; v.bits=0; uint8_t op=*p++;
  if(op==0x41) v.i32=rds32(&p);
  else if(op==0x42) v.i64=rds64(&p);
  else if(op==0x43){ uint32_t u=p[0]|(p[1]<<8)|(p[2]<<16)|((uint32_t)p[3]<<24); xmcpy(&v.f32,&u,4); }
  else if(op==0x44){ uint64_t u=0; for(int i=0;i<8;i++) u|=(uint64_t)p[i]<<(8*i); xmcpy(&v.f64,&u,8); }
  else if(op==0x23){ uint32_t g=rdu32(&p); if(inst&&g<inst->nglobals) v=inst->globals[g]; }
  else if(op==0xd2){ v.i32=(int32_t)rdu32(&p); }
  else if(op==0xd0){ v.i32=-1; }
  return v;
}
/* ---- parse ---- */
static const uint8_t* parse_resulttype(const uint8_t* p, uint8_t** out, uint32_t* n){
  uint32_t c=rdu32(&p); *n=c; if(c){ *out=(uint8_t*)xalloc(c); for(uint32_t i=0;i<c;i++)(*out)[i]=*p++; } else *out=0; return p;
}
wasm_module_t* wasm_parse(const uint8_t* bytes, size_t len, const wasm_env_t* env, wasm_status_t* out_status){
  if(env){ g_env=*env; }
  if(!g_env.alloc){ if(out_status)*out_status=WASM_ERR_BADARG; return 0; }
  if(len<8||bytes[0]!=0||bytes[1]!=0x61||bytes[2]!=0x73||bytes[3]!=0x6d){ if(out_status)*out_status=WASM_ERR_PARSE; return 0; }
  wasm_module_t* m=(wasm_module_t*)xalloc(sizeof(*m)); if(!m){ if(out_status)*out_status=WASM_ERR_NOMEM; return 0; }
  xmset(m,0,sizeof(*m)); m->bytes=bytes; m->len=len; m->start_func=0; m->table_elemtype=0x70;
  const uint8_t* p=bytes+8; const uint8_t* end=bytes+len;
  while(p<end){
    uint8_t sid=*p++; uint32_t ssz=rdu32(&p); const uint8_t* snext=p+ssz;
    if(sid==1){ /* type */
      m->ntypes=rdu32(&p); m->types=(functype_t*)xalloc(sizeof(functype_t)*(m->ntypes?m->ntypes:1)); xmset(m->types,0,sizeof(functype_t)*(m->ntypes?m->ntypes:1));
      for(uint32_t i=0;i<m->ntypes;i++){ p++; /* 0x60 */ p=parse_resulttype(p,&m->types[i].params,&m->types[i].nparams); p=parse_resulttype(p,&m->types[i].results,&m->types[i].nresults); }
    } else if(sid==2){ /* import */
      m->nimports=rdu32(&p); m->imports=(import_t*)xalloc(sizeof(import_t)*(m->nimports?m->nimports:1)); xmset(m->imports,0,sizeof(import_t)*(m->nimports?m->nimports:1));
      for(uint32_t i=0;i<m->nimports;i++){
        uint32_t ml=rdu32(&p); m->imports[i].mod=dupstr(p,ml); p+=ml;
        uint32_t nl=rdu32(&p); m->imports[i].name=dupstr(p,nl); p+=nl;
        uint8_t kind=*p++; m->imports[i].kind=kind;
        if(kind==0){ m->imports[i].type=rdu32(&p); m->nimport_funcs++; }
        else if(kind==1){ p++; uint8_t fl=*p++; m->table_min=rdu32(&p); if(fl&1) m->table_max=rdu32(&p); m->has_table=1; }
        else if(kind==2){ uint8_t fl=*p++; m->mem_min=rdu32(&p); if(fl&1) m->mem_max=rdu32(&p); m->has_mem=1; }
        else if(kind==3){ m->imports[i].type=*p++; p++; m->nimport_globals++; }
      }
    } else if(sid==3){ /* function */
      m->nfuncs=rdu32(&p); m->functypes=(uint32_t*)xalloc(sizeof(uint32_t)*(m->nfuncs?m->nfuncs:1));
      for(uint32_t i=0;i<m->nfuncs;i++) m->functypes[i]=rdu32(&p);
    } else if(sid==4){ /* table */
      uint32_t n=rdu32(&p); for(uint32_t i=0;i<n;i++){ m->table_elemtype=*p++; uint8_t fl=*p++; m->table_min=rdu32(&p); if(fl&1) m->table_max=rdu32(&p); m->has_table=1; }
    } else if(sid==5){ /* memory */
      uint32_t n=rdu32(&p); for(uint32_t i=0;i<n;i++){ uint8_t fl=*p++; m->mem_min=rdu32(&p); if(fl&1) m->mem_max=rdu32(&p); m->has_mem=1; }
    } else if(sid==6){ /* global */
      m->nglobals=rdu32(&p); m->globals=(global_t*)xalloc(sizeof(global_t)*(m->nglobals?m->nglobals:1));
      for(uint32_t i=0;i<m->nglobals;i++){ m->globals[i].type=*p++; m->globals[i].mutable_=*p++; m->globals[i].init=p; p=skip_const_expr(p); }
    } else if(sid==7){ /* export */
      m->nexports=rdu32(&p); m->exports=(export_t*)xalloc(sizeof(export_t)*(m->nexports?m->nexports:1)); xmset(m->exports,0,sizeof(export_t)*(m->nexports?m->nexports:1));
      for(uint32_t i=0;i<m->nexports;i++){ uint32_t nl=rdu32(&p); m->exports[i].name=dupstr(p,nl); p+=nl; m->exports[i].kind=*p++; m->exports[i].index=rdu32(&p); }
    } else if(sid==8){ /* start */
      m->start_func=rdu32(&p); m->has_start=1;
    } else if(sid==9){ /* element */
      m->nelems=rdu32(&p); m->elems=(elemseg_t*)xalloc(sizeof(elemseg_t)*(m->nelems?m->nelems:1)); xmset(m->elems,0,sizeof(elemseg_t)*(m->nelems?m->nelems:1));
      /* count total funcs to back arrays */
      const uint8_t* save=p; uint32_t total=0;
      for(uint32_t i=0;i<m->nelems;i++){
        uint32_t flags=rdu32(&p);
        if(flags==0){ p=skip_const_expr(p); uint32_t c=rdu32(&p); total+=c; for(uint32_t j=0;j<c;j++) rdu32(&p); }
        else if(flags==1||flags==3){ p++; uint32_t c=rdu32(&p); total+=c; for(uint32_t j=0;j<c;j++) rdu32(&p); }
        else if(flags==2){ rdu32(&p); p=skip_const_expr(p); p++; uint32_t c=rdu32(&p); total+=c; for(uint32_t j=0;j<c;j++) rdu32(&p); }
        else if(flags==4){ p=skip_const_expr(p); uint32_t c=rdu32(&p); total+=c; for(uint32_t j=0;j<c;j++) p=skip_const_expr(p); }
        else { /* 5,6,7 expr-elems */ p++; if(flags>=6) rdu32(&p); if(flags>=6) p=skip_const_expr(p); uint32_t c=rdu32(&p); total+=c; for(uint32_t j=0;j<c;j++) p=skip_const_expr(p); }
      }
      m->parsed_elem_funcs=(uint32_t*)xalloc(sizeof(uint32_t)*(total?total:1)); uint32_t fill=0; p=save;
      for(uint32_t i=0;i<m->nelems;i++){
        uint32_t flags=rdu32(&p); m->elems[i].mode=flags; m->elems[i].tableidx=0; m->elems[i].funcs=&m->parsed_elem_funcs[fill];
        if(flags==0){ m->elems[i].offset_expr=p; p=skip_const_expr(p); uint32_t c=rdu32(&p); m->elems[i].nfuncs=c; for(uint32_t j=0;j<c;j++) m->parsed_elem_funcs[fill++]=rdu32(&p); }
        else if(flags==1||flags==3){ p++; uint32_t c=rdu32(&p); m->elems[i].nfuncs=c; for(uint32_t j=0;j<c;j++) m->parsed_elem_funcs[fill++]=rdu32(&p); m->elems[i].offset_expr=0; }
        else if(flags==2){ m->elems[i].tableidx=rdu32(&p); m->elems[i].offset_expr=p; p=skip_const_expr(p); p++; uint32_t c=rdu32(&p); m->elems[i].nfuncs=c; for(uint32_t j=0;j<c;j++) m->parsed_elem_funcs[fill++]=rdu32(&p); }
        else if(flags==4){ m->elems[i].offset_expr=p; p=skip_const_expr(p); uint32_t c=rdu32(&p); m->elems[i].nfuncs=c; for(uint32_t j=0;j<c;j++){ const uint8_t* e=p; uint32_t fi=~0u; if(*e==0xd2){ const uint8_t* q=e+1; fi=rdu32(&q); } m->parsed_elem_funcs[fill++]=fi; p=skip_const_expr(p); } }
        else { p++; if(flags>=6) rdu32(&p); if(flags>=6) p=skip_const_expr(p); uint32_t c=rdu32(&p); m->elems[i].nfuncs=c; for(uint32_t j=0;j<c;j++){ const uint8_t* e=p; uint32_t fi=~0u; if(*e==0xd2){ const uint8_t* q=e+1; fi=rdu32(&q); } m->parsed_elem_funcs[fill++]=fi; p=skip_const_expr(p); } m->elems[i].offset_expr=0; }
      }
    } else if(sid==10){ /* code */
      m->nbodies=rdu32(&p); m->bodies=(funcbody_t*)xalloc(sizeof(funcbody_t)*(m->nbodies?m->nbodies:1)); xmset(m->bodies,0,sizeof(funcbody_t)*(m->nbodies?m->nbodies:1));
      for(uint32_t i=0;i<m->nbodies;i++){
        uint32_t bsz=rdu32(&p); const uint8_t* bnext=p+bsz;
        uint32_t ngroups=rdu32(&p); uint32_t nloc=0; const uint8_t* gp=p;
        for(uint32_t g=0;g<ngroups;g++){ uint32_t c=rdu32(&gp); gp++; nloc+=c; }
        m->bodies[i].nlocals=nloc; m->bodies[i].localtypes=(uint8_t*)xalloc(nloc?nloc:1);
        uint32_t fillL=0; for(uint32_t g=0;g<ngroups;g++){ uint32_t c=rdu32(&p); uint8_t t=*p++; for(uint32_t k=0;k<c;k++) m->bodies[i].localtypes[fillL++]=t; }
        m->bodies[i].code=p; m->bodies[i].code_end=bnext;
        m->bodies[i].typeidx=(i<m->nfuncs)?m->functypes[i]:0;
        p=bnext;
      }
    } else if(sid==11){ /* data */
      m->ndatas=rdu32(&p); m->datas=(dataseg_t*)xalloc(sizeof(dataseg_t)*(m->ndatas?m->ndatas:1)); xmset(m->datas,0,sizeof(dataseg_t)*(m->ndatas?m->ndatas:1));
      for(uint32_t i=0;i<m->ndatas;i++){
        uint32_t flags=rdu32(&p); m->datas[i].mode=flags;
        if(flags==0){ m->datas[i].offset_expr=p; p=skip_const_expr(p); }
        else if(flags==1){ m->datas[i].offset_expr=0; }
        else if(flags==2){ m->datas[i].memidx=rdu32(&p); m->datas[i].offset_expr=p; p=skip_const_expr(p); }
        uint32_t dl=rdu32(&p); m->datas[i].len=dl; m->datas[i].data=p; p+=dl;
      }
    }
    p=snext;
  }
  if(out_status)*out_status=WASM_OK;
  return m;
}
void wasm_module_free(wasm_module_t* m){
  if(!m)return;
  if(m->types){ for(uint32_t i=0;i<m->ntypes;i++){ xfree(m->types[i].params); xfree(m->types[i].results);} xfree(m->types);}
  if(m->imports){ for(uint32_t i=0;i<m->nimports;i++){ xfree(m->imports[i].mod); xfree(m->imports[i].name);} xfree(m->imports);}
  xfree(m->functypes);
  if(m->bodies){ for(uint32_t i=0;i<m->nbodies;i++) xfree(m->bodies[i].localtypes); xfree(m->bodies);}
  if(m->exports){ for(uint32_t i=0;i<m->nexports;i++) xfree(m->exports[i].name); xfree(m->exports);}
  xfree(m->globals); xfree(m->elems); xfree(m->parsed_elem_funcs); xfree(m->datas);
  xfree(m);
}
/* ---- instantiate ---- */
#define WASM_PAGE 65536u
wasm_instance_t* wasm_instantiate(wasm_module_t* m, wasm_status_t* out_status){
  wasm_instance_t* inst=(wasm_instance_t*)xalloc(sizeof(*inst)); if(!inst){ if(out_status)*out_status=WASM_ERR_NOMEM; return 0; }
  xmset(inst,0,sizeof(*inst)); inst->m=m;
  uint32_t maxp = m->mem_max?m->mem_max:65536u;
  inst->mem_max_pages=maxp; inst->mem_pages=m->mem_min;
  uint64_t cap=(uint64_t)inst->mem_pages*WASM_PAGE; if(cap==0) cap=WASM_PAGE; /* keep at least a page available */
  inst->mem=(uint8_t*)xalloc((size_t)cap); if(!inst->mem){ xfree(inst); if(out_status)*out_status=WASM_ERR_NOMEM; return 0; }
  xmset(inst->mem,0,(size_t)cap);
  /* globals: imported globals first (left unbound -> 0), then defined */
  inst->nglobals=m->nimport_globals+m->nglobals;
  inst->globals=(wasm_val_t*)xalloc(sizeof(wasm_val_t)*(inst->nglobals?inst->nglobals:1)); xmset(inst->globals,0,sizeof(wasm_val_t)*(inst->nglobals?inst->nglobals:1));
  for(uint32_t i=0;i<m->nglobals;i++){ inst->globals[m->nimport_globals+i]=eval_const_expr(inst,m->globals[i].init); }
  /* table */
  if(m->has_table){ inst->table_size=m->table_min; inst->table=(uint32_t*)xalloc(sizeof(uint32_t)*(inst->table_size?inst->table_size:1)); for(uint32_t i=0;i<inst->table_size;i++) inst->table[i]=~0u; }
  /* element segments (active mode 0/2) */
  for(uint32_t i=0;i<m->nelems;i++){ elemseg_t* e=&m->elems[i]; if((e->mode==0||e->mode==2)&&e->offset_expr&&inst->table){ uint32_t off=(uint32_t)eval_const_expr(inst,e->offset_expr).i32; for(uint32_t j=0;j<e->nfuncs;j++){ uint32_t t=off+j; if(t<inst->table_size) inst->table[t]=e->funcs[j]; } } }
  /* data segments (active mode 0/2) */
  for(uint32_t i=0;i<m->ndatas;i++){ dataseg_t* d=&m->datas[i]; if((d->mode==0||d->mode==2)&&d->offset_expr){ uint32_t off=(uint32_t)eval_const_expr(inst,d->offset_expr).i32; for(uint32_t k=0;k<d->len;k++){ uint64_t a=(uint64_t)off+k; if(a<cap) inst->mem[a]=d->data[k]; } } }
  /* import binds */
  inst->binds=(importbind_t*)xalloc(sizeof(importbind_t)*(m->nimports?m->nimports:1)); xmset(inst->binds,0,sizeof(importbind_t)*(m->nimports?m->nimports:1));
  if(out_status)*out_status=WASM_OK;
  return inst;
}
void wasm_instance_free(wasm_instance_t* inst){ if(!inst)return; xfree(inst->mem); xfree(inst->globals); xfree(inst->table); xfree(inst->binds); xfree(inst); }
void wasm_force_exit(wasm_instance_t* inst, int32_t code){ if(inst){ inst->exited=1; inst->exit_code=code; } }
uint8_t* wasm_memory(wasm_instance_t* inst, uint32_t off, uint32_t len){ uint64_t cap=(uint64_t)inst->mem_pages*WASM_PAGE; if((uint64_t)off+len>cap) return 0; return inst->mem+off; }
uint32_t wasm_memory_size_bytes(wasm_instance_t* inst){ return inst->mem_pages*WASM_PAGE; }
wasm_status_t wasm_register_import(wasm_instance_t* inst, const char* mod, const char* name, wasm_host_fn_t fn, void* user){
  wasm_module_t* m=inst->m; int found=0;
  for(uint32_t i=0;i<m->nimports;i++){ if(m->imports[i].kind==0 && str_eq(m->imports[i].mod,mod) && str_eq(m->imports[i].name,name)){ inst->binds[i].fn=fn; inst->binds[i].user=user; inst->binds[i].bound=1; found=1; } }
  return found?WASM_OK:WASM_OK;
}
int32_t wasm_find_export_func(wasm_instance_t* inst, const char* name){ wasm_module_t* m=inst->m; for(uint32_t i=0;i<m->nexports;i++) if(m->exports[i].kind==0 && str_eq(m->exports[i].name,name)) return (int32_t)m->exports[i].index; return -1; }
int wasm_has_export(wasm_instance_t* inst, const char* name){ wasm_module_t* m=inst->m; for(uint32_t i=0;i<m->nexports;i++) if(str_eq(m->exports[i].name,name)) return 1; return 0; }
const char* wasm_status_str(wasm_status_t s){
  switch(s){
    case WASM_OK:return "ok"; case WASM_TRAP_UNREACHABLE:return "trap:unreachable"; case WASM_TRAP_OOB_MEM:return "trap:oob-memory";
    case WASM_TRAP_OOB_TABLE:return "trap:oob-table"; case WASM_TRAP_DIV0:return "trap:div-by-zero"; case WASM_TRAP_INT_OVERFLOW:return "trap:int-overflow";
    case WASM_TRAP_INVALID_CONV:return "trap:invalid-conversion"; case WASM_TRAP_INDIRECT_TYPE:return "trap:indirect-type-mismatch"; case WASM_TRAP_CALL_NULL:return "trap:call-null";
    case WASM_TRAP_STACK_OVERFLOW:return "trap:stack-overflow"; case WASM_TRAP_UNIMPL_OP:return "trap:unimplemented-opcode"; case WASM_TRAP_EXHAUSTED:return "trap:exhausted";
    case WASM_TRAP_HOST:return "trap:host"; case WASM_ERR_PARSE:return "err:parse"; case WASM_ERR_NO_EXPORT:return "err:no-export";
    case WASM_ERR_BADARG:return "err:bad-arg"; case WASM_ERR_NOMEM:return "err:no-mem"; case WASM_ERR_LINK:return "err:link"; default:return "err:unknown";
  }
}
/* ===================== execution engine ===================== */
uint64_t g_wasm_steps=0;uint64_t g_wasm_step_budget=0;
#define VSTACK_MAX 16384
#define FRAME_MAX  1024
#define LABEL_MAX  256
#define LOCAL_MAX  2048
typedef struct { const uint8_t* tgt; uint32_t sp_at; uint32_t arity; uint8_t is_loop; } label_t;
typedef struct {
  const funcbody_t* body; const uint8_t* ip; const uint8_t* end;
  uint32_t locals_base; uint32_t vsp_base; uint32_t result_arity;
  label_t labels[LABEL_MAX]; int nlabels;
} frame_t;
typedef struct {
  wasm_instance_t* inst; wasm_module_t* m;
  wasm_val_t vs[VSTACK_MAX]; uint32_t sp;
  wasm_val_t locals[LOCAL_MAX];
  frame_t frames[FRAME_MAX]; int nframes;
  wasm_status_t status;
} exec_t;
/* type-of-funcidx -> functype index. funcidx < nimport_funcs => from import; else from functypes[]. */
static uint32_t func_typeidx(wasm_module_t* m, uint32_t fidx){
  if(fidx<m->nimport_funcs){ uint32_t seen=0; for(uint32_t i=0;i<m->nimports;i++){ if(m->imports[i].kind==0){ if(seen==fidx) return m->imports[i].type; seen++; } } return 0; }
  uint32_t d=fidx-m->nimport_funcs; return (d<m->nfuncs)?m->functypes[d]:0;
}
/* import bind index for an imported funcidx */
static int import_bind_index(wasm_module_t* m, uint32_t fidx){ uint32_t seen=0; for(uint32_t i=0;i<m->nimports;i++){ if(m->imports[i].kind==0){ if(seen==fidx) return (int)i; seen++; } } return -1; }
/* block type: returns param count (bp) and result count (br) for a blocktype byte/sleb at *p */
static void blocktype_arity(wasm_module_t* m, const uint8_t** p, uint32_t* bp, uint32_t* br){
  int64_t t=rds64(p);
  if(t==-64){ *bp=0; *br=0; }                       /* 0x40 empty */
  else if(t<0){ *bp=0; *br=1; }                     /* single value type */
  else { uint32_t ti=(uint32_t)t; if(ti<m->ntypes){ *bp=m->types[ti].nparams; *br=m->types[ti].nresults; } else { *bp=0; *br=0; } }
}
/* skip a single instruction's immediates (ip points just past opcode). */
static const uint8_t* skip_immediates(wasm_module_t* m, uint8_t op, const uint8_t* p){
  switch(op){
    case 0x02: case 0x03: case 0x04: { rds64(&p); return p; } /* blocktype */
    case 0x0c: case 0x0d: return skip_leb(p);                 /* br / br_if */
    case 0x0e: { uint32_t n=rdu32(&p); for(uint32_t i=0;i<n+1;i++) p=skip_leb(p); return p; } /* br_table */
    case 0x10: return skip_leb(p);                            /* call */
    case 0x11: { p=skip_leb(p); p=skip_leb(p); return p; }    /* call_indirect: typeidx, tableidx */
    case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: return skip_leb(p); /* local/global */
    case 0x25: case 0x26: return skip_leb(p);                 /* table.get/set */
    case 0x28: case 0x29: case 0x2a: case 0x2b: case 0x2c: case 0x2d: case 0x2e: case 0x2f:
    case 0x30: case 0x31: case 0x32: case 0x33: case 0x34: case 0x35:
    case 0x36: case 0x37: case 0x38: case 0x39: case 0x3a: case 0x3b: case 0x3c: case 0x3d: case 0x3e:
      { p=skip_leb(p); p=skip_leb(p); return p; }             /* mem align+offset */
    case 0x3f: case 0x40: return p+1;                         /* memory.size/grow (reserved byte) */
    case 0x41: { rds32(&p); return p; }
    case 0x42: { rds64(&p); return p; }
    case 0x43: return p+4;
    case 0x44: return p+8;
    case 0xd0: return skip_leb(p);                            /* ref.null */
    case 0xd2: return skip_leb(p);                            /* ref.func */
    case 0xfc: { uint32_t sub=rdu32(&p);
      switch(sub){
        case 8: { p=skip_leb(p); p=skip_leb(p); return p; }   /* memory.init: dataidx, mem */
        case 9: return skip_leb(p);                           /* data.drop */
        case 10: return p+2;                                  /* memory.copy: 2 mem idx */
        case 11: return p+1;                                  /* memory.fill: mem idx */
        case 12: { p=skip_leb(p); p=skip_leb(p); return p; }  /* table.init */
        case 13: return skip_leb(p);                          /* elem.drop */
        case 14: { p=skip_leb(p); p=skip_leb(p); return p; }  /* table.copy */
        case 15: case 16: case 17: return skip_leb(p);        /* table.grow/size/fill */
        default: return p;
      } }
    default: return p; /* 0-immediate ops */
  }
}
/* scan from ip (just after a block/loop/if opcode+blocktype) to the matching 0x0b. Returns ptr AFTER the end. */
static const uint8_t* scan_block_end(wasm_module_t* m, const uint8_t* p, const uint8_t* end){
  int depth=1;
  while(p<end){ uint8_t op=*p++;
    if(op==0x02||op==0x03||op==0x04){ rds64(&p); depth++; }
    else if(op==0x0b){ depth--; if(depth==0) return p; }
    else p=skip_immediates(m,op,p);
  }
  return p;
}
/* scan to the 'else' (0x05) at this block's depth, or to end if none. Returns ptr AFTER else/end. */
static const uint8_t* scan_to_else(wasm_module_t* m, const uint8_t* p, const uint8_t* end, int* found_else){
  int depth=1; *found_else=0;
  while(p<end){ uint8_t op=*p++;
    if(op==0x02||op==0x03||op==0x04){ rds64(&p); depth++; }
    else if(op==0x0b){ depth--; if(depth==0) return p; }
    else if(op==0x05 && depth==1){ *found_else=1; return p; }
    else p=skip_immediates(m,op,p);
  }
  return p;
}
/* float<->bits reinterpret helpers */
static uint32_t f2u(float f){ uint32_t u; xmcpy(&u,&f,4); return u; }
static float u2f(uint32_t u){ float f; xmcpy(&f,&u,4); return f; }
static uint64_t d2u(double d){ uint64_t u; xmcpy(&u,&d,8); return u; }
static double u2d(uint64_t u){ double d; xmcpy(&d,&u,8); return d; }
/* memory grow */
static int mem_grow(wasm_instance_t* inst, uint32_t delta){
  uint32_t old=inst->mem_pages; uint64_t want=(uint64_t)old+delta;
  if(want>inst->mem_max_pages || want>65536u) return -1;
  uint64_t newcap=want*WASM_PAGE; if(newcap==0) newcap=WASM_PAGE;
  uint8_t* nm=(uint8_t*)xalloc((size_t)newcap); if(!nm) return -1;
  xmset(nm,0,(size_t)newcap);
  uint64_t oldcap=(uint64_t)old*WASM_PAGE; if(oldcap) xmcpy(nm,inst->mem,(size_t)oldcap);
  xfree(inst->mem); inst->mem=nm; inst->mem_pages=(uint32_t)want;
  return (int)old;
}
/* forward decl */
static wasm_status_t exec_run(exec_t* E);
/* set up a new frame for a defined function call. caller has pushed args onto E->vs already. */
static wasm_status_t push_frame(exec_t* E, uint32_t fidx){
  wasm_module_t* m=E->m;
  if(fidx<m->nimport_funcs) return WASM_ERR_LINK; /* should be dispatched as import */
  uint32_t d=fidx-m->nimport_funcs;
  if(d>=m->nbodies) return WASM_ERR_LINK;
  const funcbody_t* body=&m->bodies[d];
  uint32_t ti=m->functypes[d]; functype_t* ft=&m->types[ti];
  if(E->nframes>=FRAME_MAX) return WASM_TRAP_STACK_OVERFLOW;
  frame_t* fr=&E->frames[E->nframes];
  /* locals = params (popped from vs) + declared locals (zeroed) */
  uint32_t nparams=ft->nparams; uint32_t total=nparams+body->nlocals;
  /* current locals base: stack the locals of all frames contiguously */
  uint32_t lb = (E->nframes==0)?0:(E->frames[E->nframes-1].locals_base + E->frames[E->nframes-1].body->nlocals + m->types[E->frames[E->nframes-1].body->typeidx].nparams);
  if(lb+total>LOCAL_MAX) return WASM_TRAP_STACK_OVERFLOW;
  if(E->sp<nparams) return WASM_TRAP_EXHAUSTED;
  for(uint32_t i=0;i<nparams;i++) E->locals[lb+nparams-1-i]=E->vs[--E->sp];
  for(uint32_t i=0;i<body->nlocals;i++) E->locals[lb+nparams+i].bits=0;
  fr->body=body; fr->ip=body->code; fr->end=body->code_end;
  fr->locals_base=lb; fr->vsp_base=E->sp; fr->result_arity=ft->nresults; fr->nlabels=0;
  E->nframes++;
  return WASM_OK;
}
/* dispatch an imported function call */
static wasm_status_t call_import(exec_t* E, uint32_t fidx){
  wasm_module_t* m=E->m; int bi=import_bind_index(m,fidx); if(bi<0) return WASM_ERR_LINK;
  importbind_t* b=&E->inst->binds[bi];
  uint32_t ti=m->imports[bi].type; functype_t* ft=&m->types[ti];
  if(!b->bound||!b->fn){ char msg[128]; const char* nm=m->imports[bi].name; int j=0; const char* pre="[wasm] unbound import: "; while(pre[j]){msg[j]=pre[j];j++;} int k=0; while(nm[k]&&j<120){msg[j++]=nm[k++];} msg[j]=0; xlog(msg); return WASM_ERR_LINK; }
  uint32_t np=ft->nparams, nr=ft->nresults;
  if(E->sp<np) return WASM_TRAP_EXHAUSTED;
  wasm_val_t args[32], res[8]; if(np>32||nr>8) return WASM_TRAP_EXHAUSTED;
  for(uint32_t i=0;i<np;i++) args[i]=E->vs[E->sp-np+i];
  E->sp-=np;
  for(uint32_t i=0;i<nr;i++) res[i].bits=0;
  wasm_status_t st=b->fn(E->inst,b->user,args,np,res,nr);
  if(st!=WASM_OK) return st;
  if(E->inst->exited) return WASM_OK;
  for(uint32_t i=0;i<nr;i++) E->vs[E->sp++]=res[i];
  return WASM_OK;
}
/* trap-checked memory access macros within exec_run; sets E->status and goes to trap. */
#define MEMCAP ((uint64_t)E->inst->mem_pages*WASM_PAGE)
#define PUSH(v) do{ if(E->sp>=VSTACK_MAX){E->status=WASM_TRAP_STACK_OVERFLOW;goto trap;} E->vs[E->sp++]=(v);}while(0)
#define POP() (E->vs[--E->sp])
static wasm_status_t exec_run(exec_t* E){
  wasm_module_t* m=E->m;
  while(E->nframes>0){
    frame_t* fr=&E->frames[E->nframes-1];
    const uint8_t* ip=fr->ip; const uint8_t* fend=fr->end;
    /* run instructions in this frame until it returns/calls */
    for(;;){
      if(E->inst->exited){ return WASM_OK; }
      if(g_wasm_step_budget&&++g_wasm_steps>g_wasm_step_budget){ E->status=WASM_TRAP_EXHAUSTED; goto trap; }
      if(ip>=fend){ /* implicit return at end of body */ goto do_return; }
      uint8_t op=*ip++;
      switch(op){
      case 0x00: E->status=WASM_TRAP_UNREACHABLE; goto trap;          /* unreachable */
      case 0x01: break;                                               /* nop */
      case 0x02: { uint32_t bp,br; const uint8_t* q=ip; blocktype_arity(m,&q,&bp,&br); ip=q; const uint8_t* e=scan_block_end(m,ip,fend); if(fr->nlabels>=LABEL_MAX){E->status=WASM_TRAP_STACK_OVERFLOW;goto trap;} fr->labels[fr->nlabels].tgt=e; fr->labels[fr->nlabels].sp_at=E->sp-bp; fr->labels[fr->nlabels].arity=br; fr->labels[fr->nlabels].is_loop=0; fr->nlabels++; break; }
      case 0x03: { uint32_t bp,br; const uint8_t* q=ip; blocktype_arity(m,&q,&bp,&br); ip=q; if(fr->nlabels>=LABEL_MAX){E->status=WASM_TRAP_STACK_OVERFLOW;goto trap;} fr->labels[fr->nlabels].tgt=ip; fr->labels[fr->nlabels].sp_at=E->sp-bp; fr->labels[fr->nlabels].arity=bp; fr->labels[fr->nlabels].is_loop=1; fr->nlabels++; break; } /* loop: branch arity = params */
      case 0x04: { uint32_t bp,br; const uint8_t* q=ip; blocktype_arity(m,&q,&bp,&br); ip=q; int32_t cond=POP().i32; const uint8_t* e=scan_block_end(m,ip,fend); if(fr->nlabels>=LABEL_MAX){E->status=WASM_TRAP_STACK_OVERFLOW;goto trap;} fr->labels[fr->nlabels].tgt=e; fr->labels[fr->nlabels].sp_at=E->sp-bp; fr->labels[fr->nlabels].arity=br; fr->labels[fr->nlabels].is_loop=0; fr->nlabels++; if(cond==0){ int fe; const uint8_t* el=scan_to_else(m,ip,fend,&fe); ip=fe?el:el; } break; }
      case 0x05: { /* else: reached after running the 'then' arm; jump to this block's end and pop the label */ if(fr->nlabels>0){ ip=fr->labels[fr->nlabels-1].tgt; fr->nlabels--; } break; }
      case 0x0b: { /* end of a block/loop/if */ if(fr->nlabels>0) fr->nlabels--; else goto do_return; break; }
      case 0x0c: { uint32_t L=rdu32(&ip); goto do_branch; do_branch: { if(L>=(uint32_t)fr->nlabels){E->status=WASM_TRAP_EXHAUSTED;goto trap;} label_t* lab=&fr->labels[fr->nlabels-1-L]; uint32_t ar=lab->arity; for(uint32_t i=0;i<ar;i++) E->vs[lab->sp_at+i]=E->vs[E->sp-ar+i]; E->sp=lab->sp_at+ar; ip=lab->tgt; fr->nlabels=(int)(fr->nlabels-1-L)+(lab->is_loop?1:0); } break; }
      case 0x0d: { uint32_t L=rdu32(&ip); int32_t c=POP().i32; if(c){ if(L>=(uint32_t)fr->nlabels){E->status=WASM_TRAP_EXHAUSTED;goto trap;} label_t* lab=&fr->labels[fr->nlabels-1-L]; uint32_t ar=lab->arity; for(uint32_t i=0;i<ar;i++) E->vs[lab->sp_at+i]=E->vs[E->sp-ar+i]; E->sp=lab->sp_at+ar; ip=lab->tgt; fr->nlabels=(int)(fr->nlabels-1-L)+(lab->is_loop?1:0); } break; }
      case 0x0e: { uint32_t n=rdu32(&ip); int32_t idx=POP().i32; uint32_t L; const uint8_t* tp=ip; uint32_t chosen=0; /* read table */ uint32_t* targets=0; /* parse inline */ uint32_t Lsel; { /* iterate */ uint32_t pick=(idx<0||(uint32_t)idx>=n)?n:(uint32_t)idx; for(uint32_t i=0;i<=n;i++){ uint32_t v=rdu32(&ip); if(i==pick) chosen=v; } L=chosen; } if(L>=(uint32_t)fr->nlabels){E->status=WASM_TRAP_EXHAUSTED;goto trap;} label_t* lab=&fr->labels[fr->nlabels-1-L]; uint32_t ar=lab->arity; for(uint32_t i=0;i<ar;i++) E->vs[lab->sp_at+i]=E->vs[E->sp-ar+i]; E->sp=lab->sp_at+ar; ip=lab->tgt; fr->nlabels=(int)(fr->nlabels-1-L)+(lab->is_loop?1:0); (void)tp;(void)targets;(void)Lsel; break; }
      case 0x0f: goto do_return;                                       /* return */
      case 0x10: { uint32_t f=rdu32(&ip); fr->ip=ip; /* save */ if(f<m->nimport_funcs){ wasm_status_t st=call_import(E,f); if(st!=WASM_OK){E->status=st;goto trap;} if(E->inst->exited)return WASM_OK; ip=fr->ip; break; } else { wasm_status_t st=push_frame(E,f); if(st!=WASM_OK){E->status=st;goto trap;} goto reenter; } }
      case 0x11: { uint32_t ti=rdu32(&ip); rdu32(&ip); int32_t ix=POP().i32; if(!E->inst->table||(uint32_t)ix>=E->inst->table_size){E->status=WASM_TRAP_OOB_TABLE;goto trap;} uint32_t f=E->inst->table[ix]; if(f==~0u){E->status=WASM_TRAP_CALL_NULL;goto trap;} if(func_typeidx(m,f)!=ti){ /* allow structural match */ functype_t* a=&m->types[ti]; functype_t* b=&m->types[func_typeidx(m,f)]; int ok=(a->nparams==b->nparams&&a->nresults==b->nresults); for(uint32_t z=0;ok&&z<a->nparams;z++) ok=(a->params[z]==b->params[z]); for(uint32_t z=0;ok&&z<a->nresults;z++) ok=(a->results[z]==b->results[z]); if(!ok){E->status=WASM_TRAP_INDIRECT_TYPE;goto trap;} } fr->ip=ip; if(f<m->nimport_funcs){ wasm_status_t st=call_import(E,f); if(st!=WASM_OK){E->status=st;goto trap;} if(E->inst->exited)return WASM_OK; ip=fr->ip; break; } else { wasm_status_t st=push_frame(E,f); if(st!=WASM_OK){E->status=st;goto trap;} goto reenter; } }
      case 0x1a: E->sp--; break;                                        /* drop */
      case 0x1b: { int32_t c=POP().i32; wasm_val_t b=POP(); wasm_val_t a=POP(); PUSH(c?a:b); break; } /* select */
      case 0x1c: { rdu32(&ip); /* select t */ int32_t c=POP().i32; wasm_val_t b=POP(); wasm_val_t a=POP(); PUSH(c?a:b); break; }
      case 0x20: { uint32_t l=rdu32(&ip); PUSH(E->locals[fr->locals_base+l]); break; }
      case 0x21: { uint32_t l=rdu32(&ip); E->locals[fr->locals_base+l]=POP(); break; }
      case 0x22: { uint32_t l=rdu32(&ip); E->locals[fr->locals_base+l]=E->vs[E->sp-1]; break; }
      case 0x23: { uint32_t g=rdu32(&ip); PUSH(E->inst->globals[g]); break; }
      case 0x24: { uint32_t g=rdu32(&ip); E->inst->globals[g]=POP(); break; }
      case 0x25: { uint32_t t=rdu32(&ip); (void)t; int32_t ix=POP().i32; wasm_val_t v; v.i32=(E->inst->table&&(uint32_t)ix<E->inst->table_size)?(int32_t)E->inst->table[ix]:-1; PUSH(v); break; }
      case 0x26: { uint32_t t=rdu32(&ip); (void)t; wasm_val_t v=POP(); int32_t ix=POP().i32; if(E->inst->table&&(uint32_t)ix<E->inst->table_size) E->inst->table[ix]=(uint32_t)v.i32; break; }
      /* ---- memory loads ---- */
      case 0x28: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+4>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; wasm_val_t v; v.i32=(int32_t)((uint32_t)mp[0]|((uint32_t)mp[1]<<8)|((uint32_t)mp[2]<<16)|((uint32_t)mp[3]<<24)); PUSH(v); break; }
      case 0x29: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+8>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; uint64_t r=0; for(int i=0;i<8;i++) r|=(uint64_t)mp[i]<<(8*i); wasm_val_t v; v.i64=(int64_t)r; PUSH(v); break; }
      case 0x2a: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+4>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; uint32_t u=(uint32_t)mp[0]|((uint32_t)mp[1]<<8)|((uint32_t)mp[2]<<16)|((uint32_t)mp[3]<<24); wasm_val_t v; v.f32=u2f(u); PUSH(v); break; }
      case 0x2b: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+8>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; uint64_t u=0; for(int i=0;i<8;i++) u|=(uint64_t)mp[i]<<(8*i); wasm_val_t v; v.f64=u2d(u); PUSH(v); break; }
      case 0x2c: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+1>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} wasm_val_t v; v.i32=(int32_t)(int8_t)E->inst->mem[a]; PUSH(v); break; } /* i32.load8_s */
      case 0x2d: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+1>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} wasm_val_t v; v.i32=(int32_t)(uint32_t)E->inst->mem[a]; PUSH(v); break; } /* i32.load8_u */
      case 0x2e: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+2>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; int16_t s=(int16_t)((uint16_t)mp[0]|((uint16_t)mp[1]<<8)); wasm_val_t v; v.i32=(int32_t)s; PUSH(v); break; }
      case 0x2f: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+2>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; uint32_t u=(uint32_t)mp[0]|((uint32_t)mp[1]<<8); wasm_val_t v; v.i32=(int32_t)u; PUSH(v); break; }
      case 0x30: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+1>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} wasm_val_t v; v.i64=(int64_t)(int8_t)E->inst->mem[a]; PUSH(v); break; } /* i64.load8_s */
      case 0x31: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+1>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} wasm_val_t v; v.i64=(int64_t)(uint64_t)E->inst->mem[a]; PUSH(v); break; }
      case 0x32: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+2>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; int16_t s=(int16_t)((uint16_t)mp[0]|((uint16_t)mp[1]<<8)); wasm_val_t v; v.i64=(int64_t)s; PUSH(v); break; }
      case 0x33: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+2>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; uint64_t u=(uint64_t)mp[0]|((uint64_t)mp[1]<<8); wasm_val_t v; v.i64=(int64_t)u; PUSH(v); break; }
      case 0x34: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+4>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; int32_t s=(int32_t)((uint32_t)mp[0]|((uint32_t)mp[1]<<8)|((uint32_t)mp[2]<<16)|((uint32_t)mp[3]<<24)); wasm_val_t v; v.i64=(int64_t)s; PUSH(v); break; } /* i64.load32_s */
      case 0x35: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+4>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; uint32_t u=(uint32_t)mp[0]|((uint32_t)mp[1]<<8)|((uint32_t)mp[2]<<16)|((uint32_t)mp[3]<<24); wasm_val_t v; v.i64=(int64_t)(uint64_t)u; PUSH(v); break; }
      /* ---- memory stores ---- */
      case 0x36: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t val=(uint32_t)POP().i32; uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+4>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; mp[0]=(uint8_t)val; mp[1]=(uint8_t)(val>>8); mp[2]=(uint8_t)(val>>16); mp[3]=(uint8_t)(val>>24); break; }
      case 0x37: { rdu32(&ip); uint32_t off=rdu32(&ip); uint64_t val=(uint64_t)POP().i64; uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+8>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; for(int i=0;i<8;i++) mp[i]=(uint8_t)(val>>(8*i)); break; }
      case 0x38: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t u=f2u(POP().f32); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+4>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; mp[0]=(uint8_t)u; mp[1]=(uint8_t)(u>>8); mp[2]=(uint8_t)(u>>16); mp[3]=(uint8_t)(u>>24); break; }
      case 0x39: { rdu32(&ip); uint32_t off=rdu32(&ip); uint64_t u=d2u(POP().f64); uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+8>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; for(int i=0;i<8;i++) mp[i]=(uint8_t)(u>>(8*i)); break; }
      case 0x3a: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t val=(uint32_t)POP().i32; uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+1>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} E->inst->mem[a]=(uint8_t)val; break; }
      case 0x3b: { rdu32(&ip); uint32_t off=rdu32(&ip); uint32_t val=(uint32_t)POP().i32; uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+2>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; mp[0]=(uint8_t)val; mp[1]=(uint8_t)(val>>8); break; }
      case 0x3c: { rdu32(&ip); uint32_t off=rdu32(&ip); uint64_t val=(uint64_t)POP().i64; uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+1>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} E->inst->mem[a]=(uint8_t)val; break; }
      case 0x3d: { rdu32(&ip); uint32_t off=rdu32(&ip); uint64_t val=(uint64_t)POP().i64; uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+2>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; mp[0]=(uint8_t)val; mp[1]=(uint8_t)(val>>8); break; }
      case 0x3e: { rdu32(&ip); uint32_t off=rdu32(&ip); uint64_t val=(uint64_t)POP().i64; uint32_t a=(uint32_t)POP().i32+off; if((uint64_t)a+4>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} uint8_t* mp=E->inst->mem+a; mp[0]=(uint8_t)val; mp[1]=(uint8_t)(val>>8); mp[2]=(uint8_t)(val>>16); mp[3]=(uint8_t)(val>>24); break; }
      case 0x3f: { ip++; wasm_val_t v; v.i32=(int32_t)E->inst->mem_pages; PUSH(v); break; }     /* memory.size */
      case 0x40: { ip++; int32_t d=POP().i32; int r=mem_grow(E->inst,(uint32_t)d); wasm_val_t v; v.i32=r; PUSH(v); break; } /* memory.grow */
      /* ---- constants ---- */
      case 0x41: { wasm_val_t v; v.i32=rds32(&ip); PUSH(v); break; }
      case 0x42: { wasm_val_t v; v.i64=rds64(&ip); PUSH(v); break; }
      case 0x43: { uint32_t u=(uint32_t)ip[0]|((uint32_t)ip[1]<<8)|((uint32_t)ip[2]<<16)|((uint32_t)ip[3]<<24); ip+=4; wasm_val_t v; v.f32=u2f(u); PUSH(v); break; }
      case 0x44: { uint64_t u=0; for(int i=0;i<8;i++) u|=(uint64_t)ip[i]<<(8*i); ip+=8; wasm_val_t v; v.f64=u2d(u); PUSH(v); break; }
      /* ---- i32 compare ---- */
      case 0x45: { wasm_val_t v; v.i32=(E->vs[E->sp-1].i32==0); E->vs[E->sp-1]=v; break; }
      case 0x46: { int32_t b=POP().i32,a=POP().i32; wasm_val_t v; v.i32=(a==b); PUSH(v); break; }
      case 0x47: { int32_t b=POP().i32,a=POP().i32; wasm_val_t v; v.i32=(a!=b); PUSH(v); break; }
      case 0x48: { int32_t b=POP().i32,a=POP().i32; wasm_val_t v; v.i32=(a<b); PUSH(v); break; }
      case 0x49: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(a<b); PUSH(v); break; }
      case 0x4a: { int32_t b=POP().i32,a=POP().i32; wasm_val_t v; v.i32=(a>b); PUSH(v); break; }
      case 0x4b: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(a>b); PUSH(v); break; }
      case 0x4c: { int32_t b=POP().i32,a=POP().i32; wasm_val_t v; v.i32=(a<=b); PUSH(v); break; }
      case 0x4d: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(a<=b); PUSH(v); break; }
      case 0x4e: { int32_t b=POP().i32,a=POP().i32; wasm_val_t v; v.i32=(a>=b); PUSH(v); break; }
      case 0x4f: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(a>=b); PUSH(v); break; }
      /* ---- i64 compare ---- */
      case 0x50: { wasm_val_t v; v.i32=(E->vs[E->sp-1].i64==0); E->vs[E->sp-1]=v; break; }
      case 0x51: { int64_t b=POP().i64,a=POP().i64; wasm_val_t v; v.i32=(a==b); PUSH(v); break; }
      case 0x52: { int64_t b=POP().i64,a=POP().i64; wasm_val_t v; v.i32=(a!=b); PUSH(v); break; }
      case 0x53: { int64_t b=POP().i64,a=POP().i64; wasm_val_t v; v.i32=(a<b); PUSH(v); break; }
      case 0x54: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; wasm_val_t v; v.i32=(a<b); PUSH(v); break; }
      case 0x55: { int64_t b=POP().i64,a=POP().i64; wasm_val_t v; v.i32=(a>b); PUSH(v); break; }
      case 0x56: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; wasm_val_t v; v.i32=(a>b); PUSH(v); break; }
      case 0x57: { int64_t b=POP().i64,a=POP().i64; wasm_val_t v; v.i32=(a<=b); PUSH(v); break; }
      case 0x58: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; wasm_val_t v; v.i32=(a<=b); PUSH(v); break; }
      case 0x59: { int64_t b=POP().i64,a=POP().i64; wasm_val_t v; v.i32=(a>=b); PUSH(v); break; }
      case 0x5a: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; wasm_val_t v; v.i32=(a>=b); PUSH(v); break; }
      /* ---- f32 compare ---- */
      case 0x5b: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.i32=(a==b); PUSH(v); break; }
      case 0x5c: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.i32=(a!=b); PUSH(v); break; }
      case 0x5d: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.i32=(a<b); PUSH(v); break; }
      case 0x5e: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.i32=(a>b); PUSH(v); break; }
      case 0x5f: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.i32=(a<=b); PUSH(v); break; }
      case 0x60: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.i32=(a>=b); PUSH(v); break; }
      /* ---- f64 compare ---- */
      case 0x61: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.i32=(a==b); PUSH(v); break; }
      case 0x62: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.i32=(a!=b); PUSH(v); break; }
      case 0x63: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.i32=(a<b); PUSH(v); break; }
      case 0x64: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.i32=(a>b); PUSH(v); break; }
      case 0x65: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.i32=(a<=b); PUSH(v); break; }
      case 0x66: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.i32=(a>=b); PUSH(v); break; }
      /* ---- i32 arithmetic/bitwise ---- */
      case 0x67: { uint32_t a=(uint32_t)POP().i32; wasm_val_t v; v.i32=a?(int32_t)__builtin_clz(a):32; PUSH(v); break; }
      case 0x68: { uint32_t a=(uint32_t)POP().i32; wasm_val_t v; v.i32=a?(int32_t)__builtin_ctz(a):32; PUSH(v); break; }
      case 0x69: { uint32_t a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(int32_t)__builtin_popcount(a); PUSH(v); break; }
      case 0x6a: { int32_t b=POP().i32,a=POP().i32; wasm_val_t v; v.i32=(int32_t)((uint32_t)a+(uint32_t)b); PUSH(v); break; }
      case 0x6b: { int32_t b=POP().i32,a=POP().i32; wasm_val_t v; v.i32=(int32_t)((uint32_t)a-(uint32_t)b); PUSH(v); break; }
      case 0x6c: { int32_t b=POP().i32,a=POP().i32; wasm_val_t v; v.i32=(int32_t)((uint32_t)a*(uint32_t)b); PUSH(v); break; }
      case 0x6d: { int32_t b=POP().i32,a=POP().i32; if(b==0){E->status=WASM_TRAP_DIV0;goto trap;} if(a==(int32_t)0x80000000&&b==-1){E->status=WASM_TRAP_INT_OVERFLOW;goto trap;} wasm_val_t v; v.i32=a/b; PUSH(v); break; }
      case 0x6e: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; if(b==0){E->status=WASM_TRAP_DIV0;goto trap;} wasm_val_t v; v.i32=(int32_t)(a/b); PUSH(v); break; }
      case 0x6f: { int32_t b=POP().i32,a=POP().i32; if(b==0){E->status=WASM_TRAP_DIV0;goto trap;} wasm_val_t v; v.i32=(b==-1)?0:(a%b); PUSH(v); break; }
      case 0x70: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; if(b==0){E->status=WASM_TRAP_DIV0;goto trap;} wasm_val_t v; v.i32=(int32_t)(a%b); PUSH(v); break; }
      case 0x71: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(int32_t)(a&b); PUSH(v); break; }
      case 0x72: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(int32_t)(a|b); PUSH(v); break; }
      case 0x73: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(int32_t)(a^b); PUSH(v); break; }
      case 0x74: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(int32_t)(a<<(b&31)); PUSH(v); break; }
      case 0x75: { uint32_t b=(uint32_t)POP().i32; int32_t a=POP().i32; wasm_val_t v; v.i32=a>>(b&31); PUSH(v); break; }
      case 0x76: { uint32_t b=(uint32_t)POP().i32,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(int32_t)(a>>(b&31)); PUSH(v); break; }
      case 0x77: { uint32_t b=(uint32_t)POP().i32&31,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(int32_t)(b?((a<<b)|(a>>(32-b))):a); PUSH(v); break; }
      case 0x78: { uint32_t b=(uint32_t)POP().i32&31,a=(uint32_t)POP().i32; wasm_val_t v; v.i32=(int32_t)(b?((a>>b)|(a<<(32-b))):a); PUSH(v); break; }
      /* ---- i64 arithmetic/bitwise ---- */
      case 0x79: { uint64_t a=(uint64_t)POP().i64; wasm_val_t v; v.i64=a?(int64_t)__builtin_clzll(a):64; PUSH(v); break; }
      case 0x7a: { uint64_t a=(uint64_t)POP().i64; wasm_val_t v; v.i64=a?(int64_t)__builtin_ctzll(a):64; PUSH(v); break; }
      case 0x7b: { uint64_t a=(uint64_t)POP().i64; wasm_val_t v; v.i64=(int64_t)__builtin_popcountll(a); PUSH(v); break; }
      case 0x7c: { int64_t b=POP().i64,a=POP().i64; wasm_val_t v; v.i64=(int64_t)((uint64_t)a+(uint64_t)b); PUSH(v); break; }
      case 0x7d: { int64_t b=POP().i64,a=POP().i64; wasm_val_t v; v.i64=(int64_t)((uint64_t)a-(uint64_t)b); PUSH(v); break; }
      case 0x7e: { int64_t b=POP().i64,a=POP().i64; wasm_val_t v; v.i64=(int64_t)((uint64_t)a*(uint64_t)b); PUSH(v); break; }
      case 0x7f: { int64_t b=POP().i64,a=POP().i64; if(b==0){E->status=WASM_TRAP_DIV0;goto trap;} if(a==(int64_t)0x8000000000000000ll&&b==-1){E->status=WASM_TRAP_INT_OVERFLOW;goto trap;} wasm_val_t v; v.i64=a/b; PUSH(v); break; }
      case 0x80: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; if(b==0){E->status=WASM_TRAP_DIV0;goto trap;} wasm_val_t v; v.i64=(int64_t)(a/b); PUSH(v); break; }
      case 0x81: { int64_t b=POP().i64,a=POP().i64; if(b==0){E->status=WASM_TRAP_DIV0;goto trap;} wasm_val_t v; v.i64=(b==-1)?0:(a%b); PUSH(v); break; }
      case 0x82: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; if(b==0){E->status=WASM_TRAP_DIV0;goto trap;} wasm_val_t v; v.i64=(int64_t)(a%b); PUSH(v); break; }
      case 0x83: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; wasm_val_t v; v.i64=(int64_t)(a&b); PUSH(v); break; }
      case 0x84: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; wasm_val_t v; v.i64=(int64_t)(a|b); PUSH(v); break; }
      case 0x85: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; wasm_val_t v; v.i64=(int64_t)(a^b); PUSH(v); break; }
      case 0x86: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; wasm_val_t v; v.i64=(int64_t)(a<<(b&63)); PUSH(v); break; }
      case 0x87: { uint64_t b=(uint64_t)POP().i64; int64_t a=POP().i64; wasm_val_t v; v.i64=a>>(b&63); PUSH(v); break; }
      case 0x88: { uint64_t b=(uint64_t)POP().i64,a=(uint64_t)POP().i64; wasm_val_t v; v.i64=(int64_t)(a>>(b&63)); PUSH(v); break; }
      case 0x89: { uint64_t b=(uint64_t)POP().i64&63,a=(uint64_t)POP().i64; wasm_val_t v; v.i64=(int64_t)(b?((a<<b)|(a>>(64-b))):a); PUSH(v); break; }
      case 0x8a: { uint64_t b=(uint64_t)POP().i64&63,a=(uint64_t)POP().i64; wasm_val_t v; v.i64=(int64_t)(b?((a>>b)|(a<<(64-b))):a); PUSH(v); break; }
      /* ---- f32 arithmetic ---- */
      case 0x8b: { float a=POP().f32; wasm_val_t v; v.f32=wfabsf(a); PUSH(v); break; }
      case 0x8c: { float a=POP().f32; wasm_val_t v; v.f32=-a; PUSH(v); break; }
      case 0x8d: { float a=POP().f32; wasm_val_t v; v.f32=wceilf(a); PUSH(v); break; }
      case 0x8e: { float a=POP().f32; wasm_val_t v; v.f32=wfloorf(a); PUSH(v); break; }
      case 0x8f: { float a=POP().f32; wasm_val_t v; v.f32=wtruncf(a); PUSH(v); break; }
      case 0x90: { float a=POP().f32; wasm_val_t v; v.f32=wnearestf(a); PUSH(v); break; }
      case 0x91: { float a=POP().f32; wasm_val_t v; v.f32=wsqrtf(a); PUSH(v); break; }
      case 0x92: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.f32=a+b; PUSH(v); break; }
      case 0x93: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.f32=a-b; PUSH(v); break; }
      case 0x94: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.f32=a*b; PUSH(v); break; }
      case 0x95: { float b=POP().f32,a=POP().f32; wasm_val_t v; v.f32=a/b; PUSH(v); break; }
      case 0x96: { float b=POP().f32,a=POP().f32; wasm_val_t v; if(wisnanf(a)||wisnanf(b)) v.f32=a+b; else if(a==b) v.f32=(f2u(a)&0x80000000u)?a:b; else v.f32=a<b?a:b; PUSH(v); break; }
      case 0x97: { float b=POP().f32,a=POP().f32; wasm_val_t v; if(wisnanf(a)||wisnanf(b)) v.f32=a+b; else if(a==b) v.f32=(f2u(a)&0x80000000u)?b:a; else v.f32=a>b?a:b; PUSH(v); break; }
      case 0x98: { float b=POP().f32,a=POP().f32; wasm_val_t v; uint32_t sb=f2u(b)&0x80000000u; uint32_t ua=f2u(a)&0x7fffffffu; v.f32=u2f(ua|sb); PUSH(v); break; } /* copysign */
      /* ---- f64 arithmetic ---- */
      case 0x99: { double a=POP().f64; wasm_val_t v; v.f64=wfabsd(a); PUSH(v); break; }
      case 0x9a: { double a=POP().f64; wasm_val_t v; v.f64=-a; PUSH(v); break; }
      case 0x9b: { double a=POP().f64; wasm_val_t v; v.f64=wceild(a); PUSH(v); break; }
      case 0x9c: { double a=POP().f64; wasm_val_t v; v.f64=wfloord(a); PUSH(v); break; }
      case 0x9d: { double a=POP().f64; wasm_val_t v; v.f64=wtruncd(a); PUSH(v); break; }
      case 0x9e: { double a=POP().f64; wasm_val_t v; v.f64=wnearestd(a); PUSH(v); break; }
      case 0x9f: { double a=POP().f64; wasm_val_t v; v.f64=wsqrtd(a); PUSH(v); break; }
      case 0xa0: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.f64=a+b; PUSH(v); break; }
      case 0xa1: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.f64=a-b; PUSH(v); break; }
      case 0xa2: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.f64=a*b; PUSH(v); break; }
      case 0xa3: { double b=POP().f64,a=POP().f64; wasm_val_t v; v.f64=a/b; PUSH(v); break; }
      case 0xa4: { double b=POP().f64,a=POP().f64; wasm_val_t v; if(wisnand(a)||wisnand(b)) v.f64=a+b; else if(a==b) v.f64=(d2u(a)&0x8000000000000000ull)?a:b; else v.f64=a<b?a:b; PUSH(v); break; }
      case 0xa5: { double b=POP().f64,a=POP().f64; wasm_val_t v; if(wisnand(a)||wisnand(b)) v.f64=a+b; else if(a==b) v.f64=(d2u(a)&0x8000000000000000ull)?b:a; else v.f64=a>b?a:b; PUSH(v); break; }
      case 0xa6: { double b=POP().f64,a=POP().f64; wasm_val_t v; uint64_t sb=d2u(b)&0x8000000000000000ull; uint64_t ua=d2u(a)&0x7fffffffffffffffull; v.f64=u2d(ua|sb); PUSH(v); break; }
      /* ---- conversions ---- */
      case 0xa7: { uint64_t a=(uint64_t)POP().i64; wasm_val_t v; v.i32=(int32_t)(uint32_t)a; PUSH(v); break; } /* i32.wrap_i64 */
      case 0xa8: { float a=POP().f32; if(wisnanf(a)||a>=2147483648.0f||a<-2147483648.0f){E->status=WASM_TRAP_INVALID_CONV;goto trap;} wasm_val_t v; v.i32=(int32_t)a; PUSH(v); break; } /* i32.trunc_f32_s */
      case 0xa9: { float a=POP().f32; if(wisnanf(a)||a>=4294967296.0f||a<=-1.0f){E->status=WASM_TRAP_INVALID_CONV;goto trap;} wasm_val_t v; v.i32=(int32_t)(uint32_t)a; PUSH(v); break; } /* i32.trunc_f32_u */
      case 0xaa: { double a=POP().f64; if(wisnand(a)||a>=2147483648.0||a<-2147483648.0){E->status=WASM_TRAP_INVALID_CONV;goto trap;} wasm_val_t v; v.i32=(int32_t)a; PUSH(v); break; } /* i32.trunc_f64_s */
      case 0xab: { double a=POP().f64; if(wisnand(a)||a>=4294967296.0||a<=-1.0){E->status=WASM_TRAP_INVALID_CONV;goto trap;} wasm_val_t v; v.i32=(int32_t)(uint32_t)a; PUSH(v); break; } /* i32.trunc_f64_u */
      case 0xac: { int32_t a=POP().i32; wasm_val_t v; v.i64=(int64_t)a; PUSH(v); break; } /* i64.extend_i32_s */
      case 0xad: { uint32_t a=(uint32_t)POP().i32; wasm_val_t v; v.i64=(int64_t)(uint64_t)a; PUSH(v); break; } /* i64.extend_i32_u */
      case 0xae: { float a=POP().f32; if(wisnanf(a)||a>=9223372036854775808.0f||a<-9223372036854775808.0f){E->status=WASM_TRAP_INVALID_CONV;goto trap;} wasm_val_t v; v.i64=(int64_t)a; PUSH(v); break; } /* i64.trunc_f32_s */
      case 0xaf: { float a=POP().f32; if(wisnanf(a)||a>=18446744073709551616.0f||a<=-1.0f){E->status=WASM_TRAP_INVALID_CONV;goto trap;} wasm_val_t v; v.i64=(int64_t)(uint64_t)a; PUSH(v); break; } /* i64.trunc_f32_u */
      case 0xb0: { double a=POP().f64; if(wisnand(a)||a>=9223372036854775808.0||a<-9223372036854775808.0){E->status=WASM_TRAP_INVALID_CONV;goto trap;} wasm_val_t v; v.i64=(int64_t)a; PUSH(v); break; } /* i64.trunc_f64_s */
      case 0xb1: { double a=POP().f64; if(wisnand(a)||a>=18446744073709551616.0||a<=-1.0){E->status=WASM_TRAP_INVALID_CONV;goto trap;} wasm_val_t v; v.i64=(int64_t)(uint64_t)a; PUSH(v); break; } /* i64.trunc_f64_u */
      case 0xb2: { int32_t a=POP().i32; wasm_val_t v; v.f32=(float)a; PUSH(v); break; } /* f32.convert_i32_s */
      case 0xb3: { uint32_t a=(uint32_t)POP().i32; wasm_val_t v; v.f32=(float)a; PUSH(v); break; } /* f32.convert_i32_u */
      case 0xb4: { int64_t a=POP().i64; wasm_val_t v; v.f32=(float)a; PUSH(v); break; } /* f32.convert_i64_s */
      case 0xb5: { uint64_t a=(uint64_t)POP().i64; wasm_val_t v; v.f32=(float)a; PUSH(v); break; } /* f32.convert_i64_u */
      case 0xb6: { double a=POP().f64; wasm_val_t v; v.f32=(float)a; PUSH(v); break; } /* f32.demote_f64 */
      case 0xb7: { int32_t a=POP().i32; wasm_val_t v; v.f64=(double)a; PUSH(v); break; } /* f64.convert_i32_s */
      case 0xb8: { uint32_t a=(uint32_t)POP().i32; wasm_val_t v; v.f64=(double)a; PUSH(v); break; } /* f64.convert_i32_u */
      case 0xb9: { int64_t a=POP().i64; wasm_val_t v; v.f64=(double)a; PUSH(v); break; } /* f64.convert_i64_s */
      case 0xba: { uint64_t a=(uint64_t)POP().i64; wasm_val_t v; v.f64=(double)a; PUSH(v); break; } /* f64.convert_i64_u */
      case 0xbb: { float a=POP().f32; wasm_val_t v; v.f64=(double)a; PUSH(v); break; } /* f64.promote_f32 */
      case 0xbc: { float a=POP().f32; wasm_val_t v; v.i32=(int32_t)f2u(a); PUSH(v); break; } /* i32.reinterpret_f32 */
      case 0xbd: { double a=POP().f64; wasm_val_t v; v.i64=(int64_t)d2u(a); PUSH(v); break; } /* i64.reinterpret_f64 */
      case 0xbe: { uint32_t a=(uint32_t)POP().i32; wasm_val_t v; v.f32=u2f(a); PUSH(v); break; } /* f32.reinterpret_i32 */
      case 0xbf: { uint64_t a=(uint64_t)POP().i64; wasm_val_t v; v.f64=u2d(a); PUSH(v); break; } /* f64.reinterpret_i64 */
      /* ---- sign extension ops ---- */
      case 0xc0: { int32_t a=POP().i32; wasm_val_t v; v.i32=(int32_t)(int8_t)a; PUSH(v); break; }  /* i32.extend8_s */
      case 0xc1: { int32_t a=POP().i32; wasm_val_t v; v.i32=(int32_t)(int16_t)a; PUSH(v); break; } /* i32.extend16_s */
      case 0xc2: { int64_t a=POP().i64; wasm_val_t v; v.i64=(int64_t)(int8_t)a; PUSH(v); break; }  /* i64.extend8_s */
      case 0xc3: { int64_t a=POP().i64; wasm_val_t v; v.i64=(int64_t)(int16_t)a; PUSH(v); break; } /* i64.extend16_s */
      case 0xc4: { int64_t a=POP().i64; wasm_val_t v; v.i64=(int64_t)(int32_t)a; PUSH(v); break; } /* i64.extend32_s */
      /* ---- ref ops ---- */
      case 0xd0: { rdu32(&ip); wasm_val_t v; v.i64=-1; PUSH(v); break; }                 /* ref.null */
      case 0xd1: { wasm_val_t v; v.i32=(E->vs[E->sp-1].i64==-1); E->sp--; PUSH(v); break; } /* ref.is_null */
      case 0xd2: { uint32_t f=rdu32(&ip); wasm_val_t v; v.i32=(int32_t)f; PUSH(v); break; } /* ref.func */
      /* ---- 0xfc prefix: saturating trunc + bulk memory/table ---- */
      case 0xfc: { uint32_t sub=rdu32(&ip);
        switch(sub){
          case 0: { float a=POP().f32; wasm_val_t v; v.i32=wisnanf(a)?0:(a<=-2147483648.0f?(int32_t)0x80000000:(a>=2147483647.0f?0x7fffffff:(int32_t)a)); PUSH(v); break; } /* i32.trunc_sat_f32_s */
          case 1: { float a=POP().f32; wasm_val_t v; v.i32=(int32_t)(wisnanf(a)?0u:(a<=0.0f?0u:(a>=4294967295.0f?0xffffffffu:(uint32_t)a))); PUSH(v); break; }
          case 2: { double a=POP().f64; wasm_val_t v; v.i32=wisnand(a)?0:(a<=-2147483648.0?(int32_t)0x80000000:(a>=2147483647.0?0x7fffffff:(int32_t)a)); PUSH(v); break; }
          case 3: { double a=POP().f64; wasm_val_t v; v.i32=(int32_t)(wisnand(a)?0u:(a<=0.0?0u:(a>=4294967295.0?0xffffffffu:(uint32_t)a))); PUSH(v); break; }
          case 4: { float a=POP().f32; wasm_val_t v; v.i64=wisnanf(a)?0:(a<=-9223372036854775808.0f?(int64_t)0x8000000000000000ll:(a>=9223372036854775807.0f?0x7fffffffffffffffll:(int64_t)a)); PUSH(v); break; }
          case 5: { float a=POP().f32; wasm_val_t v; v.i64=(int64_t)(wisnanf(a)?0ull:(a<=0.0f?0ull:(a>=18446744073709551615.0f?0xffffffffffffffffull:(uint64_t)a))); PUSH(v); break; }
          case 6: { double a=POP().f64; wasm_val_t v; v.i64=wisnand(a)?0:(a<=-9223372036854775808.0?(int64_t)0x8000000000000000ll:(a>=9223372036854775807.0?0x7fffffffffffffffll:(int64_t)a)); PUSH(v); break; }
          case 7: { double a=POP().f64; wasm_val_t v; v.i64=(int64_t)(wisnand(a)?0ull:(a<=0.0?0ull:(a>=18446744073709551615.0?0xffffffffffffffffull:(uint64_t)a))); PUSH(v); break; }
          case 8: { uint32_t di=rdu32(&ip); rdu32(&ip); uint32_t n=(uint32_t)POP().i32; uint32_t s=(uint32_t)POP().i32; uint32_t d=(uint32_t)POP().i32; if((uint64_t)d+n>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} dataseg_t* seg=(di<m->ndatas)?&m->datas[di]:0; for(uint32_t i=0;i<n;i++){ E->inst->mem[d+i]=(seg&&s+i<seg->len)?seg->data[s+i]:0; } break; } /* memory.init */
          case 9: { rdu32(&ip); break; } /* data.drop (no-op) */
          case 10: { ip+=2; uint32_t n=(uint32_t)POP().i32; uint32_t s=(uint32_t)POP().i32; uint32_t d=(uint32_t)POP().i32; if((uint64_t)d+n>MEMCAP||(uint64_t)s+n>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} if(d<=s){ for(uint32_t i=0;i<n;i++) E->inst->mem[d+i]=E->inst->mem[s+i]; } else { for(uint32_t i=n;i>0;i--) E->inst->mem[d+i-1]=E->inst->mem[s+i-1]; } break; } /* memory.copy */
          case 11: { ip+=1; uint32_t n=(uint32_t)POP().i32; uint32_t val=(uint32_t)POP().i32; uint32_t d=(uint32_t)POP().i32; if((uint64_t)d+n>MEMCAP){E->status=WASM_TRAP_OOB_MEM;goto trap;} for(uint32_t i=0;i<n;i++) E->inst->mem[d+i]=(uint8_t)val; break; } /* memory.fill */
          case 12: { uint32_t ei=rdu32(&ip); rdu32(&ip); uint32_t n=(uint32_t)POP().i32; uint32_t s=(uint32_t)POP().i32; uint32_t d=(uint32_t)POP().i32; elemseg_t* seg=(ei<m->nelems)?&m->elems[ei]:0; for(uint32_t i=0;i<n;i++){ if(E->inst->table&&d+i<E->inst->table_size) E->inst->table[d+i]=(seg&&s+i<seg->nfuncs)?seg->funcs[s+i]:~0u; } break; } /* table.init */
          case 13: { rdu32(&ip); break; } /* elem.drop */
          case 14: { rdu32(&ip); rdu32(&ip); uint32_t n=(uint32_t)POP().i32; uint32_t s=(uint32_t)POP().i32; uint32_t d=(uint32_t)POP().i32; if(E->inst->table){ if(d<=s){ for(uint32_t i=0;i<n;i++){ if(d+i<E->inst->table_size&&s+i<E->inst->table_size) E->inst->table[d+i]=E->inst->table[s+i]; } } else { for(uint32_t i=n;i>0;i--){ if(d+i-1<E->inst->table_size&&s+i-1<E->inst->table_size) E->inst->table[d+i-1]=E->inst->table[s+i-1]; } } } break; } /* table.copy */
          case 16: { rdu32(&ip); wasm_val_t v; v.i32=(int32_t)(E->inst->table?E->inst->table_size:0); PUSH(v); break; } /* table.size */
          default: { E->status=WASM_TRAP_UNIMPL_OP; goto trap; }
        } break; }
      default: { char b[48]; const char* pre="[wasm] unimpl opcode 0x"; int j=0; while(pre[j]){b[j]=pre[j];j++;} const char* hx="0123456789abcdef"; b[j++]=hx[(op>>4)&15]; b[j++]=hx[op&15]; b[j]=0; xlog(b); E->status=WASM_TRAP_UNIMPL_OP; goto trap; }
      } /* switch */
      continue;
   do_return:
      { /* move result_arity values to vsp_base, pop frame */
        frame_t* f2=&E->frames[E->nframes-1];
        uint32_t ar=f2->result_arity;
        for(uint32_t i=0;i<ar;i++) E->vs[f2->vsp_base+i]=E->vs[E->sp-ar+i];
        E->sp=f2->vsp_base+ar;
        E->nframes--;
        goto reenter;
      }
   reenter:
      goto frame_changed;
      } /* for(;;) per-frame */
   frame_changed:
      fr->ip=ip; /* harmless; we recompute fr at loop top */
      continue;
   trap:
      return E->status;
  } /* while frames */
  return WASM_OK;
}
/* call an exported function by name */
wasm_status_t wasm_call(wasm_instance_t* inst, const char* name, const wasm_val_t* args, uint32_t nargs, wasm_val_t* results, uint32_t* nresults){
  int32_t fidx=wasm_find_export_func(inst,name);
  if(fidx<0) return WASM_ERR_NO_EXPORT;
  wasm_module_t* m=inst->m;
  exec_t* E=(exec_t*)xalloc(sizeof(exec_t)); if(!E) return WASM_ERR_NOMEM;
  xmset(E,0,sizeof(exec_t)); E->inst=inst; E->m=m; E->sp=0; E->nframes=0; E->status=WASM_OK;
  inst->exited=0;
  for(uint32_t i=0;i<nargs;i++) E->vs[E->sp++]=args[i];
  wasm_status_t st;
  if((uint32_t)fidx<m->nimport_funcs){ st=call_import(E,(uint32_t)fidx); }
  else {
    st=push_frame(E,(uint32_t)fidx);
    if(st==WASM_OK) st=exec_run(E);
  }
  uint32_t ft=func_typeidx(m,(uint32_t)fidx); uint32_t nr=m->types[ft].nresults;
  if(st==WASM_OK && !inst->exited){
    if(nresults){ uint32_t cap=*nresults; uint32_t out=(nr<cap)?nr:cap; for(uint32_t i=0;i<out;i++) results[i]=E->vs[E->sp-nr+i]; *nresults=out; }
  } else if(nresults){ *nresults=0; }
  inst->status=st;
  xfree(E);
  return st;
}
