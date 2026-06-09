#include <string.h>
#include "amni_core/tls.h"
#include "amni_core/chacha20poly1305.h"
#include "amni_core/crypto.h"
#include "amni_core/x25519.h"
#include "amni_core/aesgcm.h"
void amni_hkdf_extract(const uint8_t* salt, uint32_t salt_len, const uint8_t* ikm, uint32_t ikm_len, uint8_t prk[32]){
    uint8_t zeros[32]; const uint8_t* s=salt; uint32_t sl=salt_len;
    if(!salt||salt_len==0){ for(int i=0;i<32;i++)zeros[i]=0; s=zeros; sl=32; }
    amni_hmac_sha256(s,sl,ikm,ikm_len,prk);
}
void amni_hkdf_expand(const uint8_t prk[32], const uint8_t* info, uint32_t info_len, uint8_t* out, uint32_t out_len){
    uint8_t t[32]; uint32_t tlen=0, done=0; uint8_t ctr=1;
    while(done<out_len){
        uint8_t buf[32+256+1]; uint32_t p=0;
        for(uint32_t i=0;i<tlen;i++)buf[p++]=t[i];
        for(uint32_t i=0;i<info_len&&i<256;i++)buf[p++]=info[i];
        buf[p++]=ctr;
        amni_hmac_sha256(prk,32,buf,p,t); tlen=32;
        uint32_t n=(out_len-done<32)?(out_len-done):32;
        for(uint32_t i=0;i<n;i++)out[done+i]=t[i];
        done+=n; ctr++;
    }
}
void amni_tls_expand_label(const uint8_t secret[32], const char* label, const uint8_t* ctx, uint32_t ctx_len, uint8_t* out, uint16_t out_len){
    uint8_t info[2+1+255+1+255]; uint32_t p=0;
    info[p++]=(uint8_t)(out_len>>8); info[p++]=(uint8_t)(out_len&0xFF);
    uint32_t ll=0; while(label[ll])ll++;
    info[p++]=(uint8_t)(6+ll);
    info[p++]='t';info[p++]='l';info[p++]='s';info[p++]='1';info[p++]='3';info[p++]=' ';
    for(uint32_t i=0;i<ll;i++)info[p++]=(uint8_t)label[i];
    info[p++]=(uint8_t)ctx_len;
    for(uint32_t i=0;i<ctx_len;i++)info[p++]=ctx[i];
    amni_hkdf_expand(secret,info,p,out,out_len);
}
void amni_tls_derive_secret(const uint8_t secret[32], const char* label, const uint8_t* msgs, uint32_t msgs_len, uint8_t out[32]){
    uint8_t h[32]; amni_sha256(msgs,msgs_len,h);
    amni_tls_expand_label(secret,label,h,32,out,32);
}
void amni_tls_key_schedule(const uint8_t ecdhe[32], const uint8_t* hello_hash, uint8_t early_secret[32], uint8_t handshake_secret[32], uint8_t c_hs_traffic[32], uint8_t s_hs_traffic[32]){
    uint8_t psk[32]; for(int i=0;i<32;i++)psk[i]=0;
    uint8_t empty_hash[32]; amni_sha256((const uint8_t*)"",0,empty_hash);
    amni_hkdf_extract(0,0,psk,32,early_secret);
    uint8_t derived[32]; amni_tls_expand_label(early_secret,"derived",empty_hash,32,derived,32);
    amni_hkdf_extract(derived,32,ecdhe,32,handshake_secret);
    amni_tls_expand_label(handshake_secret,"c hs traffic",hello_hash,32,c_hs_traffic,32);
    amni_tls_expand_label(handshake_secret,"s hs traffic",hello_hash,32,s_hs_traffic,32);
}
static void tls_nonce(const uint8_t iv[12], uint64_t seq, uint8_t nonce[12]){
    for(int i=0;i<12;i++)nonce[i]=iv[i];
    for(int i=0;i<8;i++)nonce[4+i]^=(uint8_t)(seq>>(8*(7-i)));
}
static void wr_u8(uint8_t* b, uint32_t* p, uint8_t v){b[(*p)++]=v;}
static void wr_u16(uint8_t* b, uint32_t* p, uint16_t v){b[(*p)++]=(uint8_t)(v>>8);b[(*p)++]=(uint8_t)(v&0xFFu);}
static void wr_u24(uint8_t* b, uint32_t* p, uint32_t v){b[(*p)++]=(uint8_t)((v>>16)&0xFFu);b[(*p)++]=(uint8_t)((v>>8)&0xFFu);b[(*p)++]=(uint8_t)(v&0xFFu);}
static uint16_t rd_u16(const uint8_t* b){return (uint16_t)(((uint16_t)b[0]<<8)|b[1]);}
void amni_tls_init(amni_tls_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->state=AMNI_TLS_STATE_INIT;
    ctx->cipher_suite=AMNI_TLS_CS_AES_128_GCM_SHA256;
}
int amni_tls_set_client_random(amni_tls_ctx_t* ctx, const uint8_t rnd[32]){
    if(!ctx||!rnd)return 0;
    memcpy(ctx->client_random,rnd,AMNI_TLS_RANDOM_LEN);
    return 1;
}
int amni_tls_build_client_hello(amni_tls_ctx_t* ctx, const char* sni, uint8_t* out, uint32_t out_cap, uint32_t* out_len){
    if(!ctx||!out||!out_len||out_cap<128u)return 0;
    uint32_t sni_len=0u;
    if(sni){while(sni[sni_len]&&sni_len<255u)sni_len++;}
    uint32_t p=0u;
    wr_u8(out,&p,AMNI_TLS_CT_HANDSHAKE);
    wr_u16(out,&p,AMNI_TLS_LEGACY_VERSION);
    uint32_t rec_len_pos=p;wr_u16(out,&p,0u);
    uint32_t rec_start=p;
    wr_u8(out,&p,AMNI_TLS_HS_CLIENT_HELLO);
    uint32_t hs_len_pos=p;wr_u24(out,&p,0u);
    uint32_t hs_start=p;
    wr_u16(out,&p,AMNI_TLS_LEGACY_VERSION);
    memcpy(out+p,ctx->client_random,AMNI_TLS_RANDOM_LEN);p+=AMNI_TLS_RANDOM_LEN;
    wr_u8(out,&p,0u);
    wr_u16(out,&p,4u);
    wr_u16(out,&p,AMNI_TLS_CS_AES_128_GCM_SHA256);
    wr_u16(out,&p,AMNI_TLS_CS_CHACHA20_POLY1305_SHA256);
    wr_u8(out,&p,1u);
    wr_u8(out,&p,0u);
    uint32_t ext_len_pos=p;wr_u16(out,&p,0u);
    uint32_t ext_start=p;
    wr_u16(out,&p,0x002bu);
    wr_u16(out,&p,3u);
    wr_u8(out,&p,2u);
    wr_u16(out,&p,AMNI_TLS_VERSION_1_3);
    wr_u16(out,&p,0x000au);
    wr_u16(out,&p,4u);
    wr_u16(out,&p,2u);
    wr_u16(out,&p,0x001du);
    wr_u16(out,&p,0x000du);
    wr_u16(out,&p,8u);
    wr_u16(out,&p,6u);
    wr_u16(out,&p,0x0403u);
    wr_u16(out,&p,0x0804u);
    wr_u16(out,&p,0x0401u);
    wr_u16(out,&p,0x0033u);
    wr_u16(out,&p,38u);
    wr_u16(out,&p,36u);
    wr_u16(out,&p,0x001du);
    wr_u16(out,&p,32u);
    memcpy(out+p,ctx->x25519_pub,32);p+=32;
    if(sni_len>0u){
        wr_u16(out,&p,0x0000u);
        wr_u16(out,&p,(uint16_t)(sni_len+5u));
        wr_u16(out,&p,(uint16_t)(sni_len+3u));
        wr_u8(out,&p,0u);
        wr_u16(out,&p,(uint16_t)sni_len);
        memcpy(out+p,sni,sni_len);p+=sni_len;
    }
    uint32_t ext_end=p;
    uint16_t ext_bytes=(uint16_t)(ext_end-ext_start);
    out[ext_len_pos]=(uint8_t)(ext_bytes>>8);out[ext_len_pos+1]=(uint8_t)(ext_bytes&0xFFu);
    uint32_t hs_end=p;
    uint32_t hs_bytes=hs_end-hs_start;
    out[hs_len_pos]=(uint8_t)((hs_bytes>>16)&0xFFu);
    out[hs_len_pos+1]=(uint8_t)((hs_bytes>>8)&0xFFu);
    out[hs_len_pos+2]=(uint8_t)(hs_bytes&0xFFu);
    uint16_t rec_bytes=(uint16_t)(hs_end-rec_start);
    out[rec_len_pos]=(uint8_t)(rec_bytes>>8);out[rec_len_pos+1]=(uint8_t)(rec_bytes&0xFFu);
    *out_len=p;
    ctx->state=AMNI_TLS_STATE_SENT_HELLO;
    return 1;
}
int amni_tls_parse_server_hello(amni_tls_ctx_t* ctx, const uint8_t* in, uint32_t in_len){
    if(!ctx||!in||in_len<44u)return 0;
    if(in[0]!=AMNI_TLS_CT_HANDSHAKE)return 0;
    if(in[5]!=AMNI_TLS_HS_SERVER_HELLO)return 0;
    memcpy(ctx->server_random,in+11u,AMNI_TLS_RANDOM_LEN);
    uint8_t sid_len=in[43];
    uint32_t off=44u+sid_len;
    if(off+2u>in_len)return 0;
    ctx->cipher_suite=rd_u16(in+off);off+=2u;
    if(off+1u>in_len)return 0;
    off+=1u; /* legacy_compression_method */
    if(off+2u>in_len){ctx->state=AMNI_TLS_STATE_RECV_HELLO;return 1;}
    uint32_t ext_total=rd_u16(in+off);off+=2u;
    uint32_t ext_end=off+ext_total; if(ext_end>in_len)ext_end=in_len;
    while(off+4u<=ext_end){
        uint16_t et=rd_u16(in+off);uint16_t el=rd_u16(in+off+2u);off+=4u;
        if(off+el>ext_end)break;
        if(et==0x0033u&&el>=36u){
            uint16_t grp=rd_u16(in+off);uint16_t klen=rd_u16(in+off+2u);
            if(grp==0x001du&&klen==32u){memcpy(ctx->server_pub,in+off+4u,32);ctx->have_server_share=1;}
        }
        off+=el;
    }
    ctx->state=AMNI_TLS_STATE_RECV_HELLO;
    return 1;
}
int amni_tls_set_x25519_priv(amni_tls_ctx_t* ctx, const uint8_t priv[32]){
    if(!ctx||!priv)return 0;
    memcpy(ctx->x25519_priv,priv,32);
    amni_x25519_base(ctx->x25519_pub,ctx->x25519_priv);
    return 1;
}
int amni_tls_handshake_secrets(amni_tls_ctx_t* ctx, const uint8_t hello_hash[32]){
    if(!ctx||!ctx->have_server_share)return 0;
    uint8_t ecdhe[32]; amni_x25519(ecdhe,ctx->x25519_priv,ctx->server_pub);
    uint8_t early[32];
    amni_tls_key_schedule(ecdhe,hello_hash,early,ctx->hs_secret,ctx->c_hs_traffic,ctx->s_hs_traffic);
    return 1;
}
void amni_tls_traffic_key_iv(const uint8_t traffic_secret[32], uint8_t key[16], uint8_t iv[12]){
    amni_tls_expand_label(traffic_secret,"key",0,0,key,16);
    amni_tls_expand_label(traffic_secret,"iv",0,0,iv,12);
}
void amni_tls_transcript_init(amni_tls_ctx_t* ctx){ amni_sha256_init(&ctx->transcript); }
void amni_tls_transcript_update(amni_tls_ctx_t* ctx, const uint8_t* msg, uint32_t len){ amni_sha256_update(&ctx->transcript,msg,len); }
void amni_tls_transcript_hash(amni_tls_ctx_t* ctx, uint8_t out[32]){ amni_sha256_ctx_t t=ctx->transcript; amni_sha256_final(&t,out); }
void amni_tls_finished_key(const uint8_t traffic_secret[32], uint8_t fk[32]){ amni_tls_expand_label(traffic_secret,"finished",0,0,fk,32); }
void amni_tls_finished_verify_data(const uint8_t traffic_secret[32], const uint8_t transcript_hash[32], uint8_t out[32]){ uint8_t fk[32]; amni_tls_finished_key(traffic_secret,fk); amni_hmac_sha256(fk,32,transcript_hash,32,out); }
void amni_tls_master_secret(const uint8_t handshake_secret[32], uint8_t master_secret[32]){
    uint8_t empty_hash[32]; amni_sha256((const uint8_t*)"",0,empty_hash);
    uint8_t derived[32]; amni_tls_expand_label(handshake_secret,"derived",empty_hash,32,derived,32);
    uint8_t zeros[32]; for(int i=0;i<32;i++)zeros[i]=0;
    amni_hkdf_extract(derived,32,zeros,32,master_secret);
}
void amni_tls_app_traffic_secrets(const uint8_t master_secret[32], const uint8_t transcript_hash[32], uint8_t c_ap[32], uint8_t s_ap[32]){
    amni_tls_expand_label(master_secret,"c ap traffic",transcript_hash,32,c_ap,32);
    amni_tls_expand_label(master_secret,"s ap traffic",transcript_hash,32,s_ap,32);
}
int amni_tls_application_secrets(amni_tls_ctx_t* ctx, const uint8_t transcript_hash[32]){
    if(!ctx)return 0;
    amni_tls_master_secret(ctx->hs_secret,ctx->master_secret);
    amni_tls_app_traffic_secrets(ctx->master_secret,transcript_hash,ctx->c_ap_traffic,ctx->s_ap_traffic);
    return 1;
}
void amni_tls_set_traffic_keys(amni_tls_ctx_t* ctx, const uint8_t send_secret[32], const uint8_t recv_secret[32]){
    if(!ctx)return;
    uint16_t klen=ctx->cipher_suite==AMNI_TLS_CS_AES_128_GCM_SHA256?16u:32u;
    amni_tls_expand_label(send_secret,"key",0,0,ctx->key_out,klen);
    amni_tls_expand_label(send_secret,"iv",0,0,ctx->iv_out,12);
    amni_tls_expand_label(recv_secret,"key",0,0,ctx->key_in,klen);
    amni_tls_expand_label(recv_secret,"iv",0,0,ctx->iv_in,12);
    ctx->seq_out=0;
    ctx->seq_in=0;
}
int amni_tls_wrap(amni_tls_ctx_t* ctx, uint8_t content_type, const uint8_t* plain, uint32_t plen, uint8_t* out, uint32_t out_cap, uint32_t* out_len){
    if(!ctx||!plain||!out||!out_len||plen>AMNI_TLS_MAX_RECORD)return 0;
    uint32_t inner=plen+1u;
    uint32_t rec_len=inner+AMNI_AEAD_TAG_LEN;
    if(out_cap<5u+rec_len)return 0;
    uint32_t p=0u;
    wr_u8(out,&p,AMNI_TLS_CT_APPDATA);
    wr_u16(out,&p,AMNI_TLS_LEGACY_VERSION);
    wr_u16(out,&p,(uint16_t)rec_len);
    for(uint32_t i=0;i<plen;i++)out[5u+i]=plain[i];
    out[5u+plen]=content_type;
    uint8_t nonce[12];tls_nonce(ctx->iv_out,ctx->seq_out,nonce);
    if(ctx->cipher_suite==AMNI_TLS_CS_AES_128_GCM_SHA256)amni_aes128_gcm_encrypt(ctx->key_out,nonce,out,5u,out+5u,inner,out+5u,out+5u+inner);
    else amni_aead_chacha20poly1305_seal(ctx->key_out,nonce,out,5u,out+5u,inner,out+5u,out+5u+inner);
    *out_len=5u+rec_len;
    ctx->seq_out++;
    return 1;
}
int amni_tls_unwrap(amni_tls_ctx_t* ctx, const uint8_t* in, uint32_t in_len, uint8_t* out, uint32_t out_cap, uint32_t* out_len, uint8_t* out_ct){
    if(!ctx||!in||in_len<5u||!out||!out_len||!out_ct)return 0;
    uint16_t rec_len=rd_u16(in+3);
    if(5u+rec_len>in_len||rec_len<AMNI_AEAD_TAG_LEN+1u)return 0;
    uint32_t inner=(uint32_t)rec_len-AMNI_AEAD_TAG_LEN;
    if(inner>out_cap)return 0;
    uint8_t nonce[12];tls_nonce(ctx->iv_in,ctx->seq_in,nonce);
    int ok=ctx->cipher_suite==AMNI_TLS_CS_AES_128_GCM_SHA256?amni_aes128_gcm_decrypt(ctx->key_in,nonce,in,5u,in+5u,inner,in+5u+inner,out):amni_aead_chacha20poly1305_open(ctx->key_in,nonce,in,5u,in+5u,inner,in+5u+inner,out);
    if(!ok)return 0;
    *out_ct=out[inner-1u];
    *out_len=inner-1u;
    ctx->seq_in++;
    return 1;
}
static uint8_t g_tls_rec[16700];
static uint8_t g_tls_pt[16700];
static uint8_t g_tls_hs[36864];
static int tls_read_rec(void* io, amni_tls_io_recv recv, uint8_t* rec, uint32_t cap, uint8_t* ct, uint32_t* reclen){
    if(!recv(io,rec,5u))return 0;
    *ct=rec[0];
    uint32_t bl=((uint32_t)rec[3]<<8)|rec[4];
    if(5u+bl>cap)return 0;
    if(bl&&!recv(io,rec+5u,bl))return 0;
    *reclen=5u+bl;
    return 1;
}
static int tls_pull_hs(amni_tls_ctx_t* ctx, void* io, amni_tls_io_recv recv, uint32_t* hslen){
    uint8_t ct=0; uint32_t rl=0;
    if(!tls_read_rec(io,recv,g_tls_rec,sizeof(g_tls_rec),&ct,&rl))return 0;
    if(ct==AMNI_TLS_CT_ALERT)return 0;
    if(ct!=AMNI_TLS_CT_APPDATA)return 2;
    uint32_t pl=0; uint8_t ict=0;
    if(!amni_tls_unwrap(ctx,g_tls_rec,rl,g_tls_pt,sizeof(g_tls_pt),&pl,&ict))return 0;
    if(ict!=AMNI_TLS_CT_HANDSHAKE)return 0;
    if(*hslen+pl>sizeof(g_tls_hs))return 0;
    for(uint32_t i=0;i<pl;i++)g_tls_hs[*hslen+i]=g_tls_pt[i];
    *hslen+=pl;
    return 1;
}
int amni_tls_client_handshake(amni_tls_ctx_t* ctx, const char* sni, void* io, amni_tls_io_send send, amni_tls_io_recv recv){
    if(!ctx||!send||!recv)return 0;
    uint8_t ch[512]; uint32_t chl=0;
    if(!amni_tls_build_client_hello(ctx,sni,ch,sizeof(ch),&chl))return 0;
    amni_tls_transcript_init(ctx);
    amni_tls_transcript_update(ctx,ch+5,chl-5u);
    if(!send(io,ch,chl))return 0;
    uint8_t ct=0; uint32_t rl=0;
    if(!tls_read_rec(io,recv,g_tls_rec,sizeof(g_tls_rec),&ct,&rl))return 0;
    if(ct!=AMNI_TLS_CT_HANDSHAKE)return 0;
    if(!amni_tls_parse_server_hello(ctx,g_tls_rec,rl))return 0;
    amni_tls_transcript_update(ctx,g_tls_rec+5,rl-5u);
    uint8_t hello_hash[32]; amni_tls_transcript_hash(ctx,hello_hash);
    if(!amni_tls_handshake_secrets(ctx,hello_hash))return 0;
    amni_tls_set_traffic_keys(ctx,ctx->c_hs_traffic,ctx->s_hs_traffic);
    uint32_t hslen=0; int got_fin=0;
    while(!got_fin){
        while(hslen<4u){ int r=tls_pull_hs(ctx,io,recv,&hslen); if(r==0)return 0; }
        uint32_t mlen=((uint32_t)g_tls_hs[1]<<16)|((uint32_t)g_tls_hs[2]<<8)|g_tls_hs[3];
        uint32_t full=4u+mlen;
        if(full>sizeof(g_tls_hs))return 0;
        while(hslen<full){ int r=tls_pull_hs(ctx,io,recv,&hslen); if(r==0)return 0; }
        if(g_tls_hs[0]==AMNI_TLS_HS_FINISHED){
            if(mlen!=32u)return 0;
            uint8_t th[32]; amni_tls_transcript_hash(ctx,th);
            uint8_t exp[32]; amni_tls_finished_verify_data(ctx->s_hs_traffic,th,exp);
            if(memcmp(exp,g_tls_hs+4,32)!=0)return 0;
            amni_tls_transcript_update(ctx,g_tls_hs,full);
            got_fin=1;
        }else{
            if(g_tls_hs[0]==AMNI_TLS_HS_CERTIFICATE){
                uint32_t o=4u; uint32_t cctx=g_tls_hs[o]; o+=1u+cctx; o+=3u;
                ctx->chain_count=0; uint32_t wo=0;
                while(o+3u<=full && ctx->chain_count<4u){
                    uint32_t cl=((uint32_t)g_tls_hs[o]<<16)|((uint32_t)g_tls_hs[o+1]<<8)|g_tls_hs[o+2]; o+=3u;
                    if(cl==0u||o+cl>full)break;
                    if(wo+cl<=sizeof(ctx->server_chain)){ memcpy(ctx->server_chain+wo,g_tls_hs+o,cl); ctx->chain_off[ctx->chain_count]=wo; ctx->chain_len[ctx->chain_count]=cl; ctx->chain_count++; wo+=cl; }
                    o+=cl;
                    if(o+2u>full)break; uint32_t el=((uint32_t)g_tls_hs[o]<<8)|g_tls_hs[o+1]; o+=2u+el;
                }
                if(ctx->chain_count>0u&&ctx->chain_len[0]<=sizeof(ctx->server_cert)){ memcpy(ctx->server_cert,ctx->server_chain+ctx->chain_off[0],ctx->chain_len[0]); ctx->server_cert_len=ctx->chain_len[0]; }
            }
            amni_tls_transcript_update(ctx,g_tls_hs,full);
        }
        uint32_t rem=hslen-full;
        for(uint32_t i=0;i<rem;i++)g_tls_hs[i]=g_tls_hs[full+i];
        hslen=rem;
    }
    uint8_t th_sf[32]; amni_tls_transcript_hash(ctx,th_sf);
    amni_tls_application_secrets(ctx,th_sf);
    uint8_t cvd[32]; amni_tls_finished_verify_data(ctx->c_hs_traffic,th_sf,cvd);
    uint8_t fin[36]; fin[0]=AMNI_TLS_HS_FINISHED; fin[1]=0; fin[2]=0; fin[3]=32; for(int i=0;i<32;i++)fin[4+i]=cvd[i];
    uint8_t frec[128]; uint32_t fl=0;
    if(!amni_tls_wrap(ctx,AMNI_TLS_CT_HANDSHAKE,fin,36u,frec,sizeof(frec),&fl))return 0;
    if(!send(io,frec,fl))return 0;
    amni_tls_set_traffic_keys(ctx,ctx->c_ap_traffic,ctx->s_ap_traffic);
    ctx->state=AMNI_TLS_STATE_HANDSHAKE_DONE;
    return 1;
}
