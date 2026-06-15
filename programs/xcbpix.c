extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_create_gc(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_create_pixmap(void*,unsigned char,unsigned,unsigned,unsigned short,unsigned short);
extern unsigned xcb_put_image(void*,unsigned char,unsigned,unsigned,unsigned short,unsigned short,short,short,unsigned char,unsigned char,unsigned,const void*);
extern unsigned xcb_copy_area(void*,unsigned,unsigned,unsigned,short,short,short,short,unsigned short,unsigned short);
extern unsigned xcb_map_window(void*,unsigned);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static unsigned img[180*140];
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("PIX-ERR\n"); return 1; }
    unsigned win=xcb_generate_id(c), gc=xcb_generate_id(c), pm=xcb_generate_id(c);
    unsigned vals[1]={0x101418};
    xcb_create_window(c,0,win,0x26b,110,110,300,200,0,1,0x21,0x2,vals);
    xcb_create_gc(c,gc,win,0,0);
    xcb_create_pixmap(c,24,pm,win,180,140);
    for(int y=0;y<140;y++)for(int x=0;x<180;x++){ unsigned r=(unsigned)(y*255)/140,g=(unsigned)(x*255)/180,b=200-(unsigned)(x*150)/180; img[y*180+x]=(r<<16)|(g<<8)|b; }
    xcb_put_image(c,2,pm,gc,180,140,0,0,0,24,180*140*4,(const void*)img);
    xcb_map_window(c,win);
    xcb_copy_area(c,pm,win,gc,0,0,60,40,180,140);
    xcb_flush(c);
    sw("PIX-OK\n");
    for(;;){ void* e=xcb_wait_for_event(c); (void)e; }
    return 0;
}
