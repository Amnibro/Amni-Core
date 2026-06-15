extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_create_gc(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_map_window(void*,unsigned);
extern unsigned xcb_put_image(void*,unsigned char,unsigned,unsigned,unsigned short,unsigned short,short,short,unsigned char,unsigned char,unsigned,const void*);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
static unsigned img[120*100];
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("XIMG-ERR\n"); return 1; }
    sw("XIMG-CONN\n");
    unsigned win=xcb_generate_id(c), gc=xcb_generate_id(c);
    unsigned vals[1]={0x101820};
    xcb_create_window(c,0,win,0x26b,70,70,200,160,0,1,0x21,0x2,vals);
    xcb_create_gc(c,gc,win,0,0);
    xcb_map_window(c,win);
    for(int y=0;y<100;y++)for(int x=0;x<120;x++){ unsigned r=(unsigned)(x*255)/120,g=(unsigned)(y*255)/100,b=(unsigned)((x+y)*255)/220; img[y*120+x]=(r<<16)|(g<<8)|b; }
    xcb_put_image(c,2,win,gc,120,100,40,30,0,24,120*100*4,(const void*)img);
    xcb_flush(c);
    sw("XIMG-OK\n");
    for(;;){ void* e=xcb_wait_for_event(c); (void)e; }
    return 0;
}
