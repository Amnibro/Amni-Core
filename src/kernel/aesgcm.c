#include <string.h>
#include "amni_core/aesgcm.h"
static const uint8_t SBOX[256]={
0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16};
static uint8_t xtime(uint8_t x){return (uint8_t)((x<<1)^(((x>>7)&1)*0x1b));}
static void key_expand(const uint8_t key[16], uint8_t rk[176]){
    static const uint8_t rcon[10]={0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80,0x1b,0x36};
    memcpy(rk,key,16);
    for(int i=16;i<176;i+=4){
        uint8_t t[4];for(int j=0;j<4;j++)t[j]=rk[i-4+j];
        if((i&15)==0){uint8_t tmp=t[0];t[0]=(uint8_t)(SBOX[t[1]]^rcon[i/16-1]);t[1]=SBOX[t[2]];t[2]=SBOX[t[3]];t[3]=SBOX[tmp];}
        for(int j=0;j<4;j++)rk[i+j]=(uint8_t)(rk[i-16+j]^t[j]);
    }
}
static void encrypt_rk(const uint8_t rk[176], const uint8_t in[16], uint8_t out[16]){
    uint8_t s[16],t[16];
    for(int j=0;j<16;j++)s[j]=(uint8_t)(in[j]^rk[j]);
    for(int r=1;r<=9;r++){
        for(int j=0;j<16;j++)s[j]=SBOX[s[j]];
        for(int c=0;c<4;c++)for(int row=0;row<4;row++)t[c*4+row]=s[((c+row)%4)*4+row];
        for(int c=0;c<4;c++){
            uint8_t a0=t[c*4+0],a1=t[c*4+1],a2=t[c*4+2],a3=t[c*4+3];
            s[c*4+0]=(uint8_t)(xtime(a0)^(uint8_t)(xtime(a1)^a1)^a2^a3);
            s[c*4+1]=(uint8_t)(a0^xtime(a1)^(uint8_t)(xtime(a2)^a2)^a3);
            s[c*4+2]=(uint8_t)(a0^a1^xtime(a2)^(uint8_t)(xtime(a3)^a3));
            s[c*4+3]=(uint8_t)((uint8_t)(xtime(a0)^a0)^a1^a2^xtime(a3));
        }
        for(int j=0;j<16;j++)s[j]=(uint8_t)(s[j]^rk[r*16+j]);
    }
    for(int j=0;j<16;j++)s[j]=SBOX[s[j]];
    for(int c=0;c<4;c++)for(int row=0;row<4;row++)t[c*4+row]=s[((c+row)%4)*4+row];
    for(int j=0;j<16;j++)out[j]=(uint8_t)(t[j]^rk[160+j]);
}
void amni_aes128_block(const uint8_t key[16], const uint8_t in[16], uint8_t out[16]){
    uint8_t rk[176];key_expand(key,rk);encrypt_rk(rk,in,out);
}
static void gf_mult(const uint8_t X[16], const uint8_t Y[16], uint8_t out[16]){
    uint8_t Z[16],V[16];
    for(int j=0;j<16;j++){Z[j]=0;V[j]=Y[j];}
    for(int i=0;i<128;i++){
        int bit=(X[i>>3]>>(7-(i&7)))&1;
        if(bit)for(int j=0;j<16;j++)Z[j]^=V[j];
        int lsb=V[15]&1;
        for(int j=15;j>0;j--)V[j]=(uint8_t)((V[j]>>1)|((V[j-1]&1)<<7));
        V[0]>>=1;
        if(lsb)V[0]^=0xe1;
    }
    memcpy(out,Z,16);
}
static void ghash_block(uint8_t X[16], const uint8_t H[16], const uint8_t blk[16]){
    uint8_t t[16];for(int j=0;j<16;j++)X[j]^=blk[j];gf_mult(X,H,t);memcpy(X,t,16);
}
static void ghash_data(uint8_t X[16], const uint8_t H[16], const uint8_t* d, uint32_t len){
    uint32_t i=0;while(i<len){uint8_t blk[16];uint32_t n=len-i;if(n>16)n=16;for(int j=0;j<16;j++)blk[j]=0;memcpy(blk,d+i,n);ghash_block(X,H,blk);i+=16;}
}
static void inc32(uint8_t ctr[16]){
    uint32_t c=((uint32_t)ctr[12]<<24)|((uint32_t)ctr[13]<<16)|((uint32_t)ctr[14]<<8)|ctr[15];
    c++;ctr[12]=(uint8_t)(c>>24);ctr[13]=(uint8_t)(c>>16);ctr[14]=(uint8_t)(c>>8);ctr[15]=(uint8_t)c;
}
static void gctr(const uint8_t rk[176], const uint8_t icb[16], const uint8_t* in, uint8_t* out, uint32_t len){
    uint8_t cb[16],ek[16];memcpy(cb,icb,16);uint32_t i=0;
    while(i<len){encrypt_rk(rk,cb,ek);uint32_t n=len-i;if(n>16)n=16;for(uint32_t j=0;j<n;j++)out[i+j]=(uint8_t)(in[i+j]^ek[j]);inc32(cb);i+=n;}
}
static void gcm_core(const uint8_t key[16], const uint8_t iv[12], const uint8_t* aad, uint32_t aad_len, const uint8_t* in, uint32_t in_len, uint8_t* out, uint8_t tag[16]){
    uint8_t rk[176];key_expand(key,rk);
    uint8_t H[16],zero[16];for(int j=0;j<16;j++)zero[j]=0;encrypt_rk(rk,zero,H);
    uint8_t J0[16];memcpy(J0,iv,12);J0[12]=0;J0[13]=0;J0[14]=0;J0[15]=1;
    uint8_t cb[16];memcpy(cb,J0,16);inc32(cb);
    gctr(rk,cb,in,out,in_len);
    uint8_t X[16];for(int j=0;j<16;j++)X[j]=0;
    ghash_data(X,H,aad,aad_len);
    ghash_data(X,H,out,in_len);
    uint8_t lb[16];for(int j=0;j<16;j++)lb[j]=0;
    uint64_t ab=(uint64_t)aad_len*8u,cbits=(uint64_t)in_len*8u;
    for(int j=0;j<8;j++)lb[7-j]=(uint8_t)(ab>>(8*j));
    for(int j=0;j<8;j++)lb[15-j]=(uint8_t)(cbits>>(8*j));
    ghash_block(X,H,lb);
    uint8_t ej0[16];encrypt_rk(rk,J0,ej0);
    for(int j=0;j<16;j++)tag[j]=(uint8_t)(ej0[j]^X[j]);
}
void amni_aes128_gcm_encrypt(const uint8_t key[16], const uint8_t iv[12], const uint8_t* aad, uint32_t aad_len, const uint8_t* pt, uint32_t pt_len, uint8_t* ct, uint8_t tag[16]){
    gcm_core(key,iv,aad,aad_len,pt,pt_len,ct,tag);
}
int amni_aes128_gcm_decrypt(const uint8_t key[16], const uint8_t iv[12], const uint8_t* aad, uint32_t aad_len, const uint8_t* ct, uint32_t ct_len, const uint8_t tag[16], uint8_t* pt){
    uint8_t rk[176];key_expand(key,rk);
    uint8_t H[16],zero[16];for(int j=0;j<16;j++)zero[j]=0;encrypt_rk(rk,zero,H);
    uint8_t J0[16];memcpy(J0,iv,12);J0[12]=0;J0[13]=0;J0[14]=0;J0[15]=1;
    uint8_t X[16];for(int j=0;j<16;j++)X[j]=0;
    ghash_data(X,H,aad,aad_len);
    ghash_data(X,H,ct,ct_len);
    uint8_t lb[16];for(int j=0;j<16;j++)lb[j]=0;
    uint64_t ab=(uint64_t)aad_len*8u,cbits=(uint64_t)ct_len*8u;
    for(int j=0;j<8;j++)lb[7-j]=(uint8_t)(ab>>(8*j));
    for(int j=0;j<8;j++)lb[15-j]=(uint8_t)(cbits>>(8*j));
    ghash_block(X,H,lb);
    uint8_t ej0[16];encrypt_rk(rk,J0,ej0);
    uint8_t want[16];int diff=0;for(int j=0;j<16;j++){want[j]=(uint8_t)(ej0[j]^X[j]);diff|=want[j]^tag[j];}
    if(diff)return 0;
    uint8_t cb[16];memcpy(cb,J0,16);inc32(cb);
    gctr(rk,cb,ct,pt,ct_len);
    return 1;
}
