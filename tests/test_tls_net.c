#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "amni_core/tls.h"
#include "amni_core/x25519.h"
static int has_http(const char* b, uint32_t n){ for(uint32_t i=0;i+7<=n;i++){ int ok=1; const char* m="HTTP/1."; for(int j=0;j<7;j++)if(b[i+j]!=m[j]){ok=0;break;} if(ok)return 1; } return 0; }
static int net_send(void* io, const uint8_t* buf, uint32_t len){
    SOCKET s=*(SOCKET*)io; uint32_t off=0;
    while(off<len){ int n=send(s,(const char*)buf+off,(int)(len-off),0); if(n<=0)return 0; off+=(uint32_t)n; }
    return 1;
}
static int net_recv(void* io, uint8_t* buf, uint32_t len){
    SOCKET s=*(SOCKET*)io; uint32_t off=0;
    while(off<len){ int n=recv(s,(char*)buf+off,(int)(len-off),0); if(n<=0)return 0; off+=(uint32_t)n; }
    return 1;
}
int main(int argc,char**argv){
    int port=argc>1?atoi(argv[1]):44330;
    WSADATA w; if(WSAStartup(MAKEWORD(2,2),&w)!=0){printf("FAIL WSAStartup\n");return 1;}
    SOCKET s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    struct sockaddr_in a; memset(&a,0,sizeof(a)); a.sin_family=AF_INET; a.sin_port=htons((u_short)port); a.sin_addr.s_addr=inet_addr("127.0.0.1");
    if(connect(s,(struct sockaddr*)&a,sizeof(a))!=0){printf("FAIL connect :%d\n",port);WSACleanup();return 1;}
    amni_tls_ctx_t ctx; amni_tls_init(&ctx);
    uint8_t priv[32]; for(int i=0;i<32;i++)priv[i]=(uint8_t)(0x31+i);
    amni_tls_set_x25519_priv(&ctx,priv);
    uint8_t rnd[32]; for(int i=0;i<32;i++)rnd[i]=(uint8_t)(0x55+i); amni_tls_set_client_random(&ctx,rnd);
    int hs=amni_tls_client_handshake(&ctx,"localhost",&s,net_send,net_recv);
    if(hs!=1){printf("FAIL handshake rc=%d (no real connection/handshake)\n",hs);closesocket(s);WSACleanup();return 1;}
    printf("PASS real TLS 1.3 handshake completed over a socket (vs OpenSSL s_server, ChaCha20-Poly1305)\n");
    const char* get="GET / HTTP/1.0\r\nHost: localhost\r\nConnection: close\r\n\r\n";
    uint8_t rec[512]; uint32_t rl=0;
    if(!amni_tls_wrap(&ctx,AMNI_TLS_CT_APPDATA,(const uint8_t*)get,(uint32_t)strlen(get),rec,sizeof(rec),&rl)){printf("FAIL wrap GET\n");closesocket(s);WSACleanup();return 1;}
    if(!net_send(&s,rec,rl)){printf("FAIL send GET\n");closesocket(s);WSACleanup();return 1;}
    int gotbody=0; static char body[8192]; uint32_t blen=0;
    for(int iter=0; iter<128 && !gotbody; iter++){
        static uint8_t full[20000];
        if(!net_recv(&s,full,5))break;
        if(full[0]==AMNI_TLS_CT_ALERT){printf("note: server alert\n");break;}
        uint32_t bl=((uint32_t)full[3]<<8)|full[4];
        if(bl>sizeof(full)-5)break;
        if(bl&&!net_recv(&s,full+5,bl))break;
        static uint8_t pt[20000]; uint32_t pl=0; uint8_t ict=0;
        if(!amni_tls_unwrap(&ctx,full,5+bl,pt,sizeof(pt),&pl,&ict)){printf("FAIL unwrap response record\n");closesocket(s);WSACleanup();return 1;}
        if(ict==AMNI_TLS_CT_HANDSHAKE)continue;
        if(ict==AMNI_TLS_CT_ALERT)break;
        if(ict==AMNI_TLS_CT_APPDATA){ for(uint32_t i=0;i<pl&&blen<sizeof(body)-1;i++)body[blen++]=(char)pt[i]; if(has_http(body,blen))gotbody=1; }
    }
    body[blen]=0;
    if(gotbody&&has_http(body,blen)){
        uint32_t n=0; while(n<blen&&body[n]!='\r'&&body[n]!='\n')n++;
        printf("PASS decrypted real HTTP over TLS (%u plaintext bytes). Status line:\n  %.*s\n",blen,(int)n,body);
        printf("ALL TLS NET TESTS PASS (real OpenSSL TLS 1.3 ChaCha20 handshake + decrypted HTTP)\n");
        closesocket(s); WSACleanup(); return 0;
    }
    printf("FAIL no HTTP body decrypted (got %u plaintext bytes)\n",blen);
    closesocket(s); WSACleanup(); return 1;
}
