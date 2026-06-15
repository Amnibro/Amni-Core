static long sys2(long n,long a,long b){ long r; __asm__ volatile("syscall":"=a"(r):"a"(n),"D"(a),"S"(b):"rcx","r11","memory"); return r; }
static void sw(const char* m){ long ln=0; while(m[ln])ln++; __asm__ volatile("syscall"::"a"(1L),"D"(1L),"S"((long)m),"d"(ln):"rcx","r11","memory"); }
static void dec(long v){ char b[24]; int n=0; if(v<0){char m[2]={'-',0};sw(m);v=-v;} if(!v)b[n++]='0'; while(v){b[n++]=(char)('0'+v%10);v/=10;} char o[26]; int k=0; while(n)o[k++]=b[--n]; o[k++]='\n'; o[k]=0; sw(o); }
int main(void){
    long ts0[2]={0,0},ts1[2]={0,0};
    sys2(228,1,(long)ts0);
    long req[2]={0,500000000L};
    sys2(35,(long)req,0);
    sys2(228,1,(long)ts1);
    long ms=(ts1[0]-ts0[0])*1000L+(ts1[1]-ts0[1])/1000000L;
    sw("NS-ELAPSED-MS=");
    dec(ms);
    sw((ms>=400L&&ms<=3000L)?"NS-OK\n":"NS-BAD\n");
    return 0;
}
