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
static int mc_isdigit(int c){return c>='0'&&c<='9';}
static int mc_isalpha(int c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z');}
static int mc_isalnum(int c){return mc_isdigit(c)||mc_isalpha(c);}
static int mc_islower(int c){return c>='a'&&c<='z';}
static int mc_isupper(int c){return c>='A'&&c<='Z';}
static int mc_isspace(int c){return c==' '||(c>=9&&c<=13);}
static int mc_isxdigit(int c){return mc_isdigit(c)||(c>='a'&&c<='f')||(c>='A'&&c<='F');}
static int mc_isprint(int c){return c>=0x20&&c<0x7f;}
static int mc_iscntrl(int c){return (c>=0&&c<0x20)||c==0x7f;}
static int mc_ispunct(int c){return mc_isprint(c)&&!mc_isalnum(c)&&c!=' ';}
static int mc_isgraph(int c){return mc_isprint(c)&&c!=' ';}
static int mc_tolower(int c){return mc_isupper(c)?c+32:c;}
static int mc_toupper(int c){return mc_islower(c)?c-32:c;}
static int mc_btowc(int c){return c;}
static void mc_noop1(void*p){(void)p;}
static int mc_stricmp(const char*a,const char*b){if(!a||!b)return a==b?0:(a?1:-1);for(;*a&&*b;a++,b++){int ca=mc_tolower((unsigned char)*a),cb=mc_tolower((unsigned char)*b);if(ca!=cb)return ca-cb;}return mc_tolower((unsigned char)*a)-mc_tolower((unsigned char)*b);}
static int mc_strnicmp(const char*a,const char*b,uint64_t n){for(uint64_t i=0;i<n;i++){if(!a[i]&&!b[i])return 0;int ca=mc_tolower((unsigned char)a[i]),cb=mc_tolower((unsigned char)b[i]);if(ca!=cb)return ca-cb;}return 0;}
static void mc_qsort(void*base,uint64_t n,uint64_t sz,int(*cmp)(const void*,const void*)){uint8_t*a=(uint8_t*)base;if(!a||!cmp||sz==0)return;for(uint64_t gap=n/2;gap>0;gap/=2){for(uint64_t i=gap;i<n;i++){uint64_t j=i;while(j>=gap&&cmp(a+(j-gap)*sz,a+j*sz)>0){uint8_t*x=a+(j-gap)*sz,*y=a+j*sz;for(uint64_t k=0;k<sz;k++){uint8_t t=x[k];x[k]=y[k];y[k]=t;}j-=gap;}}}}
static int64_t mc_get_osfhandle(int fd){(void)fd;return -1;}
static int mc_fpclass(double d){(void)d;return 0x0100;}
uint64_t crt_msvcrt_resolve(const char* func){
if(mc_streq(func,"isdigit")||mc_streq(func,"iswdigit"))return (uint64_t)(uintptr_t)&mc_isdigit;
if(mc_streq(func,"isalpha")||mc_streq(func,"iswalpha"))return (uint64_t)(uintptr_t)&mc_isalpha;
if(mc_streq(func,"isalnum")||mc_streq(func,"iswalnum"))return (uint64_t)(uintptr_t)&mc_isalnum;
if(mc_streq(func,"islower")||mc_streq(func,"iswlower"))return (uint64_t)(uintptr_t)&mc_islower;
if(mc_streq(func,"isupper")||mc_streq(func,"iswupper"))return (uint64_t)(uintptr_t)&mc_isupper;
if(mc_streq(func,"isspace")||mc_streq(func,"iswspace"))return (uint64_t)(uintptr_t)&mc_isspace;
if(mc_streq(func,"isxdigit")||mc_streq(func,"iswxdigit"))return (uint64_t)(uintptr_t)&mc_isxdigit;
if(mc_streq(func,"isprint")||mc_streq(func,"iswprint"))return (uint64_t)(uintptr_t)&mc_isprint;
if(mc_streq(func,"iscntrl")||mc_streq(func,"iswcntrl"))return (uint64_t)(uintptr_t)&mc_iscntrl;
if(mc_streq(func,"ispunct")||mc_streq(func,"iswpunct"))return (uint64_t)(uintptr_t)&mc_ispunct;
if(mc_streq(func,"isgraph")||mc_streq(func,"iswgraph"))return (uint64_t)(uintptr_t)&mc_isgraph;
if(mc_streq(func,"tolower")||mc_streq(func,"towlower")||mc_streq(func,"_tolower"))return (uint64_t)(uintptr_t)&mc_tolower;
if(mc_streq(func,"toupper")||mc_streq(func,"towupper")||mc_streq(func,"_toupper"))return (uint64_t)(uintptr_t)&mc_toupper;
if(mc_streq(func,"btowc"))return (uint64_t)(uintptr_t)&mc_btowc;
if(mc_streq(func,"_lock_file")||mc_streq(func,"_unlock_file")||mc_streq(func,"_lock")||mc_streq(func,"_unlock"))return (uint64_t)(uintptr_t)&mc_noop1;
if(mc_streq(func,"_stricmp")||mc_streq(func,"stricmp")||mc_streq(func,"strcmpi")||mc_streq(func,"_strcmpi"))return (uint64_t)(uintptr_t)&mc_stricmp;
if(mc_streq(func,"_strnicmp")||mc_streq(func,"strnicmp"))return (uint64_t)(uintptr_t)&mc_strnicmp;
if(mc_streq(func,"qsort"))return (uint64_t)(uintptr_t)&mc_qsort;
if(mc_streq(func,"_get_osfhandle"))return (uint64_t)(uintptr_t)&mc_get_osfhandle;
if(mc_streq(func,"_dclass")||mc_streq(func,"_fpclass")||mc_streq(func,"_ldclass"))return (uint64_t)(uintptr_t)&mc_fpclass;
if(mc_streq(func,"_onexit"))return (uint64_t)(uintptr_t)&mc_onexit;
if(mc_streq(func,"__dllonexit"))return (uint64_t)(uintptr_t)&mc_dllonexit;
if(mc_streq(func,"__getmainargs"))return (uint64_t)(uintptr_t)&mc_getmainargs;
if(mc_streq(func,"__wgetmainargs"))return (uint64_t)(uintptr_t)&mc_getmainargs;
if(mc_streq(func,"_XcptFilter"))return (uint64_t)(uintptr_t)&mc_xcptfilter;
if(mc_streq(func,"wcsstr"))return (uint64_t)(uintptr_t)&mc_wcsstr;
if(mc_streq(func,"srand"))return (uint64_t)(uintptr_t)&mc_srand;
if(mc_streq(func,"rand"))return (uint64_t)(uintptr_t)&mc_rand;
return 0;}
