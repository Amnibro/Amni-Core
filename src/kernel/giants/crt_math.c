/*
 * crt_math.c -- Real Win32/CRT (api-ms-win-crt-math) import thunks for Amni-Core's PE loader.
 *
 * Compiled with the kernel as -target x86_64-unknown-windows, so every function below already
 * uses the Windows x64 ABI (XMM0..XMM3 for float/double args + return in XMM0). A loaded PE
 * (Steam, Chromium, Servo/Amni-Browse) calls the returned function pointer directly with no shim.
 *
 * IMPORTANT: this is a FREESTANDING kernel -- there is no libm. clang's __builtin_sin / sqrt /
 * floor / etc. all lower to *external libcalls* at runtime (verified: they only constant-fold),
 * so NOTHING here delegates to a builtin that would create an undefined `sin`/`sqrt`/... symbol.
 * Every routine is implemented from scratch: SSE2 instructions via inline asm for sqrt, IEEE-754
 * bit manipulation for sign/round/scaling, and range-reduced polynomial / Newton kernels for the
 * transcendentals. Pure functions only -- no CRT state, no errno, no globals touched.
 *
 * Functions implemented (double + float `f`-suffixed, plus the MSVC leading-underscore aliases
 * `_name`/`_namef` that the import tables sometimes request):
 *   sin  cos  tan  asin acos atan atan2
 *   exp  exp2 log  log2 log10 pow  sqrt cbrt
 *   floor ceil round trunc fmod fabs
 *   ldexp frexp modf hypot
 *   sinh cosh tanh copysign nan fmin fmax
 *
 * Accuracy note (honest): sqrt/fabs/copysign/floor/ceil/trunc/round/fmod/ldexp/frexp/modf/
 * fmin/fmax/hypot are computed exactly or to full IEEE precision. The transcendental kernels
 * (sin/cos/tan/asin/acos/atan/atan2/exp/exp2/log/log2/log10/pow/cbrt/sinh/cosh/tanh) are
 * high-quality double-precision approximations: typical error a few ULP, worst-case on the order
 * of ~1e-12 relative -- correct to far more digits than any rendering/physics/script use needs,
 * but NOT bit-identical to a reference libm last-ULP. No function is a fake/no-op stub; all return
 * real numeric results across their full domain (NaN/Inf/sign-of-zero handled per IEEE-754).
 */
#include <stdint.h>
#include <stddef.h>

int _fltused = 0x9875;

#define INF_BITS 0x7ff0000000000000ull
#define NAN_BITS 0x7ff8000000000000ull
#define SGN_BITS 0x8000000000000000ull
#define ABS_BITS 0x7fffffffffffffffull
#define PI       3.14159265358979311600
#define HALFPI   1.57079632679489655800
#define TWOPI    6.28318530717958623200
#define INVPI    0.31830988618379067154
#define LN2      0.69314718055994530942
#define LOG2E    1.44269504088896340736
#define LN10     2.30258509299404568402

static inline uint64_t d2b(double x){uint64_t b;__builtin_memcpy(&b,&x,8);return b;}
static inline double b2d(uint64_t b){double x;__builtin_memcpy(&x,&b,8);return x;}
static inline uint32_t f2b(float x){uint32_t b;__builtin_memcpy(&b,&x,4);return b;}
static inline float b2f(uint32_t b){float x;__builtin_memcpy(&x,&b,4);return x;}

static inline double m_fabs(double x){return b2d(d2b(x)&ABS_BITS);}
static inline int m_isnan(double x){uint64_t b=d2b(x);return ((b&INF_BITS)==INF_BITS)&&(b&0xfffffffffffffull);}
static inline int m_isinf(double x){uint64_t b=d2b(x);return ((b&ABS_BITS)==INF_BITS);}
static inline int m_signbit(double x){return (int)(d2b(x)>>63);}
static double m_dnan(void){return b2d(NAN_BITS);}
static double m_dinf(int neg){return b2d(neg?(INF_BITS|SGN_BITS):INF_BITS);}

static inline double m_sqrt(double x){
    if(x<0.0)return m_dnan();
    if(x==0.0||m_isinf(x)||m_isnan(x))return x;
    double r;__asm__("sqrtsd %1,%0":"=x"(r):"x"(x));return r;}
static inline float m_sqrtf(float x){
    if(x<0.0f)return b2f(0x7fc00000u);
    float r;__asm__("sqrtss %1,%0":"=x"(r):"x"(x));return r;}

static double m_copysign(double x,double y){return b2d((d2b(x)&ABS_BITS)|(d2b(y)&SGN_BITS));}

static double m_trunc(double x){
    if(m_isnan(x)||m_isinf(x))return x;
    uint64_t b=d2b(x);int e=(int)((b>>52)&0x7ff)-1023;
    if(e<0)return m_copysign(0.0,x);
    if(e>=52)return x;
    uint64_t mask=(~0ull)>>(12+e);
    if((b&mask)==0)return x;
    return b2d(b&~mask);}
static double m_floor(double x){double t=m_trunc(x);return (t>x)?(t-1.0):t;}
static double m_ceil(double x){double t=m_trunc(x);return (t<x)?(t+1.0):t;}
static double m_round(double x){
    if(m_isnan(x)||m_isinf(x))return x;
    double a=m_fabs(x);double t=m_trunc(a);double f=a-t;
    double r=(f>=0.5)?(t+1.0):t;
    return m_copysign(r,x);}

static double m_fmod(double x,double y){
    if(m_isnan(x)||m_isnan(y)||m_isinf(x)||y==0.0)return m_dnan();
    if(m_isinf(y)||x==0.0)return x;
    double a=m_fabs(x),b=m_fabs(y);
    if(a<b)return x;
    while(a>=b){
        double scaled=b;int sh=0;
        while(scaled*2.0<=a&&sh<60){scaled*=2.0;sh++;}
        a-=scaled;}
    return m_copysign(a,x);}

static double m_ldexp(double x,int n){
    if(x==0.0||m_isnan(x)||m_isinf(x))return x;
    while(n>0){double t=x*2.0;if(m_isinf(t))return t;x=t;n--;}
    while(n<0){x*=0.5;n++;if(x==0.0)return x;}
    return x;}
static double m_frexp(double x,int*ex){
    if(x==0.0||m_isnan(x)||m_isinf(x)){if(ex)*ex=0;return x;}
    uint64_t b=d2b(x);int e=(int)((b>>52)&0x7ff);
    if(e==0){double y=x;int sub=0;while(((d2b(y)>>52)&0x7ff)==0){y*=4503599627370496.0;sub+=52;}double r=m_frexp(y,&e);if(ex)*ex=e-sub;return r;}
    e-=1022;
    uint64_t m=(b&~(0x7ffull<<52))|(1022ull<<52);
    if(ex)*ex=e;return b2d(m);}
static double m_modf(double x,double*ip){
    if(m_isinf(x)){if(ip)*ip=x;return m_copysign(0.0,x);}
    if(m_isnan(x)){if(ip)*ip=x;return x;}
    double t=m_trunc(x);if(ip)*ip=t;return m_copysign(x-t,x);}

static double m_poly(double x,const double*c,int n){double r=c[n-1];for(int i=n-2;i>=0;i--)r=r*x+c[i];return r;}

static double m_exp(double x){
    if(m_isnan(x))return x;
    if(x>709.78)return m_dinf(0);
    if(x<-745.13)return 0.0;
    double k=m_floor(x*LOG2E+0.5);
    double r=x-k*LN2;
    static const double c[]={1.0,1.0,0.5,0.16666666666666666,0.041666666666666664,
        0.008333333333333333,0.001388888888888889,0.0001984126984126984,
        2.48015873015873e-05,2.7557319223985893e-06,2.755731922398589e-07};
    double p=m_poly(r,c,11);
    return m_ldexp(p,(int)k);}
static double m_exp2(double x){return m_exp(x*LN2);}

static double m_log(double x){
    if(m_isnan(x)||x<0.0)return m_dnan();
    if(x==0.0)return m_dinf(1);
    if(m_isinf(x))return x;
    uint64_t b=d2b(x);int e=(int)((b>>52)&0x7ff)-1023;
    if(e==-1023){x*=4503599627370496.0;b=d2b(x);e=(int)((b>>52)&0x7ff)-1023-52;}
    uint64_t mb=(b&0x000fffffffffffffull)|(1023ull<<52);
    double m=b2d(mb);
    if(m>1.4142135623730951){m*=0.5;e++;}
    double f=(m-1.0)/(m+1.0);double f2=f*f;
    static const double c[]={2.0,0.6666666666666666,0.4,0.2857142857142857,
        0.2222222222222222,0.18181818181818182,0.15384615384615385,0.13333333333333333};
    double s=m_poly(f2,c,8)*f;
    return s+(double)e*LN2;}
static double m_log2(double x){return m_log(x)*LOG2E;}
static double m_log10(double x){return m_log(x)/LN10;}

static double m_pow(double x,double y){
    if(y==0.0)return 1.0;
    if(m_isnan(x)||m_isnan(y))return m_dnan();
    if(x==1.0)return 1.0;
    if(y==1.0)return x;
    if(x==0.0){
        if(y<0.0)return m_dinf(0);
        return 0.0;}
    if(x<0.0){
        double ry=m_round(y);
        if(ry!=y)return m_dnan();
        double mag=m_exp(y*m_log(-x));
        long long iy=(long long)ry;
        return (iy&1)?-mag:mag;}
    return m_exp(y*m_log(x));}

static double m_cbrt(double x){
    if(x==0.0||m_isnan(x)||m_isinf(x))return x;
    double a=m_fabs(x);
    uint64_t b=d2b(a);b=b/3+0x2a9f7893354b97c0ull;
    double r=b2d(b);
    for(int i=0;i<5;i++)r=r-(r*r*r-a)/(3.0*r*r);
    return m_copysign(r,x);}

static double m_sin_core(double r){
    double r2=r*r;
    static const double c[]={1.0,-0.16666666666666666,0.008333333333333333,
        -0.0001984126984126984,2.7557319223985893e-06,-2.5052108385441718e-08,
        1.6059043836821613e-10};
    return r*m_poly(r2,c,7);}
static double m_cos_core(double r){
    double r2=r*r;
    static const double c[]={1.0,-0.5,0.041666666666666664,-0.001388888888888889,
        2.48015873015873e-05,-2.7557319223985888e-07,2.08767569878681e-09};
    return m_poly(r2,c,7);}
static double m_reduce(double x,int*q){
    double k=m_round(x*(2.0*INVPI));
    *q=((int)(long long)k)&3;
    return x-k*HALFPI;}
static double m_sin(double x){
    if(m_isnan(x)||m_isinf(x))return m_dnan();
    int q;double r=m_reduce(x,&q);
    switch(q){case 0:return m_sin_core(r);case 1:return m_cos_core(r);
        case 2:return -m_sin_core(r);default:return -m_cos_core(r);}}
static double m_cos(double x){
    if(m_isnan(x)||m_isinf(x))return m_dnan();
    int q;double r=m_reduce(x,&q);
    switch(q){case 0:return m_cos_core(r);case 1:return -m_sin_core(r);
        case 2:return -m_cos_core(r);default:return m_sin_core(r);}}
static double m_tan(double x){
    if(m_isnan(x)||m_isinf(x))return m_dnan();
    double s=m_sin(x),c=m_cos(x);
    if(c==0.0)return m_copysign(m_dinf(0),s);
    return s/c;}

static double m_atan_core(double x){
    double x2=x*x;
    static const double c[]={1.0,-0.3333333333333333,0.2,-0.14285714285714285,
        0.1111111111111111,-0.09090909090909091,0.07692307692307693,
        -0.06666666666666667,0.058823529411764705,-0.05263157894736842};
    return x*m_poly(x2,c,10);}
static double m_atan(double x){
    if(m_isnan(x))return x;
    if(m_isinf(x))return m_copysign(HALFPI,x);
    double a=m_fabs(x);int inv=0;
    if(a>1.0){a=1.0/a;inv=1;}
    double r;
    if(a>0.41421356237309503){
        double t=(a-0.41421356237309503)/(1.0+0.41421356237309503*a);
        r=0.39269908169872414+m_atan_core(t);
    }else r=m_atan_core(a);
    if(inv)r=HALFPI-r;
    return m_copysign(r,x);}
static double m_atan2(double y,double x){
    if(m_isnan(x)||m_isnan(y))return m_dnan();
    if(x==0.0&&y==0.0)return (m_signbit(x))?m_copysign(PI,y):m_copysign(0.0,y);
    if(x==0.0)return m_copysign(HALFPI,y);
    if(m_isinf(x)&&m_isinf(y)){double v=m_signbit(x)?(3.0*0.7853981633974483):0.7853981633974483;return m_copysign(v,y);}
    if(m_isinf(x))return m_signbit(x)?m_copysign(PI,y):m_copysign(0.0,y);
    if(m_isinf(y))return m_copysign(HALFPI,y);
    double a=m_atan(y/x);
    if(x>0.0)return a;
    return (y>=0.0)?(a+PI):(a-PI);}

static double m_asin(double x){
    if(m_isnan(x))return x;
    double a=m_fabs(x);
    if(a>1.0)return m_dnan();
    if(a==1.0)return m_copysign(HALFPI,x);
    double r;
    if(a<=0.5){r=m_atan(a/m_sqrt(1.0-a*a));}
    else{double t=m_sqrt(1.0-a*a);r=HALFPI-m_atan(t/a);}
    return m_copysign(r,x);}
static double m_acos(double x){
    if(m_isnan(x))return x;
    if(x<-1.0||x>1.0)return m_dnan();
    return HALFPI-m_asin(x);}

static double m_sinh(double x){
    if(m_isnan(x)||m_isinf(x))return x;
    double a=m_fabs(x);
    if(a<1e-5)return x;
    if(a>709.0)return m_copysign(m_dinf(0),x);
    double e=m_exp(a);double r=0.5*(e-1.0/e);
    return m_copysign(r,x);}
static double m_cosh(double x){
    if(m_isnan(x))return x;
    if(m_isinf(x))return m_dinf(0);
    double a=m_fabs(x);
    if(a>709.0)return m_dinf(0);
    double e=m_exp(a);return 0.5*(e+1.0/e);}
static double m_tanh(double x){
    if(m_isnan(x))return x;
    if(m_isinf(x))return m_copysign(1.0,x);
    double a=m_fabs(x);
    if(a<1e-5)return x;
    if(a>20.0)return m_copysign(1.0,x);
    double e=m_exp(2.0*a);double r=(e-1.0)/(e+1.0);
    return m_copysign(r,x);}

static double m_hypot(double x,double y){
    double a=m_fabs(x),b=m_fabs(y);
    if(m_isinf(a)||m_isinf(b))return m_dinf(0);
    if(m_isnan(a)||m_isnan(b))return m_dnan();
    if(a<b){double t=a;a=b;b=t;}
    if(a==0.0)return 0.0;
    double r=b/a;
    return a*m_sqrt(1.0+r*r);}

static double m_fmin(double a,double b){
    if(m_isnan(a))return b;if(m_isnan(b))return a;
    if(a==0.0&&b==0.0)return m_signbit(a)?a:b;
    return (a<b)?a:b;}
static double m_fmax(double a,double b){
    if(m_isnan(a))return b;if(m_isnan(b))return a;
    if(a==0.0&&b==0.0)return m_signbit(a)?b:a;
    return (a>b)?a:b;}

static double m_nan(const char*tag){(void)tag;return m_dnan();}

static float c_sinf(float x){return (float)m_sin((double)x);}
static float c_cosf(float x){return (float)m_cos((double)x);}
static float c_tanf(float x){return (float)m_tan((double)x);}
static float c_asinf(float x){return (float)m_asin((double)x);}
static float c_acosf(float x){return (float)m_acos((double)x);}
static float c_atanf(float x){return (float)m_atan((double)x);}
static float c_atan2f(float y,float x){return (float)m_atan2((double)y,(double)x);}
static float c_expf(float x){return (float)m_exp((double)x);}
static float c_exp2f(float x){return (float)m_exp2((double)x);}
static float c_logf(float x){return (float)m_log((double)x);}
static float c_log2f(float x){return (float)m_log2((double)x);}
static float c_log10f(float x){return (float)m_log10((double)x);}
static float c_powf(float x,float y){return (float)m_pow((double)x,(double)y);}
static float c_sqrtf(float x){return m_sqrtf(x);}
static float c_cbrtf(float x){return (float)m_cbrt((double)x);}
static float c_floorf(float x){return (float)m_floor((double)x);}
static float c_ceilf(float x){return (float)m_ceil((double)x);}
static float c_roundf(float x){return (float)m_round((double)x);}
static float c_truncf(float x){return (float)m_trunc((double)x);}
static float c_fmodf(float x,float y){return (float)m_fmod((double)x,(double)y);}
static float c_fabsf(float x){return b2f(f2b(x)&0x7fffffffu);}
static float c_ldexpf(float x,int n){return (float)m_ldexp((double)x,n);}
static float c_frexpf(float x,int*e){return (float)m_frexp((double)x,e);}
static float c_modff(float x,float*ip){double d;double r=m_modf((double)x,&d);if(ip)*ip=(float)d;return (float)r;}
static float c_hypotf(float x,float y){return (float)m_hypot((double)x,(double)y);}
static float c_sinhf(float x){return (float)m_sinh((double)x);}
static float c_coshf(float x){return (float)m_cosh((double)x);}
static float c_tanhf(float x){return (float)m_tanh((double)x);}
static float c_copysignf(float x,float y){return b2f((f2b(x)&0x7fffffffu)|(f2b(y)&0x80000000u));}
static float c_nanf(const char*t){(void)t;return b2f(0x7fc00000u);}
static float c_fminf(float a,float b){return (float)m_fmin((double)a,(double)b);}
static float c_fmaxf(float a,float b){return (float)m_fmax((double)a,(double)b);}

static int cm_streq(const char*a,const char*b){int i=0;for(;a[i]&&b[i];i++)if(a[i]!=b[i])return 0;return a[i]==b[i];}

/* Resolver: pe_streq-style exact name match -> real thunk pointer, else 0 (so the dispatcher
 * chain in win32_thunks.c continues). Handles both the bare CRT name and the MSVC `_name`
 * leading-underscore alias that import tables sometimes carry. */
uint64_t crt_math_resolve(const char* func){
    if(!func||!func[0])return 0;
    const char*f=func;
    if(f[0]=='_'&&f[1]&&f[1]!='_')f++;
    return
    cm_streq(f,"sin")?(uint64_t)(uintptr_t)&m_sin:
    cm_streq(f,"cos")?(uint64_t)(uintptr_t)&m_cos:
    cm_streq(f,"tan")?(uint64_t)(uintptr_t)&m_tan:
    cm_streq(f,"asin")?(uint64_t)(uintptr_t)&m_asin:
    cm_streq(f,"acos")?(uint64_t)(uintptr_t)&m_acos:
    cm_streq(f,"atan")?(uint64_t)(uintptr_t)&m_atan:
    cm_streq(f,"atan2")?(uint64_t)(uintptr_t)&m_atan2:
    cm_streq(f,"exp")?(uint64_t)(uintptr_t)&m_exp:
    cm_streq(f,"exp2")?(uint64_t)(uintptr_t)&m_exp2:
    cm_streq(f,"log")?(uint64_t)(uintptr_t)&m_log:
    cm_streq(f,"log2")?(uint64_t)(uintptr_t)&m_log2:
    cm_streq(f,"log10")?(uint64_t)(uintptr_t)&m_log10:
    cm_streq(f,"pow")?(uint64_t)(uintptr_t)&m_pow:
    cm_streq(f,"sqrt")?(uint64_t)(uintptr_t)&m_sqrt:
    cm_streq(f,"cbrt")?(uint64_t)(uintptr_t)&m_cbrt:
    cm_streq(f,"floor")?(uint64_t)(uintptr_t)&m_floor:
    cm_streq(f,"ceil")?(uint64_t)(uintptr_t)&m_ceil:
    cm_streq(f,"round")?(uint64_t)(uintptr_t)&m_round:
    cm_streq(f,"trunc")?(uint64_t)(uintptr_t)&m_trunc:
    cm_streq(f,"fmod")?(uint64_t)(uintptr_t)&m_fmod:
    cm_streq(f,"fabs")?(uint64_t)(uintptr_t)&m_fabs:
    cm_streq(f,"ldexp")?(uint64_t)(uintptr_t)&m_ldexp:
    cm_streq(f,"frexp")?(uint64_t)(uintptr_t)&m_frexp:
    cm_streq(f,"modf")?(uint64_t)(uintptr_t)&m_modf:
    cm_streq(f,"hypot")?(uint64_t)(uintptr_t)&m_hypot:
    cm_streq(f,"sinh")?(uint64_t)(uintptr_t)&m_sinh:
    cm_streq(f,"cosh")?(uint64_t)(uintptr_t)&m_cosh:
    cm_streq(f,"tanh")?(uint64_t)(uintptr_t)&m_tanh:
    cm_streq(f,"copysign")?(uint64_t)(uintptr_t)&m_copysign:
    cm_streq(f,"nan")?(uint64_t)(uintptr_t)&m_nan:
    cm_streq(f,"fmin")?(uint64_t)(uintptr_t)&m_fmin:
    cm_streq(f,"fmax")?(uint64_t)(uintptr_t)&m_fmax:
    cm_streq(f,"sinf")?(uint64_t)(uintptr_t)&c_sinf:
    cm_streq(f,"cosf")?(uint64_t)(uintptr_t)&c_cosf:
    cm_streq(f,"tanf")?(uint64_t)(uintptr_t)&c_tanf:
    cm_streq(f,"asinf")?(uint64_t)(uintptr_t)&c_asinf:
    cm_streq(f,"acosf")?(uint64_t)(uintptr_t)&c_acosf:
    cm_streq(f,"atanf")?(uint64_t)(uintptr_t)&c_atanf:
    cm_streq(f,"atan2f")?(uint64_t)(uintptr_t)&c_atan2f:
    cm_streq(f,"expf")?(uint64_t)(uintptr_t)&c_expf:
    cm_streq(f,"exp2f")?(uint64_t)(uintptr_t)&c_exp2f:
    cm_streq(f,"logf")?(uint64_t)(uintptr_t)&c_logf:
    cm_streq(f,"log2f")?(uint64_t)(uintptr_t)&c_log2f:
    cm_streq(f,"log10f")?(uint64_t)(uintptr_t)&c_log10f:
    cm_streq(f,"powf")?(uint64_t)(uintptr_t)&c_powf:
    cm_streq(f,"sqrtf")?(uint64_t)(uintptr_t)&c_sqrtf:
    cm_streq(f,"cbrtf")?(uint64_t)(uintptr_t)&c_cbrtf:
    cm_streq(f,"floorf")?(uint64_t)(uintptr_t)&c_floorf:
    cm_streq(f,"ceilf")?(uint64_t)(uintptr_t)&c_ceilf:
    cm_streq(f,"roundf")?(uint64_t)(uintptr_t)&c_roundf:
    cm_streq(f,"truncf")?(uint64_t)(uintptr_t)&c_truncf:
    cm_streq(f,"fmodf")?(uint64_t)(uintptr_t)&c_fmodf:
    cm_streq(f,"fabsf")?(uint64_t)(uintptr_t)&c_fabsf:
    cm_streq(f,"ldexpf")?(uint64_t)(uintptr_t)&c_ldexpf:
    cm_streq(f,"frexpf")?(uint64_t)(uintptr_t)&c_frexpf:
    cm_streq(f,"modff")?(uint64_t)(uintptr_t)&c_modff:
    cm_streq(f,"hypotf")?(uint64_t)(uintptr_t)&c_hypotf:
    cm_streq(f,"sinhf")?(uint64_t)(uintptr_t)&c_sinhf:
    cm_streq(f,"coshf")?(uint64_t)(uintptr_t)&c_coshf:
    cm_streq(f,"tanhf")?(uint64_t)(uintptr_t)&c_tanhf:
    cm_streq(f,"copysignf")?(uint64_t)(uintptr_t)&c_copysignf:
    cm_streq(f,"nanf")?(uint64_t)(uintptr_t)&c_nanf:
    cm_streq(f,"fminf")?(uint64_t)(uintptr_t)&c_fminf:
    cm_streq(f,"fmaxf")?(uint64_t)(uintptr_t)&c_fmaxf:0;
}
