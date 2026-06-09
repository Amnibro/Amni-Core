#include <string.h>
#include "amni_core/locale.h"
static int sceq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i]&&a[i]==b[i];i++);
    return a[i]==b[i];
}
static void copy_str(char* dst, const char* src, uint32_t cap){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<cap-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
static uint32_t u64_to_str(uint64_t v, char* buf){
    char tmp[24];
    uint32_t n=0u;
    if(v==0ull){buf[0]='0';buf[1]='\0';return 1u;}
    while(v){tmp[n++]=(char)('0'+(v%10ull));v/=10ull;}
    for(uint32_t i=0;i<n;i++)buf[i]=tmp[n-1u-i];
    buf[n]='\0';
    return n;
}
static uint32_t pad2(uint32_t v, char* out){
    out[0]=(char)('0'+(v/10u)%10u);
    out[1]=(char)('0'+v%10u);
    return 2u;
}
void amni_locale_ctx_init(amni_locale_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
int amni_locale_register(amni_locale_ctx_t* ctx, const amni_locale_t* loc){
    if(!ctx||!loc||!loc->tag[0]||ctx->locale_count>=AMNI_LOCALE_MAX)return 0;
    for(uint32_t i=0;i<ctx->locale_count;i++)if(sceq(ctx->locales[i].tag,loc->tag))return 0;
    memcpy(&ctx->locales[ctx->locale_count++],loc,sizeof(*loc));
    return 1;
}
int amni_locale_set_active(amni_locale_ctx_t* ctx, const char* tag){
    if(!ctx||!tag)return 0;
    for(uint32_t i=0;i<ctx->locale_count;i++)if(sceq(ctx->locales[i].tag,tag)){ctx->active_index=i;return 1;}
    return 0;
}
const amni_locale_t* amni_locale_active(const amni_locale_ctx_t* ctx){
    return (ctx&&ctx->locale_count>0u&&ctx->active_index<ctx->locale_count)?&ctx->locales[ctx->active_index]:0;
}
const amni_locale_t* amni_locale_find(const amni_locale_ctx_t* ctx, const char* tag){
    if(!ctx||!tag)return 0;
    for(uint32_t i=0;i<ctx->locale_count;i++)if(sceq(ctx->locales[i].tag,tag))return &ctx->locales[i];
    return 0;
}
uint32_t amni_locale_format_int(amni_locale_ctx_t* ctx, int64_t value, char* out, uint32_t out_size){
    if(!ctx||!out||out_size<2u)return 0u;
    const amni_locale_t* loc=amni_locale_active(ctx);
    char ts=loc?loc->thousand_sep:',';
    uint32_t pos=0u;
    int neg=value<0;
    uint64_t v=neg?(uint64_t)(-value):(uint64_t)value;
    if(neg&&pos<out_size-1u)out[pos++]='-';
    char digits[24];
    uint32_t n=u64_to_str(v,digits);
    for(uint32_t i=0;i<n;i++){
        if(i>0u&&((n-i)%3u)==0u&&ts&&pos<out_size-1u)out[pos++]=ts;
        if(pos<out_size-1u)out[pos++]=digits[i];
    }
    out[pos]='\0';
    ctx->format_calls++;
    return pos;
}
uint32_t amni_locale_format_decimal(amni_locale_ctx_t* ctx, int64_t whole, uint32_t frac, uint32_t frac_digits, char* out, uint32_t out_size){
    if(!ctx||!out||out_size<4u||frac_digits>9u)return 0u;
    const amni_locale_t* loc=amni_locale_active(ctx);
    char ds=loc?loc->decimal_sep:'.';
    uint32_t n=amni_locale_format_int(ctx,whole,out,out_size);
    if(n+1u+frac_digits>=out_size)return n;
    out[n++]=ds;
    char fbuf[12];
    uint32_t fn=u64_to_str(frac,fbuf);
    for(uint32_t i=fn;i<frac_digits;i++)out[n++]='0';
    for(uint32_t i=0;i<fn&&n<out_size-1u;i++)out[n++]=fbuf[i];
    out[n]='\0';
    return n;
}
uint32_t amni_locale_format_date(amni_locale_ctx_t* ctx, const amni_locale_dt_t* dt, char* out, uint32_t out_size){
    if(!ctx||!dt||!out||out_size<11u)return 0u;
    const amni_locale_t* loc=amni_locale_active(ctx);
    char sep=loc?loc->date_sep:'-';
    uint32_t order=loc?loc->date_order:AMNI_LOCALE_DATE_YMD;
    uint32_t pos=0u;
    char buf[8];
    if(order==AMNI_LOCALE_DATE_YMD){
        u64_to_str(dt->y,buf);
        for(uint32_t i=0;buf[i]&&pos<out_size-1u;i++)out[pos++]=buf[i];
        out[pos++]=sep;
        pad2(dt->m,&out[pos]);pos+=2u;
        out[pos++]=sep;
        pad2(dt->d,&out[pos]);pos+=2u;
    }else if(order==AMNI_LOCALE_DATE_DMY){
        pad2(dt->d,&out[pos]);pos+=2u;
        out[pos++]=sep;
        pad2(dt->m,&out[pos]);pos+=2u;
        out[pos++]=sep;
        u64_to_str(dt->y,buf);
        for(uint32_t i=0;buf[i]&&pos<out_size-1u;i++)out[pos++]=buf[i];
    }else{
        pad2(dt->m,&out[pos]);pos+=2u;
        out[pos++]=sep;
        pad2(dt->d,&out[pos]);pos+=2u;
        out[pos++]=sep;
        u64_to_str(dt->y,buf);
        for(uint32_t i=0;buf[i]&&pos<out_size-1u;i++)out[pos++]=buf[i];
    }
    out[pos]='\0';
    ctx->format_calls++;
    return pos;
}
uint32_t amni_locale_format_time(amni_locale_ctx_t* ctx, const amni_locale_dt_t* dt, char* out, uint32_t out_size){
    if(!ctx||!dt||!out||out_size<9u)return 0u;
    const amni_locale_t* loc=amni_locale_active(ctx);
    uint32_t use24=loc?loc->time_24h:1u;
    uint32_t pos=0u;
    uint32_t hh=dt->hh;
    int pm=0;
    if(!use24){pm=hh>=12u?1:0;hh=hh%12u;if(hh==0u)hh=12u;}
    pad2(hh,&out[pos]);pos+=2u;
    out[pos++]=':';
    pad2(dt->mm,&out[pos]);pos+=2u;
    out[pos++]=':';
    pad2(dt->ss,&out[pos]);pos+=2u;
    if(!use24){out[pos++]=' ';out[pos++]=pm?'P':'A';out[pos++]='M';}
    out[pos]='\0';
    ctx->format_calls++;
    return pos;
}
void amni_locale_install_defaults(amni_locale_ctx_t* ctx){
    if(!ctx)return;
    amni_locale_t l;
    memset(&l,0,sizeof(l));
    copy_str(l.tag,"en_US",sizeof(l.tag));copy_str(l.name,"English (United States)",sizeof(l.name));
    l.decimal_sep='.';l.thousand_sep=',';l.date_sep='/';l.date_order=AMNI_LOCALE_DATE_MDY;l.time_24h=0u;l.first_day_of_week=0u;
    copy_str(l.currency,"USD",sizeof(l.currency));copy_str(l.language,"en",sizeof(l.language));copy_str(l.region,"US",sizeof(l.region));
    amni_locale_register(ctx,&l);
    memset(&l,0,sizeof(l));
    copy_str(l.tag,"en_GB",sizeof(l.tag));copy_str(l.name,"English (United Kingdom)",sizeof(l.name));
    l.decimal_sep='.';l.thousand_sep=',';l.date_sep='/';l.date_order=AMNI_LOCALE_DATE_DMY;l.time_24h=1u;l.first_day_of_week=1u;
    copy_str(l.currency,"GBP",sizeof(l.currency));copy_str(l.language,"en",sizeof(l.language));copy_str(l.region,"GB",sizeof(l.region));
    amni_locale_register(ctx,&l);
    memset(&l,0,sizeof(l));
    copy_str(l.tag,"fr_FR",sizeof(l.tag));copy_str(l.name,"Francais (France)",sizeof(l.name));
    l.decimal_sep=',';l.thousand_sep=' ';l.date_sep='/';l.date_order=AMNI_LOCALE_DATE_DMY;l.time_24h=1u;l.first_day_of_week=1u;
    copy_str(l.currency,"EUR",sizeof(l.currency));copy_str(l.language,"fr",sizeof(l.language));copy_str(l.region,"FR",sizeof(l.region));
    amni_locale_register(ctx,&l);
    memset(&l,0,sizeof(l));
    copy_str(l.tag,"de_DE",sizeof(l.tag));copy_str(l.name,"Deutsch (Deutschland)",sizeof(l.name));
    l.decimal_sep=',';l.thousand_sep='.';l.date_sep='.';l.date_order=AMNI_LOCALE_DATE_DMY;l.time_24h=1u;l.first_day_of_week=1u;
    copy_str(l.currency,"EUR",sizeof(l.currency));copy_str(l.language,"de",sizeof(l.language));copy_str(l.region,"DE",sizeof(l.region));
    amni_locale_register(ctx,&l);
    memset(&l,0,sizeof(l));
    copy_str(l.tag,"ja_JP",sizeof(l.tag));copy_str(l.name,"Japanese (Japan)",sizeof(l.name));
    l.decimal_sep='.';l.thousand_sep=',';l.date_sep='-';l.date_order=AMNI_LOCALE_DATE_YMD;l.time_24h=1u;l.first_day_of_week=0u;
    copy_str(l.currency,"JPY",sizeof(l.currency));copy_str(l.language,"ja",sizeof(l.language));copy_str(l.region,"JP",sizeof(l.region));
    amni_locale_register(ctx,&l);
    memset(&l,0,sizeof(l));
    copy_str(l.tag,"zh_CN",sizeof(l.tag));copy_str(l.name,"Chinese (China)",sizeof(l.name));
    l.decimal_sep='.';l.thousand_sep=',';l.date_sep='-';l.date_order=AMNI_LOCALE_DATE_YMD;l.time_24h=1u;l.first_day_of_week=1u;
    copy_str(l.currency,"CNY",sizeof(l.currency));copy_str(l.language,"zh",sizeof(l.language));copy_str(l.region,"CN",sizeof(l.region));
    amni_locale_register(ctx,&l);
}
