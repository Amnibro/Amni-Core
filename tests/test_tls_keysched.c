#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "amni_core/tls.h"
static int hx(char c){ return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:0; }
static void unhex(const char* h, uint8_t* o, int n){ for(int i=0;i<n;i++)o[i]=(uint8_t)((hx(h[i*2])<<4)|hx(h[i*2+1])); }
static int fails=0;
static void chk(const char* nm, const uint8_t* got, const char* wanthex, int n){
    uint8_t want[64]; unhex(wanthex,want,n);
    if(memcmp(got,want,n)!=0){ printf("FAIL %s\n  got:  ",nm); for(int i=0;i<n;i++)printf("%02x",got[i]); printf("\n  want: %s\n",wanthex); fails++; }
    else printf("PASS %s\n",nm);
}
int main(void){
    /* RFC 8448 Section 3: Simple 1-RTT Handshake */
    uint8_t ecdhe[32]; unhex("8bd4054fb55b9d63fdfbacf9f04b9f0d35e6d63f537563efd46272900f89492d",ecdhe,32);
    uint8_t hello[32]; unhex("860c06edc07858ee8e78f0e7428c58edd6b43f2ca3e6e95f02ed063cf0e1cad8",hello,32);
    uint8_t early[32],hs[32],chs[32],shs[32];
    amni_tls_key_schedule(ecdhe,hello,early,hs,chs,shs);
    chk("Early Secret (HKDF-Extract 0,0)",early,"33ad0a1c607ec03b09e6cd9893680ce210adf300aa1f2660e1b22e10f170f92a",32);
    chk("Handshake Secret (HKDF-Extract derived,ECDHE)",hs,"1dc826e93606aa6fdc0aadc12f741b01046aa6b99f691ed221a9f0ca043fbeac",32);
    chk("client handshake traffic secret",chs,"b3eddb126e067f35a780b3abf45e2d8f3b1a950738f52e9600746a0e27a55a21",32);
    chk("server handshake traffic secret",shs,"b67b7d690cc16c4e75e54213cb2d37b4e9c912bcded9105d42befd59d391ad38",32);
    uint8_t skey[16],siv[12];
    amni_tls_expand_label(shs,"key",0,0,skey,16);
    amni_tls_expand_label(shs,"iv",0,0,siv,12);
    chk("server write key (Expand-Label key,16)",skey,"3fce516009c21727d0f2e4e86ee403bc",16);
    chk("server write iv (Expand-Label iv,12)",siv,"5d313eb2671276ee13000b30",12);
    uint8_t derived[32]; uint8_t eh[32];
    extern void amni_sha256(const uint8_t*,uint32_t,uint8_t*);
    amni_sha256((const uint8_t*)"",0,eh);
    amni_tls_expand_label(early,"derived",eh,32,derived,32);
    chk("Derive-Secret(Early,derived,'')",derived,"6f2615a108c702c5678f54fc9dbab69716c076189c48250cebeac3576c3611ba",32);
    printf(fails?"\n%d FAILED\n":"\nALL TLS KEY-SCHEDULE VECTORS PASS (RFC 8448)\n",fails);
    return fails?1:0;
}
