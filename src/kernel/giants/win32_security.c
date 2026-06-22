#include <stdint.h>
#include <stddef.h>
typedef int BOOL;typedef uint32_t DWORD;typedef uint8_t BYTE;
static int sc_streq(const char*a,const char*b){if(!a||!b)return 0;while(*a&&*b){if(*a!=*b)return 0;a++;b++;}return *a==*b;}
typedef struct{uint8_t Revision;uint8_t SubAuthorityCount;uint8_t IdentifierAuthority[6];uint32_t SubAuthority[1];}SC_SID;
static BOOL sc_InitializeSid(void*sid,const void*auth,BYTE count){if(!sid)return 0;SC_SID*s=(SC_SID*)sid;s->Revision=1;s->SubAuthorityCount=count;for(int i=0;i<6;i++)s->IdentifierAuthority[i]=auth?((const uint8_t*)auth)[i]:0;return 1;}
static void* sc_GetSidSubAuthority(void*sid,DWORD n){return sid?(void*)((uint8_t*)sid+8+(uint64_t)n*4):(void*)0;}
static void* sc_GetSidSubAuthorityCount(void*sid){return sid?(void*)((uint8_t*)sid+1):(void*)0;}
static DWORD sc_GetSidLengthRequired(BYTE count){return 8u+(DWORD)count*4u;}
static DWORD sc_GetLengthSid(void*sid){return sid?8u+(DWORD)((SC_SID*)sid)->SubAuthorityCount*4u:8u;}
static BOOL sc_IsValidSid(void*sid){return (sid&&((SC_SID*)sid)->Revision==1)?1:0;}
static void* sc_GetSidIdentifierAuthority(void*sid){return sid?(void*)((uint8_t*)sid+2):(void*)0;}
static BOOL sc_EqualSid(void*a,void*b){if(!a||!b)return 0;DWORD la=sc_GetLengthSid(a);if(la!=sc_GetLengthSid(b))return 0;for(DWORD i=0;i<la;i++)if(((uint8_t*)a)[i]!=((uint8_t*)b)[i])return 0;return 1;}
static BOOL sc_CopySid(DWORD dlen,void*dst,void*src){DWORD l=sc_GetLengthSid(src);if(!dst||!src||l>dlen)return 0;for(DWORD i=0;i<l;i++)((uint8_t*)dst)[i]=((uint8_t*)src)[i];return 1;}
static uint8_t sc_pool[16384];static uint64_t sc_off=0;
static void* sc_alloc(uint64_t n){n=(n+15)&~15ull;if(!n||sc_off+n>sizeof(sc_pool))return 0;void*p=&sc_pool[sc_off];sc_off+=n;return p;}
static BOOL sc_AllocateAndInitializeSid(const void*auth,BYTE n,uint32_t s0,uint32_t s1,uint32_t s2,uint32_t s3,uint32_t s4,uint32_t s5,uint32_t s6,uint32_t s7,void**pSid){void*sid=sc_alloc(8u+(uint64_t)n*4u);if(!sid)return 0;sc_InitializeSid(sid,auth,n);uint32_t sa[8]={s0,s1,s2,s3,s4,s5,s6,s7};for(int i=0;i<n&&i<8;i++)*(uint32_t*)sc_GetSidSubAuthority(sid,(DWORD)i)=sa[i];if(pSid)*pSid=sid;return 1;}
static void* sc_FreeSid(void*sid){(void)sid;return 0;}
static BOOL sc_InitializeSecurityDescriptor(void*sd,DWORD rev){(void)rev;if(sd){for(int i=0;i<20;i++)((uint8_t*)sd)[i]=0;((uint8_t*)sd)[0]=1;}return 1;}
static BOOL sc_SetSecurityDescriptorDacl(void*sd,BOOL present,void*dacl,BOOL def){(void)sd;(void)present;(void)dacl;(void)def;return 1;}
static BOOL sc_SetSecurityDescriptorOwner(void*sd,void*o,BOOL def){(void)sd;(void)o;(void)def;return 1;}
static BOOL sc_SetSecurityDescriptorGroup(void*sd,void*g,BOOL def){(void)sd;(void)g;(void)def;return 1;}
static DWORD sc_GetSecurityDescriptorLength(void*sd){(void)sd;return 20u;}
static BOOL sc_IsValidSecurityDescriptor(void*sd){return sd?1:0;}
static BOOL sc_InitializeAcl(void*acl,DWORD sz,DWORD rev){(void)rev;if(acl){((uint8_t*)acl)[0]=2;((uint8_t*)acl)[1]=0;((uint16_t*)((uint8_t*)acl+2))[0]=(uint16_t)sz;((uint16_t*)((uint8_t*)acl+4))[0]=0;((uint16_t*)((uint8_t*)acl+6))[0]=0;}return 1;}
static BOOL sc_AddAccessAllowedAce(void*acl,DWORD rev,DWORD mask,void*sid){(void)acl;(void)rev;(void)mask;(void)sid;return 1;}
static BOOL sc_AddAccessAllowedAceEx(void*acl,DWORD rev,DWORD fl,DWORD mask,void*sid){(void)acl;(void)rev;(void)fl;(void)mask;(void)sid;return 1;}
static BOOL sc_GetTokenInformation(void*tok,int cls,void*info,DWORD len,DWORD*ret){(void)tok;(void)cls;if(info&&len)for(DWORD i=0;i<len;i++)((uint8_t*)info)[i]=0;if(ret)*ret=len;return 1;}
static BOOL sc_CheckTokenMembership(void*tok,void*sid,BOOL*is){(void)tok;(void)sid;if(is)*is=1;return 1;}
static BOOL sc_ConvertStringSidToSidW(const void*s,void**psid){(void)s;void*sid=sc_alloc(12);if(sid)sc_InitializeSid(sid,0,1);if(psid)*psid=sid;return sid?1:0;}
static BOOL sc_ConvertSidToStringSidW(void*sid,void**ps){(void)sid;uint16_t*b=(uint16_t*)sc_alloc(8);if(b){b[0]='S';b[1]='-';b[2]='1';b[3]=0;}if(ps)*ps=b;return b?1:0;}
static BOOL sc_ConvertStringSDToSD(const void*str,DWORD rev,void**psd,uint32_t*psz){(void)str;(void)rev;void*sd=sc_alloc(20);if(sd){for(int i=0;i<20;i++)((uint8_t*)sd)[i]=0;((uint8_t*)sd)[0]=1;}if(psd)*psd=sd;if(psz)*psz=20;return sd?1:0;}
static BOOL sc_SetSecurityDescriptorSacl(void*sd,BOOL present,void*sacl,BOOL def){(void)sd;(void)present;(void)sacl;(void)def;return 1;}
static BOOL sc_GetSecurityDescriptorDacl(void*sd,BOOL*present,void**dacl,BOOL*def){(void)sd;if(present)*present=0;if(dacl)*dacl=0;if(def)*def=0;return 1;}
static BOOL sc_GetSecurityDescriptorSacl(void*sd,BOOL*present,void**sacl,BOOL*def){(void)sd;if(present)*present=0;if(sacl)*sacl=0;if(def)*def=0;return 1;}
uint64_t win32_security_resolve(const char* func){
if(sc_streq(func,"ConvertStringSecurityDescriptorToSecurityDescriptorW")||sc_streq(func,"ConvertStringSecurityDescriptorToSecurityDescriptorA"))return (uint64_t)(uintptr_t)&sc_ConvertStringSDToSD;
if(sc_streq(func,"SetSecurityDescriptorSacl"))return (uint64_t)(uintptr_t)&sc_SetSecurityDescriptorSacl;
if(sc_streq(func,"GetSecurityDescriptorDacl"))return (uint64_t)(uintptr_t)&sc_GetSecurityDescriptorDacl;
if(sc_streq(func,"GetSecurityDescriptorSacl"))return (uint64_t)(uintptr_t)&sc_GetSecurityDescriptorSacl;
if(sc_streq(func,"InitializeSid"))return (uint64_t)(uintptr_t)&sc_InitializeSid;
if(sc_streq(func,"GetSidSubAuthority"))return (uint64_t)(uintptr_t)&sc_GetSidSubAuthority;
if(sc_streq(func,"GetSidSubAuthorityCount"))return (uint64_t)(uintptr_t)&sc_GetSidSubAuthorityCount;
if(sc_streq(func,"GetSidLengthRequired"))return (uint64_t)(uintptr_t)&sc_GetSidLengthRequired;
if(sc_streq(func,"GetLengthSid"))return (uint64_t)(uintptr_t)&sc_GetLengthSid;
if(sc_streq(func,"IsValidSid"))return (uint64_t)(uintptr_t)&sc_IsValidSid;
if(sc_streq(func,"GetSidIdentifierAuthority"))return (uint64_t)(uintptr_t)&sc_GetSidIdentifierAuthority;
if(sc_streq(func,"EqualSid"))return (uint64_t)(uintptr_t)&sc_EqualSid;
if(sc_streq(func,"CopySid"))return (uint64_t)(uintptr_t)&sc_CopySid;
if(sc_streq(func,"AllocateAndInitializeSid"))return (uint64_t)(uintptr_t)&sc_AllocateAndInitializeSid;
if(sc_streq(func,"FreeSid"))return (uint64_t)(uintptr_t)&sc_FreeSid;
if(sc_streq(func,"InitializeSecurityDescriptor"))return (uint64_t)(uintptr_t)&sc_InitializeSecurityDescriptor;
if(sc_streq(func,"SetSecurityDescriptorDacl"))return (uint64_t)(uintptr_t)&sc_SetSecurityDescriptorDacl;
if(sc_streq(func,"SetSecurityDescriptorOwner"))return (uint64_t)(uintptr_t)&sc_SetSecurityDescriptorOwner;
if(sc_streq(func,"SetSecurityDescriptorGroup"))return (uint64_t)(uintptr_t)&sc_SetSecurityDescriptorGroup;
if(sc_streq(func,"GetSecurityDescriptorLength"))return (uint64_t)(uintptr_t)&sc_GetSecurityDescriptorLength;
if(sc_streq(func,"IsValidSecurityDescriptor"))return (uint64_t)(uintptr_t)&sc_IsValidSecurityDescriptor;
if(sc_streq(func,"InitializeAcl"))return (uint64_t)(uintptr_t)&sc_InitializeAcl;
if(sc_streq(func,"AddAccessAllowedAce"))return (uint64_t)(uintptr_t)&sc_AddAccessAllowedAce;
if(sc_streq(func,"AddAccessAllowedAceEx"))return (uint64_t)(uintptr_t)&sc_AddAccessAllowedAceEx;
if(sc_streq(func,"GetTokenInformation"))return (uint64_t)(uintptr_t)&sc_GetTokenInformation;
if(sc_streq(func,"CheckTokenMembership"))return (uint64_t)(uintptr_t)&sc_CheckTokenMembership;
if(sc_streq(func,"ConvertStringSidToSidW"))return (uint64_t)(uintptr_t)&sc_ConvertStringSidToSidW;
if(sc_streq(func,"ConvertSidToStringSidW"))return (uint64_t)(uintptr_t)&sc_ConvertSidToStringSidW;
return 0;}
