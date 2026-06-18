#include <stdint.h>
#include <stddef.h>
/*
 * crt_string.c -- real Win32/CRT import thunks for Amni-Core's PE loader.
 *
 * Batch: api-ms-win-crt-string + api-ms-win-crt-convert.
 * Calling convention is the default Windows x64 ABI (kernel is built
 * -target x86_64-unknown-windows), so each thunk is a plain C function the
 * loaded PE calls directly with zero shim. Resolver returns 0 on no-match so
 * the dispatcher chain in amni_win32_resolve continues.
 *
 * Functions implemented (all REAL, not stubs unless noted):
 *   strtol   -- string -> long, base 0/2..36, sign, overflow clamps to LONG_MIN/MAX.
 *   strtoul  -- string -> unsigned long, same parsing, overflow clamps to ULONG_MAX.
 *   strtoll  -- string -> long long (64-bit), overflow clamps to LLONG_MIN/MAX.
 *   strtoull -- string -> unsigned long long (added for completeness; same engine).
 *   strtod   -- string -> double; PARTIAL: decimal mantissa + 'e' exponent + inf/nan,
 *               correct for typical inputs; does NOT do hex-float (0x1p4) and uses
 *               iterative power-of-ten scaling so the last ULP is not always perfectly
 *               rounded. Honest partial.
 *   wcstol   -- wide (UTF-16) string -> long. Delegates to the same integer engine.
 *   wcstoul  -- wide (UTF-16) string -> unsigned long (added; same engine).
 *   mbstowcs -- narrow byte -> UTF-16. PARTIAL: each byte becomes one wide char
 *               (latin1/ASCII), no real UTF-8/multibyte decoding.
 *   wcstombs -- UTF-16 -> narrow; PARTIAL: low byte of each wide char only.
 *   _ultow_s -- unsigned long -> wide string, radix 2..36, buffer-size checked (errno_t).
 *   _itoa_s  -- int -> narrow string, radix 2..36, '-' sign for base 10, buffer checked.
 *   tolower  -- ASCII lower (non-ASCII passthrough).
 *   toupper  -- ASCII upper (non-ASCII passthrough).
 *   isalpha  -- ASCII A-Z a-z.
 *   isdigit  -- ASCII 0-9.
 *   isspace  -- ' ' \t \n \v \f \r.
 *
 * NOTE on duplicates: tolower/toupper/memcmp already exist in win32_thunks.c and are
 * matched there FIRST (its resolver runs before this one), so those win; the copies here
 * are behavior-identical and provided per the batch spec. memcmp/memchr/memcpy/memmove
 * are already in win32_thunks.c so they are intentionally NOT re-added here.
 */
#define CRTS_LONG_MAX 2147483647L
#define CRTS_LONG_MIN (-2147483647L - 1L)
#define CRTS_ULONG_MAX 4294967295UL
#define CRTS_LLONG_MAX 9223372036854775807LL
#define CRTS_LLONG_MIN (-9223372036854775807LL - 1LL)
#define CRTS_ULLONG_MAX 18446744073709551615ULL
static int crts_isspace(int c){return c==' '||c=='\t'||c=='\n'||c=='\v'||c=='\f'||c=='\r';}
static int crts_digitval(int c){return (c>='0'&&c<='9')?c-'0':(c>='a'&&c<='z')?c-'a'+10:(c>='A'&&c<='Z')?c-'A'+10:99;}
static unsigned long long crts_parse_u(const char*s,const char**endp,int base,int*neg,int*any){
    const char*p=s;int sign=0;while(crts_isspace((unsigned char)*p))p++;
    (*p=='+'||*p=='-')?(sign=(*p++=='-')):0;
    if(base==0){if(p[0]=='0'&&(p[1]=='x'||p[1]=='X')){base=16;p+=2;}else if(p[0]=='0'){base=8;p++;}else base=10;}
    else if(base==16&&p[0]=='0'&&(p[1]=='x'||p[1]=='X'))p+=2;
    unsigned long long acc=0;int found=0,over=0;
    for(;;p++){int d=crts_digitval((unsigned char)*p);if(d>=base)break;found=1;
        (acc>(CRTS_ULLONG_MAX-(unsigned)d)/(unsigned)base)?(over=1):0;
        acc=acc*(unsigned)base+(unsigned)d;}
    *neg=sign;*any=found;if(endp)*endp=found?p:s;return over?CRTS_ULLONG_MAX:acc;}
static long crts_strtol(const char*s,char**endp,int base){
    int neg,any;unsigned long long v=crts_parse_u(s,(const char**)endp,base,&neg,&any);
    return !any?0L:neg?((v>=(unsigned long long)CRTS_LONG_MAX+1ULL)?CRTS_LONG_MIN:-(long)v):
        ((v>(unsigned long long)CRTS_LONG_MAX)?CRTS_LONG_MAX:(long)v);}
static unsigned long crts_strtoul(const char*s,char**endp,int base){
    int neg,any;unsigned long long v=crts_parse_u(s,(const char**)endp,base,&neg,&any);
    unsigned long r=(v>(unsigned long long)CRTS_ULONG_MAX)?CRTS_ULONG_MAX:(unsigned long)v;
    return !any?0UL:neg?(unsigned long)(-(long)r):r;}
static long long crts_strtoll(const char*s,char**endp,int base){
    int neg,any;unsigned long long v=crts_parse_u(s,(const char**)endp,base,&neg,&any);
    return !any?0LL:neg?((v>=(unsigned long long)CRTS_LLONG_MAX+1ULL)?CRTS_LLONG_MIN:-(long long)v):
        ((v>(unsigned long long)CRTS_LLONG_MAX)?CRTS_LLONG_MAX:(long long)v);}
static unsigned long long crts_strtoull(const char*s,char**endp,int base){
    int neg,any;unsigned long long v=crts_parse_u(s,(const char**)endp,base,&neg,&any);
    return !any?0ULL:neg?(unsigned long long)(-(long long)v):v;}
static int crts_ci2(int c,int up){return (c==up)||(c==(up+32));}
static double crts_strtod(const char*s,char**endp){
    const char*p=s;while(crts_isspace((unsigned char)*p))p++;
    int sign=0;(*p=='+'||*p=='-')?(sign=(*p++=='-')):0;
    if(crts_ci2(p[0],'I')&&crts_ci2(p[1],'N')&&crts_ci2(p[2],'F')){
        double inf=1e308;inf*=10.0;p+=3;
        (crts_ci2(p[0],'I')&&crts_ci2(p[1],'N')&&crts_ci2(p[2],'I')&&crts_ci2(p[3],'T')&&crts_ci2(p[4],'Y'))?(p+=5):0;
        if(endp)*endp=(char*)p;return sign?-inf:inf;}
    if(crts_ci2(p[0],'N')&&crts_ci2(p[1],'A')&&crts_ci2(p[2],'N')){
        double inf=1e308;inf*=10.0;double nan=inf-inf;p+=3;if(endp)*endp=(char*)p;return nan;}
    double mant=0.0;int any=0;long expo=0;
    for(;*p>='0'&&*p<='9';p++){mant=mant*10.0+(double)(*p-'0');any=1;}
    if(*p=='.'){p++;for(;*p>='0'&&*p<='9';p++){mant=mant*10.0+(double)(*p-'0');expo--;any=1;}}
    if(!any){if(endp)*endp=(char*)s;return 0.0;}
    if(*p=='e'||*p=='E'){const char*q=p+1;int es=0;(*q=='+'||*q=='-')?(es=(*q++=='-')):0;
        if(*q>='0'&&*q<='9'){long ev=0;for(;*q>='0'&&*q<='9';q++)ev=ev*10+(*q-'0');expo+=es?-ev:ev;p=q;}}
    double r=mant;long e=expo;
    for(;e>0;e--)r*=10.0;
    for(;e<0;e++)r/=10.0;
    if(endp)*endp=(char*)p;return sign?-r:r;}
static long crts_wcstol(const uint16_t*s,uint16_t**endp,int base){
    char buf[96];int i=0;const uint16_t*p=s;
    while(p[i]&&i<95){buf[i]=(p[i]<128)?(char)p[i]:'?';i++;}buf[i]=0;
    char*ce=0;long r=crts_strtol(buf,&ce,base);
    if(endp)*endp=(uint16_t*)(s+(ce-buf));return r;}
static unsigned long crts_wcstoul(const uint16_t*s,uint16_t**endp,int base){
    char buf[96];int i=0;const uint16_t*p=s;
    while(p[i]&&i<95){buf[i]=(p[i]<128)?(char)p[i]:'?';i++;}buf[i]=0;
    char*ce=0;unsigned long r=crts_strtoul(buf,&ce,base);
    if(endp)*endp=(uint16_t*)(s+(ce-buf));return r;}
static size_t crts_mbstowcs(uint16_t*dst,const char*src,size_t n){
    size_t i=0;if(!src)return 0;
    if(!dst){while(src[i])i++;return i;}
    for(;i<n&&src[i];i++)dst[i]=(uint16_t)(unsigned char)src[i];
    (i<n)?(dst[i]=0):0;return i;}
static size_t crts_wcstombs(char*dst,const uint16_t*src,size_t n){
    size_t i=0;if(!src)return 0;
    if(!dst){while(src[i])i++;return i;}
    for(;i<n&&src[i];i++)dst[i]=(char)(src[i]&0xFF);
    (i<n)?(dst[i]=0):0;return i;}
static int crts_uto(char*tmp,unsigned long long v,int radix){
    int n=0;const char*dig="0123456789abcdefghijklmnopqrstuvwxyz";
    do{tmp[n++]=dig[v%(unsigned)radix];v/=(unsigned)radix;}while(v&&n<64);return n;}
static int crts__ultow_s(unsigned long value,uint16_t*buf,size_t bufsz,int radix){
    if(!buf||bufsz==0||radix<2||radix>36)return 22;
    char tmp[64];int n=crts_uto(tmp,(unsigned long long)value,radix);
    if((size_t)(n+1)>bufsz){buf[0]=0;return 34;}
    int i=0;for(;i<n;i++)buf[i]=(uint16_t)(unsigned char)tmp[n-1-i];buf[n]=0;return 0;}
static int crts__itoa_s(int value,char*buf,size_t bufsz,int radix){
    if(!buf||bufsz==0||radix<2||radix>36)return 22;
    int neg=(radix==10&&value<0);
    unsigned long long uv=neg?(unsigned long long)(-(long long)value):(unsigned long long)(unsigned int)value;
    char tmp[64];int n=crts_uto(tmp,uv,radix);
    size_t need=(size_t)n+(neg?1u:0u)+1u;
    if(need>bufsz){buf[0]=0;return 34;}
    int o=0;neg?(buf[o++]='-'):0;
    for(int i=0;i<n;i++)buf[o++]=tmp[n-1-i];buf[o]=0;return 0;}
static int crts_tolower(int c){return (c>='A'&&c<='Z')?c+32:c;}
static int crts_toupper(int c){return (c>='a'&&c<='z')?c-32:c;}
static int crts_isalpha(int c){return ((c>='A'&&c<='Z')||(c>='a'&&c<='z'))?1:0;}
static int crts_isdigit(int c){return (c>='0'&&c<='9')?1:0;}
static int crts_isspace_p(int c){return crts_isspace(c)?1:0;}
static int crts_streq(const char*a,const char*b){int i=0;for(;a[i]&&b[i];i++)if(a[i]!=b[i])return 0;return a[i]==b[i];}
uint64_t crt_string_resolve(const char* func){
    return crts_streq(func,"strtol")?(uint64_t)(uintptr_t)&crts_strtol:
        crts_streq(func,"strtoul")?(uint64_t)(uintptr_t)&crts_strtoul:
        crts_streq(func,"strtoll")?(uint64_t)(uintptr_t)&crts_strtoll:
        crts_streq(func,"_strtoi64")?(uint64_t)(uintptr_t)&crts_strtoll:
        crts_streq(func,"strtoull")?(uint64_t)(uintptr_t)&crts_strtoull:
        crts_streq(func,"_strtoui64")?(uint64_t)(uintptr_t)&crts_strtoull:
        crts_streq(func,"strtod")?(uint64_t)(uintptr_t)&crts_strtod:
        crts_streq(func,"wcstol")?(uint64_t)(uintptr_t)&crts_wcstol:
        crts_streq(func,"wcstoul")?(uint64_t)(uintptr_t)&crts_wcstoul:
        crts_streq(func,"mbstowcs")?(uint64_t)(uintptr_t)&crts_mbstowcs:
        crts_streq(func,"wcstombs")?(uint64_t)(uintptr_t)&crts_wcstombs:
        crts_streq(func,"_ultow_s")?(uint64_t)(uintptr_t)&crts__ultow_s:
        crts_streq(func,"_itoa_s")?(uint64_t)(uintptr_t)&crts__itoa_s:
        crts_streq(func,"tolower")?(uint64_t)(uintptr_t)&crts_tolower:
        crts_streq(func,"toupper")?(uint64_t)(uintptr_t)&crts_toupper:
        crts_streq(func,"isalpha")?(uint64_t)(uintptr_t)&crts_isalpha:
        crts_streq(func,"isdigit")?(uint64_t)(uintptr_t)&crts_isdigit:
        crts_streq(func,"isspace")?(uint64_t)(uintptr_t)&crts_isspace_p:0;}
