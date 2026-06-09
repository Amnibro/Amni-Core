#include <stdio.h>
#include "amni_core/ec_p384.h"
static int fails=0;
static int hx(char c){return c<='9'?c-'0':(c|32)-'a'+10;}
static void unhex(const char*s,unsigned char*o){int n=0;while(s[0]&&s[1]){o[n++]=(unsigned char)((hx(s[0])<<4)|hx(s[1]));s+=2;}}
static void ck(int c,const char*m){if(!c){printf("  FAIL: %s\n",m);fails++;}}
int main(void){
unsigned char qx[48],qy[48],z[48],r[48],s[48];
unhex("ca26682a6c44f7daffafa83947207fcebacf33f37d9d37dff01df915ce601ccf745cfc820d157c30adaeead2a7ad9fb5",qx);
unhex("6cfeee9f1e79c7729cae58ad80e3d0d18371616de5cb9345f3e55520a7d1c7f9aead3e0b02a5be4fc4ca7a398dcc2b3e",qy);
unhex("2838224fe2b8e249477e2504c096e35aa7077f2a7e34e7d220fb8644c360e746e0adb815d461f981273087aa7bd8561b",z);
unhex("cccbe78e6ba30bf22fb4ee4744d360d23bb4a29a9877ba05e35194d4e538cf625a8ede10cdf1d379925dee41a348efdc",r);
unhex("958ea3c7cef5d5b0491710cece991241b4824c2b3e21b419dfaca42257a4773a35a358f37ab0d63d547f309152b7b541",s);
ck(amni_ecdsa_p384_verify(qx,qy,z,r,s)==1,"ECDSA-P384-SHA384 verify (real openssl sig)");
z[0]^=1; ck(amni_ecdsa_p384_verify(qx,qy,z,r,s)==0,"tampered hash rejected"); z[0]^=1;
s[47]^=1; ck(amni_ecdsa_p384_verify(qx,qy,z,r,s)==0,"tampered s rejected"); s[47]^=1;
qx[0]^=1; ck(amni_ecdsa_p384_verify(qx,qy,z,r,s)==0,"wrong pubkey rejected");
if(fails==0)printf("test_ecdsa384: ALL PASS (NIST P-384 + ECDSA-SHA384, real vector)\n");else printf("test_ecdsa384: %d FAILED\n",fails);
return fails?1:0;}
