#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "amni_core/tls.h"
int main(void){
    int fail=0;
    amni_tls_ctx_t tx;amni_tls_init(&tx);
    uint8_t plain[37];for(int i=0;i<37;i++)plain[i]=(uint8_t)(i*7+1);
    uint8_t rec[256];uint32_t rlen=0;
    if(amni_tls_wrap(&tx,AMNI_TLS_CT_APPDATA,plain,37,rec,sizeof(rec),&rlen)!=1){printf("FAIL: wrap\n");return 1;}
    if(rlen!=5u+37u+1u+16u){printf("FAIL: wrap len %u (want %u)\n",rlen,5u+37u+1u+16u);fail=1;}
    if(rec[0]!=AMNI_TLS_CT_APPDATA){printf("FAIL: outer type\n");fail=1;}
    /* ciphertext must not equal plaintext (real encryption, not a no-op) */
    if(memcmp(rec+5,plain,37)==0){printf("FAIL: ciphertext == plaintext\n");fail=1;}
    amni_tls_ctx_t rx;amni_tls_init(&rx);
    uint8_t dec[256];uint32_t dlen=0;uint8_t ct=0;
    if(amni_tls_unwrap(&rx,rec,rlen,dec,sizeof(dec),&dlen,&ct)!=1){printf("FAIL: unwrap\n");return 1;}
    if(ct!=AMNI_TLS_CT_APPDATA){printf("FAIL: content type %u\n",ct);fail=1;}
    if(dlen!=37){printf("FAIL: dec len %u\n",dlen);fail=1;}
    if(memcmp(dec,plain,37)!=0){printf("FAIL: roundtrip mismatch\n");fail=1;}
    if(!fail)printf("PASS: TLS record AEAD round-trips (real ChaCha20-Poly1305)\n");
    /* tamper: flip a ciphertext byte -> unwrap must reject (auth) */
    amni_tls_ctx_t rx2;amni_tls_init(&rx2);
    uint8_t bad[256];memcpy(bad,rec,rlen);bad[7]^=0x01;
    uint8_t d2[256];uint32_t dl2=0;uint8_t c2=0;
    if(amni_tls_unwrap(&rx2,bad,rlen,d2,sizeof(d2),&dl2,&c2)==0)printf("PASS: TLS unwrap rejects tampered record\n");else{printf("FAIL: TLS unwrap accepted tampered record\n");fail=1;}
    printf("%s\n",fail?"=== FAIL ===":"=== TLS AEAD OK ===");
    return fail;
}
