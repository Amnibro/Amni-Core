typedef struct { int x,y,w,h; } Rect;
extern int SDL_Init(unsigned);
extern void* SDL_CreateWindow(const char*,int,int,int,int,unsigned);
extern void* SDL_CreateRenderer(void*,int,unsigned);
extern int SDL_SetRenderDrawColor(void*,unsigned char,unsigned char,unsigned char,unsigned char);
extern int SDL_RenderClear(void*);
extern int SDL_RenderFillRect(void*,const Rect*);
extern void SDL_RenderPresent(void*);
extern void SDL_Delay(unsigned);
extern const char* SDL_GetError(void);
static long sw(const char* m){int n=0;while(m[n])n++;long r;__asm__ volatile("syscall":"=a"(r):"a"(1L),"D"(1L),"S"((long)m),"d"((long)n):"rcx","r11","memory");return r;}
int main(void){
    if(SDL_Init(0x20)!=0){ sw("SDL-INIT-FAIL: "); sw(SDL_GetError()); sw("\n"); return 1; }
    sw("SDL-INIT-OK\n");
    void* w=SDL_CreateWindow("amni-sdl",80,80,320,200,0x4);
    if(!w){ sw("SDL-WIN-FAIL: "); sw(SDL_GetError()); sw("\n"); return 1; }
    sw("SDL-WIN-OK\n");
    void* r=SDL_CreateRenderer(w,-1,0x1);
    if(!r){ sw("SDL-REN-FAIL: "); sw(SDL_GetError()); sw("\n"); return 1; }
    sw("SDL-REN-OK\n");
    SDL_SetRenderDrawColor(r,25,30,60,255); SDL_RenderClear(r);
    SDL_SetRenderDrawColor(r,240,90,90,255); Rect a={40,30,120,80}; SDL_RenderFillRect(r,&a);
    SDL_SetRenderDrawColor(r,90,220,130,255); Rect b={170,100,110,70}; SDL_RenderFillRect(r,&b);
    SDL_RenderPresent(r);
    sw("SDL-PRESENT-OK\n");
    for(;;)SDL_Delay(200);
    return 0;
}
