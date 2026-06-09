#include <string.h>
#include "amni_core/rsa.h"
#define RNL 128
typedef struct{uint32_t v[RNL];}bn;
typedef struct{uint32_t v[2*RNL];}bn2;
static void bn_from_be(const uint8_t*b,uint32_t len,bn*o){for(int i=0;i<RNL;i++)o->v[i]=0;for(uint32_t i=0;i<len&&i<RNL*4u;i++){uint8_t by=b[len-1-i];o->v[i>>2]|=(uint32_t)by<<((i&3)*8);}}
static void bn_to_be(const bn*a,uint8_t*b,uint32_t len){for(uint32_t i=0;i<len;i++)b[len-1-i]=(uint8_t)(a->v[i>>2]>>((i&3)*8));}
static void bn_mul(const bn*a,const bn*b,bn2*o){
for(int i=0;i<2*RNL;i++)o->v[i]=0;
for(int i=0;i<RNL;i++){uint64_t carry=0;
for(int j=0;j<RNL;j++){uint64_t t=(uint64_t)a->v[i]*(uint64_t)b->v[j]+(uint64_t)o->v[i+j]+carry;o->v[i+j]=(uint32_t)t;carry=t>>32;}
o->v[i+RNL]=(uint32_t)carry;}}
static int r_ge_n(const uint32_t*r,const bn*n){if(r[RNL])return 1;for(int i=RNL-1;i>=0;i--){if(r[i]!=n->v[i])return r[i]>n->v[i];}return 1;}
static void r_sub_n(uint32_t*r,const bn*n){uint64_t borrow=0;for(int i=0;i<RNL;i++){uint64_t t=(uint64_t)r[i]-(uint64_t)n->v[i]-borrow;r[i]=(uint32_t)t;borrow=(t>>63)&1;}r[RNL]-=(uint32_t)borrow;}
static void bn_mod(const bn2*p,const bn*n,bn*out){
uint32_t r[RNL+1];for(int i=0;i<=RNL;i++)r[i]=0;
for(int bit=2*RNL*32-1;bit>=0;bit--){
uint32_t carry=0;for(int i=0;i<=RNL;i++){uint32_t nv=(r[i]<<1)|carry;carry=r[i]>>31;r[i]=nv;}
r[0]|=(p->v[bit>>5]>>(bit&31))&1u;
if(r_ge_n(r,n))r_sub_n(r,n);}
for(int i=0;i<RNL;i++)out->v[i]=r[i];}
static void mulmod(const bn*a,const bn*b,const bn*n,bn*o){bn2 p;bn_mul(a,b,&p);bn_mod(&p,n,o);}
static void modexp(const bn*s,const bn*n,const uint8_t*e,uint32_t elen,bn*out){
bn base;{bn2 sp;for(int i=0;i<2*RNL;i++)sp.v[i]=(i<RNL)?s->v[i]:0;bn_mod(&sp,n,&base);}
bn r;for(int i=0;i<RNL;i++)r.v[i]=0;r.v[0]=1;
for(uint32_t bi=0;bi<elen*8u;bi++){bn t;mulmod(&r,&r,n,&t);r=t;int b=(e[bi>>3]>>(7-(bi&7)))&1;if(b){mulmod(&r,&base,n,&t);r=t;}}
*out=r;}
int amni_rsa_pkcs1_sha256_verify(const uint8_t* n,uint32_t n_len,const uint8_t* e,uint32_t e_len,const uint8_t* sig,uint32_t sig_len,const uint8_t hash[32]){
if(!n||!e||!sig||!hash||n_len<64u||n_len>RNL*4u||sig_len!=n_len)return 0;
bn N,S,M;bn_from_be(n,n_len,&N);bn_from_be(sig,sig_len,&S);
modexp(&S,&N,e,e_len,&M);
static uint8_t m[RNL*4];bn_to_be(&M,m,n_len);
static const uint8_t di[19]={0x30,0x31,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x01,0x05,0x00,0x04,0x20};
uint8_t exp[RNL*4];uint32_t p=0;exp[p++]=0x00;exp[p++]=0x01;
uint32_t ps=n_len-3u-19u-32u;for(uint32_t i=0;i<ps;i++)exp[p++]=0xFF;
exp[p++]=0x00;for(int i=0;i<19;i++)exp[p++]=di[i];for(int i=0;i<32;i++)exp[p++]=hash[i];
int diff=0;for(uint32_t i=0;i<n_len;i++)diff|=exp[i]^m[i];
return diff?0:1;}
