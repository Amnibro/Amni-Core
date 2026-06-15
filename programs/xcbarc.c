extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_create_gc(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_map_window(void*,unsigned);
extern unsigned xcb_poly_fill_arc(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_fill_poly(void*,unsigned,unsigned,unsigned char,unsigned char,unsigned,const void*);
extern unsigned xcb_change_gc(void*,unsigned,unsigned,const void*);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
struct arc{ short x,y; unsigned short w,h; short a1,a2; };
struct pt{ short x,y; };
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("ARC-ERR\n"); return 1; }
    unsigned win=xcb_generate_id(c), gc=xcb_generate_id(c);
    unsigned wv[1]={0x101828};
    xcb_create_window(c,0,win,0x26b,80,40,318,130,0,1,0x21,0x2,wv);
    unsigned gv[1]={0x60E0A0};
    xcb_create_gc(c,gc,win,0x4,gv);
    xcb_map_window(c,win);
    struct arc all[3]={{8,12,96,96,0,360*64},{110,12,96,96,0,90*64},{212,12,96,96,45*64,270*64}};
    xcb_poly_fill_arc(c,win,gc,3,all);
    unsigned tv[1]={0xFFC050};
    xcb_change_gc(c,gc,0x4,tv);
    struct pt tri[3]={{55,118},{8,118},{31,80}};
    xcb_fill_poly(c,win,gc,0,0,3,tri);
    xcb_flush(c);
    sw("ARC-OK\n");
    for(;;){ void* e=xcb_wait_for_event(c); (void)e; }
    return 0;
}
