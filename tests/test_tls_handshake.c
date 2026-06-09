#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "amni_core/tls.h"
static int hxv(char c){ return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:0; }
static void unhex(const char* h, uint8_t* o, int n){ for(int i=0;i<n;i++)o[i]=(uint8_t)((hxv(h[i*2])<<4)|hxv(h[i*2+1])); }
static int fails=0;
static void chk(const char* nm, const uint8_t* got, const char* wh, int n){
    uint8_t w[64]; unhex(wh,w,n);
    if(memcmp(got,w,n)!=0){ printf("FAIL %s\n  got:  ",nm); for(int i=0;i<n;i++)printf("%02x",got[i]); printf("\n  want: %s\n",wh); fails++; }
    else printf("PASS %s\n",nm);
}
static int contains(const uint8_t* h, int hl, const uint8_t* n, int nl){ for(int i=0;i+nl<=hl;i++){ int ok=1; for(int j=0;j<nl;j++)if(h[i+j]!=n[j]){ok=0;break;} if(ok)return 1; } return 0; }
int main(void){
    /* RFC 8448 Section 3 client/server X25519 keys + transcript */
    uint8_t cpriv[32],cpub[32],spub[32],hello[32];
    unhex("49af42ba7f7994852d713ef2784bcbcaa7911de26adc5642cb634540e7ea5005",cpriv,32);
    unhex("99381de560e4bd43d23d8e435a7dbafeb3c06e51c13cae4d5413691e529aaf2c",cpub,32);
    unhex("c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f",spub,32);
    unhex("860c06edc07858ee8e78f0e7428c58edd6b43f2ca3e6e95f02ed063cf0e1cad8",hello,32);
    amni_tls_ctx_t ctx; amni_tls_init(&ctx);
    uint8_t rnd[32]; for(int i=0;i<32;i++)rnd[i]=(uint8_t)i; amni_tls_set_client_random(&ctx,rnd);
    amni_tls_set_x25519_priv(&ctx,cpriv);
    chk("client X25519 public (from RFC 8448 priv)",ctx.x25519_pub,"99381de560e4bd43d23d8e435a7dbafeb3c06e51c13cae4d5413691e529aaf2c",32);
    /* ClientHello carries our key_share */
    uint8_t ch[512]; uint32_t chl=0;
    int chok=amni_tls_build_client_hello(&ctx,"example.ulfheim.net",ch,sizeof(ch),&chl);
    if(chok&&contains(ch,(int)chl,(const uint8_t[]){0x00,0x33},2)&&contains(ch,(int)chl,ctx.x25519_pub,32)) printf("PASS ClientHello carries key_share(0x0033)+pubkey (%u bytes)\n",chl); else { printf("FAIL ClientHello key_share missing\n"); fails++; }
    /* Assemble a minimal ServerHello with the RFC 8448 server key_share, parse it */
    uint8_t sh[256]; uint32_t p=0;
    sh[p++]=0x16;sh[p++]=0x03;sh[p++]=0x03; uint32_t rlp=p; p+=2; uint32_t hss=p;
    sh[p++]=0x02; uint32_t hlp=p; p+=3; uint32_t hb=p;
    sh[p++]=0x03;sh[p++]=0x03; for(int i=0;i<32;i++)sh[p++]=0x55; sh[p++]=0x00;
    sh[p++]=0x13;sh[p++]=0x01; sh[p++]=0x00;
    uint32_t elp=p; p+=2; uint32_t es=p;
    sh[p++]=0x00;sh[p++]=0x2b;sh[p++]=0x00;sh[p++]=0x02;sh[p++]=0x03;sh[p++]=0x04;
    sh[p++]=0x00;sh[p++]=0x33;sh[p++]=0x00;sh[p++]=0x24;sh[p++]=0x00;sh[p++]=0x1d;sh[p++]=0x00;sh[p++]=0x20;
    memcpy(sh+p,spub,32); p+=32;
    uint16_t el=(uint16_t)(p-es); sh[elp]=(uint8_t)(el>>8); sh[elp+1]=(uint8_t)(el&0xff);
    uint32_t hl=p-hb; sh[hlp]=(uint8_t)((hl>>16)&0xff); sh[hlp+1]=(uint8_t)((hl>>8)&0xff); sh[hlp+2]=(uint8_t)(hl&0xff);
    uint16_t rl=(uint16_t)(p-hss); sh[rlp]=(uint8_t)(rl>>8); sh[rlp+1]=(uint8_t)(rl&0xff);
    amni_tls_parse_server_hello(&ctx,sh,p);
    chk("parsed server key_share from ServerHello",ctx.server_pub,"c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f",32);
    /* Integrated: X25519(priv,server_pub) -> key schedule (RFC 8448 transcript hash) */
    amni_tls_handshake_secrets(&ctx,hello);
    chk("client handshake traffic secret",ctx.c_hs_traffic,"b3eddb126e067f35a780b3abf45e2d8f3b1a950738f52e9600746a0e27a55a21",32);
    chk("server handshake traffic secret",ctx.s_hs_traffic,"b67b7d690cc16c4e75e54213cb2d37b4e9c912bcded9105d42befd59d391ad38",32);
    uint8_t k[16],iv[12]; amni_tls_traffic_key_iv(ctx.s_hs_traffic,k,iv);
    chk("server write key",k,"3fce516009c21727d0f2e4e86ee403bc",16);
    chk("server write iv",iv,"5d313eb2671276ee13000b30",12);
    printf(fails?"\n%d FAILED\n":"\nALL TLS HANDSHAKE STEPS PASS (RFC 8448: key_share + ECDHE + key schedule)\n",fails);
    return fails?1:0;
}
