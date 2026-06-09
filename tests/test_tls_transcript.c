#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "amni_core/tls.h"
static int hxv(char c){ return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:0; }
static int unhex(const char* h, uint8_t* o){ int n=0; while(h[0]&&h[1]){ o[n++]=(uint8_t)((hxv(h[0])<<4)|hxv(h[1])); h+=2; } return n; }
static int fails=0;
static void chk(const char* nm, const uint8_t* got, const char* wh, int n){
    uint8_t w[64]; unhex(wh,w);
    if(memcmp(got,w,n)!=0){ printf("FAIL %s\n  got:  ",nm); for(int i=0;i<n;i++)printf("%02x",got[i]); printf("\n  want: %s\n",wh); fails++; }
    else printf("PASS %s\n",nm);
}
/* RFC 8448 Section 3 ClientHello handshake message (no record header), field-by-field */
static const char* CH =
"010000c0" "0303"
"cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef6283024dece7"
"00" "0006" "130113031302" "0100" "0091"
"0000" "000b" "0009" "00" "0006" "736572766572"
"ff01" "0001" "00"
"000a" "0014" "0012" "001d00170018001901000101010201030104"
"0023" "0000"
"0033" "0026" "0024" "001d" "0020" "99381de560e4bd43d23d8e435a7dbafeb3c06e51c13cae4d5413691e529aaf2c"
"002b" "0003" "02" "0304"
"000d" "0020" "001e" "040305030603020308040805080604010501060102010402050206020202"
"002d" "0002" "01" "01"
"001c" "0002" "4001";
/* RFC 8448 Section 3 ServerHello handshake message (no record header) */
static const char* SH =
"02000056" "0303"
"a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155772ed3e26928"
"00" "1301" "00" "002e"
"0033" "0024" "001d" "0020" "c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f"
"002b" "0002" "0304";
int main(void){
    uint8_t ch[512], sh[256]; int chn=unhex(CH,ch), shn=unhex(SH,sh);
    amni_tls_ctx_t ctx; amni_tls_init(&ctx);
    amni_tls_transcript_init(&ctx);
    amni_tls_transcript_update(&ctx,ch,(uint32_t)chn);
    amni_tls_transcript_update(&ctx,sh,(uint32_t)shn);
    uint8_t hh[32]; amni_tls_transcript_hash(&ctx,hh);
    chk("RFC 8448 CH..SH transcript (hello) hash",hh,"860c06edc07858ee8e78f0e7428c58edd6b43f2ca3e6e95f02ed063cf0e1cad8",32);
    /* transcript_hash is non-destructive: a second call must match */
    uint8_t hh2[32]; amni_tls_transcript_hash(&ctx,hh2);
    if(memcmp(hh,hh2,32)==0)printf("PASS transcript_hash non-destructive (can continue)\n"); else { printf("FAIL transcript_hash destructive\n"); fails++; }
    /* incremental == one-shot over the same bytes */
    uint8_t cat[768]; memcpy(cat,ch,chn); memcpy(cat+chn,sh,shn);
    uint8_t one[32]; amni_sha256(cat,(uint32_t)(chn+shn),one);
    chk("incremental transcript == one-shot SHA256",hh,"860c06edc07858ee8e78f0e7428c58edd6b43f2ca3e6e95f02ed063cf0e1cad8",32);
    if(memcmp(hh,one,32)==0)printf("PASS incremental matches one-shot\n"); else { printf("FAIL incremental != one-shot\n"); fails++; }
    /* Finished verify_data: deterministic HMAC(finished_key, transcript_hash) */
    uint8_t s[32]; unhex("b67b7d690cc16c4e75e54213cb2d37b4e9c912bcded9105d42befd59d391ad38",s);
    uint8_t vd1[32],vd2[32]; amni_tls_finished_verify_data(s,hh,vd1); amni_tls_finished_verify_data(s,hh,vd2);
    int nz=0; for(int i=0;i<32;i++)nz|=vd1[i];
    if(memcmp(vd1,vd2,32)==0&&nz)printf("PASS Finished verify_data deterministic + nonzero\n"); else { printf("FAIL Finished verify_data\n"); fails++; }
    printf(fails?"\n%d FAILED\n":"\nALL TLS TRANSCRIPT TESTS PASS (RFC 8448 hello hash)\n",fails);
    return fails?1:0;
}
