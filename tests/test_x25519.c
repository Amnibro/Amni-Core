#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "amni_core/x25519.h"
static int hxv(char c){ return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:0; }
static void unhex(const char* h, uint8_t* o, int n){ for(int i=0;i<n;i++)o[i]=(uint8_t)((hxv(h[i*2])<<4)|hxv(h[i*2+1])); }
static int fails=0;
static void chk(const char* nm, const uint8_t* got, const char* wh){
    uint8_t w[32]; unhex(wh,w,32);
    if(memcmp(got,w,32)!=0){ printf("FAIL %s\n  got:  ",nm); for(int i=0;i<32;i++)printf("%02x",got[i]); printf("\n  want: %s\n",wh); fails++; }
    else printf("PASS %s\n",nm);
}
int main(void){
    uint8_t s[32],u[32],out[32];
    /* RFC 7748 Section 5.2 vector 1 */
    unhex("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4",s,32);
    unhex("e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c",u,32);
    amni_x25519(out,s,u);
    chk("RFC 7748 scalarmult vector 1",out,"c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552");
    /* RFC 7748 Section 5.2 vector 2 */
    unhex("4b66e9d4d1b4673c5ad22691957d6af5c11b6421e0ea01d42ca4169e7918ba0d",s,32);
    unhex("e5210f12786811d3f4b7959d0538ae2c31dbe7106fc03c3efc4cd549c715a493",u,32);
    amni_x25519(out,s,u);
    chk("RFC 7748 scalarmult vector 2",out,"95cbde9476e8907d7aade45cb4b873f88b595a68799fa152e6f8f7647aac7957");
    /* RFC 7748 Section 6.1: Diffie-Hellman */
    uint8_t apriv[32],bpriv[32],apub[32],bpub[32],ka[32],kb[32];
    unhex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a",apriv,32);
    unhex("5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb",bpriv,32);
    amni_x25519_base(apub,apriv);
    chk("Alice public (X25519 base)",apub,"8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a");
    amni_x25519_base(bpub,bpriv);
    chk("Bob public (X25519 base)",bpub,"de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f");
    amni_x25519(ka,apriv,bpub);
    amni_x25519(kb,bpriv,apub);
    chk("Shared secret K (Alice side)",ka,"4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742");
    chk("Shared secret K (Bob side)",kb,"4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742");
    printf(fails?"\n%d FAILED\n":"\nALL X25519 VECTORS PASS (RFC 7748 + DH agreement)\n",fails);
    return fails?1:0;
}
