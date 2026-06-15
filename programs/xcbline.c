extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void*,unsigned char,unsigned,unsigned,short,short,unsigned short,unsigned short,unsigned short,unsigned short,unsigned,unsigned,const void*);
extern unsigned xcb_create_gc(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_map_window(void*,unsigned);
extern unsigned xcb_poly_segment(void*,unsigned,unsigned,unsigned,const void*);
extern unsigned xcb_poly_line(void*,unsigned char,unsigned,unsigned,unsigned,const void*);
extern int xcb_flush(void*);
extern void* xcb_wait_for_event(void*);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
struct seg{ short x1,y1,x2,y2; };
struct pt{ short x,y; };
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("LINE-ERR\n"); return 1; }
    unsigned win=xcb_generate_id(c), gc=xcb_generate_id(c);
    unsigned wv[1]={0x101828};
    xcb_create_window(c,0,win,0x26b,130,130,260,200,0,1,0x21,0x2,wv);
    unsigned gv[1]={0x40E0FF};
    xcb_create_gc(c,gc,win,0x4,gv);
    xcb_map_window(c,win);
    int cx=130,cy=100,R=70;
    struct seg segs[8]={{cx,cy,cx+R,cy},{cx,cy,cx-R,cy},{cx,cy,cx,cy+R},{cx,cy,cx,cy-R},{cx,cy,cx+50,cy+50},{cx,cy,cx-50,cy+50},{cx,cy,cx+50,cy-50},{cx,cy,cx-50,cy-50}};
    xcb_poly_segment(c,win,gc,8,segs);
    struct pt dia[5]={{cx,cy-80},{cx+90,cy},{cx,cy+80},{cx-90,cy},{cx,cy-80}};
    xcb_poly_line(c,0,win,gc,5,dia);
    xcb_flush(c);
    sw("LINE-OK\n");
    for(;;){ void* e=xcb_wait_for_event(c); (void)e; }
    return 0;
}
