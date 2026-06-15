extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_window(void* c, unsigned char depth, unsigned wid, unsigned parent, short x, short y, unsigned short w, unsigned short h, unsigned short bw, unsigned short cls, unsigned visual, unsigned mask, const void* vals);
extern unsigned xcb_map_window(void* c, unsigned win);
extern int xcb_flush(void* c);
extern void* xcb_wait_for_event(void* c);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("XCBWIN-ERR\n"); return 1; }
    sw("XCBWIN-CONN\n");
    unsigned win=xcb_generate_id(c);
    unsigned vals[1]={0x3060FF};
    xcb_create_window(c,0,win,0x26b,90,90,380,260,0,1,0x21,0x2,vals);
    xcb_map_window(c,win);
    xcb_flush(c);
    sw("XCBWIN-OK\n");
    for(;;){ void* e=xcb_wait_for_event(c); (void)e; }
    return 0;
}
