#include <stdio.h>
#include "amni_core/tls.h"
int main(void){
    int b=amni_tls_selftest();
    printf("%s handshake completed\n",(b&1)?"PASS":"FAIL");
    printf("%s app secrets agree\n",(b&2)?"PASS":"FAIL");
    printf("%s server verified client Finished\n",(b&4)?"PASS":"FAIL");
    printf("%s server->client app data\n",(b&8)?"PASS":"FAIL");
    printf("%s client->server app data\n",(b&16)?"PASS":"FAIL");
    if(b==31){printf("\nALL TLS SELFTEST CHECKS PASS (shared in-OS handshake self-roundtrip)\n");return 0;}
    printf("\nFAILED mask=0x%02x\n",b);
    return 1;
}
