#include <string.h>
#include "amni_core/x509.h"
static int read_len(const uint8_t* p, uint32_t avail, uint32_t* out_len, uint32_t* out_consumed){
    if(avail<1u)return 0;
    uint8_t b=p[0];
    if((b&0x80u)==0u){*out_len=b;*out_consumed=1u;return 1;}
    uint32_t nbytes=b&0x7Fu;
    if(nbytes==0u||nbytes>4u||nbytes+1u>avail)return 0;
    uint32_t v=0u;
    for(uint32_t i=0;i<nbytes;i++)v=(v<<8)|p[1+i];
    *out_len=v;*out_consumed=1u+nbytes;
    return 1;
}
uint64_t amni_x509_epoch_ms(uint32_t year,uint32_t mo,uint32_t da,uint32_t hh,uint32_t mi,uint32_t se){
    static const uint32_t md[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    uint64_t days=0;
    for(uint32_t y=1970;y<year;y++){int leap=((y%4==0&&y%100!=0)||y%400==0)?1:0;days+=leap?366u:365u;}
    for(uint32_t m=1;m<mo;m++){uint32_t d=md[m-1];if(m==2){int leap=((year%4==0&&year%100!=0)||year%400==0)?1:0;if(leap)d=29;}days+=d;}
    days+=da-1u;
    return (days*86400ull+hh*3600ull+mi*60ull+se)*1000ull;
}
static int parse_utc(const uint8_t* s, uint32_t len, uint64_t* out_ms){
    if(len!=13u||s[12]!='Z')return 0;
    for(uint32_t i=0;i<12;i++)if(s[i]<'0'||s[i]>'9')return 0;
    uint32_t yy=(s[0]-'0')*10u+(s[1]-'0');
    uint32_t year=yy<50u?2000u+yy:1900u+yy;
    uint32_t mo=(s[2]-'0')*10u+(s[3]-'0');
    uint32_t da=(s[4]-'0')*10u+(s[5]-'0');
    uint32_t hh=(s[6]-'0')*10u+(s[7]-'0');
    uint32_t mi=(s[8]-'0')*10u+(s[9]-'0');
    uint32_t se=(s[10]-'0')*10u+(s[11]-'0');
    if(mo<1u||mo>12u||da<1u||da>31u||hh>23u||mi>59u||se>60u)return 0;
    *out_ms=amni_x509_epoch_ms(year,mo,da,hh,mi,se);
    return 1;
}
static int copy_str(char* dst, uint32_t cap, const uint8_t* src, uint32_t len){
    uint32_t n=len<cap-1u?len:cap-1u;
    for(uint32_t i=0;i<n;i++)dst[i]=(char)src[i];
    dst[n]='\0';
    return 1;
}
static int find_cn_in_name(const uint8_t* p, uint32_t len, char* out, uint32_t cap){
    static const uint8_t oid_cn[3]={0x55,0x04,0x03};
    uint32_t i=0;
    while(i+1u<len){
        if(p[i]==0x06u&&p[i+1]==3u&&i+5u<=len&&memcmp(p+i+2,oid_cn,3)==0){
            if(i+5u>=len)return 0;
            uint32_t vl=0u,vc=0u;
            if(p[i+5]!=0x0Cu&&p[i+5]!=0x13u&&p[i+5]!=0x16u){i++;continue;}
            if(!read_len(p+i+6,len-i-6,&vl,&vc))return 0;
            if(i+6u+vc+vl>len)return 0;
            return copy_str(out,cap,p+i+6+vc,vl);
        }
        i++;
    }
    return 0;
}
static void find_sans(const uint8_t* p, uint32_t len, amni_x509_cert_t* out){
    static const uint8_t oid_san[5]={0x06,0x03,0x55,0x1D,0x11};
    uint32_t i=0;
    while(i+5u<len){
        if(memcmp(p+i,oid_san,5)==0){
            uint32_t j=i+5u;
            if(j<len&&p[j]==0x01u){uint32_t bl=0u,bc=0u;if(read_len(p+j+1,len-j-1,&bl,&bc))j+=1u+bc+bl;}
            if(j<len&&p[j]==0x04u){
                uint32_t ol=0u,oc=0u;if(!read_len(p+j+1,len-j-1,&ol,&oc))return;j+=1u+oc;
                if(j<len&&p[j]==0x30u){
                    uint32_t gl=0u,gc=0u;if(!read_len(p+j+1,len-j-1,&gl,&gc))return;uint32_t g=j+1u+gc;uint32_t gend=g+gl;if(gend>len)gend=len;
                    while(g+1u<gend&&out->san_count<AMNI_X509_SAN_MAX){
                        uint8_t t=p[g];uint32_t nl=0u,nc=0u;if(!read_len(p+g+1,gend-g-1,&nl,&nc))break;
                        if(g+1u+nc+nl>gend)break; /* SAN value overruns the GeneralNames sequence -> avoid OOB read */
                        if(t==0x82u)copy_str(out->sans[out->san_count++],AMNI_X509_CN_MAX,p+g+1u+nc,nl);
                        g+=1u+nc+nl;
                    }
                }
            }
            return;
        }
        i++;
    }
}
static int ci_streq(const char* a, const char* b){
    uint32_t i=0;
    for(;a[i]&&b[i];i++){char ca=a[i],cb=b[i];if(ca>='A'&&ca<='Z')ca=(char)(ca+32);if(cb>='A'&&cb<='Z')cb=(char)(cb+32);if(ca!=cb)return 0;}
    return a[i]==b[i];
}
static int name_match(const char* pat, const char* host){
    if(pat[0]=='*'&&pat[1]=='.'){const char* hd=host;while(*hd&&*hd!='.')hd++;return *hd=='.'?ci_streq(pat+1,hd):0;}
    return ci_streq(pat,host);
}
int amni_x509_host_matches(const amni_x509_cert_t* cert, const char* host){
    if(!cert||!host||!host[0])return 0;
    for(uint32_t i=0;i<cert->san_count;i++)if(name_match(cert->sans[i],host))return 1;
    return cert->subject_cn[0]?name_match(cert->subject_cn,host):0;
}
static int der_field(const uint8_t* p, uint32_t rem, uint8_t tag, uint32_t* hdr, uint32_t* body){
    if(rem<2u||p[0]!=tag)return 0;uint32_t l,h;if(!read_len(p+1,rem-1,&l,&h))return 0;if(1u+h+l>rem)return 0;*hdr=1u+h;*body=l;return 1;}
int amni_x509_tbs(const uint8_t* der, uint32_t len, const uint8_t** tbs, uint32_t* tbs_len){
    uint32_t oh,ob;if(!der_field(der,len,0x30,&oh,&ob))return 0;
    const uint8_t* p=der+oh;uint32_t th,tb;if(!der_field(p,ob,0x30,&th,&tb))return 0;
    *tbs=p;*tbs_len=th+tb;return 1;}
int amni_x509_signature(const uint8_t* der, uint32_t len, const uint8_t** sig, uint32_t* sig_len){
    uint32_t oh,ob;if(!der_field(der,len,0x30,&oh,&ob))return 0;
    const uint8_t* p=der+oh;uint32_t rem=ob,fh,fb;
    if(!der_field(p,rem,0x30,&fh,&fb))return 0;p+=fh+fb;rem-=fh+fb;
    if(!der_field(p,rem,0x30,&fh,&fb))return 0;p+=fh+fb;rem-=fh+fb;
    if(!der_field(p,rem,0x03,&fh,&fb))return 0;if(fb<2u)return 0;
    *sig=p+fh+1u;*sig_len=fb-1u;return 1;}
int amni_x509_rsa_pubkey(const uint8_t* der, uint32_t len, const uint8_t** n, uint32_t* n_len, const uint8_t** e, uint32_t* e_len){
    const uint8_t* tbs;uint32_t tl;if(!amni_x509_tbs(der,len,&tbs,&tl))return 0;
    uint32_t th,tb;if(!der_field(tbs,tl,0x30,&th,&tb))return 0;
    const uint8_t* p=tbs+th;uint32_t rem=tb,fh,fb;
    if(rem>0&&p[0]==0xA0){if(!der_field(p,rem,0xA0,&fh,&fb))return 0;p+=fh+fb;rem-=fh+fb;}
    for(int skip=0;skip<5;skip++){uint8_t tag=skip==0?0x02:0x30;if(!der_field(p,rem,tag,&fh,&fb))return 0;p+=fh+fb;rem-=fh+fb;}
    uint32_t sh,sb;if(!der_field(p,rem,0x30,&sh,&sb))return 0;
    const uint8_t* sp=p+sh;uint32_t sr=sb;
    if(!der_field(sp,sr,0x30,&fh,&fb))return 0;sp+=fh+fb;sr-=fh+fb;
    if(!der_field(sp,sr,0x03,&fh,&fb))return 0;if(fb<2u)return 0;
    const uint8_t* bs=sp+fh+1u;uint32_t br=fb-1u;
    if(!der_field(bs,br,0x30,&fh,&fb))return 0;
    const uint8_t* rp=bs+fh;uint32_t rr=fb;
    uint32_t mh,mb;if(!der_field(rp,rr,0x02,&mh,&mb))return 0;
    const uint8_t* mod=rp+mh;uint32_t modl=mb;while(modl>0&&mod[0]==0x00){mod++;modl--;}
    *n=mod;*n_len=modl;rp+=mh+mb;rr-=mh+mb;
    uint32_t eh,eb;if(!der_field(rp,rr,0x02,&eh,&eb))return 0;
    const uint8_t* ex=rp+eh;uint32_t exl=eb;while(exl>0&&ex[0]==0x00){ex++;exl--;}
    *e=ex;*e_len=exl;return 1;}
static int spki_bits(const uint8_t* der, uint32_t len, const uint8_t** out, uint32_t* outlen){
    const uint8_t* tbs;uint32_t tl;if(!amni_x509_tbs(der,len,&tbs,&tl))return 0;
    uint32_t th,tb;if(!der_field(tbs,tl,0x30,&th,&tb))return 0;
    const uint8_t* p=tbs+th;uint32_t rem=tb,fh,fb;
    if(rem>0&&p[0]==0xA0){if(!der_field(p,rem,0xA0,&fh,&fb))return 0;p+=fh+fb;rem-=fh+fb;}
    for(int skip=0;skip<5;skip++){uint8_t tag=skip==0?0x02:0x30;if(!der_field(p,rem,tag,&fh,&fb))return 0;p+=fh+fb;rem-=fh+fb;}
    uint32_t sh,sb;if(!der_field(p,rem,0x30,&sh,&sb))return 0;
    const uint8_t* sp=p+sh;uint32_t sr=sb;
    if(!der_field(sp,sr,0x30,&fh,&fb))return 0;sp+=fh+fb;sr-=fh+fb;
    if(!der_field(sp,sr,0x03,&fh,&fb))return 0;if(fb<1u)return 0;
    *out=sp+fh;*outlen=fb;return 1;}
int amni_x509_ec_pubkey(const uint8_t* der, uint32_t len, uint8_t x[48], uint8_t y[48], int* coordlen){
    const uint8_t* bs;uint32_t br;if(!spki_bits(der,len,&bs,&br))return 0;
    if(br<2u||bs[0]!=0x00)return 0;bs++;br--;
    if(br<3u||bs[0]!=0x04)return 0;
    int cl=(int)(br-1u)/2;if(cl!=32&&cl!=48)return 0;
    for(int i=0;i<cl;i++){x[i]=bs[1+i];y[i]=bs[1+cl+i];}
    if(coordlen)*coordlen=cl;return 1;}
int amni_x509_ecdsa_sig(const uint8_t* sig, uint32_t sig_len, uint8_t r[48], uint8_t s[48], int coordlen){
    if(coordlen!=32&&coordlen!=48)return 0;
    uint32_t sh,sb;if(!der_field(sig,sig_len,0x30,&sh,&sb))return 0;
    const uint8_t* p=sig+sh;uint32_t rem=sb,fh,fb;
    if(!der_field(p,rem,0x02,&fh,&fb))return 0;const uint8_t* rb=p+fh;uint32_t rl=fb;while(rl>0&&rb[0]==0x00){rb++;rl--;}if((int)rl>coordlen)return 0;
    for(int i=0;i<coordlen;i++)r[i]=0;for(uint32_t i=0;i<rl;i++)r[coordlen-(int)rl+i]=rb[i];p+=fh+fb;rem-=fh+fb;
    if(!der_field(p,rem,0x02,&fh,&fb))return 0;const uint8_t* sv=p+fh;uint32_t sl=fb;while(sl>0&&sv[0]==0x00){sv++;sl--;}if((int)sl>coordlen)return 0;
    for(int i=0;i<coordlen;i++)s[i]=0;for(uint32_t i=0;i<sl;i++)s[coordlen-(int)sl+i]=sv[i];return 1;}
int amni_x509_sigalg(const uint8_t* der, uint32_t len){
    uint32_t oh,ob;if(!der_field(der,len,0x30,&oh,&ob))return 0;
    const uint8_t* p=der+oh;uint32_t rem=ob,fh,fb;
    if(!der_field(p,rem,0x30,&fh,&fb))return 0;p+=fh+fb;rem-=fh+fb;
    if(!der_field(p,rem,0x30,&fh,&fb))return 0;
    const uint8_t* a=p+fh;uint32_t al=fb,oih,oib;
    if(!der_field(a,al,0x06,&oih,&oib))return 0;
    const uint8_t* oid=a+oih;
    static const uint8_t rsa[9]={0x2A,0x86,0x48,0x86,0xF7,0x0D,0x01,0x01,0x0B};
    static const uint8_t ec[8]={0x2A,0x86,0x48,0xCE,0x3D,0x04,0x03,0x02};
    static const uint8_t ec384[8]={0x2A,0x86,0x48,0xCE,0x3D,0x04,0x03,0x03};
    if(oib==9u&&memcmp(oid,rsa,9)==0)return 1;
    if(oib==8u&&memcmp(oid,ec,8)==0)return 2;
    if(oib==8u&&memcmp(oid,ec384,8)==0)return 3;
    return 0;}
void amni_x509_ctx_init(amni_x509_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_x509_parse(amni_x509_ctx_t* ctx, const uint8_t* der, uint32_t len, amni_x509_cert_t* out){
    if(!ctx||!der||!out)return 0;
    if(len<8u||len>AMNI_X509_MAX_SIZE){ctx->rejected_size++;return 0;}
    memset(out,0,sizeof(*out));
    if(der[0]!=AMNI_X509_TAG_SEQUENCE){ctx->rejected_tag++;return 0;}
    uint32_t outer_len=0u,outer_hdr=0u;
    if(!read_len(der+1,len-1,&outer_len,&outer_hdr)){ctx->rejected_length++;return 0;}
    if(1u+outer_hdr+outer_len>len){ctx->rejected_length++;return 0;}
    const uint8_t* p=der+1u+outer_hdr;
    uint32_t rem=outer_len;
    if(rem<1u||p[0]!=AMNI_X509_TAG_SEQUENCE){ctx->rejected_tag++;return 0;}
    uint32_t tbs_len=0u,tbs_hdr=0u;
    if(!read_len(p+1,rem-1,&tbs_len,&tbs_hdr)){ctx->rejected_length++;return 0;}
    if(1u+tbs_hdr+tbs_len>rem){ctx->rejected_length++;return 0;}
    const uint8_t* tbs=p+1u+tbs_hdr;
    uint32_t tbs_rem=tbs_len;
    uint32_t off=0u;
    if(tbs_rem>=1u&&tbs[0]==0xA0u){
        uint32_t vl=0u,vc=0u;
        if(read_len(tbs+1,tbs_rem-1,&vl,&vc)&&vl>=1){
            out->version=tbs[1+vc+vl-1]+1u;
            off=1u+vc+vl;
        }
    }
    if(off>=tbs_rem||tbs[off]!=AMNI_X509_TAG_INTEGER){ctx->rejected_tag++;return 0;}
    uint32_t sl=0u,sc=0u;
    if(!read_len(tbs+off+1,tbs_rem-off-1,&sl,&sc)){ctx->rejected_length++;return 0;}
    if(sl>AMNI_X509_SERIAL_MAX)sl=AMNI_X509_SERIAL_MAX;
    memcpy(out->serial,tbs+off+1+sc,sl);
    out->serial_len=sl;
    off+=1u+sc+sl;
    if(off>=tbs_rem||tbs[off]!=AMNI_X509_TAG_SEQUENCE){ctx->rejected_tag++;return 0;}
    uint32_t sig_len=0u,sig_hdr=0u;
    if(!read_len(tbs+off+1,tbs_rem-off-1,&sig_len,&sig_hdr)){ctx->rejected_length++;return 0;}
    off+=1u+sig_hdr+sig_len;
    if(off>=tbs_rem||tbs[off]!=AMNI_X509_TAG_SEQUENCE){ctx->rejected_tag++;return 0;}
    uint32_t iss_len=0u,iss_hdr=0u;
    if(!read_len(tbs+off+1,tbs_rem-off-1,&iss_len,&iss_hdr)){ctx->rejected_length++;return 0;}
    find_cn_in_name(tbs+off+1+iss_hdr,iss_len,out->issuer_cn,AMNI_X509_CN_MAX);
    off+=1u+iss_hdr+iss_len;
    if(off>=tbs_rem||tbs[off]!=AMNI_X509_TAG_SEQUENCE){ctx->rejected_tag++;return 0;}
    uint32_t val_len=0u,val_hdr=0u;
    if(!read_len(tbs+off+1,tbs_rem-off-1,&val_len,&val_hdr)){ctx->rejected_length++;return 0;}
    const uint8_t* vp=tbs+off+1+val_hdr;
    uint32_t vrem=val_len;
    if(vrem<2u||(vp[0]!=AMNI_X509_TAG_UTCTIME&&vp[0]!=AMNI_X509_TAG_GENTIME)){ctx->rejected_time++;return 0;}
    uint32_t nl=0u,nc=0u;
    if(!read_len(vp+1,vrem-1,&nl,&nc)){ctx->rejected_time++;return 0;}
    if(vp[0]==AMNI_X509_TAG_UTCTIME){if(!parse_utc(vp+1+nc,nl,&out->not_before_ms)){ctx->rejected_time++;return 0;}}
    uint32_t vo=1u+nc+nl;
    if(vo+2u>vrem){ctx->rejected_time++;return 0;}
    if(!read_len(vp+vo+1,vrem-vo-1,&nl,&nc)){ctx->rejected_time++;return 0;}
    if(vp[vo]==AMNI_X509_TAG_UTCTIME){if(!parse_utc(vp+vo+1+nc,nl,&out->not_after_ms)){ctx->rejected_time++;return 0;}}
    off+=1u+val_hdr+val_len;
    if(off<tbs_rem&&tbs[off]==AMNI_X509_TAG_SEQUENCE){
        uint32_t sub_len=0u,sub_hdr=0u;
        if(read_len(tbs+off+1,tbs_rem-off-1,&sub_len,&sub_hdr)){
            find_cn_in_name(tbs+off+1+sub_hdr,sub_len,out->subject_cn,AMNI_X509_CN_MAX);
        }
    }
    find_sans(tbs,tbs_len,out);
    out->valid=1u;
    ctx->parsed++;
    return 1;
}
