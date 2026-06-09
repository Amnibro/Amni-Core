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
    uint8_t c_hs[32],s_hs[32],s_ap[32];
    unhex("b3eddb126e067f35a780b3abf45e2d8f3b1a950738f52e9600746a0e27a55a21",c_hs,32);
    unhex("b67b7d690cc16c4e75e54213cb2d37b4e9c912bcded9105d42befd59d391ad38",s_hs,32);
    unhex("a11af9f05531f856ad47116b45a950328204b4f44bfb6b3a4b4f1f3fcb631643",s_ap,32);
    amni_tls_ctx_t kc; amni_tls_init(&kc);
    amni_tls_set_traffic_keys(&kc,s_hs,s_ap);
    chk("write iv from server handshake secret (RFC 8448, cipher-indep)",kc.iv_out,"5d313eb2671276ee13000b30",12);
    chk("read iv from server application secret (RFC 8448, cipher-indep)",kc.iv_in,"cf782b88dd83549aadf1e984",12);
    if(memcmp(kc.key_out,kc.key_in,32)!=0)printf("PASS write/read keys differ (directional)\n"); else { printf("FAIL keys identical\n"); fails++; }
    amni_tls_ctx_t cl,sv; amni_tls_init(&cl); amni_tls_init(&sv);
    amni_tls_set_traffic_keys(&cl,c_hs,s_hs);
    amni_tls_set_traffic_keys(&sv,s_hs,c_hs);
    uint8_t recs[3][128]; uint32_t rlen[3]; uint8_t msg[3][24];
    for(int r=0;r<3;r++){ for(int i=0;i<24;i++)msg[r][i]=(uint8_t)(r*40+i+1); if(amni_tls_wrap(&cl,AMNI_TLS_CT_APPDATA,msg[r],24,recs[r],128,&rlen[r])!=1){printf("FAIL wrap rec %d\n",r);fails++;} }
    int ok=1;
    for(int r=0;r<3;r++){ uint8_t dec[128];uint32_t dl=0;uint8_t ct=0; if(amni_tls_unwrap(&sv,recs[r],rlen[r],dec,128,&dl,&ct)!=1||dl!=24||ct!=AMNI_TLS_CT_APPDATA||memcmp(dec,msg[r],24)!=0)ok=0; }
    if(ok)printf("PASS 3-record sequenced round-trip (seq 0,1,2, real IV^seq nonce)\n"); else { printf("FAIL sequenced round-trip\n"); fails++; }
    amni_tls_ctx_t sv2; amni_tls_init(&sv2); amni_tls_set_traffic_keys(&sv2,s_hs,c_hs);
    uint8_t d2[128];uint32_t dl2=0;uint8_t c2=0;
    if(amni_tls_unwrap(&sv2,recs[2],rlen[2],d2,128,&dl2,&c2)==0)printf("PASS receiver rejects record #2 at seq 0 (nonce tracks seq)\n"); else { printf("FAIL accepted out-of-order record (constant nonce?)\n"); fails++; }
    amni_tls_ctx_t cl2; amni_tls_init(&cl2); amni_tls_set_traffic_keys(&cl2,c_hs,s_hs);
    uint8_t d3[128];uint32_t dl3=0;uint8_t c3=0;
    if(amni_tls_unwrap(&cl2,recs[0],rlen[0],d3,128,&dl3,&c3)==0)printf("PASS sender's own read key can't open its sent record (directional separation)\n"); else { printf("FAIL read key opened a write-key record\n"); fails++; }
    printf(fails?"\n%d FAILED\n":"\nALL TLS RECORD-KEYING TESTS PASS (RFC 8448 IVs + IV^seq nonce + directional)\n",fails);
    return fails?1:0;
}
