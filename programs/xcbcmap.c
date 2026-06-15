extern void* xcb_connect(const char*, int*);
extern int xcb_connection_has_error(void*);
extern unsigned xcb_generate_id(void*);
extern unsigned xcb_create_colormap(void* c, unsigned char alloc, unsigned mid, unsigned window, unsigned visual);
extern unsigned xcb_create_window(void* c, unsigned char depth, unsigned wid, unsigned parent, short x, short y, unsigned short w, unsigned short h, unsigned short bw, unsigned short cls, unsigned visual, unsigned mask, const void* vals);
extern unsigned xcb_configure_window(void* c, unsigned window, unsigned short mask, const void* vals);
extern unsigned xcb_map_window(void* c, unsigned win);
extern int xcb_flush(void* c);
extern unsigned xcb_get_input_focus(void* c);
extern void* xcb_get_input_focus_reply(void* c, unsigned cookie, void** e);
extern unsigned xcb_get_window_attributes(void* c, unsigned window);
extern void* xcb_get_window_attributes_reply(void* c, unsigned cookie, void** e);
extern unsigned xcb_get_geometry(void* c, unsigned drawable);
extern void* xcb_get_geometry_reply(void* c, unsigned cookie, void** e);
extern unsigned xcb_intern_atom(void* c, unsigned char only_if_exists, unsigned short name_len, const char* name);
extern void* xcb_intern_atom_reply(void* c, unsigned cookie, void** e);
extern unsigned xcb_get_property(void* c, unsigned char dlt, unsigned window, unsigned property, unsigned type, unsigned long_offset, unsigned long_length);
extern void* xcb_get_property_reply(void* c, unsigned cookie, void** e);
extern unsigned xcb_change_property(void* c, unsigned char mode, unsigned window, unsigned property, unsigned type, unsigned char format, unsigned data_len, const void* data);
extern unsigned xcb_change_window_attributes(void* c, unsigned window, unsigned mask, const void* vals);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
int main(void){
    void* c=xcb_connect(":0",0);
    if(!c||xcb_connection_has_error(c)){ sw("XC-ERR\n"); return 1; }
    sw("XC-CONN\n");
    unsigned root=0x26b, visual=0x21;
    unsigned cmap=xcb_generate_id(c);
    xcb_create_colormap(c,0,cmap,root,visual);
    unsigned win=xcb_generate_id(c);
    unsigned vals[1]={cmap};
    xcb_create_window(c,24,win,root,0,0,400,300,0,1,visual,0x2000,vals);
    xcb_flush(c); sw("XC-WIN\n");
    void* e=0;
    unsigned gck=xcb_get_window_attributes(c,win); void* gr=xcb_get_window_attributes_reply(c,gck,&e); sw(gr?"XC-ATTR-OK\n":"XC-ATTR-NULL\n");
    unsigned gck2=xcb_get_geometry(c,win); void* gr2=xcb_get_geometry_reply(c,gck2,&e); sw(gr2?"XC-GEOM-OK\n":"XC-GEOM-NULL\n");
    unsigned ick=xcb_intern_atom(c,0,7,"WM_NAME"); void* ir=xcb_intern_atom_reply(c,ick,&e); sw(ir?"XC-ATOM-OK\n":"XC-ATOM-NULL\n");
    unsigned pck=xcb_get_property(c,0,win,39,0,0,1024); void* pr=xcb_get_property_reply(c,pck,&e); sw(pr?"XC-PROP-OK\n":"XC-PROP-NULL\n");
    xcb_change_property(c,0,win,39,31,8,5,"Hello"); sw("XC-CHPROP\n");
    unsigned cwa[1]={0x000F0900}; xcb_change_window_attributes(c,win,0x800,cwa); sw("XC-CWA\n");
    unsigned cvals[2]={400,300};
    xcb_configure_window(c,win,0x4|0x8,cvals);
    xcb_map_window(c,win);
    xcb_flush(c); sw("XC-MAP\n");
    unsigned ck=xcb_get_input_focus(c); void* r=xcb_get_input_focus_reply(c,ck,&e);
    sw(r?"CMAP-OK\n":"CMAP-NULL\n");
    sw("XC-DONE\n");
    for(;;){ unsigned fk=xcb_get_input_focus(c); void* fr=xcb_get_input_focus_reply(c,fk,&e); if(!fr)break; }
    return 0;
}
