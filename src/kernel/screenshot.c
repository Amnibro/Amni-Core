#include <string.h>
#include "amni_core/screenshot.h"
static uint32_t udigits(uint32_t n){uint32_t d=1u;while(n>=10u){n/=10u;d++;}return d;}
static uint32_t write_u32(char* b, uint32_t n){
    uint32_t d=udigits(n);
    for(uint32_t i=0;i<d;i++){b[d-1-i]=(char)('0'+n%10u);n/=10u;}
    return d;
}
uint32_t amni_screenshot_ppm_header_bytes(uint32_t w, uint32_t h){
    return 3u+1u+udigits(w)+1u+udigits(h)+1u+3u+1u;
}
void amni_screenshot_init(amni_screenshot_ctx_t* ctx){if(ctx)memset(ctx,0,sizeof(*ctx));}
int amni_screenshot_capture(amni_screenshot_ctx_t* ctx, const uint8_t* fb, uint32_t fb_w, uint32_t fb_h, uint32_t rx, uint32_t ry, uint32_t rw, uint32_t rh, uint32_t format, uint8_t* out, uint32_t out_cap, uint32_t* out_len){
    if(!ctx||!fb||!out)return 0;
    if(fb_w==0u||fb_w>AMNI_SCREENSHOT_W_MAX||fb_h==0u||fb_h>AMNI_SCREENSHOT_H_MAX){ctx->rejected_dims++;return 0;}
    if(rw==0u||rh==0u||rx+rw>fb_w||ry+rh>fb_h){ctx->rejected_region++;return 0;}
    if(format!=AMNI_SCREENSHOT_FMT_RGBA&&format!=AMNI_SCREENSHOT_FMT_PPM){ctx->rejected_dims++;return 0;}
    uint32_t pos=0u;
    if(format==AMNI_SCREENSHOT_FMT_PPM){
        uint32_t hdr_need=amni_screenshot_ppm_header_bytes(rw,rh);
        uint32_t pix_need=rw*rh*3u;
        if(hdr_need+pix_need>out_cap){ctx->rejected_dims++;return 0;}
        out[pos++]='P';out[pos++]='6';out[pos++]='\n';
        pos+=write_u32((char*)(out+pos),rw);
        out[pos++]=' ';
        pos+=write_u32((char*)(out+pos),rh);
        out[pos++]='\n';
        out[pos++]='2';out[pos++]='5';out[pos++]='5';out[pos++]='\n';
        for(uint32_t y=0;y<rh;y++){
            for(uint32_t x=0;x<rw;x++){
                uint32_t si=((ry+y)*fb_w+(rx+x))*4u;
                out[pos++]=fb[si];
                out[pos++]=fb[si+1];
                out[pos++]=fb[si+2];
            }
        }
    }else{
        uint32_t need=rw*rh*4u;
        if(need>out_cap){ctx->rejected_dims++;return 0;}
        for(uint32_t y=0;y<rh;y++){
            for(uint32_t x=0;x<rw;x++){
                uint32_t si=((ry+y)*fb_w+(rx+x))*4u;
                out[pos++]=fb[si];
                out[pos++]=fb[si+1];
                out[pos++]=fb[si+2];
                out[pos++]=fb[si+3];
            }
        }
    }
    if(out_len)*out_len=pos;
    ctx->bytes_written+=pos;
    ctx->captures++;
    return 1;
}
