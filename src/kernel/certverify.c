#include <string.h>
#include "amni_core/certverify.h"
#include "amni_core/x509.h"
#include "amni_core/rsa.h"
#include "amni_core/ec_p256.h"
#include "amni_core/ec_p384.h"
#include "amni_core/crypto.h"
#include "amni_core/sha512.h"
int amni_cert_signed_by(const uint8_t* child, uint32_t child_len, const uint8_t* issuer, uint32_t issuer_len){
    const uint8_t *tbs,*sig;uint32_t tbsl,sigl;
    if(!amni_x509_tbs(child,child_len,&tbs,&tbsl))return 0;
    if(!amni_x509_signature(child,child_len,&sig,&sigl))return 0;
    int alg=amni_x509_sigalg(child,child_len);
    if(alg==1){uint8_t hash[32];amni_sha256(tbs,tbsl,hash);const uint8_t*n,*e;uint32_t nl,el;if(!amni_x509_rsa_pubkey(issuer,issuer_len,&n,&nl,&e,&el))return 0;return amni_rsa_pkcs1_sha256_verify(n,nl,e,el,sig,sigl,hash);}
    if(alg==2||alg==3){uint8_t qx[48],qy[48],r[48],s[48];int cl;if(!amni_x509_ec_pubkey(issuer,issuer_len,qx,qy,&cl))return 0;if(!amni_x509_ecdsa_sig(sig,sigl,r,s,cl))return 0;
        if(alg==3||cl==48){uint8_t h[48];amni_sha384(tbs,tbsl,h);return amni_ecdsa_p384_verify(qx,qy,h,r,s);}
        uint8_t h[32];amni_sha256(tbs,tbsl,h);return amni_ecdsa_p256_verify(qx,qy,h,r,s);}
    return 0;}
static int dates_ok(const uint8_t* der, uint32_t len, uint64_t now_ms){
    if(!now_ms)return 1;
    amni_x509_ctx_t xc;amni_x509_cert_t c;amni_x509_ctx_init(&xc);
    if(!amni_x509_parse(&xc,der,len,&c))return 0;
    return (c.not_before_ms<=now_ms&&now_ms<=c.not_after_ms)?1:0;}
int amni_cert_verify_chain(const amni_cert_t* chain, int count, const char* host, uint64_t now_ms, const amni_cert_t* roots, int nroots){
    if(count<1||!chain)return 0;
    amni_x509_ctx_t xc;amni_x509_cert_t lc;amni_x509_ctx_init(&xc);
    if(!amni_x509_parse(&xc,chain[0].der,chain[0].len,&lc))return 0;
    if(host&&host[0]&&!amni_x509_host_matches(&lc,host))return 0;
    for(int i=0;i<count;i++)if(!dates_ok(chain[i].der,chain[i].len,now_ms))return 0;
    for(int i=0;i<count-1;i++)if(!amni_cert_signed_by(chain[i].der,chain[i].len,chain[i+1].der,chain[i+1].len))return 0;
    for(int r=0;r<nroots;r++){if(!dates_ok(roots[r].der,roots[r].len,now_ms))continue;if(amni_cert_signed_by(chain[count-1].der,chain[count-1].len,roots[r].der,roots[r].len))return 1;}
    return 0;}
