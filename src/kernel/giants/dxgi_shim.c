/* Builtin DXGI factory shim (wine-style): Microsoft's real dxgi.dll factory can't init standalone
   (needs the win32k compositor). d3d11 imports only CreateDXGIFactory2 from dxgi, so we provide a
   real IDXGIFactory2 COM object enumerating the WARP adapter, feeding the REAL d3d11 + d3d10warp.
   This implements the PUBLIC documented COM interfaces (dxgi.h) -- not RE of dxgi internals. */
#include <stdint.h>
typedef int32_t HRESULT;
#define S_OK 0
#define E_NOTIMPL ((HRESULT)0x80004001)
#define E_NOINTERFACE ((HRESULT)0x80004002)
#define E_POINTER ((HRESULT)0x80004003)
#define DXGI_ERR_NOT_FOUND ((HRESULT)0x887A0002)
static int ds_streq(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*b){if(*a!=*b)return 0;a++;b++;}return *a==*b;}
static inline void ds_o(unsigned short p,unsigned char v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline unsigned char ds_i(unsigned short p){unsigned char v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static void ds_pc(char c){int g=0;while(!(ds_i(0x3FD)&0x20)&&g++<100000){}ds_o(0x3F8,(unsigned char)c);}
static void ds_s(const char*s){for(int i=0;s[i];i++)ds_pc(s[i]);}
typedef struct{const void**vt;uint32_t ref;int kind;}ds_obj_t; /* kind 0=factory 1=adapter */
static const void* g_fac_vt[48];
static const void* g_adp_vt[24];
static const void* g_priv_vt[48];
static ds_obj_t g_factory={g_fac_vt,1,0};
static ds_obj_t g_adapter={g_adp_vt,1,1};
static ds_obj_t g_priv={g_priv_vt,1,2}; /* d3d11's private adapter interface */
/* d3d11's private/internal DXGI adapter interfaces (from the QI E_NOINTERFACE trace v3.416) */
static const uint8_t IID_PRIV1[16]={0x63,0x65,0xbb,0x7a,0xbc,0x02,0xc4,0x47,0x8e,0xf9,0xac,0xc4,0x79,0x5e,0xdb,0xcf};
static const uint8_t IID_PRIV2[16]={0xd1,0x99,0x8d,0x3c,0xbf,0x4f,0x81,0x41,0xa8,0x2c,0xaf,0x66,0xbf,0x7b,0xd2,0x4e};
static const uint8_t IID_PRIV3[16]={0x0a,0xae,0xa1,0x0a,0x0e,0xfa,0x84,0x4b,0x86,0x44,0xe0,0x5f,0xf8,0xe5,0xac,0xb5};
/* public DXGI/IUnknown IIDs (dxgi.h) -- 16 raw little-endian bytes each. */
static const uint8_t IID_IUnknown[16]={0,0,0,0,0,0,0,0,0xC0,0,0,0,0,0,0,0x46};
static const uint8_t IID_IDXGIObject[16]={0xB8,0x2F,0xC2,0xAE,0xF3,0x76,0x39,0x46,0x9B,0xE0,0x28,0xEB,0x43,0xA6,0x7A,0x2E};
static const uint8_t IID_IDXGIFactory[16]={0xEC,0x66,0x71,0x7B,0xC7,0x21,0xAE,0x44,0xB2,0x1A,0xC9,0xAE,0x32,0x1A,0xE3,0x69};
static const uint8_t IID_IDXGIFactory1[16]={0x78,0xAE,0x0A,0x77,0x6F,0xF2,0xBA,0x4D,0xA8,0x29,0x25,0x3C,0x83,0xD1,0xB3,0x87};
static const uint8_t IID_IDXGIFactory2[16]={0x1C,0x3A,0xC8,0x50,0x72,0xE0,0x48,0x4C,0x87,0xB0,0x36,0x30,0xFA,0x36,0xA6,0xD0};
static const uint8_t IID_IDXGIAdapter[16]={0xE1,0xE7,0x11,0x24,0xAC,0x12,0xCF,0x4C,0xBD,0x14,0x97,0x98,0xE8,0x53,0x4D,0xC0};
static const uint8_t IID_IDXGIAdapter1[16]={0x61,0x8F,0x03,0x29,0x39,0x38,0x26,0x46,0x91,0xFD,0x08,0x68,0x79,0x01,0x1A,0x05};
static int ds_guideq(const void*a,const uint8_t*b){const uint8_t*p=(const uint8_t*)a;for(int i=0;i<16;i++)if(p[i]!=b[i])return 0;return 1;}
/* generic catch-all for unimplemented vtable slots -> E_NOTIMPL (never garbage). */
static HRESULT ds_stub(void){return E_NOTIMPL;}
static HRESULT ds_QI(void*self,const void*riid,void**ppv){if(!ppv)return E_POINTER;ds_obj_t*o=(ds_obj_t*)self;
if((o->kind==1||o->kind==2)&&(ds_guideq(riid,IID_PRIV1)||ds_guideq(riid,IID_PRIV2)||ds_guideq(riid,IID_PRIV3))){g_priv.ref++;*ppv=&g_priv;ds_s("DXGI-SHIM: QI -> private adapter iface (granted)\r\n");return S_OK;}
int ok=ds_guideq(riid,IID_IUnknown)||ds_guideq(riid,IID_IDXGIObject);if(o->kind==0)ok=ok||ds_guideq(riid,IID_IDXGIFactory)||ds_guideq(riid,IID_IDXGIFactory1)||ds_guideq(riid,IID_IDXGIFactory2);else if(o->kind==1)ok=ok||ds_guideq(riid,IID_IDXGIAdapter)||ds_guideq(riid,IID_IDXGIAdapter1);if(!ok){*ppv=0;const uint8_t*g=(const uint8_t*)riid;ds_s("DXGI-SHIM: QI E_NOINTERFACE iid=");for(int i=0;i<16;i++){int b=g[i];ds_pc("0123456789abcdef"[(b>>4)&15]);ds_pc("0123456789abcdef"[b&15]);}ds_pc('\r');ds_pc('\n');return E_NOINTERFACE;}*ppv=self;o->ref++;return S_OK;}
static HRESULT ds_SetPrivateData(void){return S_OK;}
static HRESULT ds_GetPrivateData(void){return DXGI_ERR_NOT_FOUND;}
static uint32_t ds_AddRef(void*self){return ++((ds_obj_t*)self)->ref;}
static uint32_t ds_Release(void*self){ds_obj_t*o=(ds_obj_t*)self;if(o->ref>1)o->ref--;return o->ref;}
static HRESULT ds_GetParent(void*self,const void*riid,void**ppv){(void)self;(void)riid;if(ppv)*ppv=0;return E_NOINTERFACE;}
/* IDXGIFactory::EnumAdapters / Factory1::EnumAdapters1 -> one WARP adapter at index 0 */
static HRESULT ds_EnumAdapters(void*self,uint32_t idx,void**ppAdapter){(void)self;ds_s("DXGI-SHIM: EnumAdapters\r\n");if(!ppAdapter)return E_POINTER;if(idx!=0){*ppAdapter=0;return DXGI_ERR_NOT_FOUND;}g_adapter.ref++;*ppAdapter=&g_adapter;return S_OK;}
static HRESULT ds_CreateSoftwareAdapter(void*self,void*mod,void**ppAdapter){(void)self;(void)mod;ds_s("DXGI-SHIM: CreateSoftwareAdapter\r\n");if(!ppAdapter)return E_POINTER;g_adapter.ref++;*ppAdapter=&g_adapter;return S_OK;}
static HRESULT ds_IsCurrent(void*self){(void)self;return 1;}
static HRESULT ds_IsWindowedStereoEnabled(void*self){(void)self;return 0;}
static HRESULT ds_GetSharedResourceAdapterLuid(void*self,void*h,void*luid){(void)self;(void)h;if(luid){*(uint32_t*)luid=1;*(uint32_t*)((uint8_t*)luid+4)=0;}return S_OK;}
/* IDXGIAdapter::GetDesc / Desc1 / Desc2 -> WARP "Microsoft Basic Render Driver" */
static HRESULT ds_GetDesc(void*self,void*desc){(void)self;ds_s("DXGI-SHIM: Adapter GetDesc\r\n");if(!desc)return E_POINTER;uint8_t*d=(uint8_t*)desc;for(int i=0;i<320;i++)d[i]=0;const char*nm="Microsoft Basic Render Driver";uint16_t*w=(uint16_t*)d;int i=0;for(;nm[i]&&i<127;i++)w[i]=(uint16_t)nm[i];w[i]=0;*(uint32_t*)(d+256)=0x1414u;*(uint32_t*)(d+260)=0x008Cu;*(uint32_t*)(d+264)=0u;*(uint32_t*)(d+268)=0u;*(uint64_t*)(d+272)=0u;*(uint64_t*)(d+280)=0u;*(uint64_t*)(d+288)=256ull*1024*1024;*(uint32_t*)(d+296)=1u;*(uint32_t*)(d+300)=0u;return S_OK;}
static HRESULT ds_EnumOutputs(void*self,uint32_t idx,void**ppOut){(void)self;(void)idx;if(ppOut)*ppOut=0;return DXGI_ERR_NOT_FOUND;}
static HRESULT ds_CheckInterfaceSupport(void*self,const void*riid,void*ver){(void)self;(void)riid;if(ver){*(uint64_t*)ver=(11ull<<48);}return S_OK;}
static HRESULT ds_CreateFactory(void**ppF){if(!ppF)return E_POINTER;g_factory.ref++;*ppF=&g_factory;ds_s("DXGI-SHIM: CreateDXGIFactory -> IDXGIFactory2 (WARP)\r\n");return S_OK;}
static HRESULT ds_CreateDXGIFactory(const void*riid,void**ppF){(void)riid;return ds_CreateFactory(ppF);}
static HRESULT ds_CreateDXGIFactory1(const void*riid,void**ppF){(void)riid;return ds_CreateFactory(ppF);}
static HRESULT ds_CreateDXGIFactory2(uint32_t flags,const void*riid,void**ppF){(void)flags;(void)riid;return ds_CreateFactory(ppF);}
static void ds_zero_out(void* p){uintptr_t v=(uintptr_t)p;if(v>=0x10000&&v<0xC0000000&&(v&7)==0){uint8_t* q=(uint8_t*)p;for(int i=0;i<64;i++)q[i]=0;}}
#define PRIVSTUB(n) static HRESULT ds_p##n(void* self,void* a,void* b,void* c){(void)self;ds_s("DXGI-SHIM: PRIV vt[" #n "]\r\n");ds_zero_out(a);ds_zero_out(b);ds_zero_out(c);return S_OK;}
PRIVSTUB(3) PRIVSTUB(4) PRIVSTUB(5) PRIVSTUB(6) PRIVSTUB(7) PRIVSTUB(8) PRIVSTUB(10) PRIVSTUB(11) PRIVSTUB(12) PRIVSTUB(13) PRIVSTUB(14) PRIVSTUB(15) PRIVSTUB(16) PRIVSTUB(17) PRIVSTUB(18) PRIVSTUB(19) PRIVSTUB(20) PRIVSTUB(21) PRIVSTUB(22) PRIVSTUB(23)
/* method 9 (RE, runtime-trace): log the real arg regs, and point every plausible out-param at
   a TRACED table so d3d11 reveals which arg is the output + whether it calls into the table. */
static void ds_hx(uint64_t v){for(int i=15;i>=0;i--)ds_pc("0123456789abcdef"[(v>>(i*4))&15]);}
static HRESULT ds_tbl_h(void){ds_s("DXGI-SHIM: TBLFN called\r\n");return S_OK;}
static const void* g_noop_table[64];
static int ds_plaus(void* p){uintptr_t v=(uintptr_t)p;return v>=0x10000&&v<0xC0000000&&(v&7)==0;}
static HRESULT ds_p9(void* self,void* a,void* b,void* c){ds_s("DXGI-SHIM: vt[9] rcx=");ds_hx((uint64_t)self);ds_s(" rdx=");ds_hx((uint64_t)a);ds_s(" r8=");ds_hx((uint64_t)b);ds_s(" r9=");ds_hx((uint64_t)c);ds_s("\r\n");(void)a;uint64_t n=(uint64_t)c;uint64_t cnt=n/8;if(cnt==0||cnt>64)cnt=7;if(ds_plaus(b)){for(uint64_t i=0;i<cnt;i++)((const void**)b)[i]=(const void*)ds_tbl_h;}return S_OK;}
static int g_dxgi_shim_init=0;
static int g_use_real_dxgi=1;
static void ds_init(void){if(g_dxgi_shim_init)return;for(int i=0;i<64;i++)g_noop_table[i]=(const void*)ds_tbl_h;for(int i=0;i<48;i++)g_fac_vt[i]=(const void*)ds_stub;for(int i=0;i<24;i++)g_adp_vt[i]=(const void*)ds_stub;for(int i=0;i<48;i++)g_priv_vt[i]=(const void*)ds_stub;
g_priv_vt[0]=(const void*)ds_QI;g_priv_vt[1]=(const void*)ds_AddRef;g_priv_vt[2]=(const void*)ds_Release;g_priv_vt[3]=(const void*)ds_p3;g_priv_vt[4]=(const void*)ds_p4;g_priv_vt[5]=(const void*)ds_p5;g_priv_vt[6]=(const void*)ds_p6;g_priv_vt[7]=(const void*)ds_p7;g_priv_vt[8]=(const void*)ds_p8;g_priv_vt[9]=(const void*)ds_p9;g_priv_vt[10]=(const void*)ds_p10;g_priv_vt[11]=(const void*)ds_p11;g_priv_vt[12]=(const void*)ds_p12;g_priv_vt[13]=(const void*)ds_p13;g_priv_vt[14]=(const void*)ds_p14;g_priv_vt[15]=(const void*)ds_p15;g_priv_vt[16]=(const void*)ds_p16;g_priv_vt[17]=(const void*)ds_p17;g_priv_vt[18]=(const void*)ds_p18;g_priv_vt[19]=(const void*)ds_p19;g_priv_vt[20]=(const void*)ds_p20;g_priv_vt[21]=(const void*)ds_p21;g_priv_vt[22]=(const void*)ds_p22;g_priv_vt[23]=(const void*)ds_p23;
g_fac_vt[0]=(const void*)ds_QI;g_fac_vt[1]=(const void*)ds_AddRef;g_fac_vt[2]=(const void*)ds_Release;g_fac_vt[3]=(const void*)ds_SetPrivateData;g_fac_vt[4]=(const void*)ds_SetPrivateData;g_fac_vt[5]=(const void*)ds_GetPrivateData;g_fac_vt[6]=(const void*)ds_GetParent;g_fac_vt[7]=(const void*)ds_EnumAdapters;g_fac_vt[11]=(const void*)ds_CreateSoftwareAdapter;g_fac_vt[12]=(const void*)ds_EnumAdapters;g_fac_vt[13]=(const void*)ds_IsCurrent;g_fac_vt[14]=(const void*)ds_IsWindowedStereoEnabled;g_fac_vt[17]=(const void*)ds_GetSharedResourceAdapterLuid;
g_adp_vt[0]=(const void*)ds_QI;g_adp_vt[1]=(const void*)ds_AddRef;g_adp_vt[2]=(const void*)ds_Release;g_adp_vt[3]=(const void*)ds_SetPrivateData;g_adp_vt[4]=(const void*)ds_SetPrivateData;g_adp_vt[5]=(const void*)ds_GetPrivateData;g_adp_vt[6]=(const void*)ds_GetParent;g_adp_vt[7]=(const void*)ds_EnumOutputs;g_adp_vt[8]=(const void*)ds_GetDesc;g_adp_vt[9]=(const void*)ds_CheckInterfaceSupport;g_adp_vt[10]=(const void*)ds_GetDesc;g_adp_vt[11]=(const void*)ds_GetDesc;
g_dxgi_shim_init=1;}
uint64_t dxgi_shim_resolve(const char*func){
if(!func)return 0;
/* g_use_real_dxgi=1: don't intercept the factory creators -> let d3d11 use the REAL dxgi factory
   (the csrsrv GetModuleHandle gate is fixed). Flip to 0 to fall back to the builtin shim. */
if(!g_use_real_dxgi){
if(ds_streq(func,"CreateDXGIFactory2")){ds_init();return (uint64_t)(uintptr_t)&ds_CreateDXGIFactory2;}
if(ds_streq(func,"CreateDXGIFactory1")){ds_init();return (uint64_t)(uintptr_t)&ds_CreateDXGIFactory1;}
if(ds_streq(func,"CreateDXGIFactory")){ds_init();return (uint64_t)(uintptr_t)&ds_CreateDXGIFactory;}
}
/* optional post-factory app-deps dxgi GetProcAddress's: report a clean failure so dxgi skips them. */
if(ds_streq(func,"CreateGameConfigStoreClient"))return (uint64_t)(uintptr_t)&ds_stub;
return 0;}
