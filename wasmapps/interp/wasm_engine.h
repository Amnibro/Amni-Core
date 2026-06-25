#ifndef AMNI_WASM_ENGINE_H
#define AMNI_WASM_ENGINE_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { WT_I32=0x7f, WT_I64=0x7e, WT_F32=0x7d, WT_F64=0x7c, WT_V128=0x7b, WT_FUNCREF=0x70, WT_EXTERNREF=0x6f } wasm_valtype_t;
typedef union { int32_t i32; int64_t i64; float f32; double f64; uint64_t bits; } wasm_val_t;
typedef enum {
  WASM_OK=0, WASM_TRAP_UNREACHABLE, WASM_TRAP_OOB_MEM, WASM_TRAP_OOB_TABLE, WASM_TRAP_DIV0,
  WASM_TRAP_INT_OVERFLOW, WASM_TRAP_INVALID_CONV, WASM_TRAP_INDIRECT_TYPE, WASM_TRAP_CALL_NULL,
  WASM_TRAP_STACK_OVERFLOW, WASM_TRAP_UNIMPL_OP, WASM_TRAP_EXHAUSTED, WASM_TRAP_HOST,
  WASM_ERR_PARSE, WASM_ERR_NO_EXPORT, WASM_ERR_BADARG, WASM_ERR_NOMEM, WASM_ERR_LINK
} wasm_status_t;
typedef struct wasm_module wasm_module_t;
typedef struct wasm_instance wasm_instance_t;
/* host import callback: gets the instance (so it can read/write linear memory), an opaque user ptr,
   the incoming args (count = param count of the import type) and writes results (count = result count). */
typedef wasm_status_t (*wasm_host_fn_t)(wasm_instance_t* inst, void* user, const wasm_val_t* args, uint32_t nargs, wasm_val_t* results, uint32_t nresults);
/* injectable primitives so this ports to a freestanding kernel. Pass NULL to use C stdlib defaults (host build). */
typedef struct {
  void* (*alloc)(size_t n, void* ud);
  void  (*freep)(void* p, void* ud);
  void* (*mcpy)(void* d, const void* s, size_t n);
  void* (*mset)(void* d, int c, size_t n);
  void  (*logf)(void* ud, const char* msg); /* plain message logger */
  void* ud;
} wasm_env_t;
/* Parse a module ONCE. Returns NULL on failure (status written to *out_status). The byte buffer must outlive the module. */
wasm_module_t* wasm_parse(const uint8_t* bytes, size_t len, const wasm_env_t* env, wasm_status_t* out_status);
void wasm_module_free(wasm_module_t* m);
/* Instantiate: allocate linear memory, init globals, load data/elements. Imports must be registered BEFORE first call;
   use wasm_register_import after instantiate but before calling, the engine resolves lazily by (module,name). */
wasm_instance_t* wasm_instantiate(wasm_module_t* m, wasm_status_t* out_status);
void wasm_instance_free(wasm_instance_t* inst);
/* Register a host import by (module,name). Returns WASM_OK if the module actually imports it (or always, harmless if not). */
wasm_status_t wasm_register_import(wasm_instance_t* inst, const char* module, const char* name, wasm_host_fn_t fn, void* user);
/* Host import (e.g. wasi proc_exit) can request the running module unwind cleanly. */
void wasm_force_exit(wasm_instance_t* inst, int32_t code);
/* Direct linear-memory access for host callbacks. Returns pointer or NULL if OOB. */
uint8_t* wasm_memory(wasm_instance_t* inst, uint32_t offset, uint32_t len);
uint32_t wasm_memory_size_bytes(wasm_instance_t* inst);
/* Find an export function index by name; returns -1 if not present / not a function. */
int32_t wasm_find_export_func(wasm_instance_t* inst, const char* name);
int     wasm_has_export(wasm_instance_t* inst, const char* name);
/* Call an exported function by name. args/nargs supplied by caller; results written to results[] (caller provides capacity). */
wasm_status_t wasm_call(wasm_instance_t* inst, const char* name, const wasm_val_t* args, uint32_t nargs, wasm_val_t* results, uint32_t* nresults);
const char* wasm_status_str(wasm_status_t s);
#ifdef __cplusplus
}
#endif
#endif
