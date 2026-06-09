#include <string.h>
#include "amni_core/chacha20poly1305.h"
static uint32_t rotl32(uint32_t x,int n){return (x<<n)|(x>>(32-n));}
static uint32_t ld32(const uint8_t* p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void st32(uint8_t* p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
#define QR(a,b,c,d) a+=b;d^=a;d=rotl32(d,16);c+=d;b^=c;b=rotl32(b,12);a+=b;d^=a;d=rotl32(d,8);c+=d;b^=c;b=rotl32(b,7);
void amni_chacha20_block(const uint8_t key[32],uint32_t counter,const uint8_t nonce[12],uint8_t out[64]){
  uint32_t s[16];
  s[0]=0x61707865u;s[1]=0x3320646eu;s[2]=0x79622d32u;s[3]=0x6b206574u;
  for(int i=0;i<8;i++)s[4+i]=ld32(key+4*i);
  s[12]=counter;s[13]=ld32(nonce+0);s[14]=ld32(nonce+4);s[15]=ld32(nonce+8);
  uint32_t x[16];for(int i=0;i<16;i++)x[i]=s[i];
  for(int i=0;i<10;i++){
    QR(x[0],x[4],x[8],x[12]) QR(x[1],x[5],x[9],x[13]) QR(x[2],x[6],x[10],x[14]) QR(x[3],x[7],x[11],x[15])
    QR(x[0],x[5],x[10],x[15]) QR(x[1],x[6],x[11],x[12]) QR(x[2],x[7],x[8],x[13]) QR(x[3],x[4],x[9],x[14])
  }
  for(int i=0;i<16;i++)st32(out+4*i,x[i]+s[i]);
}
void amni_chacha20_xor(const uint8_t key[32],uint32_t counter,const uint8_t nonce[12],const uint8_t* in,uint8_t* out,uint32_t len){
  uint8_t blk[64];uint32_t off=0;
  while(off<len){
    amni_chacha20_block(key,counter,nonce,blk);
    uint32_t n=len-off;if(n>64)n=64;
    for(uint32_t i=0;i<n;i++)out[off+i]=in[off+i]^blk[i];
    off+=n;counter++;
  }
}
typedef struct{uint32_t r0,r1,r2,r3,r4,s1,s2,s3,s4,h0,h1,h2,h3,h4,k0,k1,k2,k3;}poly_st;
static void poly_init(poly_st* p,const uint8_t key[32]){
  uint32_t t0=ld32(key+0),t1=ld32(key+4),t2=ld32(key+8),t3=ld32(key+12);
  p->r0=t0&0x3ffffffu;
  p->r1=((t0>>26)|(t1<<6))&0x3ffff03u;
  p->r2=((t1>>20)|(t2<<12))&0x3ffc0ffu;
  p->r3=((t2>>14)|(t3<<18))&0x3f03fffu;
  p->r4=(t3>>8)&0x00fffffu;
  p->s1=p->r1*5u;p->s2=p->r2*5u;p->s3=p->r3*5u;p->s4=p->r4*5u;
  p->h0=p->h1=p->h2=p->h3=p->h4=0;
  p->k0=ld32(key+16);p->k1=ld32(key+20);p->k2=ld32(key+24);p->k3=ld32(key+28);
}
static void poly_block(poly_st* p,const uint8_t blk[16],uint32_t hibit){
  uint32_t m0=ld32(blk+0),m1=ld32(blk+4),m2=ld32(blk+8),m3=ld32(blk+12);
  uint32_t h0=p->h0+(m0&0x3ffffffu);
  uint32_t h1=p->h1+(((m0>>26)|(m1<<6))&0x3ffffffu);
  uint32_t h2=p->h2+(((m1>>20)|(m2<<12))&0x3ffffffu);
  uint32_t h3=p->h3+(((m2>>14)|(m3<<18))&0x3ffffffu);
  uint32_t h4=p->h4+((m3>>8)|hibit);
  uint64_t d0=(uint64_t)h0*p->r0+(uint64_t)h1*p->s4+(uint64_t)h2*p->s3+(uint64_t)h3*p->s2+(uint64_t)h4*p->s1;
  uint64_t d1=(uint64_t)h0*p->r1+(uint64_t)h1*p->r0+(uint64_t)h2*p->s4+(uint64_t)h3*p->s3+(uint64_t)h4*p->s2;
  uint64_t d2=(uint64_t)h0*p->r2+(uint64_t)h1*p->r1+(uint64_t)h2*p->r0+(uint64_t)h3*p->s4+(uint64_t)h4*p->s3;
  uint64_t d3=(uint64_t)h0*p->r3+(uint64_t)h1*p->r2+(uint64_t)h2*p->r1+(uint64_t)h3*p->r0+(uint64_t)h4*p->s4;
  uint64_t d4=(uint64_t)h0*p->r4+(uint64_t)h1*p->r3+(uint64_t)h2*p->r2+(uint64_t)h3*p->r1+(uint64_t)h4*p->r0;
  uint64_t c;
  c=d0>>26;h0=(uint32_t)d0&0x3ffffffu;d1+=c;
  c=d1>>26;h1=(uint32_t)d1&0x3ffffffu;d2+=c;
  c=d2>>26;h2=(uint32_t)d2&0x3ffffffu;d3+=c;
  c=d3>>26;h3=(uint32_t)d3&0x3ffffffu;d4+=c;
  c=d4>>26;h4=(uint32_t)d4&0x3ffffffu;h0+=(uint32_t)c*5u;
  c=h0>>26;h0&=0x3ffffffu;h1+=(uint32_t)c;
  p->h0=h0;p->h1=h1;p->h2=h2;p->h3=h3;p->h4=h4;
}
static void poly_finish(poly_st* p,uint8_t tag[16]){
  uint32_t h0=p->h0,h1=p->h1,h2=p->h2,h3=p->h3,h4=p->h4,c;
  c=h1>>26;h1&=0x3ffffffu;h2+=c;
  c=h2>>26;h2&=0x3ffffffu;h3+=c;
  c=h3>>26;h3&=0x3ffffffu;h4+=c;
  c=h4>>26;h4&=0x3ffffffu;h0+=c*5u;
  c=h0>>26;h0&=0x3ffffffu;h1+=c;
  uint32_t g0=h0+5u;c=g0>>26;g0&=0x3ffffffu;
  uint32_t g1=h1+c;c=g1>>26;g1&=0x3ffffffu;
  uint32_t g2=h2+c;c=g2>>26;g2&=0x3ffffffu;
  uint32_t g3=h3+c;c=g3>>26;g3&=0x3ffffffu;
  uint32_t g4=h4+c-(1u<<26);
  uint32_t mask=(g4>>31)-1u;
  g0&=mask;g1&=mask;g2&=mask;g3&=mask;g4&=mask;
  mask=~mask;
  h0=(h0&mask)|g0;h1=(h1&mask)|g1;h2=(h2&mask)|g2;h3=(h3&mask)|g3;h4=(h4&mask)|g4;
  h0=(h0|(h1<<26));
  h1=((h1>>6)|(h2<<20));
  h2=((h2>>12)|(h3<<14));
  h3=((h3>>18)|(h4<<8));
  uint64_t f;
  f=(uint64_t)h0+p->k0;h0=(uint32_t)f;
  f=(uint64_t)h1+p->k1+(f>>32);h1=(uint32_t)f;
  f=(uint64_t)h2+p->k2+(f>>32);h2=(uint32_t)f;
  f=(uint64_t)h3+p->k3+(f>>32);h3=(uint32_t)f;
  st32(tag+0,h0);st32(tag+4,h1);st32(tag+8,h2);st32(tag+12,h3);
}
void amni_poly1305(const uint8_t key[32],const uint8_t* msg,uint32_t len,uint8_t tag[16]){
  poly_st st;poly_init(&st,key);
  uint32_t off=0;
  while(off+16<=len){poly_block(&st,msg+off,1u<<24);off+=16;}
  if(off<len){uint8_t b[16];for(int i=0;i<16;i++)b[i]=0;memcpy(b,msg+off,len-off);b[len-off]=1;poly_block(&st,b,0);}
  poly_finish(&st,tag);
}
static void aead_mac(const uint8_t otk[32],const uint8_t* aad,uint32_t aadlen,const uint8_t* cipher,uint32_t clen,uint8_t tag[16]){
  poly_st st;poly_init(&st,otk);
  uint8_t b[16];uint32_t off;
  for(off=0;off+16<=aadlen;off+=16)poly_block(&st,aad+off,1u<<24);
  if(off<aadlen){for(int i=0;i<16;i++)b[i]=0;memcpy(b,aad+off,aadlen-off);poly_block(&st,b,1u<<24);}
  for(off=0;off+16<=clen;off+=16)poly_block(&st,cipher+off,1u<<24);
  if(off<clen){for(int i=0;i<16;i++)b[i]=0;memcpy(b,cipher+off,clen-off);poly_block(&st,b,1u<<24);}
  for(int i=0;i<16;i++)b[i]=0;
  for(int i=0;i<8;i++)b[i]=(uint8_t)((uint64_t)aadlen>>(8*i));
  for(int i=0;i<8;i++)b[8+i]=(uint8_t)((uint64_t)clen>>(8*i));
  poly_block(&st,b,1u<<24);
  poly_finish(&st,tag);
}
static int ct_eq(const uint8_t* a,const uint8_t* b,uint32_t n){uint8_t d=0;for(uint32_t i=0;i<n;i++)d|=(uint8_t)(a[i]^b[i]);return d==0;}
void amni_aead_chacha20poly1305_seal(const uint8_t key[32],const uint8_t nonce[12],const uint8_t* aad,uint32_t aad_len,const uint8_t* plain,uint32_t plen,uint8_t* cipher_out,uint8_t tag_out[16]){
  uint8_t blk0[64];amni_chacha20_block(key,0,nonce,blk0);
  if(plen)amni_chacha20_xor(key,1,nonce,plain,cipher_out,plen);
  aead_mac(blk0,aad,aad_len,cipher_out,plen,tag_out);
}
int amni_aead_chacha20poly1305_open(const uint8_t key[32],const uint8_t nonce[12],const uint8_t* aad,uint32_t aad_len,const uint8_t* cipher,uint32_t clen,const uint8_t tag[16],uint8_t* plain_out){
  uint8_t blk0[64];amni_chacha20_block(key,0,nonce,blk0);
  uint8_t calc[16];aead_mac(blk0,aad,aad_len,cipher,clen,calc);
  if(!ct_eq(calc,tag,16))return 0;
  if(clen)amni_chacha20_xor(key,1,nonce,cipher,plain_out,clen);
  return 1;
}
