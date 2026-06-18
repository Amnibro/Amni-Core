#include <stdint.h>
#include <stddef.h>
/* classic msvcrt CRT-startup fns 7-Zip imports that were falling to win_unimpl (return 0):
   _onexit must return its arg (success); __getmainargs must FILL argc/argv/env (else the
   caller reads uninitialized garbage -> #PF). */
static int mc_streq(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*b){if(*a!=*b)return 0;a++;b++;}return *a==*b;}
static void* mc_onexit(void* f){return f;}
static void* mc_dllonexit(void* f,void** b,void** e){(void)b;(void)e;return f;}
static char mc_arg0[]="7zfm.exe";
static char* mc_argv[2]={mc_arg0,0};
static char* mc_env[1]={0};
static int mc_getmainargs(int* argc,char*** argv,char*** env,int wild,void* si){(void)wild;(void)si;if(argc)*argc=1;if(argv)*argv=mc_argv;if(env)*env=mc_env;return 0;}
static long mc_xcptfilter(unsigned code,void* p){(void)code;(void)p;return 0;}
static const uint16_t* mc_wcsstr(const uint16_t* h,const uint16_t* n){if(!h||!n)return 0;if(!*n)return h;for(;*h;h++){const uint16_t*a=h,*b=n;while(*a&&*b&&*a==*b){a++;b++;}if(!*b)return h;}return 0;}
static uint32_t mc_seed=1u;
static void mc_srand(uint32_t s){mc_seed=s;}
static int mc_rand(void){mc_seed=mc_seed*1103515245u+12345u;return (int)((mc_seed>>16)&0x7fffu);}
uint64_t crt_msvcrt_resolve(const char* func){
if(mc_streq(func,"_onexit"))return (uint64_t)(uintptr_t)&mc_onexit;
if(mc_streq(func,"__dllonexit"))return (uint64_t)(uintptr_t)&mc_dllonexit;
if(mc_streq(func,"__getmainargs"))return (uint64_t)(uintptr_t)&mc_getmainargs;
if(mc_streq(func,"__wgetmainargs"))return (uint64_t)(uintptr_t)&mc_getmainargs;
if(mc_streq(func,"_XcptFilter"))return (uint64_t)(uintptr_t)&mc_xcptfilter;
if(mc_streq(func,"wcsstr"))return (uint64_t)(uintptr_t)&mc_wcsstr;
if(mc_streq(func,"srand"))return (uint64_t)(uintptr_t)&mc_srand;
if(mc_streq(func,"rand"))return (uint64_t)(uintptr_t)&mc_rand;
return 0;}
