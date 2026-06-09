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
int main(void){
    uint8_t ecdhe[32],hello[32],th[32];
    unhex("8bd4054fb55b9d63fdfbacf9f04b9f0d35e6d63f537563efd46272900f89492d",ecdhe,32);
    unhex("860c06edc07858ee8e78f0e7428c58edd6b43f2ca3e6e95f02ed063cf0e1cad8",hello,32);
    unhex("9608102a0f1ccc6db6250b7b7e417b1a000eaada3daae4777a7686c9ff83df13",th,32);
    uint8_t early[32],hs[32],c_hs[32],s_hs[32];
    amni_tls_key_schedule(ecdhe,hello,early,hs,c_hs,s_hs);
    chk("RFC 8448 handshake secret (ECDHE -> key schedule)",hs,"1dc826e93606aa6fdc0aadc12f741b01046aa6b99f691ed221a9f0ca043fbeac",32);
    uint8_t master[32]; amni_tls_master_secret(hs,master);
    chk("RFC 8448 master secret",master,"18df06843d13a08bf2a449844c5f8a478001bc4d4c627984d5a41da8d0402919",32);
    uint8_t c_ap[32],s_ap[32]; amni_tls_app_traffic_secrets(master,th,c_ap,s_ap);
    chk("RFC 8448 client application traffic secret",c_ap,"9e40646ce79a7f9dc05af8889bce6552875afa0b06df0087f792ebb7c17504a5",32);
    chk("RFC 8448 server application traffic secret",s_ap,"a11af9f05531f856ad47116b45a950328204b4f44bfb6b3a4b4f1f3fcb631643",32);
    uint8_t sk[16],siv[12]; amni_tls_traffic_key_iv(s_ap,sk,siv);
    chk("RFC 8448 server application write key",sk,"9f02283b6c9c07efc26bb9f2ac92e356",16);
    chk("RFC 8448 server application write iv",siv,"cf782b88dd83549aadf1e984",12);
    uint8_t ck[16],civ[12]; amni_tls_traffic_key_iv(c_ap,ck,civ);
    chk("RFC 8448 client application write key",ck,"17422dda596ed5d9acd890e3c63f5051",16);
    chk("RFC 8448 client application write iv",civ,"5b78923dee08579033e523d9",12);
    amni_tls_ctx_t ctx; amni_tls_init(&ctx);
    memcpy(ctx.hs_secret,hs,32);
    amni_tls_application_secrets(&ctx,th);
    if(memcmp(ctx.c_ap_traffic,c_ap,32)==0&&memcmp(ctx.s_ap_traffic,s_ap,32)==0)printf("PASS ctx application_secrets matches direct derivation\n"); else { printf("FAIL ctx application_secrets\n"); fails++; }
    printf(fails?"\n%d FAILED\n":"\nALL TLS APP-SECRET TESTS PASS (RFC 8448: ECDHE -> master -> app write keys)\n",fails);
    return fails?1:0;
}
