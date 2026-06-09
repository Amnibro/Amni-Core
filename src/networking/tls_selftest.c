#include <string.h>
#include "amni_core/tls.h"
#include "amni_core/x25519.h"
typedef struct{
    uint8_t c2s[8192]; uint32_t c2s_len; uint32_t ch_len;
    uint8_t s2c[8192]; uint32_t s2c_len; uint32_t s2c_rd;
    int produced;
    uint8_t client_priv[32]; uint8_t server_priv[32];
    amni_tls_ctx_t srv;
    uint8_t c_hs[32]; uint8_t s_hs[32]; uint8_t th_sf[32];
    uint8_t s_c_ap[32]; uint8_t s_s_ap[32];
}selftest_pipe_t;
static selftest_pipe_t g_stp;
static int s2cw(selftest_pipe_t* p, const uint8_t* b, uint32_t n){ if(p->s2c_len+n>sizeof(p->s2c))return 0; memcpy(p->s2c+p->s2c_len,b,n); p->s2c_len+=n; return 1; }
static uint32_t hsmsg(uint8_t* o, uint8_t type, const uint8_t* body, uint32_t blen){ o[0]=type; o[1]=(uint8_t)((blen>>16)&0xff); o[2]=(uint8_t)((blen>>8)&0xff); o[3]=(uint8_t)(blen&0xff); for(uint32_t i=0;i<blen;i++)o[4+i]=body[i]; return 4u+blen; }
static void srv_produce(selftest_pipe_t* p){
    p->ch_len=p->c2s_len;
    uint8_t client_pub[32]; amni_x25519_base(client_pub,p->client_priv);
    uint8_t server_pub[32]; amni_x25519_base(server_pub,p->server_priv);
    uint8_t srnd[32]; for(int i=0;i<32;i++)srnd[i]=(uint8_t)(0xA0+i);
    uint8_t sh[256]; uint32_t q=0;
    sh[q++]=0x16;sh[q++]=0x03;sh[q++]=0x03; uint32_t rlp=q; q+=2; uint32_t hss=q;
    sh[q++]=0x02; uint32_t hlp=q; q+=3; uint32_t hb=q;
    sh[q++]=0x03;sh[q++]=0x03; memcpy(sh+q,srnd,32); q+=32; sh[q++]=0x00;
    sh[q++]=0x13;sh[q++]=0x03; sh[q++]=0x00;
    uint32_t elp=q; q+=2; uint32_t es=q;
    sh[q++]=0x00;sh[q++]=0x2b;sh[q++]=0x00;sh[q++]=0x02;sh[q++]=0x03;sh[q++]=0x04;
    sh[q++]=0x00;sh[q++]=0x33;sh[q++]=0x00;sh[q++]=0x24;sh[q++]=0x00;sh[q++]=0x1d;sh[q++]=0x00;sh[q++]=0x20;
    memcpy(sh+q,server_pub,32); q+=32;
    uint16_t el=(uint16_t)(q-es); sh[elp]=(uint8_t)(el>>8); sh[elp+1]=(uint8_t)(el&0xff);
    uint32_t hl=q-hb; sh[hlp]=(uint8_t)((hl>>16)&0xff); sh[hlp+1]=(uint8_t)((hl>>8)&0xff); sh[hlp+2]=(uint8_t)(hl&0xff);
    uint16_t rl=(uint16_t)(q-hss); sh[rlp]=(uint8_t)(rl>>8); sh[rlp+1]=(uint8_t)(rl&0xff);
    uint8_t ecdhe[32]; amni_x25519(ecdhe,p->server_priv,client_pub);
    amni_tls_transcript_init(&p->srv);
    amni_tls_transcript_update(&p->srv,p->c2s+5,p->ch_len-5u);
    amni_tls_transcript_update(&p->srv,sh+5,q-5u);
    uint8_t hello_hash[32]; amni_tls_transcript_hash(&p->srv,hello_hash);
    uint8_t early[32],hs[32]; amni_tls_key_schedule(ecdhe,hello_hash,early,hs,p->c_hs,p->s_hs);
    amni_tls_set_traffic_keys(&p->srv,p->s_hs,p->c_hs);
    uint8_t eeb[2]={0,0}; uint8_t certb[10]; for(int i=0;i<10;i++)certb[i]=0xC1; uint8_t cvb[8]; for(int i=0;i<8;i++)cvb[i]=0x2F;
    uint8_t flight[64]; uint32_t fl=0;
    fl+=hsmsg(flight+fl,AMNI_TLS_HS_ENCRYPTED_EXT,eeb,2);
    fl+=hsmsg(flight+fl,11,certb,10);
    fl+=hsmsg(flight+fl,15,cvb,8);
    amni_tls_transcript_update(&p->srv,flight,fl);
    uint8_t thb[32]; amni_tls_transcript_hash(&p->srv,thb);
    uint8_t svd[32]; amni_tls_finished_verify_data(p->s_hs,thb,svd);
    uint8_t finmsg[36]; uint32_t finl=hsmsg(finmsg,AMNI_TLS_HS_FINISHED,svd,32);
    amni_tls_transcript_update(&p->srv,finmsg,finl);
    amni_tls_transcript_hash(&p->srv,p->th_sf);
    uint8_t master[32]; amni_tls_master_secret(hs,master);
    amni_tls_app_traffic_secrets(master,p->th_sf,p->s_c_ap,p->s_s_ap);
    s2cw(p,sh,q);
    uint8_t ccs[6]={0x14,0x03,0x03,0x00,0x01,0x01}; s2cw(p,ccs,6);
    uint8_t recA[128]; uint32_t ra=0; amni_tls_wrap(&p->srv,AMNI_TLS_CT_HANDSHAKE,flight,fl,recA,sizeof(recA),&ra); s2cw(p,recA,ra);
    uint8_t recB[128]; uint32_t rb=0; amni_tls_wrap(&p->srv,AMNI_TLS_CT_HANDSHAKE,finmsg,finl,recB,sizeof(recB),&rb); s2cw(p,recB,rb);
    p->produced=1;
}
static int st_snd(void* io, const uint8_t* buf, uint32_t len){ selftest_pipe_t* p=io; if(p->c2s_len+len>sizeof(p->c2s))return 0; memcpy(p->c2s+p->c2s_len,buf,len); p->c2s_len+=len; return 1; }
static int st_rcv(void* io, uint8_t* buf, uint32_t len){ selftest_pipe_t* p=io; if(!p->produced)srv_produce(p); if(p->s2c_rd+len>p->s2c_len)return 0; memcpy(buf,p->s2c+p->s2c_rd,len); p->s2c_rd+=len; return 1; }
int amni_tls_selftest(void){
    selftest_pipe_t* p=&g_stp; memset(p,0,sizeof(*p));
    for(int i=0;i<32;i++)p->client_priv[i]=(uint8_t)(i+1);
    for(int i=0;i<32;i++)p->server_priv[i]=(uint8_t)(0x40+i);
    amni_tls_ctx_t cl; amni_tls_init(&cl);
    uint8_t crnd[32]; for(int i=0;i<32;i++)crnd[i]=(uint8_t)(0x10+i); amni_tls_set_client_random(&cl,crnd);
    amni_tls_set_x25519_priv(&cl,p->client_priv);
    int bits=0;
    if(amni_tls_client_handshake(&cl,"amni.test",p,st_snd,st_rcv)==1)bits|=1;
    if(memcmp(cl.c_ap_traffic,p->s_c_ap,32)==0&&memcmp(cl.s_ap_traffic,p->s_s_ap,32)==0)bits|=2;
    uint8_t cfin[64]; uint32_t cfl=0; uint8_t ict=0;
    if(amni_tls_unwrap(&p->srv,p->c2s+p->ch_len,p->c2s_len-p->ch_len,cfin,sizeof(cfin),&cfl,&ict)==1&&ict==AMNI_TLS_CT_HANDSHAKE&&cfl==36&&cfin[0]==AMNI_TLS_HS_FINISHED){
        uint8_t exp[32]; amni_tls_finished_verify_data(p->c_hs,p->th_sf,exp);
        if(memcmp(exp,cfin+4,32)==0)bits|=4;
    }
    amni_tls_set_traffic_keys(&p->srv,p->s_s_ap,p->s_c_ap);
    uint8_t msg1[16]; for(int i=0;i<16;i++)msg1[i]=(uint8_t)(0x70+i);
    uint8_t r1[64]; uint32_t r1l=0; amni_tls_wrap(&p->srv,AMNI_TLS_CT_APPDATA,msg1,16,r1,sizeof(r1),&r1l);
    uint8_t d1[64]; uint32_t d1l=0; uint8_t c1=0;
    if(amni_tls_unwrap(&cl,r1,r1l,d1,sizeof(d1),&d1l,&c1)==1&&d1l==16&&memcmp(d1,msg1,16)==0)bits|=8;
    uint8_t msg2[20]; for(int i=0;i<20;i++)msg2[i]=(uint8_t)(0x90+i);
    uint8_t r2[64]; uint32_t r2l=0; amni_tls_wrap(&cl,AMNI_TLS_CT_APPDATA,msg2,20,r2,sizeof(r2),&r2l);
    uint8_t d2[64]; uint32_t d2l=0; uint8_t c2=0;
    if(amni_tls_unwrap(&p->srv,r2,r2l,d2,sizeof(d2),&d2l,&c2)==1&&d2l==20&&memcmp(d2,msg2,20)==0)bits|=16;
    return bits;
}
