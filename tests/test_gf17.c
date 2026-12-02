#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "amni_core/gf17.h"
#include "amni_core/amniscript.h"
static int g_pass=0,g_fail=0;
static void ck(int c,const char*m){if(c)g_pass++;else{printf("  FAIL: %s\n",m);g_fail++;}}
int main(void){
for(int a=0;a<17;a++){
ck(amni_gf17_norm(a)==a,"norm pos");
ck(amni_gf17_norm(a-17)==a,"norm neg");
ck(amni_gf17_norm(a+34)==a,"norm +34");
ck(amni_gf17_add(a,amni_gf17_neg(a))==0,"add neg");
ck(amni_gf17_isbox(amni_gf17_sbox(a))==a,"sbox bijection");
if(a>0){
int64_t inv=amni_gf17_inv(a);
ck(amni_gf17_mul(a,inv)==1,"mul inv");
ck(amni_gf17_exp(amni_gf17_log(a))==a,"exp log");
}else{
ck(amni_gf17_inv(0)==0,"inv 0");
ck(amni_gf17_log(0)==-1,"log 0");
}
for(int b=0;b<17;b++){
ck(amni_gf17_add(a,b)==(a+b)%17,"add table");
ck(amni_gf17_sub(a,b)==(a-b+17)%17,"sub table");
ck(amni_gf17_mul(a,b)==(a*b)%17,"mul table");
if(b>0)ck(amni_gf17_mul(amni_gf17_div(a,b),b)==a,"div mul");
}
}
for(int len=1;len<=51;len++){
uint8_t src[64],packed[64],out[64];
for(int i=0;i<len;i++)src[i]=(uint8_t)((i*7+3)%17);
int64_t nb=amni_gf17_pack_bytes(src,len,packed);
int64_t want_nb=(((len+3)/4)*17+7)/8;
ck(nb==want_nb,"pack17 byte len");
int64_t nd=amni_gf17_unpack_bytes(packed,len,out);
ck(nd==len&&memcmp(src,out,(size_t)len)==0,"pack17 roundtrip");
}
uint64_t vals[]={0,1,5,6,16,17,289,4913,0xA001C0DEull,0x123456789ABCDEF0ull,0xFFFFFFFFFFFFFFFFull};
for(size_t i=0;i<sizeof(vals)/sizeof(vals[0]);i++){
char b[32];
int64_t n=amni_gf17_u64_to_b17(vals[i],b,32);
int has6=0;for(int64_t j=0;j<n;j++)if(b[j]=='6')has6=1;
ck(n>0&&!has6,"b17 no 6s");
ck(amni_gf17_b17_to_u64(b,n)==vals[i],"b17 roundtrip");
}
uint8_t msg[12]={1,4,7,11,0,15,3,9,12,2,14,8},cw[16],cor[16];
ck(amni_gf17_rs_encode(msg,cw)==16,"rs encode");
memcpy(cor,cw,16);
ck(amni_gf17_rs_decode(cor)==0,"rs 0 err");
for(int p=0;p<16;p++){
for(int e=1;e<17;e++){
memcpy(cor,cw,16);
cor[p]=(uint8_t)((cor[p]+e)%17);
ck(amni_gf17_rs_decode(cor)==1&&memcmp(cor,cw,16)==0,"rs 1 err");
}
}
for(int p1=0;p1<16;p1++){
for(int p2=p1+1;p2<16;p2++){
memcpy(cor,cw,16);
cor[p1]=(uint8_t)((cor[p1]+((p1*3+1)%16+1))%17);
cor[p2]=(uint8_t)((cor[p2]+((p2*5+2)%16+1))%17);
ck(amni_gf17_rs_decode(cor)==2&&memcmp(cor,cw,16)==0,"rs 2 err");
}
}
uint64_t h1=amni_gf17_hash64((const uint8_t*)"Amni-Core v0.17.0",17);
uint64_t h2=amni_gf17_hash64((const uint8_t*)"Amni-Core v0.17.0",17);
uint64_t h3=amni_gf17_hash64((const uint8_t*)"Amni-Core v0.17.1",17);
ck(h1!=0&&h1==h2&&h1!=h3,"sponge det & avalanche");
uint8_t va[5]={3,5,7,11,13},vb[5]={2,4,6,8,10};
ck(amni_gf17_dot(va,vb,5)==(6+20+42+88+130)%17,"gf17 dot");
ck(amni_gf17_selftest()==1,"kernel selftest");
char sout[256];
const char*sc="print gf17(35), \" \", gf17inv(3), \" \", gf17sbox(5), \" \", gf17pow(3, 4)";
ck(amni_script_run(sc,(int)strlen(sc),sout,256)==0&&strcmp(sout,"1 6 6 13\n")==0,"amniscript gf17 builtins");
printf("test_gf17: %d passed, %d failed\n",g_pass,g_fail);
return g_fail?1:0;
}
