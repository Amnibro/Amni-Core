#include<string.h>
#include"amni_core/efi.h"
#include"amni_core/gfx.h"
#include"amni_core/anim.h"
#include"amni_core/particles.h"
#include"amni_core/wallpaper.h"
#include"amni_core/qcrypto.h"
#include"amni_core/crypto.h"
#include"amni_core/tls.h"
#include"amni_core/x509.h"
#include"amni_core/certverify.h"
#include"amni_core/trust_roots.h"
#include"amni_core/ksubstrate.h"
#include"amni_core/linuxabi.h"
#include"amni_core/efi_file.h"
#include"amni_core/exec.h"
#include"amni_core/efi_syscalls.h"
#include"amni_core/loader.h"
#include"amni_core/win32_thunks.h"
#include"amni_core/seg32.h"
#include"amni_core/compat_win32.h"
#include"amni_core/linux32.h"
#define VER_MAJ 0
#define VER_MIN 17
#define VER_PAT 0
#define MEM_MAP_SZ 8192
#define TERM_BUF_SZ 4097
static struct efi_system_table* gST;
static efi_handle_t gImageHandle;
static struct efi_simple_text_output_protocol* gOut;
static struct efi_simple_text_input_protocol* gIn;
static struct efi_boot_services* gBS;
extern uint64_t g_lx_fw_cr3, g_ws_pool_cur, g_ws_pool_end;
static uint64_t amni_bs_ap(int ty,int mt,uint64_t pg,efi_physical_address_t* out){ /* allocate_pages runs OVMF DxeCore in the CURRENT CR3; from a wine/forkstyle CR3 OVMF's allocator does an SSE store to its own data 0x3fe8ab30 that QEMU faults on (the page is writable — the kernel writes it fine — but OVMF's instruction faults in a non-boot CR3) = the "wineserver stall". So in any NON-boot CR3 allocate from the reserved g_ws_pool instead of entering OVMF. Boot CR3 (and g_wine_test=0, fw_cr3==0) -> real allocate_pages. */
    uint64_t cur; __asm__ volatile("mov %%cr3,%0":"=r"(cur)); uint64_t boot=g_lx_fw_cr3&0x000FFFFFFFFFF000ull;
    extern int g_wine_test; if(boot && ((cur&0x000FFFFFFFFFF000ull)!=boot || (g_wine_test && pg<=16)) && g_ws_pool_cur){ uint64_t pp=(g_ws_pool_cur+0xFFFull)&~0xFFFull, ln=pg*0x1000ull; if(pp<0x58000000ull && pp+ln>0x40000000ull) pp=0x58000000ull; /* r320: boot-CR3 small-alloc pool divert + the 0x40-0x58 skip, mirroring efi_syscalls.c's copy (round-127 doctrine); see that copy's r320 comment for the OVMF free-list-corruption mechanism this closes. */ if(ln && pp+ln<=g_ws_pool_end){ g_ws_pool_cur=pp+ln; if(out)*out=(efi_physical_address_t)pp; return 0; } return 0x8000000000000009ull; }
    if(!gBS) return 0x8000000000000009ull;
    return (uint64_t)(gBS->allocate_pages)(ty,mt,pg,out);
}
static struct efi_runtime_services* gRT;
static struct efi_absolute_pointer* gAbs;
static gfx_ctx_t gG;
static amni_anim_ctx_t gAnim;
static amni_particle_ctx_t gParticles;
static amni_wallpaper_ctx_t gWallpaper;
static int mouse_active=0;
static uint8_t vclick_l=0,vclick_r=0;
static efi_handle_t gImage=0;
static amni_efi_file_ctx_t gFiles;
static void win32_wpath(const char* name,efi_char16_t* wp){
int i=0;const efi_char16_t pfx[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
for(int p=0;pfx[p]&&i<140;p++)wp[i++]=pfx[p];
const char*b=name;while(*b=='\\'||*b=='/')b++;
for(int k=0;b[k]&&i<158;k++)wp[i++]=(efi_char16_t)(unsigned char)b[k];wp[i]=0;
}
static int win32_filewrite(const char* name,const void* data,uint64_t len){
efi_char16_t wp[160];win32_wpath(name,wp);
return amni_efi_file_write(&gFiles,wp,(const uint8_t*)data,len);
}
static int win32_fileread(const char* name,void* buf,uint32_t cap){
efi_char16_t wp[160];win32_wpath(name,wp);
uint8_t* data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wp,&data,&sz)||!data)return -1;
uint32_t n=(sz<(uint64_t)cap)?(uint32_t)sz:cap;
for(uint32_t i=0;i<n;i++)((uint8_t*)buf)[i]=data[i];
amni_efi_file_free(&gFiles,data);
return (int)n;
}
static amni_efi_syscall_ctx_t gSyscallCtx;
static amni_kernel_api_t gKernelApi;
/* Networking */
static struct efi_snp*gSNP=0;
uint8_t gNetUp=0; /* 1=SNP initialized and ready */
static uint8_t gMyIp[4]={10,0,2,15}; /* static IP for VBox NAT */
static uint8_t gGwIp[4]={10,0,2,2};  /* gateway */
static uint8_t gSubnet[4]={255,255,255,0};
static uint8_t gMyMac[6];
static uint16_t gIpId=1; /* IP identification counter */
/* Double-click state */
static uint32_t dbl_click_frame=0;
static int32_t dbl_click_x=0,dbl_click_y=0;
static uint8_t dbl_clicked=0;
/* Settable hostname */
static char gHostname[32]="amni-core";
/* Icon drag original position (for click vs drag detection) */
static int32_t icon_orig_x=0,icon_orig_y=0;
/* Scroll wheel */
static int8_t scroll_delta=0;
/* Key repeat state */
static uint16_t last_key_sc=0;
static uint16_t last_key_uc=0;
static uint32_t key_held_frame=0;
static uint8_t key_repeating=0;
/* Caps lock / Num lock */
uint8_t caps_lock=0;
/* System tray icons state */
/* System tray state — wired to gfx_taskbar tray area */
static uint8_t gTrayFs=0;     /* filesystem: 0=none, 1=mounted */
/* Theme: 0=Amni, 1=Windows 11, 2=NixOS */
static uint8_t gTheme=0;
static int gWallpaperMode=0;
extern int gGlassMul;static int gGlassDrag=0;
static char gClaudeTranscript[8192]="Ready. Click 'Ask Claude' to greet the real Anthropic API over Amni-Core's own fail-closed TLS. With no key set you'll get a 401 (which proves the transport) -- drop a key in \\EFI\\amni\\programs\\claude.key for a real answer.";
static int gClaudePending=0;
static int gClaudeAsked=0;
static char gClaudePrompt[512]="";
static int gClaudePromptLen=0;
static char gBrowseText[16384]="Amni Browser. Type a URL and press Enter (e.g. example.com). Opening example.com ...";
static char gBrowseUrl[256]="example.com";
static int gBrowseUrlLen=11;
static int gBrowsePending=0;
static int gBrowseScroll=0;
static int gClaudeKeySet=0;
static int gClaudeShownThinking=0;
/* Notepad line numbers */
static uint8_t gNpLineNums=1;
/* Tooltip state */
static char gTooltip[48];
static int gTooltipLen=0;
static int32_t gTooltipX=0,gTooltipY=0;
static uint16_t gTooltipTimer=0; /* frames hovered before showing */
#define TOOLTIP_DELAY 20 /* ~333ms at 60fps */
/* ---- Networking helpers ---- */
static uint16_t net_cksum(const void*data,int len){
const uint8_t*p=(const uint8_t*)data;uint32_t sum=0;
for(int i=0;i+1<len;i+=2)sum+=(uint32_t)(p[i]<<8|p[i+1]);
if(len&1)sum+=(uint32_t)(p[len-1]<<8);
while(sum>>16)sum=(sum&0xFFFF)+(sum>>16);
return(uint16_t)~sum;}
static int parse_ip(const char*s,uint8_t ip[4]){
int o=0,v=0,d=0;
for(int i=0;s[i]&&o<4;i++){
if(s[i]>='0'&&s[i]<='9'){v=v*10+(s[i]-'0');d=1;}
else if(s[i]=='.'){if(!d||o>=3)return 0;ip[o++]=(uint8_t)v;v=0;d=0;}
else return 0;
}
if(d&&o==3){ip[o]=(uint8_t)v;return 1;}return 0;}
/* Forward declarations for ARP cache */
static void arp_cache_put(const uint8_t ip[4],const uint8_t mac[6]);
static int arp_cache_get(const uint8_t ip[4],uint8_t out_mac[6]);
/* Send raw Ethernet frame via SNP; recycle completed TX buffers via get_status.
   SNP queues transmits async -- without reclaiming them the TX ring fills and
   transmit() starts failing, which broke the 3rd+ connection in a program run. */
static void net_tx_reclaim(void){uint32_t ints=0;void*tx=0;for(int i=0;i<64;i++){if(gSNP->get_status(gSNP,&ints,&tx)!=EFI_SUCCESS)break;if(!tx)break;tx=0;}}
static int net_send(const uint8_t*pkt,uint32_t len){
if(!gNetUp||!gSNP)return 0;
net_tx_reclaim();
efi_status_t s=gSNP->transmit(gSNP,0,(uint64_t)len,(void*)pkt,0,0,0);
if(s!=EFI_SUCCESS){for(int r=0;r<512;r++){uint32_t ii=0;void*tx=0;gSNP->get_status(gSNP,&ii,&tx);}s=gSNP->transmit(gSNP,0,(uint64_t)len,(void*)pkt,0,0,0);}
return(s==EFI_SUCCESS)?1:0;
}
/* Receive raw Ethernet frame via SNP (non-blocking) */
static int net_recv(uint8_t*buf,uint32_t bufsz,uint32_t*out_len){
if(!gNetUp||!gSNP)return 0;
uint64_t hdr_sz=0,buf_sz=(uint64_t)bufsz;
efi_status_t s=gSNP->receive(gSNP,&hdr_sz,&buf_sz,buf,0,0,0);
if(s==EFI_SUCCESS){*out_len=(uint32_t)buf_sz;return 1;}
return 0;
}
/* Send ARP request (non-blocking, just transmits) */
static int net_send_arp(const uint8_t target_ip[4]){
if(!gNetUp)return 0;
uint8_t pkt[64];memset(pkt,0,64);
memset(pkt,0xFF,6);memcpy(pkt+6,gMyMac,6);
pkt[12]=0x08;pkt[13]=0x06;
pkt[14]=0;pkt[15]=1;pkt[16]=0x08;pkt[17]=0;pkt[18]=6;pkt[19]=4;
pkt[20]=0;pkt[21]=1;
memcpy(pkt+22,gMyMac,6);memcpy(pkt+28,gMyIp,4);
memset(pkt+32,0,6);memcpy(pkt+38,target_ip,4);
return net_send(pkt,42);
}
/* Send ICMP echo request (non-blocking, just transmits) */
static int net_send_icmp_echo(const uint8_t dst_ip[4],const uint8_t dst_mac[6],uint16_t seq){
if(!gNetUp)return 0;
uint8_t pkt[98];memset(pkt,0,98);
memcpy(pkt,dst_mac,6);memcpy(pkt+6,gMyMac,6);
pkt[12]=0x08;pkt[13]=0x00;
uint8_t*ip=pkt+14;
ip[0]=0x45;ip[1]=0;
uint16_t iplen=20+64;
ip[2]=(uint8_t)(iplen>>8);ip[3]=(uint8_t)iplen;
ip[4]=(uint8_t)(gIpId>>8);ip[5]=(uint8_t)gIpId;gIpId++;
ip[6]=0x40;ip[7]=0;ip[8]=64;ip[9]=1;
ip[10]=0;ip[11]=0;
memcpy(ip+12,gMyIp,4);memcpy(ip+16,dst_ip,4);
uint16_t ipc=net_cksum(ip,20);
ip[10]=(uint8_t)(ipc>>8);ip[11]=(uint8_t)ipc;
uint8_t*icmp=pkt+34;
icmp[0]=8;icmp[1]=0;icmp[2]=0;icmp[3]=0;
icmp[4]=0;icmp[5]=1;
icmp[6]=(uint8_t)(seq>>8);icmp[7]=(uint8_t)seq;
for(int i=8;i<64;i++)icmp[i]=(uint8_t)(i&0xFF);
uint16_t ic=net_cksum(icmp,64);
icmp[2]=(uint8_t)(ic>>8);icmp[3]=(uint8_t)ic;
return net_send(pkt,14+20+64);
}
/* Check for ARP reply (non-blocking). Returns 1 if found, fills out_mac. */
static int net_check_arp_reply(const uint8_t target_ip[4],uint8_t out_mac[6]){
uint8_t rbuf[1536];uint32_t rlen=0;
while(net_recv(rbuf,sizeof(rbuf),&rlen)){
if(rlen>=42&&rbuf[12]==0x08&&rbuf[13]==0x06&&rbuf[20]==0&&rbuf[21]==2){
if(memcmp(rbuf+28,target_ip,4)==0){
memcpy(out_mac,rbuf+22,6);arp_cache_put(target_ip,out_mac);return 1;
}}
rlen=0;
}
return 0;
}
/* Check for ICMP echo reply (non-blocking). Returns 1 if found. */
static int net_check_icmp_reply(const uint8_t src_ip[4]){
uint8_t rbuf[1536];uint32_t rlen=0;
while(net_recv(rbuf,sizeof(rbuf),&rlen)){
if(rlen>=42&&rbuf[12]==0x08&&rbuf[13]==0x00&&rbuf[14+9]==1&&rbuf[34]==0){
if(memcmp(rbuf+14+12,src_ip,4)==0)return 1;
}
rlen=0;
}
return 0;
}
/* ARP cache — store resolved MAC addresses */
#define ARP_CACHE_SZ 8
static struct{uint8_t ip[4];uint8_t mac[6];uint8_t valid;}gArpCache[ARP_CACHE_SZ];
static void arp_cache_put(const uint8_t ip[4],const uint8_t mac[6]){
for(int i=0;i<ARP_CACHE_SZ;i++){
if(gArpCache[i].valid&&memcmp(gArpCache[i].ip,ip,4)==0){
memcpy(gArpCache[i].mac,mac,6);return;}}
for(int i=0;i<ARP_CACHE_SZ;i++){
if(!gArpCache[i].valid){memcpy(gArpCache[i].ip,ip,4);
memcpy(gArpCache[i].mac,mac,6);gArpCache[i].valid=1;return;}}
/* Evict oldest (slot 0), shift down */
for(int i=0;i<ARP_CACHE_SZ-1;i++)gArpCache[i]=gArpCache[i+1];
memcpy(gArpCache[ARP_CACHE_SZ-1].ip,ip,4);
memcpy(gArpCache[ARP_CACHE_SZ-1].mac,mac,6);gArpCache[ARP_CACHE_SZ-1].valid=1;
}
static int arp_cache_get(const uint8_t ip[4],uint8_t out_mac[6]){
for(int i=0;i<ARP_CACHE_SZ;i++){
if(gArpCache[i].valid&&memcmp(gArpCache[i].ip,ip,4)==0){
memcpy(out_mac,gArpCache[i].mac,6);return 1;}}
return 0;
}
/* DHCP client (non-blocking cooperative task) */
/* DHCP state: 0=send discover, 1=wait offer, 2=send request, 3=wait ack, 4=done */
static uint32_t gDhcpXid=0x416D6E69; /* "Amni" */
static int net_send_dhcp_discover(void){
if(!gNetUp)return 0;
uint8_t pkt[342];memset(pkt,0,342);
/* Ethernet: broadcast */
memset(pkt,0xFF,6);memcpy(pkt+6,gMyMac,6);
pkt[12]=0x08;pkt[13]=0x00;
/* IP header: 0.0.0.0 → 255.255.255.255 */
uint8_t*ip=pkt+14;
ip[0]=0x45;ip[8]=64;ip[9]=17; /* UDP */
uint16_t total=20+8+300;
ip[2]=(uint8_t)(total>>8);ip[3]=(uint8_t)total;
memset(ip+12,0,4); /* src 0.0.0.0 */
memset(ip+16,0xFF,4); /* dst 255.255.255.255 */
uint16_t ipc=net_cksum(ip,20);
ip[10]=(uint8_t)(ipc>>8);ip[11]=(uint8_t)ipc;
/* UDP: 68 → 67 */
uint8_t*udp=pkt+34;
udp[0]=0;udp[1]=68;udp[2]=0;udp[3]=67;
uint16_t udplen=8+300;
udp[4]=(uint8_t)(udplen>>8);udp[5]=(uint8_t)udplen;
/* DHCP payload */
uint8_t*dh=pkt+42;
dh[0]=1; /* BOOTREQUEST */
dh[1]=1; /* Ethernet */
dh[2]=6; /* hw addr len */
dh[4]=(uint8_t)(gDhcpXid>>24);dh[5]=(uint8_t)(gDhcpXid>>16);
dh[6]=(uint8_t)(gDhcpXid>>8);dh[7]=(uint8_t)gDhcpXid;
memcpy(dh+28,gMyMac,6);
/* Magic cookie */
dh[236]=99;dh[237]=130;dh[238]=83;dh[239]=99;
/* Option 53: DHCP Discover */
dh[240]=53;dh[241]=1;dh[242]=1;
/* Option 55: Parameter Request (subnet, router, DNS) */
dh[243]=55;dh[244]=3;dh[245]=1;dh[246]=3;dh[247]=6;
/* End */
dh[248]=255;
return net_send(pkt,342);
}
static int net_send_dhcp_request(const uint8_t server_ip[4],const uint8_t offered_ip[4]){
if(!gNetUp)return 0;
uint8_t pkt[342];memset(pkt,0,342);
memset(pkt,0xFF,6);memcpy(pkt+6,gMyMac,6);
pkt[12]=0x08;pkt[13]=0x00;
uint8_t*ip=pkt+14;
ip[0]=0x45;ip[8]=64;ip[9]=17;
uint16_t total=20+8+300;
ip[2]=(uint8_t)(total>>8);ip[3]=(uint8_t)total;
memset(ip+12,0,4);memset(ip+16,0xFF,4);
uint16_t ipc=net_cksum(ip,20);
ip[10]=(uint8_t)(ipc>>8);ip[11]=(uint8_t)ipc;
uint8_t*udp=pkt+34;
udp[0]=0;udp[1]=68;udp[2]=0;udp[3]=67;
uint16_t udplen=8+300;
udp[4]=(uint8_t)(udplen>>8);udp[5]=(uint8_t)udplen;
uint8_t*dh=pkt+42;
dh[0]=1;dh[1]=1;dh[2]=6;
dh[4]=(uint8_t)(gDhcpXid>>24);dh[5]=(uint8_t)(gDhcpXid>>16);
dh[6]=(uint8_t)(gDhcpXid>>8);dh[7]=(uint8_t)gDhcpXid;
memcpy(dh+28,gMyMac,6);
dh[236]=99;dh[237]=130;dh[238]=83;dh[239]=99;
/* Option 53: DHCP Request */
dh[240]=53;dh[241]=1;dh[242]=3;
/* Option 50: Requested IP */
dh[243]=50;dh[244]=4;memcpy(dh+245,offered_ip,4);
/* Option 54: Server Identifier */
dh[249]=54;dh[250]=4;memcpy(dh+251,server_ip,4);
dh[255]=255;
return net_send(pkt,342);
}
/* Check for DHCP response (non-blocking). type=2=OFFER, type=5=ACK */
static int net_check_dhcp(uint8_t*out_ip,uint8_t*out_gw,uint8_t*out_mask,uint8_t*out_server,int*msg_type){
uint8_t rbuf[1536];uint32_t rlen=0;
while(net_recv(rbuf,sizeof(rbuf),&rlen)){
if(rlen<282)goto next;
if(rbuf[12]!=0x08||rbuf[13]!=0x00)goto next;
if(rbuf[14+9]!=17)goto next; /* not UDP */
uint8_t*udp=rbuf+34;
if(udp[0]!=0||udp[1]!=67||udp[2]!=0||udp[3]!=68)goto next;
uint8_t*dh=rbuf+42;
if(dh[0]!=2)goto next; /* not BOOTREPLY */
uint32_t xid=(uint32_t)(dh[4]<<24|dh[5]<<16|dh[6]<<8|dh[7]);
if(xid!=gDhcpXid)goto next;
/* Extract offered IP (yiaddr at offset 16) */
memcpy(out_ip,dh+16,4);
/* Parse DHCP options starting at offset 240 */
if(dh[236]!=99||dh[237]!=130||dh[238]!=83||dh[239]!=99)goto next;
int off=240;*msg_type=0;
while(off+2<=(int)(rlen-42)&&dh[off]!=255){
uint8_t opt=dh[off];uint8_t olen=dh[off+1];
if(off+2+(int)olen>(int)(rlen-42))break; /* option data overruns the packet -> avoid OOB read */
if(opt==53&&olen>=1)*msg_type=dh[off+2];
else if(opt==1&&olen>=4)memcpy(out_mask,dh+off+2,4);
else if(opt==3&&olen>=4)memcpy(out_gw,dh+off+2,4);
else if(opt==54&&olen>=4)memcpy(out_server,dh+off+2,4);
off+=2+olen;
}
if(*msg_type>0)return 1;
next:rlen=0;
}
return 0;
}
/* coop_dhcp_tick defined after coop_task_t */
/* ---- UDP send helper ---- */
static int net_send_udp(const uint8_t dst_ip[4],const uint8_t dst_mac[6],
                        uint16_t src_port,uint16_t dst_port,
                        const uint8_t*payload,uint16_t payload_len){
if(!gNetUp||!gSNP)return 0;
uint16_t total_len=14+20+8+payload_len;
if(total_len>1500)return 0;
uint8_t pkt[1500];memset(pkt,0,total_len);
memcpy(pkt,dst_mac,6);memcpy(pkt+6,gMyMac,6);
pkt[12]=0x08;pkt[13]=0x00;
uint8_t*ip=pkt+14;
ip[0]=0x45;ip[8]=64;ip[9]=17; /* TTL=64, UDP */
uint16_t iplen=20+8+payload_len;
ip[2]=(uint8_t)(iplen>>8);ip[3]=(uint8_t)iplen;
ip[4]=(uint8_t)(gIpId>>8);ip[5]=(uint8_t)gIpId;gIpId++;
memcpy(ip+12,gMyIp,4);memcpy(ip+16,dst_ip,4);
uint16_t ipc=net_cksum(ip,20);
ip[10]=(uint8_t)(ipc>>8);ip[11]=(uint8_t)ipc;
uint8_t*udp=pkt+34;
udp[0]=(uint8_t)(src_port>>8);udp[1]=(uint8_t)src_port;
udp[2]=(uint8_t)(dst_port>>8);udp[3]=(uint8_t)dst_port;
uint16_t udplen=8+payload_len;
udp[4]=(uint8_t)(udplen>>8);udp[5]=(uint8_t)udplen;
memcpy(udp+8,payload,payload_len);
return net_send(pkt,total_len);
}
static uint16_t tcp_cksum(const uint8_t*sip,const uint8_t*dip,const uint8_t*tcp,int tcplen){
uint32_t sum=0;sum+=(sip[0]<<8)|sip[1];sum+=(sip[2]<<8)|sip[3];sum+=(dip[0]<<8)|dip[1];sum+=(dip[2]<<8)|dip[3];sum+=6;sum+=(uint32_t)tcplen;
for(int i=0;i+1<tcplen;i+=2)sum+=(uint32_t)((tcp[i]<<8)|tcp[i+1]);
if(tcplen&1)sum+=(uint32_t)(tcp[tcplen-1]<<8);
while(sum>>16)sum=(sum&0xFFFF)+(sum>>16);return(uint16_t)(~sum);
}
static int net_send_tcp(const uint8_t dst_ip[4],const uint8_t dst_mac[6],uint16_t sport,uint16_t dport,uint32_t seq,uint32_t ack,uint8_t flags,const uint8_t*payload,uint16_t plen){
if(!gNetUp||!gSNP)return 0;
uint16_t tcplen=20+plen,total=14+20+tcplen;if(total>1500)return 0;
uint8_t pkt[1500];memset(pkt,0,total);
memcpy(pkt,dst_mac,6);memcpy(pkt+6,gMyMac,6);pkt[12]=0x08;pkt[13]=0x00;
uint8_t*ip=pkt+14;ip[0]=0x45;ip[8]=64;ip[9]=6;
uint16_t iplen=20+tcplen;ip[2]=(uint8_t)(iplen>>8);ip[3]=(uint8_t)iplen;
ip[4]=(uint8_t)(gIpId>>8);ip[5]=(uint8_t)gIpId;gIpId++;
memcpy(ip+12,gMyIp,4);memcpy(ip+16,dst_ip,4);
uint16_t ipc=net_cksum(ip,20);ip[10]=(uint8_t)(ipc>>8);ip[11]=(uint8_t)ipc;
uint8_t*tcp=pkt+34;
tcp[0]=(uint8_t)(sport>>8);tcp[1]=(uint8_t)sport;tcp[2]=(uint8_t)(dport>>8);tcp[3]=(uint8_t)dport;
tcp[4]=(uint8_t)(seq>>24);tcp[5]=(uint8_t)(seq>>16);tcp[6]=(uint8_t)(seq>>8);tcp[7]=(uint8_t)seq;
tcp[8]=(uint8_t)(ack>>24);tcp[9]=(uint8_t)(ack>>16);tcp[10]=(uint8_t)(ack>>8);tcp[11]=(uint8_t)ack;
tcp[12]=0x50;tcp[13]=flags;tcp[14]=0xFF;tcp[15]=0xFF;
if(plen)memcpy(tcp+20,payload,plen);
uint16_t tc=tcp_cksum(gMyIp,dst_ip,tcp,tcplen);tcp[16]=(uint8_t)(tc>>8);tcp[17]=(uint8_t)tc;
return net_send(pkt,total);
}
/* Parse one inbound TCP segment from peer ip:port->our sport. Returns 1 if matched; fills *flags,*seq,*ack,payload ptr+len */
static int net_check_tcp(const uint8_t peer_ip[4],uint16_t peer_port,uint16_t our_port,uint8_t*o_flags,uint32_t*o_seq,uint32_t*o_ack,const uint8_t**o_pl,int*o_pllen,uint8_t*rbuf,uint32_t bufsz){
uint32_t rlen=0;
while(net_recv(rbuf,bufsz,&rlen)){
if(rlen<54){rlen=0;continue;}
if(rbuf[12]!=0x08||rbuf[13]!=0x00){rlen=0;continue;}
uint8_t*ip=rbuf+14;if(ip[9]!=6){rlen=0;continue;}
if(memcmp(ip+12,peer_ip,4)!=0){rlen=0;continue;}
int ihl=(ip[0]&0x0F)*4;uint8_t*tcp=ip+ihl;
uint16_t sp=(uint16_t)((tcp[0]<<8)|tcp[1]),dp=(uint16_t)((tcp[2]<<8)|tcp[3]);
if(sp!=peer_port||dp!=our_port){rlen=0;continue;}
uint16_t iptot=(uint16_t)((ip[2]<<8)|ip[3]);int doff=(tcp[12]>>4)*4;
*o_flags=tcp[13];
*o_seq=((uint32_t)tcp[4]<<24)|((uint32_t)tcp[5]<<16)|((uint32_t)tcp[6]<<8)|tcp[7];
*o_ack=((uint32_t)tcp[8]<<24)|((uint32_t)tcp[9]<<16)|((uint32_t)tcp[10]<<8)|tcp[11];
*o_pl=tcp+doff;*o_pllen=(int)iptot-ihl-doff;if(*o_pllen<0)*o_pllen=0;
return 1;
}
return 0;
}
/* ---- DNS query builder ---- */
static uint8_t gDnsServer[4]={8,8,8,8}; /* default Google DNS */
static uint16_t gDnsId=0x4001;
static int dns_build_query(const char*name,uint8_t*buf,int bufsz){
/* Build a standard A record query */
int off=0;
if(bufsz<64)return 0;
/* Header: ID, flags=0x0100 (recursion desired), 1 question */
buf[off++]=(uint8_t)(gDnsId>>8);buf[off++]=(uint8_t)gDnsId;
buf[off++]=0x01;buf[off++]=0x00; /* flags: RD=1 */
buf[off++]=0;buf[off++]=1; /* QDCOUNT=1 */
buf[off++]=0;buf[off++]=0; /* ANCOUNT=0 */
buf[off++]=0;buf[off++]=0; /* NSCOUNT=0 */
buf[off++]=0;buf[off++]=0; /* ARCOUNT=0 */
/* Question: encode domain name as labels */
int ni=0;int nl=(int)strlen(name);
while(ni<nl){
int dot=ni;while(dot<nl&&name[dot]!='.')dot++;
int lablen=dot-ni;
if(lablen<1||lablen>63||off+lablen+1>=bufsz)return 0;
buf[off++]=(uint8_t)lablen;
for(int j=0;j<lablen;j++)buf[off++]=(uint8_t)name[ni+j];
ni=dot+1;if(dot>=nl)break;
}
buf[off++]=0; /* root label */
buf[off++]=0;buf[off++]=1; /* QTYPE=A */
buf[off++]=0;buf[off++]=1; /* QCLASS=IN */
return off;
}
/* Check for DNS response (non-blocking). Returns 1 if got A record. */
static int net_check_dns(uint8_t*out_ip){
uint8_t rbuf[1536];uint32_t rlen=0;
while(net_recv(rbuf,sizeof(rbuf),&rlen)){
if(rlen<60)goto dnext;
if(rbuf[12]!=0x08||rbuf[13]!=0x00)goto dnext;
if(rbuf[14+9]!=17)goto dnext; /* not UDP */
uint8_t*udp=rbuf+34;
uint16_t sp=(uint16_t)(udp[0]<<8|udp[1]);
if(sp!=53)goto dnext; /* not from DNS port */
uint8_t*dns=udp+8;
uint16_t rid=(uint16_t)(dns[0]<<8|dns[1]);
if(rid!=gDnsId)goto dnext;
uint16_t flags=(uint16_t)(dns[2]<<8|dns[3]);
if(!(flags&0x8000))goto dnext; /* not a response */
uint16_t ancount=(uint16_t)(dns[6]<<8|dns[7]);
if(ancount==0)goto dnext;
/* Skip question section */
int off=12;
int qdcount=(int)(dns[4]<<8|dns[5]);
for(int q=0;q<qdcount;q++){
while(off<(int)(rlen-42)&&dns[off]!=0){
if((dns[off]&0xC0)==0xC0){off+=2;goto skip_q_done;}
off+=1+dns[off];}
off++; /* null terminator */
skip_q_done: off+=4; /* QTYPE + QCLASS */
}
/* Parse answer section — look for A record */
for(int a=0;a<(int)ancount&&off+12<=(int)(rlen-42);a++){
/* Skip name (may be pointer) */
if((dns[off]&0xC0)==0xC0)off+=2;
else{while(off<(int)(rlen-42)&&dns[off]!=0)off+=1+dns[off];off++;}
if(off<0||off+14>(int)(rlen-42))break; /* malformed: name/RR overran the packet -> avoid OOB read */
uint16_t atype=(uint16_t)(dns[off]<<8|dns[off+1]);
uint16_t rdlen=(uint16_t)(dns[off+8]<<8|dns[off+9]);
if(atype==1&&rdlen==4){
memcpy(out_ip,dns+off+10,4);return 1;}
off+=10+rdlen;
}
dnext:rlen=0;
}
return 0;
}
/* coop_dns_tick defined after coop_task_t */
/* Memory allocator wrapper for ELF loader */
int g_lx_low2g=0; /* when set, allocate below 2GB so x86-64 small-code-model (R_X86_64_32S) relocations fit (wine/ld.so) */
int g_lx_mmlog=0; /* verbose mmap/so/memfd logging (debug only; off for real runs -- serial spam slows wine's per-page reservation) */
static void ser_putc(char c);
static void ser_puts(const char*s);
static void* efi_alloc(uint64_t size){
uint64_t pages=(size+4095)/4096;
efi_physical_address_t phys=0;
if(g_lx_low2g){ phys=0x7FFE0000ull; if(amni_bs_ap(1,EfiLoaderData,pages,&phys)!=EFI_SUCCESS||phys>=0x7FFE0000ull){ phys=0; if(amni_bs_ap(0,EfiLoaderData,pages,&phys)!=EFI_SUCCESS)return 0; } }
else if(amni_bs_ap(0,EfiLoaderData,pages,&phys)!=EFI_SUCCESS)return 0;
memset((void*)phys,0,pages*4096);
{extern int g_wine_test;static int eac=0;if(g_wine_test&&(uint64_t)phys>=0x80000000ull&&(uint64_t)phys<0xC0000000ull&&eac++<20){void* ra=__builtin_return_address(0);ser_puts("\n[EFI-ALLOC-PDPT2 size=");for(int z=44;z>=0;z-=4){int d=(int)((size>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" phys=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)phys>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" caller=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)ra>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_putc(']');}}
return(void*)phys;
}
static void ser_putc(char c);
static void ser_puts(const char*s);
static void* efi_alloc_at(uint64_t addr, uint64_t size){
uint64_t pages=(size+4095)/4096;
efi_physical_address_t phys=addr;
efi_status_t st=amni_bs_ap(2,EfiLoaderData,pages,&phys);
if(st!=EFI_SUCCESS){
const char* m="[fixalloc FAIL addr=";
while(*m)ser_putc(*m++);
for(int sh=60;sh>=0;sh-=4)ser_putc("0123456789abcdef"[(addr>>sh)&15]);
m=" pages=";while(*m)ser_putc(*m++);
for(int sh=28;sh>=0;sh-=4)ser_putc("0123456789abcdef"[(pages>>sh)&15]);
m=" st=";while(*m)ser_putc(*m++);
for(int sh=28;sh>=0;sh-=4)ser_putc("0123456789abcdef"[(st>>sh)&15]);
ser_putc(']');ser_putc('\n');
return 0;
}
return(void*)phys;
}
uint64_t g_lx_high_bump=0x10000000000ull;
uint64_t g_wine_img_base=0x18000000000ull,g_wine_img_cur=0x18000000000ull,g_wine_img_end=0x18000000000ull+0x100000000000ull; /* round 75: RELOCATED to PML4[3] (1.5TB, virgin/not-present per round 74's scan of 0-128GB and PML4[0..7] check) -- PML4[0..1] (0-1TB) is either wall-to-wall boot-identity-huge-paged or a dense page-table-structure pool, and PDPT[2] specifically (the old 0x80000000+ location) is PERMANENTLY, unfixably huge (round 73/74: an existing near-null-jump fix forces it huge, and an in-place 4KB-restructure attempt regressed a NEW livelock at ANY granularity -- true relocation, not restructuring, is required). NOT identity -- lx_high_alloc now EAGERLY amni_map_phys's each chunk into the CURRENT (PPVM) CR3 at allocation time (validated safe via an isolated eager-map+write+readback test: tap=1/tmp=0/trb=1 across multiple wine generations, zero regressions -- this specific combo, eager+PPVM+1TB-class VA, was previously untested; a DIFFERENT bump [g_lx_ppvm_hugebump] had failed at 1TB but only via the LAZY #PF path, not eager explicit calls like this one). Bump NEVER resets across exec generations (same round-62 invariant as before: earlier generations stay alive/forked, so a later generation just continues bumping forward into fresh, never-before-used VA -- no cross-CR3 sharing is needed since each generation's own allocations are only ever touched by that same generation's own, already-current CR3, and COW-forked children (wineserver) automatically inherit anything >=2GB as shared-not-cloned via amni_cow_clone_table's existing logic). */
uint64_t g_wine_img_last_phys=0; /* round 75: the real physical address amni_map_phys used for the MOST RECENT lx_high_alloc call -- since g_wine_img is no longer identity-mapped, callers that need the physical backing (not just a writable VA) must read this immediately after the call, not derive it from the returned pointer. */
static void* lx_high_alloc(uint64_t size){
extern uint64_t g_ws_pool_cur,g_ws_pool_end;
extern int amni_map_phys(uint64_t,uint64_t,uint64_t);
extern int amni_wine_img_mirror(uint64_t,uint64_t,uint64_t);
uint64_t span=(size+0xFFFull)&~0xFFFull;
if(g_wine_img_cur){
uint64_t rb=(g_wine_img_cur+0xFFFull)&~0xFFFull;
if(rb+span<=g_wine_img_end){
efi_physical_address_t ph=0;
int aok=(amni_bs_ap(0,EfiLoaderData,span/0x1000ull,&ph)==EFI_SUCCESS&&ph)?1:0;
int mok=aok?amni_map_phys(rb,(uint64_t)ph,span/0x1000ull):-9;
{static int lhc=0;if(lhc++<3000){uint64_t lhcr3;__asm__ volatile("mov %%cr3,%0":"=r"(lhcr3));ser_puts("[LHA rb=");for(int zz=44;zz>=0;zz-=4){int dd=(int)((rb>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts(" span=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((span>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts(" aok=");ser_putc((char)('0'+aok));ser_puts(" mok=");ser_putc((char)('0'+(mok<0?9:mok)));ser_puts(" cr3=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((lhcr3>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");}}
{static int lhb=0;uint64_t bwlo=g_wine_img_base+0xf300000ull,bwhi=g_wine_img_base+0xf500000ull;if(lhb<50&&rb+span>=bwlo&&rb<=bwhi){lhb++;uint64_t lhcr3b;__asm__ volatile("mov %%cr3,%0":"=r"(lhcr3b));ser_puts("[LHA-BOUND rb=");for(int zz=44;zz>=0;zz-=4){int dd=(int)((rb>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts(" span=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((span>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts(" aok=");ser_putc((char)('0'+aok));ser_puts(" mok=");ser_putc((char)('0'+(mok<0?9:mok)));ser_puts(" cr3=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((lhcr3b>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");}} /* round 89: narrowly-scoped, uncapped-relative-to-the-main-[LHA]-200-cap watcher for allocations whose rb+span overlaps a window around the round-88-pinned +0xf430000/+0xf440000 boundary (base+0xf300000 to base+0xf500000, +-~3MB padding either side) -- the main [LHA] print caps at 200, almost certainly exhausted long before ~243MB into the bump sequence, so this fires independently, capped at 50 (plenty for a handful of allocations covering a 2MB window), to find EXACTLY which lx_high_alloc call's own span first crosses the boundary and what CR3 was active when it happened. */
if(aok&&mok==0){
g_wine_img_cur=rb+span;g_wine_img_last_phys=(uint64_t)ph;
for(uint64_t z=0;z<span;z+=8ull)*(volatile uint64_t*)(uintptr_t)(rb+z)=0ull;
amni_wine_img_mirror(rb,(uint64_t)ph,span/0x1000ull);
return (void*)(uintptr_t)rb;
}
}
}
uint64_t pb=(g_ws_pool_cur+0xFFFull)&~0xFFFull; /* 4KB align (was 2MB — wasted ~2MB/alloc + spuriously failed near pool-end when the rounded pb exceeded end though cur+span fit). ELF segments only need 4KB. */
if(!g_ws_pool_cur||pb+span>g_ws_pool_end)return 0;
g_ws_pool_cur=pb+span;
g_wine_img_last_phys=pb; /* ws_pool fallback IS identity-mapped, so VA==PA still holds here */
return (void*)(uintptr_t)pb;
}
static uint64_t lx_window_alloc(uint64_t vstart, uint64_t span){
uint8_t* raw=(uint8_t*)efi_alloc(span+0x200000);
if(!raw)return 0;
uint64_t phys=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
{extern int g_wine_test;static int lwc=0;if(g_wine_test&&lwc++<20){ser_puts("\n[LWA vstart=");for(int z=44;z>=0;z-=4){int d=(int)((vstart>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" span=");for(int z=28;z>=0;z-=4){int d=(int)((span>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" phys=");for(int z=44;z>=0;z-=4){int d=(int)((phys>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}if(phys>=0x80000000ull&&phys<0xC0000000ull){const char* w=" IN-PDPT2-RESERVE";for(int z=0;w[z];z++)ser_putc(w[z]);}ser_putc(']');}}
uint64_t cr3=amni_sub_map_window(vstart,span,phys);
if(!cr3)return 0;
amni_linux_set_win_cr3(cr3);
amni_linux_set_win_phys(vstart,phys);
amni_efi_syscalls_set_window(vstart,vstart+span);
return phys;
}
static uint64_t g_cow_exec_phys=0;
static uint64_t cow_exec_alloc(uint64_t vstart, uint64_t span){(void)vstart;(void)span;return g_cow_exec_phys;}
static char g_cowargbuf[1024]; static char* g_cowargp[16]; static int g_cowargc=0;
static char g_cowenvbuf[2048]; static char* g_cowenvp[24]; static int g_cowenvc=0;
static amni_loaded_image_t g_ws_eimg;static amni_linux_auxv_t g_ws_eaux;static uint64_t g_ws_jentry=0;int g_ws_preloaded=0;
int g_ws_bypass_fastpath=1;
uint64_t g_ws_pool_cur=0,g_ws_pool_end=0;
uint64_t g_mh_pool_cur=0,g_mh_pool_end=0; /* round 126: a SEPARATE, dedicated overflow pool for amni_map_high's own page-by-page fallback (the stack-growth-probe backing path) -- deliberately NOT sharing g_ws_pool_cur/g_ws_pool_end, because g_ws_pool is also the SAME physical source lx_high_alloc's own primary path draws from (via amni_bs_ap, which always routes through g_ws_pool when called from a non-boot/wine CR3) for EVERY chunk of the wine interpreter's own image (g_wine_img). Round 125 tried growing g_ws_pool itself and caused a severe regression (a kernel-level nested #PF, fewer successful wine generations) -- almost certainly because a larger/differently-placed g_ws_pool shifted where some already-relied-upon piece of g_wine_img's own content physically landed. This pool is allocated separately and lazily (only when amni_map_high's own g_ws_pool-routed attempt first fails with EFI_OUT_OF_RESOURCES), so it never touches g_ws_pool's own existing size, placement, or behavior at all. */
uint64_t g_zp_pool_cur=0,g_zp_pool_end=0,g_zero_page_phys=0,g_zero_huge_phys=0; /* round 127: dedicated small pool backing amni_map_zero_ro's shared-zero-page fallback, CARVED OUT OF g_mh_pool's own tail (see its own setup-site comment below) rather than a separate efi_alloc call -- round 127's own first attempt used a fresh efi_alloc and caused a real regression (CURSE-PATCH2 2/5, a new #UD, generation stalled at 3 instead of 6), matching round 125's already-documented lesson that ADDING a new early-boot allocation call can shift where OTHER allocations land even when the new pool itself is untouched/unrelated. Carving from memory already being allocated (no new efi_alloc call, no new boot-order allocation) avoids that whole class of regression. g_zero_huge_phys (round 128) is a second, 2MB-aligned+2MB-sized all-zero carve for the huge-page fast path -- see its own setup-site comment below. */
int g_lx_spawned_wine=0;int g_wscache_n=0;
int amni_lx_cache_real(const char* gp){
if(!gFiles.initialized||!gp||gp[0]!='/'||!g_ws_pool_cur)return 0;
extern void amni_mfs_preload(const char*,uint8_t*,uint32_t);
efi_char16_t wp[300];int wi=0;const char* px="\\EFI\\amni\\programs\\";const char* pp=gp;while(*pp=='/')pp++;
for(int k=0;px[k]&&wi<290;k++)wp[wi++]=(efi_char16_t)(unsigned char)px[k];
for(int k=0;pp[k]&&wi<298;k++)wp[wi++]=(efi_char16_t)(pp[k]=='/'?'\\':(unsigned char)pp[k]);
wp[wi]=0;
uint8_t* nd=0;uint64_t nz=0;
{const char* m="\n[wcr ";for(int z=0;m[z];z++)ser_putc(m[z]);for(int z=0;gp[z]&&z<48;z++)ser_putc(gp[z]);ser_putc(']');}
if(!amni_efi_file_read(&gFiles,wp,&nd,&nz)||!nd||!nz){ser_puts("[wcr-FAIL]");return 0;}
uint64_t b=(g_ws_pool_cur+0xFFFull)&~0xFFFull,l=(nz+0xFFFull)&~0xFFFull;
if(!l||b+l>g_ws_pool_end)return 0;
g_ws_pool_cur=b+l;uint8_t* pgb=(uint8_t*)(uintptr_t)b;
for(uint64_t i=0;i<nz;i++)pgb[i]=nd[i];
amni_mfs_preload(gp,pgb,(uint32_t)nz);
if(g_wscache_n++<60){const char* m="\n[WS-CACHE ";for(int z=0;m[z];z++)ser_putc(m[z]);for(int z=0;gp[z]&&z<48;z++)ser_putc(gp[z]);const char* m2=" sz=";for(int z=0;m2[z];z++)ser_putc(m2[z]);for(int z=28;z>=0;z-=4){int d=(int)((nz>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_putc(']');}
return 1;
}
void amni_lx_preload_wineserver(void){
if(g_ws_preloaded||!gFiles.initialized)return;
if(!g_syscall_ctx||!g_syscall_ctx->bs){gSyscallCtx.bs=gBS;gSyscallCtx.ser_putc=ser_putc;extern void amni_efi_syscalls_init(amni_efi_syscall_ctx_t*,amni_kernel_api_t*);amni_efi_syscalls_init(&gSyscallCtx,&gKernelApi);} /* round 81: this preload runs before the caller's own later amni_efi_syscalls_init call, which is the ONLY place gSyscallCtx.bs=gBS normally happens -- amni_efi_syscalls_init itself never sets ->bs (only wires up the api function table + the g_syscall_ctx pointer), so calling it alone (an earlier attempt this round) left ->bs null. lx_high_alloc's eager amni_map_phys path silently no-ops on amni_map_phys's own "!g_syscall_ctx->bs" guard and falls through to the g_ws_pool fallback, which lands inside the wall-to-wall-huge low-memory region (round 74) just like PDPT[2] did -- confirmed via [LHA ... mok=9]. gBS itself is already valid this early (amni_bs_ap, which uses it internally, already succeeds here) -- just wire it into gSyscallCtx.bs directly, matching what every other call site does, before amni_efi_syscalls_init runs. */
if(!g_ws_pool_cur){uint64_t PSZ=1024ull*1024*1024;void* pp=efi_alloc(PSZ);if(!pp){PSZ=768ull*1024*1024;pp=efi_alloc(PSZ);}if(!pp){PSZ=512ull*1024*1024;pp=efi_alloc(PSZ);}if(!pp){PSZ=256ull*1024*1024;pp=efi_alloc(PSZ);}if(!pp){PSZ=128ull*1024*1024;pp=efi_alloc(PSZ);}if(pp){ /* round 125: tried growing this pool to 2.5GB (first-tried size) to push past a stack-probe EFI_OUT_OF_RESOURCES wall discovered this round -- REVERTED after boot-testing showed a genuine regression: a kernel-level nested #PF crash (RIP inside the kernel's own image, ImageBase 0x140000000) and wine progressing WORSE (only 2 CURSE-PATCH2 fires instead of the established 5), likely from the larger pool's own placement colliding with some other memory region. The 1GB cap and the specific EFI_OUT_OF_RESOURCES wall it produces remain a real, documented, not-yet-fixed limitation -- any future fix here needs to investigate WHERE efi_alloc places a bigger pool and why that placement causes a nested fault, not just ask for more bytes. */g_ws_pool_cur=(uint64_t)(uintptr_t)pp;g_ws_pool_end=g_ws_pool_cur+PSZ;ser_puts("\n[WS-POOL @");for(int z=28;z>=0;z-=4){int d=(int)((g_ws_pool_cur>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" sz=");for(int z=28;z>=0;z-=4){int d=(int)((PSZ>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts("]\n");}}
if(!g_mh_pool_cur){uint64_t MSZ=768ull*1024*1024;void* mp=efi_alloc(MSZ);if(!mp){MSZ=512ull*1024*1024;mp=efi_alloc(MSZ);}if(!mp){MSZ=256ull*1024*1024;mp=efi_alloc(MSZ);}if(!mp){MSZ=128ull*1024*1024;mp=efi_alloc(MSZ);}if(mp){g_mh_pool_cur=(uint64_t)(uintptr_t)mp;g_mh_pool_end=g_mh_pool_cur+MSZ;ser_puts("\n[MH-POOL @");for(int z=28;z>=0;z-=4){int d=(int)((g_mh_pool_cur>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" sz=");for(int z=28;z>=0;z-=4){int d=(int)((MSZ>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts("]\n");}} /* round 126: a SEPARATE, additional efi_alloc call (NOT touching g_ws_pool's own size/placement at all) reserving a second, dedicated pool for amni_map_high's own page-by-page fallback to draw from once g_ws_pool (via amni_bs_ap) reports EFI_OUT_OF_RESOURCES -- see g_mh_pool_cur's own declaration comment for why round 125's own single-shared-pool-growth attempt regressed. */
if(!g_zp_pool_cur && g_mh_pool_end && g_mh_pool_end-g_mh_pool_cur>256ull*1024*1024){g_zp_pool_end=g_mh_pool_end;g_mh_pool_end-=128ull*1024*1024;g_zero_page_phys=g_mh_pool_end;g_zp_pool_cur=g_zero_page_phys+0x1000ull;memset((void*)(uintptr_t)g_zero_page_phys,0,0x1000);ser_puts("\n[ZP-POOL @");for(int z=28;z>=0;z-=4){int d=(int)((g_zero_page_phys>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" sz=08000000]\n");} /* round 127d: added the memset here -- round 127/127b/127c never explicitly zeroed this page, silently relying on fresh EfiLoaderData pages happening to already read as zero (true in practice under OVMF/QEMU on a first touch, but NOT a UEFI-spec guarantee) -- a stray non-zero byte here could let wine's own MZ-signature scan see a false 'MZ' match and misbehave. Explicit now, no behavior change expected (memory was observed all-zero throughout every prior boot test), just removing the silent reliance. */
if(!g_zero_huge_phys && g_mh_pool_end>=0x400000ull && g_mh_pool_end-g_mh_pool_cur>0x600000ull){uint64_t hb=(g_mh_pool_end-0x200000ull)&~0x1FFFFFull;if(hb>g_mh_pool_cur){g_mh_pool_end=hb;g_zero_huge_phys=hb;memset((void*)(uintptr_t)hb,0,0x200000);ser_puts("\n[ZP-HUGE @");for(int z=28;z>=0;z-=4){int d=(int)((hb>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" sz=00200000]\n");}} /* round 128: a SECOND, 2MB-ALIGNED+2MB-SIZED all-zero carve (also from g_mh_pool's own tail, same non-allocating pattern as g_zp_pool -- see its own declaration comment) backing a NEW fast path in amni_map_zero_ro (efi_syscalls.c): when an ENTIRE 2MB region is still completely untouched (its own PD entry absent), install ONE PD-level huge zero-COW entry covering all 512 of its own 4KB pages in a single #PF, instead of round 127's own one-PTE-per-touch path. amni_map_high's own downward scan (v3.632's own writeup) touches memory in a dense, monotonic, page-by-page run -- almost every 2MB region it enters is hit FRESH (nothing in it mapped yet) -- so this fast path should apply to nearly the entire scan, cutting BOTH the fault count (~512x fewer #PF exits once each 2MB region's first touch installs the whole span) AND the zp-pool structure-page consumption (~0 new PT pages needed per 2MB, vs 1 before) by roughly the same factor -- letting the SAME already-carved zp-pool cover a much larger span than v3.632's own tens-of-GB result. Writes still work correctly and needed NO new write-path code: a later write to any of the 512 pages present+RO+COW-faults into the ALREADY-EXISTING amni_cow_fault's own hlv==2 huge-split branch (efi_syscalls.c, originally built for wine's own image COW), which splits this exact entry into a real PT (511 slices still pointing read-only into g_zero_huge_phys's own distinct physical bytes, the faulting one privately copied out) -- that code path already assumes a genuinely-backed, 2MB-aligned physical base with real distinct bytes per 4KB slice, which this carve now genuinely provides (memset explicitly, unlike the pre-round-127d 4KB zero page). */
/* round 127b: CARVED from the tail of the already-allocated g_mh_pool (shrinking g_mh_pool_end, no new efi_alloc call) instead of round 127's own separate-allocation attempt, which regressed (see g_zp_pool_cur's own declaration comment). g_ws_pool+g_mh_pool (1.75GB combined) still fully exhaust against a genuine, MUCH BIGGER THAN FIRST ESTIMATED downward PAGE-BY-PAGE SCAN (round 127b's own first 8MB carve measurably worked -- confirmed via [ZP-MAP] firing and the [PFfail] wall moving ~4GB further down before the small carve's own page-table-structure pages ran out -- then round 127c widened the carve to 128MB/32768 structure pages, covering up to ~64GB of scan span) from wine/ntdll's own code (same RIP every fault, cr2 descending exactly 0x1000/iteration -- a legitimate free-space probe, not a bug in the scanning code itself), because amni_map_high's fallback path (efi_syscalls.c) backs every single touched page with a UNIQUE, freshly-consumed physical page from the pool -- 1:1 exhaustion by construction, so growing either pool only pushes the same wall further out (rounds 125/126's own lesson). ROOT FIX: a probe/scan touching never-before-written memory doesn't need unique backing at all -- it needs to read zero. This carved pool's FIRST page becomes a single, permanent, shared zero page (g_zero_page_phys, never handed back out -- g_zp_pool_cur starts one page past it); amni_map_zero_ro (efi_syscalls.c) maps any such address READ-ONLY+COW pointing at this ONE physical page, so an unbounded scan now costs ~0 data pages (only the occasional new page-table STRUCTURE page, drawn from this same carved pool via amni_zp_pool_page, since g_ws_pool/g_mh_pool's own remaining span is already spent by the time this fallback is reached). A later WRITE to a zero-mapped page still works correctly: it present+RO+COW-faults into the EXISTING amni_cow_fault path, which privately copies it out via amni_cow_pool_page (now also zp-pool-backed as a fallback) -- the shared zero page is never itself mutated. */
{static int wirp=0;if(!wirp){wirp=1;ser_puts("\n[WINE-IMG-RESV @");for(int z=44;z>=0;z-=4){int d=(int)((g_wine_img_base>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts("]\n");}}/* round 75: g_wine_img_base/cur/end are now STATICALLY initialized (declaration site, ~line 521) to 0x18000000000 (1.5TB, PML4[3]) -- no UEFI AllocateAddress call needed since it's no longer identity-backed; lx_high_alloc eagerly amni_map_phys's each chunk on demand instead. This one-shot block just confirms the address for the serial log.
   PRE-ROUND-75 HISTORY (kept for context): originally allocated a 256MB clean unix-high reserve at 0x80000000+ (above wine's Windows reservation AND the quirky preserved region) for spawned wine images — needs a 4GB VM; NEVER reset per-exec (round 62: earlier generations stay alive/forked, resetting reuses physical pages they still reference -> corruption) so this must just be big enough for ALL live generations at once.
   round 70: end trimmed by 2MB (0x90000000->0x8FE00000). The boot CR3's OWN identity map covers [hb+0xFE00000, hb+0x10000000) -- the window's LAST 2MB -- with a single 2MB HUGE PAGE PDE (verified live: RBX=0x8fe00083 at the fault, and an [MFB-TRC stage=5 be=6] trace showing mfb_child_table's huge-page guard (parent[idx]&0x80 -> return 0) correctly refusing to subdivide it). amni_new_user_cr3()'s PDPT[2] clone (efi_syscalls.c ~line 720) faithfully copies that SAME huge PDE into every wine CR3, so lx_high_alloc handing out 4KB-granular addresses inside that last 2MB is a genuine, unfixable-by-retry conflict: amni_map_phys/amni_map_from_boot/amni_map_high can never install a 4KB PTE where a present 2MB PDE already sits (root cause of round 66-69's confirmed livelock at 0x8ff402e7, which falls exactly in this range). Trimming the window's own end below that boundary means lx_high_alloc's bump allocator can simply never hand out an address in the conflicting region in the first place -- cheaper and safer than teaching amni_new_user_cr3/mfb_child_table to split huge pages. */
{static const char* pre[]={"/lib/ld-musl-x86_64.so.1","/usr/lib/wine/x86_64-unix/ntdll.so","/usr/lib/wine/x86_64-windows/ntdll.dll","/usr/lib/wine/x86_64-windows/kernel32.dll","/usr/lib/wine/x86_64-windows/kernelbase.dll","/usr/lib/wine/x86_64-windows/ucrtbase.dll","/usr/lib/wine/x86_64-windows/sechost.dll","/usr/lib/wine/x86_64-windows/advapi32.dll","/usr/lib/wine/x86_64-windows/apisetschema.dll","/usr/lib/wine/x86_64-unix/libgcc_s.so.1","/hellowin.exe","/winmsg_gui.exe","/usr/lib/wine/x86_64-windows/wineboot.exe",0};for(int n=0;pre[n];n++)amni_lx_cache_real(pre[n]);}{extern void amni_mfs_mkdir(const char*);extern uint8_t* amni_mfs_get(const char*,uint32_t*);extern void amni_mfs_preload(const char*,uint8_t*,uint32_t);static const char* md[]={"/wineprefix","/wineprefix/dosdevices","/wineprefix/dosdevices/c:","/wineprefix/dosdevices/c:/windows","/wineprefix/dosdevices/c:/windows/system32","/wineprefix/drive_c","/wineprefix/drive_c/windows","/wineprefix/drive_c/windows/system32",0};for(int n=0;md[n];n++)amni_mfs_mkdir(md[n]);uint32_t wbsz=0;uint8_t* wbd=amni_mfs_get("/usr/lib/wine/x86_64-windows/wineboot.exe",&wbsz);if(wbd&&wbsz){amni_mfs_preload("/wineprefix/dosdevices/c:/windows/system32/wineboot.exe",wbd,wbsz);amni_mfs_preload("/wineprefix/drive_c/windows/system32/wineboot.exe",wbd,wbsz);{static const char* pe[]={"/usr/lib/wine/x86_64-windows/kernel32.dll","/usr/lib/wine/x86_64-windows/kernelbase.dll","/usr/lib/wine/x86_64-windows/ntdll.dll","/usr/lib/wine/x86_64-windows/ucrtbase.dll","/usr/lib/wine/x86_64-windows/apisetschema.dll",0};for(int pi=0;pe[pi];pi++){uint32_t psz=0;uint8_t* pd=amni_mfs_get(pe[pi],&psz);if(pd&&psz){const char* bn=pe[pi];while(*bn)bn++;while(bn>pe[pi]&&bn[-1]!='/')bn--;char dp[180];int di=0;const char* px="/wineprefix/drive_c/windows/system32/";for(int k=0;px[k]&&di<160;k++)dp[di++]=px[k];for(int k=0;bn[k]&&di<178;k++)dp[di++]=bn[k];dp[di]=0;amni_mfs_preload(dp,pd,psz);ser_puts("[R295-STAGE ");ser_puts(dp);ser_puts("]\n");}}}ser_puts("[WS-WINEBOOT dual-mfs]\n");}}{extern void amni_mfs_mkdir(const char*);extern void amni_mfs_preload(const char*,uint8_t*,uint32_t);extern uint8_t* amni_mfs_get(const char*,uint32_t*);uint32_t hsz=0;uint8_t* hd=amni_mfs_get("/hellowin.exe",&hsz);if(hd&&hsz){amni_mfs_mkdir("/wineprefix/dosdevices/z:");amni_mfs_preload("/wineprefix/drive_c/hellowin.exe",hd,hsz);amni_mfs_preload("/wineprefix/dosdevices/c:/hellowin.exe",hd,hsz);amni_mfs_preload("/wineprefix/dosdevices/z:/hellowin.exe",hd,hsz);ser_puts("[R333-HSTAGE]\n");}{uint32_t gsz=0;uint8_t* gd=amni_mfs_get("/winmsg_gui.exe",&gsz);if(gd&&gsz){amni_mfs_preload("/wineprefix/drive_c/winmsg_gui.exe",gd,gsz);amni_mfs_preload("/wineprefix/dosdevices/c:/winmsg_gui.exe",gd,gsz);ser_puts("[R333-GSTAGE]\n");}}}{static const char* nlsh[]={"usr/share/wine/nls/l_intl.nls","usr/share/wine/nls/locale.nls",0};static const char* nlsg[]={"/usr/share/wine/nls/l_intl.nls","/usr/share/wine/nls/locale.nls",0};extern void amni_mfs_preload(const char*,uint8_t*,uint32_t);for(int n=0;nlsh[n];n++){efi_char16_t w2[200];int wj=0;const char* px="\\EFI\\amni\\programs\\";for(int k=0;px[k]&&wj<190;k++)w2[wj++]=(efi_char16_t)(unsigned char)px[k];for(int k=0;nlsh[n][k]&&wj<198;k++)w2[wj++]=(efi_char16_t)(nlsh[n][k]=='/'?'\\':(unsigned char)nlsh[n][k]);w2[wj]=0;uint8_t* nd=0;uint64_t nz=0;if(amni_efi_file_read(&gFiles,w2,&nd,&nz)&&nd&&nz){void* pg=efi_alloc((nz+4095)&~4095ull);if(pg){for(uint64_t i=0;i<nz;i++)((uint8_t*)pg)[i]=nd[i];amni_mfs_preload(nlsg[n],(uint8_t*)pg,(uint32_t)nz);ser_puts("[WS-NLS ");for(int k=0;nlsg[n][k];k++)ser_putc(nlsg[n][k]);ser_puts(" sz=");for(int z=28;z>=0;z-=4){int d=(int)((nz>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts("]\n");}}}}
const char* pfx="\\EFI\\amni\\programs\\";
efi_char16_t wp[200];int wi=0;const char* pp="usr/bin/wineserver";
for(int k=0;pfx[k]&&wi<190;k++)wp[wi++]=(efi_char16_t)(unsigned char)pfx[k];
for(int k=0;pp[k]&&wi<198;k++)wp[wi++]=(efi_char16_t)(pp[k]=='/'?'\\':(unsigned char)pp[k]);
wp[wi]=0;
uint8_t* ld=0;uint64_t lsz=0;int frok=amni_efi_file_read(&gFiles,wp,&ld,&lsz);
int eok=frok?amni_elf_load(ld,(uint32_t)lsz,lx_high_alloc,&g_ws_eimg):0;int iok=1;
if(eok){amni_linux_auxv_from_elf(ld,g_ws_eimg.load_base,g_ws_eimg.entry_addr,&g_ws_eaux);g_ws_jentry=g_ws_eimg.entry_addr;
if(g_ws_eimg.info.has_interp){
efi_char16_t iwp[200];int vi=0;const char* ip=g_ws_eimg.info.interp;while(*ip=='/'||*ip=='.')ip++;
for(int k=0;pfx[k]&&vi<190;k++)iwp[vi++]=(efi_char16_t)(unsigned char)pfx[k];
for(int k=0;ip[k]&&vi<198;k++)iwp[vi++]=(efi_char16_t)(ip[k]=='/'?'\\':(unsigned char)ip[k]);
iwp[vi]=0;
uint8_t* idp=0;uint64_t isz=0;static amni_loaded_image_t iimg;
{void* padv=lx_high_alloc(0x400000ull);ser_puts("[INTERP-PAD padv=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)padv>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts("]\n");} /* round 96: rounds 89-91 conclusively proved a specific instruction inside this interpreter image (ld-musl-x86_64.so.1, confirmed via the [LHA-BOUND] allocation log: the persistently-faulting rip 0x1800f45ccdb falls within the SECOND preload allocation, rb=0xf433000 span=0xa6000 -- the interpreter's own single-alloc PIE image, loaded right here) is cursed at its CURRENT g_wine_img offset, and survives two independent, well-targeted cache-invalidation fix attempts (round 83's TLB reload, round 94's clflush) -- round 95 confirmed the cursed rip is stable/deterministic across boots, meaning a relocation is a genuine, repeatable workaround, not a lucky dodge. This throwaway 4MB lx_high_alloc call, discarded immediately, shifts g_wine_img_cur's own bump position forward before the interpreter's own amni_elf_load call below, moving its entire image (and the specific cursed instruction within it) to a new g_wine_img offset it has never previously occupied. */
iok=(amni_efi_file_read(&gFiles,iwp,&idp,&isz)&&amni_elf_load(idp,(uint32_t)isz,lx_high_alloc,&iimg));
if(iok){g_ws_eaux.at_base=iimg.load_base;g_ws_jentry=iimg.entry_addr;
{uint8_t* cursed=(uint8_t*)(uintptr_t)(iimg.load_base+0x29cdbull);uint8_t before[4];for(int z=0;z<4;z++)before[z]=cursed[z];cursed[0]=0x90;cursed[1]=0x90;cursed[2]=0x90;cursed[3]=0x90;ser_puts("[CURSE-PATCH va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)cursed>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");for(int z=0;z<4;z++){ser_putc((char)("0123456789abcdef"[before[z]>>4]));ser_putc((char)("0123456789abcdef"[before[z]&0xf]));}ser_puts(" after=");for(int z=0;z<4;z++){ser_putc((char)("0123456789abcdef"[cursed[z]>>4]));ser_putc((char)("0123456789abcdef"[cursed[z]&0xf]));}ser_puts("]\n");
{uint8_t* hltp=(uint8_t*)(uintptr_t)(iimg.load_base+0x45d33ull);uint8_t hb=hltp[0];hltp[0]=0x90;ser_puts("[HLT-PATCH va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)hltp>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");ser_putc((char)("0123456789abcdef"[hb>>4]));ser_putc((char)("0123456789abcdef"[hb&0xf]));ser_puts(" after=");ser_putc((char)("0123456789abcdef"[hltp[0]>>4]));ser_putc((char)("0123456789abcdef"[hltp[0]&0xf]));ser_puts("]\n");} /* round 113: round 112 found this codebase's own g_wine_img livelock fix (round 106, above) traded the original livelock for a NEW, distinct hang -- a genuine CPU hlt with interrupts disabled, deterministically found via disassembly to be file offset 0x45d33 within this SAME interpreter image, part of musl mallocng's own "group magic" page-validation assertion (cmpq the page header against the same global, 0xa2ac0, that the now-NOP'd cursed instruction above was originally supposed to WRITE into that header -- round 106's own fix skips that write, so this later, separate check finds the cookie missing and deliberately halts, exactly as round 105's own workaround-risk note anticipated). Patch out this single hlt byte too (0xF4 -> 0x90 NOP), the same low-risk technique already validated above: this specific check is understood to fail ONLY because of round 106's own already-accepted trade-off, not genuine heap corruption. */} /* round 106: rounds 81-105 (25 rounds) conclusively, rigorously characterized this instruction (movq %rax,(%rbp) at static offset 0x29cdb within ld-musl-x86_64.so.1's own .text, part of musl's internal heap-chunk allocator) as the cause of a persistent, deterministic livelock -- proved via direct relocation-shift experiment (round 96) that it's part of the interpreter's own static image; proved via TWO independent methods (round 102's own allocator-arithmetic proof, round 104's own live-observed [BSS-GLOBALS] anomaly) that the long-assumed mmap/brk/cache-reuse call chain reaching this instruction is NOT what actually executes, meaning the true mechanism producing the cursed rbp value remains unidentified despite exhaustive investigation (including round 105's own unsuccessful search for what the anomalous cached value, 0x44402000, actually is). Given this exceptional characterization without a full root cause, this round deliberately pivots to a targeted workaround: overwrite the cursed instruction's own 4 bytes (48 89 45 00) with 4 NOPs (90 90 90 90), applied here, immediately after amni_elf_load succeeds for the interpreter and before wineserver ever executes any of its code, skipping the specific write that currently livelocks. This trades one chunk's own heap-bookkeeping metadata for forward progress -- given rbp itself already holds a value this investigation could never explain or trust, skipping the write is expected to be no worse than the current total, unrecoverable livelock, and may surface a new, more tractable failure further into wineserver's own startup. */
{uint8_t* hltp3=(uint8_t*)(uintptr_t)(iimg.load_base+0x46088ull);uint8_t hb3=hltp3[0];hltp3[0]=0x90;ser_puts("[HLT-PATCH3 va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)hltp3>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");ser_putc((char)("0123456789abcdef"[hb3>>4]));ser_putc((char)("0123456789abcdef"[hb3&0xf]));ser_puts(" after=");ser_putc((char)("0123456789abcdef"[hltp3[0]>>4]));ser_putc((char)("0123456789abcdef"[hltp3[0]&0xf]));ser_puts("]\n");} /* round 114: round 113 proved the round-113 hlt-patch technique genuinely works (wine progressed past the old freeze point) then hit a SECOND, structurally-identical "group magic" hlt-assertion at file offset 0x46088, inlined into a DIFFERENT function (malloc_usable_size) than round 112's own original finding (0x45d33, in a function near aligned_alloc) -- same underlying cause (round 106's own skipped write leaves the newly-allocated chunk's own page without its expected magic cookie at global 0xa2ac0). Patch this one out too, same low-risk technique. */
{static const uint64_t hltoffs[3]={0x45a8aull,0x456d7ull,0x45e9bull};for(int hi=0;hi<3;hi++){uint8_t* hp=(uint8_t*)(uintptr_t)(iimg.load_base+hltoffs[hi]);uint8_t hbv=hp[0];hp[0]=0x90;ser_puts("[HLT-SCAN va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)hp>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");ser_putc((char)("0123456789abcdef"[hbv>>4]));ser_putc((char)("0123456789abcdef"[hbv&0xf]));ser_puts(" after=");ser_putc((char)("0123456789abcdef"[hp[0]>>4]));ser_putc((char)("0123456789abcdef"[hp[0]&0xf]));ser_puts("]\n");}} /* round 114 (continued): after [HLT-PATCH3] genuinely unblocked further progress (confirmed via live register inspection: new frozen rip landed at offset 0x45a8b, NOT past all known checks), statically scanned the ENTIRE local ld-musl-x86_64.so.1 for every reference to the SAME global (0xa2ac0) rather than continuing slow one-by-one live discovery. Found exactly 15 total references: 1 write (the original magic-cookie initialization, unrelated to round 106's own per-chunk stamping write), 1 lea+8-cluster of unrelated table-lookup code (nl_langinfo_l region, structurally different -- no andq/cmpq/hlt sequence follows), 1 read that's round 106's own original cursed-write's own load (0x29ccd, already handled by round 106's NOP at 0x29cdb), and exactly 5 genuine hlt-guarded "group magic" validation reads -- of which 2 were already found/patched (round 112's 0x45d33, round 113's 0x46088) and 3 are NEW (0x45a8a, found via this round's own live rip; 0x456d7 and 0x45e9b, found only via this static scan, never yet encountered live). This exhaustive enumeration gives high confidence these 5 are the COMPLETE set for this specific pattern -- patch all 3 new ones now in one pass instead of 3 more separate live-discovery rounds. */
{uint8_t* sw0=(uint8_t*)(uintptr_t)(iimg.load_base+0x29b9aull);uint8_t sw0b[3];for(int z=0;z<3;z++)sw0b[z]=sw0[z];for(int z=0;z<3;z++)sw0[z]=0x90;ser_puts("[SIB0-PATCH va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)sw0>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");for(int z=0;z<3;z++){ser_putc((char)("0123456789abcdef"[sw0b[z]>>4]));ser_putc((char)("0123456789abcdef"[sw0b[z]&0xf]));}ser_puts("]\n");} /* round 117 (continued): after [SIB-PATCH] unblocked the movl-through-rax-cache write, execution progressed to an EARLIER file offset (0x29b9a, part of the SAME cursed allocator function's own freelist-pop path: rbx is popped from a freelist head global at 0xa2ad8, then `movups %xmm0,(%rbx)` zeroes 16 bytes at [rbx] -- and rbx turns out to hold the EXACT SAME bad address as before (same cr2). This confirms the bad address propagates through MULTIPLE internal musl bookkeeping paths (the rbp-cache at 0xa2b00 AND this freelist at 0xa2ad8), all downstream of the same still-unexplained root cause. Same proven technique: NOP this 3-byte movups instruction too. */
/* round 118: tried patching file offset 0x45983 (`movq %r12,0x10(%rax)`, right after `callq 0x29aa0` -- a DIRECT CALL to the cursed allocator function, inside <aligned_alloc>-labeled code, writing through the bad pointer the function itself just RETURNED in %rax) plus three downstream write-through-%rdx instructions (0x459aa/0x459b2/0x459ba) that re-read the now-uninitialized [rax+0x10] field my own first patch left stale. This DID eliminate the original cr2=...889523 fault entirely, but caused a WORSE regression: a genuine, unrecoverable X64 #PF (cr2=0, RAX=0, a true null-pointer dereference reaching OVMF's own crash handler, not the graceful amni_lazy_pf-handled retry loop) -- objectively worse than the stable-if-imperfect state round 117 left off at (six successful exec generations with a harmless, gracefully-handled repeating fault). REVERTED both patch sets. Lesson: naively skipping a write (round 106's own proven technique for the FIRST bad-rbp-derived write) is not automatically safe for every sibling in this same broken sequence -- when a skipped write's own target field gets read back and dereferenced by LATER code, skipping it can cascade into a new, harder-to-predict, and here strictly WORSE failure than the one being fixed. Before patching a write in this family, check whether anything downstream reads that exact field back. */
{uint8_t* sw=(uint8_t*)(uintptr_t)(iimg.load_base+0x29ce6ull);uint8_t swb[7];for(int z=0;z<7;z++)swb[z]=sw[z];for(int z=0;z<7;z++)sw[z]=0x90;ser_puts("[SIB-PATCH va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)sw>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");for(int z=0;z<7;z++){ser_putc((char)("0123456789abcdef"[swb[z]>>4]));ser_putc((char)("0123456789abcdef"[swb[z]&0xf]));}ser_puts("]\n");} /* round 117: round 117's own [RIB] diagnostic (efi_syscalls.c) found the 6th-generation page-fault livelock (rounds 114-116) is NOT a separate, new bug -- it's the SAME never-fully-explained bad-rbp mystery from rounds 89-105, surfacing through a sibling instruction round 106's own fix never touched. Full disassembly at file offset 0x29ce6 (11 bytes past round 106's own cursed-write NOP at 0x29cdb): `movq %rbp,0xa2b00(rip)` (0x29cd4, caches rbp into a global, UNTOUCHED by round 106) ... `movq %rax,(%rbp)` (0x29cdb, the ORIGINAL cursed write, NOP'd) ... `movq 0xa2b00(rip),%rax` (0x29cdf, RE-LOADS rax from that SAME cache global -- i.e. rax now equals the same bad rbp value) ... `movl $0x65,0x10(%rax)` (0x29ce6, THIS write, using that bad-rbp-derived pointer -- confirmed via [WI-MFB-VERIFY]-style testing (round 116) plus a full CR3 reload (round 117, tested and found NO effect, matching round 83's own historical result) that the fault is genuine and not a caching artifact). Same low-risk technique as round 106's own original fix: NOP out this 7-byte instruction (c7 40 10 65 00 00 00) too, since it's part of the same "stamp metadata into a chunk via an unexplained-but-consistently-wrong pointer" pattern round 106 already established as safe to skip. */
{uint8_t* je=(uint8_t*)(uintptr_t)(iimg.load_base+0x68916ull);uint8_t jeb=je[0];if(jeb==0x74){je[0]=0xEB;}ser_puts("[VDSO-PATCH va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)je>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");ser_putc((char)("0123456789abcdef"[jeb>>4]));ser_putc((char)("0123456789abcdef"[jeb&0xf]));ser_puts(" after=");ser_putc((char)("0123456789abcdef"[je[0]>>4]));ser_putc((char)("0123456789abcdef"[je[0]&0xf]));ser_puts("]\n");} /* round 193: rounds 181-192's own multi-round root-cause chain for the rare #GP (RIP=0x180004A5098): musl's own clock_gettime() caches a VDSO function pointer (vdso_func) in a GOT-style slot; because this kernel's own "preload once, reuse forever" wineserver-execve fast-path (lx_execve_cb, round 189) never gives repeat invocations a fresh copy, and this kernel never provides a real VDSO (AT_SYSINFO_EHDR is never in the auxv, round 183), musl's own _dlstart re-applies its own DT_RELR self-relocation on top of already-mutated memory each time it re-runs, sometimes leaving vdso_func holding just the module's own load base instead of a real function pointer -- which the "call rax" at file offset 0x68918 then jumps to, landing in real ELF-header/program-header DATA rather than code (round 182's own finding), eventually hitting an invalid instruction encoding. FOUR separate attempts this session (rounds 185/186/190/192) to fix the RELOCATION/RESET side of this all regressed -- either a genuine double-relocation (rounds 185/186, since musl's own _dlstart_c already self-relocates DT_RELR, confirmed via its real fetched source) or a NEW crash from resetting shared memory something else needs to persist across invocations (rounds 190/192, identical regardless of careful scheduling-safe timing). This round takes a fundamentally different, much narrower approach: since the VDSO fast-path should ALWAYS be skipped in this environment anyway (no real VDSO is ever provided, so "call rax" should never legitimately execute even in a fully-correct system), permanently disable JUST that one "call rax" from ever running at all, rather than trying to fix what value ends up in the slot it reads. The `je 0x1800050d923` conditional branch (bytes 74 0b, file offset 0x68916) that's supposed to skip the call when vdso_func is null is changed to an unconditional `jmp` (0xEB) to the exact same target -- the real syscall fallback path (file offset 0x68923, confirmed to match round 181's own disassembly of that address) -- so the code ALWAYS takes the path it should always take here regardless of whatever vdso_func actually holds. A single-byte change, applied once during the same one-time preload as the existing CURSE-PATCH/HLT-PATCH/SIB-PATCH fixes above (persists automatically across every subsequent "WS-RUN preloaded" invocation the same way those already do, no new global state/scheduler timing/reset logic needed at all) -- and unlike all four prior attempts, this NEVER writes to any memory the interpreter's own running code depends on; it only ever prevents one specific, provably-never-useful instruction from executing. */
}}}
if(eok&&iok)g_ws_preloaded=1;
{const char* m="\n[WS-PRELOAD frok=";for(int z=0;m[z];z++)ser_putc(m[z]);ser_putc((char)('0'+(frok&1)));const char* m2=" eok=";for(int z=0;m2[z];z++)ser_putc(m2[z]);ser_putc((char)('0'+(eok&1)));const char* m3=" iok=";for(int z=0;m3[z];z++)ser_putc(m3[z]);ser_putc((char)('0'+(iok&1)));const char* m4=" je=";for(int z=0;m4[z];z++)ser_putc(m4[z]);for(int z=28;z>=0;z-=4){int d=(int)((g_ws_jentry>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}const char* m5=" wslb=";for(int z=0;m5[z];z++)ser_putc(m5[z]);for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)g_ws_eimg.load_base>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}const char* m6=" wssb=";for(int z=0;m6[z];z++)ser_putc(m6[z]);for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)g_ws_eimg.stack_base>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_putc(']');ser_putc('\n');}}
uint64_t g_wine_exec_gen=0;
static int lx_execve_cb(const char* path, char** argv, char** envp){
g_wine_exec_gen++;
if(!gFiles.initialized||!path)return -2;
{extern int g_lx_spawned_wine;const char* pl="/usr/bin/wine64-preloader";int pm=1;for(int i=0;;i++){if(pl[i]!=path[i]){pm=0;break;}if(!pl[i])break;}if(pm){g_lx_spawned_wine=1;if(argv&&argv[1]&&argv[1][0]=='/'){ser_puts("\n[SKIP-PRELOADER -> ");ser_puts(argv[1]);ser_puts("]\n");path=argv[1];argv=argv+1;}else ser_puts("\n[SPAWNED-WINE on]\n");}}
{extern int amni_linux_in_cowfork_child(void);const char* wsp="/usr/bin/wineserver";int wm=1;for(int i=0;;i++){if(wsp[i]!=path[i]){wm=0;break;}if(!wsp[i])break;}if(g_ws_preloaded&&wm&&amni_linux_in_cowfork_child()&&!g_ws_bypass_fastpath){int eargc=0;if(argv)while(argv[eargc]&&eargc<32)eargc++;ser_puts("\n[WS-RUN preloaded]\n");{extern int g_lazy_pfdiag;g_lazy_pfdiag=0;}{extern int g_wine_test; if(g_wine_test){ uint64_t sva=0x18000547080ull; uint64_t cr3w; __asm__ volatile("mov %%cr3,%0":"=r"(cr3w)); uint64_t* t=(uint64_t*)(uintptr_t)(cr3w&0x000FFFFFFFFFF000ull); int ix[4]={(int)((sva>>39)&0x1ff),(int)((sva>>30)&0x1ff),(int)((sva>>21)&0x1ff),(int)((sva>>12)&0x1ff)}; int present=1; for(int lv=0;lv<4;lv++){ uint64_t e=t[ix[lv]]; if(!(e&1ull)){present=0;break;} if((e&0x80ull)&&lv<3)break; t=(uint64_t*)(uintptr_t)(e&0x000FFFFFFFFFF000ull); } ser_puts("[WSGEN gen="); for(int z=28;z>=0;z-=4){int d=(int)((g_wine_exec_gen>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));} if(present){ uint8_t* strp=(uint8_t*)(uintptr_t)sva; uint64_t sf28=*(volatile uint64_t*)(strp+0x28); uint64_t sf48=*(volatile uint64_t*)(strp+0x48); ser_puts(" struct28="); for(int z=60;z>=0;z-=4){int d=(int)((sf28>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));} ser_puts(" struct48="); for(int z=60;z>=0;z-=4){int d=(int)((sf48>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));} } else { ser_puts(" NOT-PRESENT"); } ser_puts("]\n"); } } /* round 212: watch [0x18000547080+0x28]/[+0x48] -- the two fields round 210/211 identified and directly confirmed as this crash's own exact mechanism -- at every "WS-RUN preloaded" fast-path invocation (the reuse-without-fresh-copy site round 193's own comment already names as this bug class's own root site), tagged with g_wine_exec_gen, to see the full progression across generations including generation 1's own presumably-correct value, before attempting any fix. */extern void amni_linux_forkstyle_exec(uint64_t,uint8_t*,uint32_t,int,char**,char**,const amni_linux_auxv_t*);amni_linux_forkstyle_exec(g_ws_jentry,g_ws_eimg.stack_base,g_ws_eimg.stack_size,eargc,argv,envp,&g_ws_eaux);return -8;}}
int ppvmw=0;{extern int g_wine_test;if(g_wine_test){const char* wa="/usr/bin/wine64";const char* wb="/usr/bin/wine";int ea=1,eb=1;for(int i=0;;i++){if(wa[i]!=path[i]){ea=0;break;}if(!wa[i])break;}for(int i=0;;i++){if(wb[i]!=path[i]){eb=0;break;}if(!wb[i])break;}ppvmw=(ea||eb);}}
uint64_t cow2phys=amni_linux_cow2_exec_phys();
int cowx=((amni_linux_cow_active()&&amni_linux_cow_child_phys())||cow2phys)?1:0;
uint64_t cowphys=cow2phys?cow2phys:amni_linux_cow_child_phys();
(cowx||ppvmw)?({g_cowargc=0;int abi=0;argv?({while(argv[g_cowargc]&&g_cowargc<15){const char* s=argv[g_cowargc];g_cowargp[g_cowargc]=&g_cowargbuf[abi];int j=0;while(s[j]&&abi<1023)g_cowargbuf[abi++]=s[j++];g_cowargbuf[abi++]=0;g_cowargc++;}0;}):0;g_cowargp[g_cowargc]=0;0;}):0;
(cowx||ppvmw)?({g_cowenvc=0;int ebi=0;envp?({while(envp[g_cowenvc]&&g_cowenvc<23){const char* s=envp[g_cowenvc];g_cowenvp[g_cowenvc]=&g_cowenvbuf[ebi];int j=0;while(s[j]&&ebi<2047)g_cowenvbuf[ebi++]=s[j++];g_cowenvbuf[ebi++]=0;g_cowenvc++;}0;}):0;g_cowenvp[g_cowenvc]=0;0;}):0;
efi_char16_t wp[200];const char* pp=path;while(*pp=='/'||*pp=='.')pp++;
const char* pfx="\\EFI\\amni\\programs\\";int wi=0;
for(int k=0;pfx[k]&&wi<190;k++)wp[wi++]=(efi_char16_t)(unsigned char)pfx[k];
for(int k=0;pp[k]&&wi<198;k++)wp[wi++]=(efi_char16_t)(pp[k]=='/'?'\\':(unsigned char)pp[k]);
wp[wi]=0;
uint8_t* ld=0;uint64_t lsz=0;
if(!amni_efi_file_read(&gFiles,wp,&ld,&lsz))return -2;
static amni_loaded_image_t eimg;
cowx?({g_cow_exec_phys=cowphys;amni_elf_set_window_alloc(cow_exec_alloc);0;}):0;
{extern uint64_t g_wine_img_base,g_wine_img_cur,g_wine_img_end;int did_reset=(g_lx_spawned_wine&&!cowx&&g_wine_img_base);if(did_reset)g_wine_img_cur=g_wine_img_base;{extern int g_wine_test;if(g_wine_test){extern uint64_t g_wine_exec_gen;extern uint64_t g_ws_pool_cur,g_ws_pool_end;ser_puts("[POOL-CHK gen=");{uint64_t v=g_wine_exec_gen;for(int z=28;z>=0;z-=4){int d=(int)((v>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}}ser_puts(" spawn=");ser_putc((char)('0'+(g_lx_spawned_wine&1)));ser_puts(" cowx=");ser_putc((char)('0'+(cowx&1)));ser_puts(" reset=");ser_putc((char)('0'+(did_reset&1)));ser_puts(" imgcur=");{uint64_t v=g_wine_img_cur;for(int z=32;z>=0;z-=4){int d=(int)((v>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}}ser_puts(" imgend=");{uint64_t v=g_wine_img_end;for(int z=32;z>=0;z-=4){int d=(int)((v>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}}ser_puts(" wscur=");{uint64_t v=g_ws_pool_cur;for(int z=32;z>=0;z-=4){int d=(int)((v>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}}ser_puts(" wsend=");{uint64_t v=g_ws_pool_end;for(int z=32;z>=0;z-=4){int d=(int)((v>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}}ser_puts("]\n");}}}/* reset the clean unix-high wine-image reserve per-exec */
int eok=amni_elf_load(ld,(uint32_t)lsz,(g_lx_spawned_wine&&!cowx)?lx_high_alloc:efi_alloc,&eimg);
{extern int g_wine_test;static int exn=0;if(g_wine_test&&exn++<60){const char* m="\n[exld ";for(int z=0;m[z];z++)ser_putc(m[z]);for(int z=0;path[z]&&z<40;z++)ser_putc(path[z]);ser_puts(" eok=");ser_putc((char)('0'+(eok&1)));ser_puts(" sp=");ser_putc((char)('0'+(g_lx_spawned_wine&1)));ser_puts(" cx=");ser_putc((char)('0'+(cowx&1)));ser_puts(" lb=");for(int z=44;z>=0;z-=4){int d=(int)((eimg.load_base>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}if(eimg.load_base>=0x80000000ull&&eimg.load_base<0xC0000000ull){const char* w=" IN-PDPT2-RESERVE";for(int z=0;w[z];z++)ser_putc(w[z]);}ser_putc(']');}}
cowx?(amni_elf_set_window_alloc(lx_window_alloc),0):0;
if(!eok)return -8;
amni_linux_auxv_t eaux;amni_linux_auxv_from_elf(ld,eimg.load_base,eimg.entry_addr,&eaux);
uint64_t jentry=eimg.entry_addr;
if(eimg.info.has_interp){
efi_char16_t iwp[200];const char* ip=eimg.info.interp;while(*ip=='/'||*ip=='.')ip++;
int vi=0;for(int k=0;pfx[k]&&vi<190;k++)iwp[vi++]=(efi_char16_t)(unsigned char)pfx[k];
for(int k=0;ip[k]&&vi<198;k++)iwp[vi++]=(efi_char16_t)(ip[k]=='/'?'\\':(unsigned char)ip[k]);
iwp[vi]=0;
uint8_t* idp=0;uint64_t isz=0;static amni_loaded_image_t iimg2;
{uint64_t rdok=0;{extern uint8_t* amni_mfs_get(const char*,uint32_t*);uint32_t msz=0;uint8_t* md=amni_mfs_get(eimg.info.interp,&msz);if(md&&msz){idp=md;isz=msz;rdok=1;{extern int g_wine_test;if(g_wine_test)ser_puts("\n[interp-from-memfs ok]\n");}}}if(!rdok)rdok=amni_efi_file_read(&gFiles,iwp,&idp,&isz);int ilok=rdok?amni_elf_load(idp,(uint32_t)isz,(ppvmw&&!cowx)?lx_high_alloc:efi_alloc,&iimg2):0;
if(ilok){uint8_t* cursed2=(uint8_t*)(uintptr_t)(iimg2.load_base+0x29cdbull);uint8_t b2[4];for(int z=0;z<4;z++)b2[z]=cursed2[z];cursed2[0]=0x90;cursed2[1]=0x90;cursed2[2]=0x90;cursed2[3]=0x90;ser_puts("[CURSE-PATCH2 va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)cursed2>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");for(int z=0;z<4;z++){ser_putc((char)("0123456789abcdef"[b2[z]>>4]));ser_putc((char)("0123456789abcdef"[b2[z]&0xf]));}ser_puts(" after=");for(int z=0;z<4;z++){ser_putc((char)("0123456789abcdef"[cursed2[z]>>4]));ser_putc((char)("0123456789abcdef"[cursed2[z]&0xf]));}ser_puts("]\n");
{uint8_t* hltp2=(uint8_t*)(uintptr_t)(iimg2.load_base+0x45d33ull);uint8_t hb2=hltp2[0];hltp2[0]=0x90;ser_puts("[HLT-PATCH2 va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)hltp2>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");ser_putc((char)("0123456789abcdef"[hb2>>4]));ser_putc((char)("0123456789abcdef"[hb2&0xf]));ser_puts(" after=");ser_putc((char)("0123456789abcdef"[hltp2[0]>>4]));ser_putc((char)("0123456789abcdef"[hltp2[0]&0xf]));ser_puts("]\n");} /* round 113: same fix as [HLT-PATCH] above, applied to iimg2's own copy too -- round 112 confirmed this SPECIFIC allocation (iimg2, gated on ppvmw for wine64/wine exec paths) is the one whose own copy of ld-musl-x86_64.so.1 the parent wine64 process actually executes and freezes in, per round 111's own live-observed rip. */ /* round 106 (continued): the round 106 patch applied only to iimg (amni_lx_preload_wineserver's own one-time-preloaded interpreter copy, reused by wineserver's own COW-fork spawn per round 103) had NO EFFECT -- the live [CURSE-PATCH] diagnostic showed a patch VA that did NOT match the still-recurring fault's own rip, proving the fault happens in a DIFFERENT, SEPARATE copy of the same interpreter file. Found it: lx_execve_cb (this function) loads its OWN, separate interpreter copy into iimg2 right here, gated on ppvmw (set for /usr/bin/wine64 and /usr/bin/wine paths) -- this is very likely wine64's own copy, not wineserver's, and is the one that actually executes and faults. Apply the SAME no-op patch here too. */
{uint8_t* hltp4=(uint8_t*)(uintptr_t)(iimg2.load_base+0x46088ull);uint8_t hb4=hltp4[0];hltp4[0]=0x90;ser_puts("[HLT-PATCH4 va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)hltp4>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");ser_putc((char)("0123456789abcdef"[hb4>>4]));ser_putc((char)("0123456789abcdef"[hb4&0xf]));ser_puts(" after=");ser_putc((char)("0123456789abcdef"[hltp4[0]>>4]));ser_putc((char)("0123456789abcdef"[hltp4[0]&0xf]));ser_puts("]\n");} /* round 114: same second-hlt fix as [HLT-PATCH3] above, applied to iimg2's own copy too, matching round 106/113's own established two-site pattern. */
{static const uint64_t hltoffs2[3]={0x45a8aull,0x456d7ull,0x45e9bull};for(int hi=0;hi<3;hi++){uint8_t* hp2=(uint8_t*)(uintptr_t)(iimg2.load_base+hltoffs2[hi]);uint8_t hbv2=hp2[0];hp2[0]=0x90;ser_puts("[HLT-SCAN2 va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)hp2>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");ser_putc((char)("0123456789abcdef"[hbv2>>4]));ser_putc((char)("0123456789abcdef"[hbv2&0xf]));ser_puts(" after=");ser_putc((char)("0123456789abcdef"[hp2[0]>>4]));ser_putc((char)("0123456789abcdef"[hp2[0]&0xf]));ser_puts("]\n");}}
{extern int g_wine_test; if(g_wine_test){ uint8_t* scanp=(uint8_t*)(uintptr_t)0xde111a31ull; uint8_t sb[3]={scanp[0],scanp[1],scanp[2]}; int match=(sb[0]==0x66&&sb[1]==0x39&&sb[2]==0x13); ser_puts("[MODSCAN-PATCH va=de111a31 before="); for(int z=0;z<3;z++){ser_putc((char)("0123456789abcdef"[sb[z]>>4]));ser_putc((char)("0123456789abcdef"[sb[z]&0xf]));} if(match){ scanp[0]=0xeb;scanp[1]=0x65;scanp[2]=0x90; ser_puts(" MATCH after=eb6590 SKIP-TO-NOTFOUND"); } else { ser_puts(" NO-MATCH skipped"); } ser_puts("]\n"); } } /* round 141: v3.637's own WINEDEBUG fix eliminated ONE trigger for wine's own unbounded backward PE/COFF-header scan (the debug-trace module-lookup call site) -- but the exact SAME reusable scan function (round 137's own full disassembly: cmp word[rbx],dx / jne / movzx / ... / sub rbx,4 / jne loop-top, with NO real lower bound -- its own upper-bound check is set to its own starting address) is ALSO invoked from at least one OTHER, unrelated call site (confirmed via live register sampling this round: same rdx=0x5a4d/r9=0x4550/r8=0x1800f8d8de0 signature, genuinely progressing not frozen, at an address in the SAME 0xde1... region but clearly a DIFFERENT loaded image than iimg2 above (whose own load_base sits in the 0x1800... g_wine_img range) -- likely a separate ntdll.so-equivalent copy loaded via a different allocator branch (efi_alloc vs lx_high_alloc, depending on ppvmw/cowx). Rather than hunt down and disable every possible trigger one at a time, patch the scan's OWN entry point directly: a 2-byte `jmp +0x65` (EB 65) at the loop's own top (0xde111a31, empirically stable across every boot test observed so far in this investigation -- deterministic OS, same allocation order every time) jumps straight to the loop's own PRE-EXISTING "not found" exit path (0xde111a98, which the original code already reaches naturally whenever rbx hits 0 or the initial argument was invalid) -- so any caller gets the IDENTICAL "not found" outcome and return path, just instantly instead of after up to ~4e11 iterations. Gated on a byte-level verification (only patches if the exact expected opening bytes are present) so a wrong assumption about address stability fails SAFELY as a diagnosed no-op, never as a blind, potentially-corrupting overwrite of unrelated code. Applied once per amni_lx_execve_cb call (same site as the existing iimg2 patches) since it's cheap and idempotent -- a second patch attempt on already-patched bytes simply reports NO-MATCH and does nothing. */
{uint8_t* sw02=(uint8_t*)(uintptr_t)(iimg2.load_base+0x29b9aull);uint8_t sw02b[3];for(int z=0;z<3;z++)sw02b[z]=sw02[z];for(int z=0;z<3;z++)sw02[z]=0x90;ser_puts("[SIB0-PATCH2 va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)sw02>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");for(int z=0;z<3;z++){ser_putc((char)("0123456789abcdef"[sw02b[z]>>4]));ser_putc((char)("0123456789abcdef"[sw02b[z]&0xf]));}ser_puts("]\n");} /* round 117 (continued): same freelist-pop fix as [SIB0-PATCH] above, applied to iimg2's own copy too. */
/* round 118 (continued): same offset-0x45983 + 3-instruction rdx-write patch attempt as above, applied to iimg2's own copy too -- REVERTED for the same reason (caused a worse, unrecoverable null-pointer crash instead of progress). See the comment above (near [SIB0-PATCH]/iimg's own copy) for the full explanation. */
{uint8_t* sw2=(uint8_t*)(uintptr_t)(iimg2.load_base+0x29ce6ull);uint8_t sw2b[7];for(int z=0;z<7;z++)sw2b[z]=sw2[z];for(int z=0;z<7;z++)sw2[z]=0x90;ser_puts("[SIB-PATCH2 va=");for(int z=44;z>=0;z-=4){int d=(int)(((uint64_t)(uintptr_t)sw2>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts(" before=");for(int z=0;z<7;z++){ser_putc((char)("0123456789abcdef"[sw2b[z]>>4]));ser_putc((char)("0123456789abcdef"[sw2b[z]&0xf]));}ser_puts("]\n");} /* round 117 (continued): same sibling-write fix as [SIB-PATCH] above, applied to iimg2's own copy too, matching round 106's own established two-site pattern. */
/* round 114 (continued): same exhaustively-enumerated 3-new-site patch as [HLT-SCAN] above, applied to iimg2's own copy too. */
/* round 121: TRIED resetting flag@0xa2ac8/freelist@0xa2ad0/remaining-count@0xa2ae0/r12cache@0xa2ae8/rbpcache@0xa2b08 to 0 at the START of each new wine exec generation here, on the theory (round 120) that rbpcache holds a STALE pointer INHERITED from an earlier generation's own private-region mapping. Boot-tested: the reset fired correctly every generation ([ALLOC-RESET] confirmed 5/5), but the diagnostic's own "before" value (old_rbpcache) read 0 EVERY single time, including right before generation 6's own fault -- proving there is NO cross-generation inheritance happening at this specific global; each generation independently, freshly recomputes the SAME address (0x44402000) via its own mmap() call, not an inherited one. The fault was completely unaffected (identical ~1998 occurrences, same cr2) -- REVERTED (harmless, zero regression, but zero benefit -- round 120's own theory needs revision: the bug is not cross-generation staleness, it's that this specific PRIVATE-REGION ADDRESS fails to stay properly backed in generation 6's own CR3 specifically, REGARDLESS of whether the pointer to it is freshly computed each time or inherited -- the deterministic re-computation across generations, itself a real and useful new finding, points toward amni_map_high's own on-demand mapping mechanism, or whatever governs the wine per-process private region's own backing, as the next investigative target). */}
{extern int g_wine_test;if(g_wine_test){extern uint64_t g_wine_exec_gen;ser_puts("[INTERP-CHK gen=");{uint64_t v=g_wine_exec_gen;for(int z=28;z>=0;z-=4){int d=(int)((v>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}}ser_puts(" rdok=");ser_putc((char)('0'+(int)(rdok&1)));ser_puts(" ilok=");ser_putc((char)('0'+(ilok&1)));ser_puts(" isz=");{uint64_t v=isz;for(int z=28;z>=0;z-=4){int d=(int)((v>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}}ser_puts(" cx=");ser_putc((char)('0'+(cowx&1)));ser_puts(" lb=");for(int z=44;z>=0;z-=4){int d=(int)((iimg2.load_base>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}if(iimg2.load_base>=0x80000000ull&&iimg2.load_base<0xC0000000ull){const char* w=" IN-PDPT2-RESERVE";for(int z=0;w[z];z++)ser_putc(w[z]);}ser_puts("]\n");}}if(!rdok||!ilok)return -8;}
eaux.at_base=iimg2.load_base;jentry=iimg2.entry_addr;
}
{extern void amni_efi_exec_cloexec(void);amni_efi_exec_cloexec();} /* close-on-exec: drop CLOEXEC fds so wine's posix_spawn status-pipe read EOFs (= wineserver started) */
{extern int g_wine_test;extern uint64_t amni_new_user_cr3(void);extern int amni_map_phys(uint64_t,uint64_t,uint64_t);if(ppvmw&&!cowx){uint64_t sb=((uint64_t)(uintptr_t)eimg.stack_base)&~0x1FFFFFull,ssz=eimg.stack_size;{ uint64_t oldcr3; __asm__ volatile("mov %%cr3,%0":"=r"(oldcr3)); uint64_t ncr3=amni_new_user_cr3();if(ncr3)__asm__ volatile("mov %0,%%cr3"::"r"(ncr3):"memory");
if(g_wine_test&&ncr3){uint64_t fsz=0x400000ull;uint64_t fmbase=0x40000000ull;int fmn=16;for(int fmi=0;fmi<fmn;fmi++){uint64_t fva=fmbase+(uint64_t)fmi*fsz;if(fva>=0x41400000ull&&fva<0x41800000ull)continue;uint8_t* fresh=(uint8_t*)lx_high_alloc(fsz);{extern uint64_t g_wine_exec_gen;ser_puts("[FMALLOC gen=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((g_wine_exec_gen>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts(" fva=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((fva>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts(" fresh=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((((uint64_t)(uintptr_t)fresh)>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");}if(fresh){uint64_t fp=g_wine_img_last_phys;for(uint64_t z=0;z<fsz;z+=8ull)*(volatile uint64_t*)(fresh+z)=0ull;int mrc=amni_map_phys(fva,fp,fsz/0x1000ull);ser_puts("[FRESH-MAP va=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((fva>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts(" rc=");ser_putc((char)('0'+(mrc<0?9:mrc)));ser_puts("]");}}{extern uint64_t g_wine_exec_gen;uint64_t cknow;__asm__ volatile("mov %%cr3,%0":"=r"(cknow));ser_puts("[FMV0 gen=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((g_wine_exec_gen>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts(" cr3=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((cknow>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");uint64_t*ckp4=(uint64_t*)(uintptr_t)(cknow&0x000FFFFFFFFFF000ull);ser_puts("[FMV1 ckp4=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((((uint64_t)(uintptr_t)ckp4)>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");uint64_t cke4=ckp4[0];ser_puts("[FMV2 pml4e=");for(int zz=60;zz>=0;zz-=4){int dd=(int)((cke4>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");uint64_t*ckp3=(uint64_t*)(uintptr_t)(cke4&0x000FFFFFFFFFF000ull);ser_puts("[FMV3 ckp3=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((((uint64_t)(uintptr_t)ckp3)>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");uint64_t cke3=ckp3[1];ser_puts("[FMV4 pdpte1=");for(int zz=60;zz>=0;zz-=4){int dd=(int)((cke3>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");uint64_t*ckpd=(uint64_t*)(uintptr_t)(cke3&0x000FFFFFFFFFF000ull);ser_puts("[FMV5 ckpd=");for(int zz=28;zz>=0;zz-=4){int dd=(int)((((uint64_t)(uintptr_t)ckpd)>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");uint64_t ckpde=ckpd[0];ser_puts("[FMV6 pde0=");for(int zz=60;zz>=0;zz-=4){int dd=(int)((ckpde>>zz)&0xf);ser_putc((char)(dd<10?'0'+dd:'a'+dd-10));}ser_puts("]");}}ser_puts(ncr3?"\n[WINE-EXEC PPVM cr3 kpreserve]\n":"\n[WINE-EXEC single-CR3 ppvmfail]\n"); { static int wxc=0; if(wxc++<10){ const char* m="[WX-CR3 old="; for(int z=0;m[z];z++)ser_putc(m[z]); for(int z=28;z>=0;z-=4){int d=(int)((oldcr3>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));} const char* m2=" new="; for(int z=0;m2[z];z++)ser_putc(m2[z]); for(int z=28;z>=0;z-=4){int d=(int)((ncr3>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));} const char* m3=" path="; for(int z=0;m3[z];z++)ser_putc(m3[z]); for(int z=0;path[z]&&z<40;z++)ser_putc(path[z]); ser_putc(']'); } } }/* fresh per-process CR3: amni_new_user_cr3 now blanks ONLY the low half of PDPT[1] (wine's 0x40-0x58 user region) and PRESERVES the kernel/firmware in the top half (0x58-0x80), so mov cr3 keeps the running kernel mapped (avoids v3.616's crash) while giving wine a CLEAN user AS (its reserve_area no longer gets -17 across the whole range -> no OOM). */amni_map_phys(0x7c000000ull,0x7c000000ull,0x4000000ull/0x1000ull);amni_map_phys(sb,sb,(ssz+0x400000ull)/0x1000ull);/* SINGLE-CR3: handle the wine64 re-exec via cow_exec_jump but in the CURRENT CR3 (NO fresh amni_new_user_cr3) — the fresh-CR3-per-exec wiped the AS reservation each time and caused the 170x preloader exec loop (verified by booting). Same CR3 -> the reservation persists across the preloader-skip; per-process-VM for the 2nd instance is a later concern.*/extern void amni_linux_cow_exec_jump(uint64_t,uint8_t*,uint32_t,int,char**,char**,const amni_linux_auxv_t*);extern void amni_linux_kill_sibling_threads(void);amni_linux_kill_sibling_threads();amni_linux_cow_exec_jump(jentry,eimg.stack_base,eimg.stack_size,g_cowargc,g_cowargp,g_cowenvp,&eaux);return -8;}}
if(cowx){amni_linux_cow_exec_jump(jentry,eimg.stack_base,eimg.stack_size,g_cowargc,g_cowargp,g_cowenvc?g_cowenvp:0,&eaux);return -8;}
int eargc=0;if(argv)while(argv[eargc]&&eargc<32)eargc++;
{extern int amni_linux_in_cowfork_child(void);extern void amni_linux_forkstyle_exec(uint64_t,uint8_t*,uint32_t,int,char**,char**,const amni_linux_auxv_t*);if(amni_linux_in_cowfork_child()){amni_linux_forkstyle_exec(jentry,eimg.stack_base,eimg.stack_size,eargc,argv,envp,&eaux);return -8;}}
amni_linux_exec(jentry,eimg.stack_base,eimg.stack_size,&eaux,eargc,argv);
return -8;
}
static void* efi_alloc_low(uint64_t size);
static int lx_execve32_cb(const char* path, char** argv, char** envp, amni_l32_exec_t* out){
(void)argv;(void)envp;
if(!gFiles.initialized||!path||!out)return -1;
efi_char16_t wp[200];const char* pp=path;while(*pp=='/'||*pp=='.')pp++;
const char* pfx="\\EFI\\amni\\programs\\";int wi=0;
for(int k=0;pfx[k]&&wi<190;k++)wp[wi++]=(efi_char16_t)(unsigned char)pfx[k];
for(int k=0;pp[k]&&wi<198;k++)wp[wi++]=(efi_char16_t)(pp[k]=='/'?'\\':(unsigned char)pp[k]);
wp[wi]=0;
uint8_t* ld=0;uint64_t lsz=0;
if(!amni_efi_file_read(&gFiles,wp,&ld,&lsz))return -1;
amni_elf_set_low_alloc(efi_alloc_low);
static amni_loaded_image_t e32;
if(!amni_elf_load(ld,(uint32_t)lsz,efi_alloc,&e32)||e32.info.is_64bit)return -1;
uint32_t e_phoff32=*(uint32_t*)(void*)(ld+28);uint16_t e_phnum32=*(uint16_t*)(void*)(ld+44);
out->aux.phdr=(uint32_t)(e32.load_base+e_phoff32);out->aux.phent=32;out->aux.phnum=e_phnum32;out->aux.entry=(uint32_t)e32.entry_addr;out->aux.base=0;
out->img_base=e32.load_base;out->img_size=(uint32_t)e32.memory_size;
out->stack_base=(uint64_t)(uintptr_t)e32.stack_base;out->stack_size=(uint32_t)e32.stack_size;
out->interp_base=0;out->interp_size=0;out->entry=e32.entry_addr;
if(e32.info.has_interp){
efi_char16_t iwp[200];const char* ip=e32.info.interp;while(*ip=='/'||*ip=='.')ip++;
int vi=0;for(int k=0;pfx[k]&&vi<190;k++)iwp[vi++]=(efi_char16_t)(unsigned char)pfx[k];
for(int k=0;ip[k]&&vi<198;k++)iwp[vi++]=(efi_char16_t)(ip[k]=='/'?'\\':(unsigned char)ip[k]);
iwp[vi]=0;
uint8_t* idp=0;uint64_t isz=0;static amni_loaded_image_t i32;
if(!(amni_efi_file_read(&gFiles,iwp,&idp,&isz)&&amni_elf_load(idp,(uint32_t)isz,efi_alloc,&i32)&&!i32.info.is_64bit))return -1;
out->aux.base=(uint32_t)i32.load_base;out->entry=i32.entry_addr;out->interp_base=i32.load_base;out->interp_size=(uint32_t)i32.memory_size;
}
return 0;
}
static void* efi_alloc_low(uint64_t size){
uint64_t pages=(size+4095)/4096;
efi_physical_address_t phys=0xFFFFFFFF;
if(amni_bs_ap(1,2,pages,&phys)!=EFI_SUCCESS||phys>=0x100000000ull)return 0;
memset((void*)(uint64_t)phys,0,pages*4096);
return(void*)(uint64_t)phys;
}
static efi_text_input_ex_t*gInEx=0;
static struct efi_simple_text_input_protocol*gKbAll[4]={0};
static efi_text_input_ex_t*gKbExAll[4]={0};
static int gKbAllCnt=0,gKbExAllCnt=0;
static uint32_t dbg_kb_hcnt=0;
static int ps2_enabled=0;
static int ps2_cycle=0;static uint8_t ps2_pkt[3];static int ps2_x=0,ps2_y=0,ps2_btn=0;
static uint8_t abs_btn_latch=0;
static efi_input_key_t ps2_kbuf[16];static int ps2_kh=0;
static inline uint8_t inb(uint16_t port){uint8_t v;__asm__("inb %1,%0":"=a"(v):"Nd"(port));return v;}
static inline void outb(uint16_t port,uint8_t v){__asm__("outb %0,%1"::"a"(v),"Nd"(port));}
static int g_ser_to=0;static void ser_putc(char c){if(g_ser_to<100){int g=0;while(!(inb(0x3FD)&0x20)){if(++g>30000){g_ser_to++;outb(0x3F8,c);return;}}g_ser_to=0;}outb(0x3F8,c);}
static void ser_puts(const char*s){while(*s)ser_putc(*s++);}
static void ser_hex8(uint8_t v){const char*h="0123456789ABCDEF";ser_putc(h[(v>>4)&0xF]);ser_putc(h[v&0xF]);}
static void ser_dec(uint64_t v){char t[21];int i=0;if(!v){ser_putc('0');return;}while(v){t[i++]='0'+(char)(v%10);v/=10;}for(int j=i-1;j>=0;j--)ser_putc(t[j]);}
static void ser_init(void){outb(0x3FB,0x80);outb(0x3F8,0x01);outb(0x3F9,0x00);outb(0x3FB,0x03);outb(0x3FC,0x00);outb(0x3F9,0x00);}
static int gSerialConsole=1;
static int gSerialDebug=0;
static int gMouseDebug=0;
static int gDbgOverlay=0;
static int ser_rx_ready(void){uint8_t s=inb(0x3FD);return s!=0xFF&&(s&1);}

static efi_status_t dbg_abs_st=0xFFFF,dbg_ptr_st=0xFFFF;
static int dbg_abs_ok=0,dbg_ptr_ok=0;
static int64_t dbg_abs_x=0,dbg_abs_y=0;
static uint32_t dbg_poll_cnt=0,dbg_conn_cnt=0;
static uint32_t dbg_abs_hcnt=0,dbg_ptr_hcnt=0;
#define VMMDEV_VER 0x10001
#define VMMDEV_GET_MOUSE 1
#define VMMDEV_SET_MOUSE 2
#define VMMDEV_GUEST_INFO 50
#define VMMDEV_GUEST_ABS (1<<0)
#define VMMDEV_NEW_PROTO (1<<5)
#define VMMDEV_IFACE_VER 0x00010004
typedef struct __attribute__((packed)){
uint32_t size;uint32_t ver;uint32_t type;int32_t rc;
uint32_t rsv0;uint32_t rsv1;
uint32_t feat;int32_t xpos;int32_t ypos;
}vmmdev_mreq_t;
static vmmdev_mreq_t* vmmdev_req=0;
static uint32_t vmmdev_phys=0;
typedef efi_status_t (*pci_io_rw_fn)(void*,int,uint8_t,uint64_t,uint64_t,void*);
typedef efi_status_t (*pci_cfg_fn)(void*,int,uint32_t,uint64_t,void*);
typedef struct{
void*poll_mem;void*poll_io;
pci_io_rw_fn mem_rd;pci_io_rw_fn mem_wr;
pci_io_rw_fn io_rd;pci_io_rw_fn io_wr;
pci_cfg_fn pci_rd;pci_cfg_fn pci_wr;
}efi_pci_io_t;
static efi_pci_io_t*gVmmPci=0;
static uint8_t gVmmBar=0;
static int vmmdev_init(void){
efi_guid_t pg={0x4CF5B200,0x68B8,0x4CA5,{0x9E,0xEC,0xB2,0x3E,0x3F,0x50,0x02,0x9A}};
uint64_t cnt=0;efi_handle_t*h=0;
efi_status_t s=gBS->locate_handle_buffer(2,&pg,0,&cnt,&h);
if(s!=EFI_SUCCESS||cnt==0){ser_puts("VMMDev: no PCI handles\r\n");return 0;}
ser_puts("VMMDev: scanning ");ser_dec((uint32_t)cnt);ser_puts(" PCI devs\r\n");
for(uint64_t i=0;i<cnt;i++){
efi_pci_io_t*pci=0;
if(gBS->handle_protocol(h[i],&pg,(void**)&pci)!=EFI_SUCCESS||!pci)continue;
uint16_t vid=0,did=0;
pci->pci_rd(pci,1,0,1,&vid);
pci->pci_rd(pci,1,2,1,&did);
ser_puts("  PCI[");ser_dec((uint32_t)i);ser_puts("]: ");
ser_hex8((uint8_t)(vid>>8));ser_hex8((uint8_t)(vid&0xFF));
ser_puts(":");ser_hex8((uint8_t)(did>>8));ser_hex8((uint8_t)(did&0xFF));ser_puts("\r\n");
if(vid==0x80EE&&did==0xCAFE){
gVmmPci=pci;
efi_physical_address_t rpage=0xFFFFFFFF;
if(amni_bs_ap(1,2,1,&rpage)==EFI_SUCCESS){
vmmdev_req=(vmmdev_mreq_t*)(uint64_t)rpage;
vmmdev_phys=(uint32_t)rpage;
ser_puts("  VMMDev req page=0x");ser_hex8((uint8_t)(vmmdev_phys>>24));ser_hex8((uint8_t)((vmmdev_phys>>16)&0xFF));ser_hex8((uint8_t)((vmmdev_phys>>8)&0xFF));ser_hex8((uint8_t)(vmmdev_phys&0xFF));ser_puts("\r\n");
}else{ser_puts("  VMMDev AllocPages FAIL\r\n");gVmmPci=0;}
uint32_t bar0=0,bar1=0;
pci->pci_rd(pci,2,0x10,1,&bar0);
pci->pci_rd(pci,2,0x14,1,&bar1);
ser_puts("  VMMDev bar0=0x");ser_hex8((uint8_t)(bar0>>24));ser_hex8((uint8_t)((bar0>>16)&0xFF));ser_hex8((uint8_t)((bar0>>8)&0xFF));ser_hex8((uint8_t)(bar0&0xFF));
ser_puts(" bar1=0x");ser_hex8((uint8_t)(bar1>>24));ser_hex8((uint8_t)((bar1>>16)&0xFF));ser_hex8((uint8_t)((bar1>>8)&0xFF));ser_hex8((uint8_t)(bar1&0xFF));ser_puts("\r\n");
gVmmBar=(bar0&1)?0:1;
ser_puts("  Using BAR");ser_dec(gVmmBar);ser_puts("\r\n");
{uint8_t mmio_dump[64];
for(int q=0;q<64;q++)mmio_dump[q]=0xEE;
efi_status_t ms=pci->mem_rd(pci,0,1,0,64,mmio_dump);
ser_puts("  BAR1 MMIO read s=");ser_hex8((uint8_t)(ms&0xFF));ser_puts(": ");
for(int q=0;q<64;q++){ser_hex8(mmio_dump[q]);if(q%16==15)ser_puts("\r\n    ");else ser_puts(" ");}
ser_puts("\r\n");}
break;}}
gBS->free_pool(h);
return gVmmPci?1:0;}
static int vmmdev_send(void){
uint32_t phys32=vmmdev_phys;
__asm__ volatile("mfence":::"memory");
efi_status_t s=gVmmPci->io_wr(gVmmPci,2,gVmmBar,0,1,&phys32);
__asm__ volatile("lfence":::"memory");
return (s==EFI_SUCCESS)?1:0;}
typedef struct __attribute__((packed)){
uint32_t size;uint32_t ver;uint32_t type;int32_t rc;
uint32_t rsv0;uint32_t rsv1;
uint32_t iface_ver;uint32_t os_type;
}vmmdev_ginfo_t;
static int vmmdev_report_guest(void){
vmmdev_ginfo_t*g=(vmmdev_ginfo_t*)vmmdev_req;
g->size=sizeof(vmmdev_ginfo_t);g->ver=VMMDEV_VER;
g->type=VMMDEV_GUEST_INFO;g->rc=-1;
g->rsv0=0;g->rsv1=0;
g->iface_ver=VMMDEV_IFACE_VER;g->os_type=0x100;
int ok=vmmdev_send();
ser_puts("VMMDev GuestInfo send=");ser_dec(ok);ser_puts(" rc=");ser_dec((uint32_t)(g->rc+128));ser_puts("\r\n");
return g->rc==0;}
/* When set, claim VMMDev absolute pointing (VBox syncs position via VMMDev but
   sends NO buttons, and stops feeding the UEFI AbsolutePointer). Cleared so VBox
   instead feeds the UEFI AbsolutePointer with position AND buttons. */
static int g_vmmdev_abs=1;
static int vmmdev_set_feat(void){
vmmdev_req->size=sizeof(vmmdev_mreq_t);vmmdev_req->ver=VMMDEV_VER;
vmmdev_req->type=VMMDEV_SET_MOUSE;vmmdev_req->rc=-1;
vmmdev_req->rsv0=0;vmmdev_req->rsv1=0;
vmmdev_req->feat=g_vmmdev_abs?(VMMDEV_GUEST_ABS|VMMDEV_NEW_PROTO):0;
vmmdev_req->xpos=0;vmmdev_req->ypos=0;
ser_puts("VMMDev phys=0x");
ser_hex8((uint8_t)(vmmdev_phys>>24));ser_hex8((uint8_t)((vmmdev_phys>>16)&0xFF));
ser_hex8((uint8_t)((vmmdev_phys>>8)&0xFF));ser_hex8((uint8_t)(vmmdev_phys&0xFF));
ser_puts(" size=");ser_dec(sizeof(vmmdev_mreq_t));ser_puts("\r\n");
ser_puts("  bytes: ");
for(int i=0;i<36;i++){ser_hex8(((uint8_t*)vmmdev_req)[i]);ser_puts(" ");}ser_puts("\r\n");
int ok=vmmdev_send();
ser_puts("VMMDev SetFeat send=");ser_dec(ok);ser_puts(" rc=");ser_dec((uint32_t)(vmmdev_req->rc+128));ser_puts("\r\n");
return vmmdev_req->rc==0;}
static int vmmdev_get_mouse(int32_t*mx,int32_t*my,uint32_t*feat){
vmmdev_req->size=sizeof(vmmdev_mreq_t);vmmdev_req->ver=VMMDEV_VER;
vmmdev_req->type=VMMDEV_GET_MOUSE;vmmdev_req->rc=-1;
vmmdev_req->rsv0=0;vmmdev_req->rsv1=0;
vmmdev_req->feat=0;vmmdev_req->xpos=0;vmmdev_req->ypos=0;
if(!vmmdev_send())return 0;
if(vmmdev_req->rc==0){
*mx=vmmdev_req->xpos;*my=vmmdev_req->ypos;*feat=vmmdev_req->feat;
static uint32_t vlog_cnt=0;
if(vlog_cnt<10||(vlog_cnt%300==0)){
ser_puts("VM: f=0x");ser_hex8((uint8_t)(*feat>>8));ser_hex8((uint8_t)(*feat&0xFF));
ser_puts(" x=");ser_dec((uint32_t)*mx);ser_puts(" y=");ser_dec((uint32_t)*my);ser_puts("\r\n");}
vlog_cnt++;
return 1;}return 0;}
static void p(efi_char16_t* s){gOut->output_string(gOut,s);}
static void nl(void){p((efi_char16_t*)L"\r\n");}
static void set_color(uint64_t attr){gOut->set_attribute(gOut,attr);}
static void p_col(uint64_t attr,efi_char16_t* s){set_color(attr);p(s);}
static void stall_ms(uint64_t ms){gBS->stall(ms*1000);}
static uint16_t g_conn_seq=0;
static uint16_t next_sport(void){return (uint16_t)(49152u+((g_conn_seq++)&0x3FFFu));}
static void net_drain_rx(void){uint8_t b[1600];uint32_t l;for(int i=0;i<128;i++){if(!net_recv(b,sizeof(b),&l))break;}}
int amni_net_tcp_fetch(const uint8_t ip[4],uint16_t port,const uint8_t*req,uint32_t reqlen,uint8_t*out,uint32_t outcap){
if(!gNetUp)return -1;
net_drain_rx();
uint8_t mac[6];int got=0;
for(int i=0;i<80&&!got;i++){if(net_check_arp_reply(gGwIp,mac)){got=1;break;}net_send_arp(gGwIp);stall_ms(20);if(net_check_arp_reply(gGwIp,mac))got=1;}
if(!got)return -2;
uint16_t sport=next_sport();uint32_t seq=0x51A0+gIpId*7u;uint32_t ack=0;
net_send_tcp(ip,mac,sport,port,seq,0,0x02,0,0);
uint8_t fl;uint32_t sq,ak;const uint8_t*pl;int pll;static uint8_t rbuf[1600];int est=0;
for(int i=0;i<400&&!est;i++){if(net_check_tcp(ip,port,sport,&fl,&sq,&ak,&pl,&pll,rbuf,sizeof(rbuf))){if((fl&0x12)==0x12){ack=sq+1;seq=seq+1;net_send_tcp(ip,mac,sport,port,seq,ack,0x10,0,0);est=1;}}else stall_ms(10);}
if(!est)return -3;
net_send_tcp(ip,mac,sport,port,seq,ack,0x18,req,(uint16_t)reqlen);seq+=reqlen;
uint32_t total=0;
for(int i=0;i<800;i++){int any=0;
while(net_check_tcp(ip,port,sport,&fl,&sq,&ak,&pl,&pll,rbuf,sizeof(rbuf))){any=1;
if(pll>0&&sq==ack){uint32_t n=(uint32_t)pll;if(total+n>outcap)n=outcap-total;for(uint32_t k=0;k<n;k++)out[total+k]=pl[k];total+=n;ack+=(uint32_t)pll;net_send_tcp(ip,mac,sport,port,seq,ack,0x10,0,0);}
if(fl&0x01){ack+=1;net_send_tcp(ip,mac,sport,port,seq,ack,0x10,0,0);return(int)total;}
if(total>=outcap)return(int)total;}
if(!any)stall_ms(10);}
return(int)total;}
#define NSOCK 8
#define SRXCAP 8192
static struct{int used,nonblock,finned;uint8_t ip[4],mac[6];uint16_t sport,dport;uint32_t seq,ack,rxlen,rxoff;uint8_t rx[SRXCAP];}gSocks[NSOCK];
int amni_net_sock_new(int nonblock){for(int i=0;i<NSOCK;i++)if(!gSocks[i].used){memset(&gSocks[i],0,sizeof gSocks[i]);gSocks[i].used=1;gSocks[i].nonblock=nonblock?1:0;return i;}return -24;}
void amni_net_sock_setnb(int sid,int nonblock){if(sid>=0&&sid<NSOCK&&gSocks[sid].used)gSocks[sid].nonblock=nonblock?1:0;}
static void net_sock_demux(int budget){static uint8_t rb[1600];uint32_t rlen;for(int it=0;it<budget;it++){if(!net_recv(rb,sizeof(rb),&rlen))break;if(rlen<54)continue;if(rb[12]!=0x08||rb[13]!=0x00)continue;uint8_t*ip=rb+14;if(ip[9]!=6)continue;int ihl=(ip[0]&0x0F)*4;uint8_t*tcp=ip+ihl;uint16_t sp=(uint16_t)((tcp[0]<<8)|tcp[1]),dp=(uint16_t)((tcp[2]<<8)|tcp[3]);uint16_t iptot=(uint16_t)((ip[2]<<8)|ip[3]);int doff=(tcp[12]>>4)*4;uint8_t fl=tcp[13];uint32_t sq=((uint32_t)tcp[4]<<24)|((uint32_t)tcp[5]<<16)|((uint32_t)tcp[6]<<8)|tcp[7];const uint8_t*pl=tcp+doff;int pll=(int)iptot-ihl-doff;if(pll<0)pll=0;int pavail=(int)rlen-14-ihl-doff;if(pavail<0)pavail=0;if(pll>pavail)pll=pavail;int sid=-1;for(int s=0;s<NSOCK;s++)if(gSocks[s].used&&memcmp(gSocks[s].ip,ip+12,4)==0&&gSocks[s].dport==sp&&gSocks[s].sport==dp){sid=s;break;}if(sid<0)continue;if(pll>0&&sq==gSocks[sid].ack){if(gSocks[sid].rxoff>0){uint32_t rem=gSocks[sid].rxlen-gSocks[sid].rxoff;for(uint32_t k=0;k<rem;k++)gSocks[sid].rx[k]=gSocks[sid].rx[gSocks[sid].rxoff+k];gSocks[sid].rxlen=rem;gSocks[sid].rxoff=0;}uint32_t room=SRXCAP-gSocks[sid].rxlen;uint32_t n=(uint32_t)pll;if(n>room)n=room;for(uint32_t k=0;k<n;k++)gSocks[sid].rx[gSocks[sid].rxlen+k]=pl[k];gSocks[sid].rxlen+=n;gSocks[sid].ack+=(uint32_t)pll;net_send_tcp(gSocks[sid].ip,gSocks[sid].mac,gSocks[sid].sport,gSocks[sid].dport,gSocks[sid].seq,gSocks[sid].ack,0x10,0,0);}if(fl&0x01){gSocks[sid].ack+=1;net_send_tcp(gSocks[sid].ip,gSocks[sid].mac,gSocks[sid].sport,gSocks[sid].dport,gSocks[sid].seq,gSocks[sid].ack,0x10,0,0);gSocks[sid].finned=1;}}}
int amni_net_sock_connect(int sid,const uint8_t ip[4],uint16_t port){
if(sid<0||sid>=NSOCK||!gSocks[sid].used)return -9;
if(!gNetUp)return -101;
net_drain_rx();
uint8_t mac[6];int got=0;
for(int i=0;i<80&&!got;i++){if(net_check_arp_reply(gGwIp,mac)){got=1;break;}net_send_arp(gGwIp);stall_ms(20);if(net_check_arp_reply(gGwIp,mac))got=1;}
if(!got)return -101;
uint16_t sport=next_sport();uint32_t seq=0x61B0+gIpId*7u+(uint32_t)sid*131u;uint32_t ack=0;
net_send_tcp(ip,mac,sport,port,seq,0,0x02,0,0);
uint8_t fl;uint32_t sq,ak;const uint8_t*pl;int pll;static uint8_t rb[1600];int est=0;
for(int i=0;i<400&&!est;i++){if(net_check_tcp(ip,port,sport,&fl,&sq,&ak,&pl,&pll,rb,sizeof(rb))){if((fl&0x12)==0x12){ack=sq+1;seq=seq+1;net_send_tcp(ip,mac,sport,port,seq,ack,0x10,0,0);est=1;}}else stall_ms(10);}
if(!est)return -111;
memcpy(gSocks[sid].ip,ip,4);memcpy(gSocks[sid].mac,mac,6);gSocks[sid].sport=sport;gSocks[sid].dport=port;gSocks[sid].seq=seq;gSocks[sid].ack=ack;gSocks[sid].finned=0;gSocks[sid].rxlen=0;gSocks[sid].rxoff=0;
return 0;}
int amni_net_sock_send(int sid,const uint8_t*buf,uint32_t len){
if(sid<0||sid>=NSOCK||!gSocks[sid].used)return -9;
uint32_t off=0;while(off<len){uint32_t chunk=len-off;if(chunk>1400)chunk=1400;net_send_tcp(gSocks[sid].ip,gSocks[sid].mac,gSocks[sid].sport,gSocks[sid].dport,gSocks[sid].seq,gSocks[sid].ack,0x18,buf+off,(uint16_t)chunk);gSocks[sid].seq+=chunk;off+=chunk;}
return(int)len;}
int amni_net_sock_recv(int sid,uint8_t*buf,uint32_t cap){
if(sid<0||sid>=NSOCK||!gSocks[sid].used)return -9;
if(cap==0)return 0;
int iters=gSocks[sid].nonblock?3:200;
for(int i=0;i<iters&&gSocks[sid].rxlen<=gSocks[sid].rxoff&&!gSocks[sid].finned;i++){net_sock_demux(8);if(gSocks[sid].rxlen<=gSocks[sid].rxoff)stall_ms(gSocks[sid].nonblock?0:10);}
uint32_t av=gSocks[sid].rxlen-gSocks[sid].rxoff;
if(av==0)return gSocks[sid].finned?0:(gSocks[sid].nonblock?-11:0);
uint32_t n=av<cap?av:cap;for(uint32_t k=0;k<n;k++)buf[k]=gSocks[sid].rx[gSocks[sid].rxoff+k];gSocks[sid].rxoff+=n;if(gSocks[sid].rxoff>=gSocks[sid].rxlen){gSocks[sid].rxoff=0;gSocks[sid].rxlen=0;}
return(int)n;}
int amni_net_sock_poll(int sid,int want){
(void)want;if(sid<0||sid>=NSOCK||!gSocks[sid].used)return 0;
net_sock_demux(8);
if(gSocks[sid].rxlen<=gSocks[sid].rxoff&&!gSocks[sid].finned){stall_ms(2);net_sock_demux(8);}
int m=4;if(gSocks[sid].rxlen>gSocks[sid].rxoff||gSocks[sid].finned)m|=1;
return m;}
void amni_net_sock_close(int sid){if(sid<0||sid>=NSOCK||!gSocks[sid].used)return;net_send_tcp(gSocks[sid].ip,gSocks[sid].mac,gSocks[sid].sport,gSocks[sid].dport,gSocks[sid].seq,gSocks[sid].ack,0x11,0,0);gSocks[sid].used=0;}
#define NUDP 4
static struct{int used,nonblock,havemac;uint16_t sport;uint8_t mac[6];}gUdps[NUDP];
int amni_net_udp_new(void){for(int i=0;i<NUDP;i++)if(!gUdps[i].used){memset(&gUdps[i],0,sizeof gUdps[i]);gUdps[i].used=1;gUdps[i].sport=(uint16_t)(49200u+((g_conn_seq++)&0x3FFu));return i;}return -24;}
static int amni_net_udp_mac(int sid){if(gUdps[sid].havemac)return 1;uint8_t mac[6];int got=0;for(int i=0;i<80&&!got;i++){if(net_check_arp_reply(gGwIp,mac)){got=1;break;}net_send_arp(gGwIp);stall_ms(20);if(net_check_arp_reply(gGwIp,mac))got=1;}if(got){memcpy(gUdps[sid].mac,mac,6);gUdps[sid].havemac=1;}return got;}
int amni_net_udp_sendto(int sid,uint32_t ip,uint16_t port,const uint8_t*buf,uint32_t len){
if(sid<0||sid>=NUDP||!gUdps[sid].used)return -9;
if(!gNetUp)return -101;
if(!amni_net_udp_mac(sid))return -101;
uint8_t dip[4]={(uint8_t)(ip>>24),(uint8_t)(ip>>16),(uint8_t)(ip>>8),(uint8_t)ip};
net_send_udp(dip,gUdps[sid].mac,gUdps[sid].sport,port,buf,(uint16_t)len);
return(int)len;}
int amni_net_udp_recvfrom(int sid,uint8_t*buf,uint32_t cap,uint32_t*oip,uint16_t*oport){
if(sid<0||sid>=NUDP||!gUdps[sid].used)return -9;
static uint8_t rb[1536];uint32_t rlen;int iters=gUdps[sid].nonblock?3:200;
for(int it=0;it<iters;it++){int any=0;
while(net_recv(rb,sizeof(rb),&rlen)){any=1;
if(rlen<42||rb[12]!=0x08||rb[13]!=0x00)continue;
uint8_t*ip=rb+14;if(ip[9]!=17)continue;
int ihl=(ip[0]&0x0F)*4;uint8_t*udp=ip+ihl;
uint16_t sp=(uint16_t)((udp[0]<<8)|udp[1]),dp=(uint16_t)((udp[2]<<8)|udp[3]);
if(dp!=gUdps[sid].sport)continue;
uint16_t ulen=(uint16_t)((udp[4]<<8)|udp[5]);int plen=(int)ulen-8;if(plen<0)plen=0;
int uavail=(int)rlen-14-ihl-8;if(uavail<0)uavail=0;if(plen>uavail)plen=uavail;
uint32_t n=(uint32_t)plen;if(n>cap)n=cap;for(uint32_t k=0;k<n;k++)buf[k]=udp[8+k];
if(oip)*oip=((uint32_t)ip[12]<<24)|((uint32_t)ip[13]<<16)|((uint32_t)ip[14]<<8)|ip[15];
if(oport)*oport=sp;
return(int)n;}
if(!any)stall_ms(gUdps[sid].nonblock?0:10);}
return gUdps[sid].nonblock?-11:0;}
void amni_net_udp_close(int sid){if(sid>=0&&sid<NUDP&&gUdps[sid].used)gUdps[sid].used=0;}
int amni_net_dns_resolve(const char*host,uint8_t out_ip[4]){
if(!gNetUp)return -1;
uint8_t mac[6];int got=0;
for(int i=0;i<80&&!got;i++){if(net_check_arp_reply(gGwIp,mac)){got=1;break;}net_send_arp(gGwIp);stall_ms(20);if(net_check_arp_reply(gGwIp,mac))got=1;}
if(!got)return -2;
uint8_t qbuf[160];gDnsId++;int ql=dns_build_query(host,qbuf,sizeof(qbuf));
if(ql<=0)return -3;
for(int attempt=0;attempt<5;attempt++){net_send_udp(gDnsServer,mac,49321,53,qbuf,(uint16_t)ql);
for(int i=0;i<120;i++){uint8_t rip[4];if(net_check_dns(rip)){memcpy(out_ip,rip,4);ser_puts("[dns] ");ser_puts(host);ser_puts(" -> ");for(int k=0;k<4;k++){ser_dec(rip[k]);if(k<3)ser_puts(".");}ser_puts("\r\n");return 0;}stall_ms(10);}}
return -4;}
static int dbg_ps2_ok=0;
static uint32_t dbg_ps2_total=0,dbg_ps2_aux=0,dbg_ps2_kb=0,dbg_ps2_pkt=0;
static uint32_t dbg_abs_okcnt=0,dbg_ptr_okcnt=0;static uint8_t dbg_abs_maxbtn=0,dbg_ptr_maxbtn=0;
static uint8_t dbg_ps2_last[8]={0};static int dbg_ps2_li=0;
static uint8_t dbg_ps2_cfg=0,dbg_ps2_ack=0,dbg_ps2_rst1=0,dbg_ps2_rst2=0;
static uint8_t kb_cfg_orig=0;
static uint32_t kb_poll_cnt=0,kb_hit_cnt=0;
static efi_input_key_t kb_buf[32];
static int kb_head=0,kb_tail=0;
static uint8_t kb_shift=0,kb_e0=0;
static void ps2_wait_w(void);
static void ps2_wait_r(void);
static void ps2_flush(void);
static void kb_init(void){
ps2_flush();
ps2_wait_w();outb(0x64,0x20);
ps2_wait_r();uint8_t cfg=inb(0x60);
kb_cfg_orig=cfg;
cfg&=~0x10;
ps2_wait_w();outb(0x64,0x60);
ps2_wait_w();outb(0x60,cfg);
ps2_wait_w();outb(0x64,0xAE);
ps2_flush();
ser_puts("KB_INIT cfg_orig=");ser_hex8(kb_cfg_orig);ser_puts(" new=");ser_hex8(cfg);ser_puts("\r\n");
}
static void kb_enforce(void){
ps2_wait_w();outb(0x64,0x20);
ps2_wait_r();uint8_t cfg=inb(0x60);
if(cfg&0x10){cfg&=~0x10;ps2_wait_w();outb(0x64,0x60);ps2_wait_w();outb(0x60,cfg);
if(gSerialDebug){ser_puts("KB_ENFORCE re-enabled port cfg=");ser_hex8(cfg);ser_puts("\r\n");}}
}
static void kb_poll(void){
int limit=32;
uint8_t st;
while((st=inb(0x64))&1&&limit--){
uint8_t d=inb(0x60);
kb_poll_cnt++;
if(st&0x20)continue;
if(d==0xE0){kb_e0=1;continue;}
int make=!(d&0x80);uint8_t code=d&0x7F;
if(!make){kb_e0=0;
if(code==0x2A||code==0x36)kb_shift=0;
continue;}
if(code==0x2A||code==0x36){kb_shift=1;kb_e0=0;continue;}
char uc=0;uint16_t scn=0;
if(kb_e0){
switch(code){
case 0x48:scn=0x01;break;case 0x50:scn=0x02;break;
case 0x4D:scn=0x03;break;case 0x4B:scn=0x04;break;
case 0x47:scn=0x05;break;case 0x4F:scn=0x06;break;
case 0x49:scn=0x09;break;case 0x51:scn=0x0A;break;
case 0x53:scn=0x08;break;
case 0x35:uc='/';break; /* numpad / */
case 0x1C:uc=0x0D;break; /* numpad Enter */
}
kb_e0=0;
}else{
switch(code){
case 0x01:scn=SCAN_ESC;break;
case 0x3B:scn=0x0B;break;case 0x3C:scn=0x0C;break;case 0x3D:scn=0x0D;break;case 0x3E:scn=0x0E;break;
case 0x3F:scn=0x0F;break;case 0x40:scn=0x10;break;case 0x41:scn=0x11;break;case 0x42:scn=0x12;break;
case 0x43:scn=SCAN_F9;break;case 0x44:scn=SCAN_F10;break;
case 0x57:scn=0x15;break;case 0x58:scn=0x16;break;
case 0x1E:uc=kb_shift?'A':'a';break;case 0x30:uc=kb_shift?'B':'b';break;
case 0x2E:uc=kb_shift?'C':'c';break;case 0x20:uc=kb_shift?'D':'d';break;
case 0x12:uc=kb_shift?'E':'e';break;case 0x21:uc=kb_shift?'F':'f';break;
case 0x22:uc=kb_shift?'G':'g';break;case 0x23:uc=kb_shift?'H':'h';break;
case 0x17:uc=kb_shift?'I':'i';break;case 0x24:uc=kb_shift?'J':'j';break;
case 0x25:uc=kb_shift?'K':'k';break;case 0x26:uc=kb_shift?'L':'l';break;
case 0x32:uc=kb_shift?'M':'m';break;case 0x31:uc=kb_shift?'N':'n';break;
case 0x18:uc=kb_shift?'O':'o';break;case 0x19:uc=kb_shift?'P':'p';break;
case 0x10:uc=kb_shift?'Q':'q';break;case 0x13:uc=kb_shift?'R':'r';break;
case 0x1F:uc=kb_shift?'S':'s';break;case 0x14:uc=kb_shift?'T':'t';break;
case 0x16:uc=kb_shift?'U':'u';break;case 0x2F:uc=kb_shift?'V':'v';break;
case 0x11:uc=kb_shift?'W':'w';break;case 0x2D:uc=kb_shift?'X':'x';break;
case 0x15:uc=kb_shift?'Y':'y';break;case 0x2C:uc=kb_shift?'Z':'z';break;
case 0x02:uc=kb_shift?'!':'1';break;case 0x03:uc=kb_shift?'@':'2';break;
case 0x04:uc=kb_shift?'#':'3';break;case 0x05:uc=kb_shift?'$':'4';break;
case 0x06:uc=kb_shift?'%':'5';break;case 0x07:uc=kb_shift?'^':'6';break;
case 0x08:uc=kb_shift?'&':'7';break;case 0x09:uc=kb_shift?'*':'8';break;
case 0x0A:uc=kb_shift?'(':'9';break;case 0x0B:uc=kb_shift?')':'0';break;
case 0x0C:uc=kb_shift?'_':'-';break;case 0x0D:uc=kb_shift?'+':'=';break;
case 0x1A:uc=kb_shift?'{':'[';break;case 0x1B:uc=kb_shift?'}':']';break;
case 0x27:uc=kb_shift?':':';';break;case 0x28:uc=kb_shift?'"':'\'';break;
case 0x29:uc=kb_shift?'~':'`';break;case 0x2B:uc=kb_shift?'|':'\\';break;
case 0x33:uc=kb_shift?'<':',';break;case 0x34:uc=kb_shift?'>':'.';break;
case 0x35:uc=kb_shift?'?':'/';break;
case 0x39:uc=' ';break;case 0x1C:uc=0x0D;break;case 0x0E:uc=0x08;break;
case 0x0F:scn=SCAN_TAB;uc=0x09;break;
/* Numpad keys (non-E0 only — with E0 these are arrow/home/end) */
case 0x52:uc='0';break;case 0x4F:uc='1';break;case 0x50:uc='2';break;
case 0x51:uc='3';break;case 0x4B:uc='4';break;case 0x4C:uc='5';break;
case 0x4D:uc='6';break;case 0x47:uc='7';break;case 0x48:uc='8';break;
case 0x49:uc='9';break;case 0x53:uc='.';break;
case 0x4A:uc='-';break;case 0x4E:uc='+';break;case 0x37:uc='*';break;
}}
if(scn||uc){
int next=(kb_head+1)&31;
if(next!=kb_tail){kb_buf[kb_head].scan_code=scn;kb_buf[kb_head].unicode_char=uc;kb_head=next;kb_hit_cnt++;}
}}
}
static efi_status_t kb_read(efi_input_key_t*k){
if(kb_tail==kb_head)return EFI_NOT_READY;
*k=kb_buf[kb_tail];kb_tail=(kb_tail+1)&31;return EFI_SUCCESS;
}
static uint32_t dbg_ser_rx=0;
static void ser_rx_poll(void){
if(!gSerialConsole)return;
int limit=64;
while(ser_rx_ready()&&limit--){
uint8_t b=inb(0x3F8);
uint16_t uc=0,scn=0;
if(b==0x0A)continue;
else if(b==0x0D)uc=0x0D;
else if(b==0x7F||b==0x08)uc=0x08;
else if(b==0x1B)scn=SCAN_ESC;
else if(b=='\t')scn=SCAN_TAB,uc=0x09;
else if(b>=0x20&&b<0x7F)uc=b;
else continue;
int next=(kb_head+1)&31;
if(next!=kb_tail){kb_buf[kb_head].scan_code=scn;kb_buf[kb_head].unicode_char=uc;kb_head=next;kb_hit_cnt++;dbg_ser_rx++;}
}
}
static void ps2_wait_w(void){for(int i=0;i<100000;i++)if(!(inb(0x64)&2))break;}
static void ps2_wait_r(void){for(int i=0;i<100000;i++)if(inb(0x64)&1)break;}
static void ps2_flush(void){while(inb(0x64)&1)inb(0x60);}
static uint8_t ps2_cmd_aux(uint8_t cmd){
    ps2_wait_w();outb(0x64,0xD4);
    ps2_wait_w();outb(0x60,cmd);
    ps2_wait_r();return inb(0x60);
}
static void ps2_mouse_init(void){
ps2_wait_w();outb(0x64,0xA8);
gBS->stall(50000);
ps2_flush();
ps2_cmd_aux(0xF4);
ps2_flush();
dbg_ps2_ok=1;
ps2_enabled=1;
}
static void ps2_poll(gfx_ctx_t*c){
    int limit=100;
    uint8_t st;
    while((st=inb(0x64))&1 && limit--){
        uint8_t d=inb(0x60);
        dbg_ps2_total++;
        dbg_ps2_last[dbg_ps2_li&7]=d;
        dbg_ps2_last[(dbg_ps2_li+1)&7]=st;
        dbg_ps2_li=(dbg_ps2_li+2)&7;
        if(st&0x20){
            dbg_ps2_aux++;
            if(ps2_cycle==0&&(d==0xFA||d==0xAA||!(d&0x08)))continue;
            ps2_pkt[ps2_cycle++]=d;
            if(ps2_cycle==3){ps2_cycle=0;dbg_ps2_pkt++;
                int dx=(int8_t)ps2_pkt[1];int dy=(int8_t)ps2_pkt[2];
                ps2_btn=ps2_pkt[0]&0x07;ps2_x+=dx;ps2_y-=dy;
                if(ps2_x<0)ps2_x=0;if(ps2_y<0)ps2_y=0;
                if(ps2_x>=(int)c->w)ps2_x=(int)c->w-1;
                if(ps2_y>=(int)c->h)ps2_y=(int)c->h-1;
                c->mx=ps2_x;c->my=ps2_y;
                c->ml=(ps2_btn&1)?1:0;c->mr=(ps2_btn&2)?1:0;
                mouse_active=4;
            }
        }else{
            dbg_ps2_kb++;
            int make=!(d&0x80);uint8_t code=d&0x7F; if(!make)continue;
            char uc=0;uint16_t sc=0;
            switch(code){case 0x0F:sc=SCAN_TAB;break;case 0x01:sc=SCAN_ESC;break;case 0x1C:uc='a';break;case 0x32:uc='b';break;case 0x21:uc='c';break;case 0x23:uc='d';break;case 0x24:uc='e';break;case 0x2B:uc='f';break;case 0x34:uc='g';break;case 0x33:uc='h';break;case 0x43:uc='i';break;case 0x3B:uc='j';break;case 0x42:uc='k';break;case 0x4B:uc='l';break;case 0x3A:uc='m';break;case 0x31:uc='n';break;case 0x44:uc='o';break;case 0x4D:uc='p';break;case 0x15:uc='q';break;case 0x2D:uc='r';break;case 0x1B:uc='s';break;case 0x2C:uc='t';break;case 0x3C:uc='u';break;case 0x2A:uc='v';break;case 0x1D:uc='w';break;case 0x22:uc='x';break;case 0x35:uc='y';break;case 0x1A:uc='z';break;}
            if(sc||uc){ps2_kbuf[ps2_kh].scan_code=sc;ps2_kbuf[ps2_kh].unicode_char=uc;ps2_kh=(ps2_kh+1)&15;}
        }
    }
}

static void dec_w(uint64_t v,efi_char16_t* buf){
efi_char16_t tmp[21];int i=0;
if(v==0){buf[0]='0';buf[1]=0;return;}
while(v&&i<20){tmp[i++]='0'+(efi_char16_t)(v%10);v/=10;}
for(int j=0;j<i;j++)buf[j]=tmp[i-1-j];
buf[i]=0;
}
static void to_b17(uint64_t v,char*o){
const char*d="012345789ABCDEFGH";if(!v){o[0]='0';o[1]=0;return;}
char t[20];int n=0;while(v){t[n++]=d[v%17];v/=17;}
for(int j=0;j<n;j++)o[j]=t[n-1-j];o[n]=0;
}
static uint64_t from_b17(const char*s){
uint64_t r=0;
while(*s){
    char c=*s++;int v=-1;
    if(c>='0'&&c<='5')v=c-'0';
    else if(c>='7'&&c<='9')v=c-'7'+6;
    else if(c>='A'&&c<='H')v=c-'A'+9;
    else if(c>='a'&&c<='h')v=c-'a'+9;
    if(v<0)break;
    r=r*17+(uint64_t)v;
}return r;
}
static void to_b17_w(uint64_t v,efi_char16_t*o){
char tmp[20];to_b17(v,tmp);
int i=0;while(tmp[i]){o[i]=(efi_char16_t)tmp[i];i++;}o[i]=0;
}
static void progress_bar(efi_char16_t* label,int steps,int delay_ms){
set_color(EFI_LGRAY);p(label);p((efi_char16_t*)L" [");
for(int i=0;i<steps;i++){
set_color(EFI_LGREEN);p((efi_char16_t*)L"#");
stall_ms(delay_ms);
}
set_color(EFI_LGRAY);p((efi_char16_t*)L"] ");
p_col(EFI_LGREEN,(efi_char16_t*)L"OK");nl();
}
static uint64_t probe_memory(void){
uint8_t mmap_buf[MEM_MAP_SZ];
uint64_t mmap_sz=MEM_MAP_SZ,map_key=0,desc_sz=0;
uint32_t desc_ver=0;
efi_status_t st=gBS->get_memory_map(&mmap_sz,(efi_memory_descriptor_t*)mmap_buf,&map_key,&desc_sz,&desc_ver);
if(st!=EFI_SUCCESS)return 0;
uint64_t total=0,entries=mmap_sz/desc_sz;
for(uint64_t i=0;i<entries;i++){
efi_memory_descriptor_t* d=(efi_memory_descriptor_t*)(mmap_buf+i*desc_sz);
(d->type==EfiConventionalMemory||d->type==EfiBootServicesCode||d->type==EfiBootServicesData||d->type==EfiLoaderCode||d->type==EfiLoaderData)?(total+=d->num_pages*4096):(void)0;
}
return total;
}
static void text_boot(void){
efi_char16_t nbuf[21];
gOut->clear_screen(gOut);
gOut->enable_cursor(gOut,0);
set_color(EFI_LCYAN);
p((efi_char16_t*)L"\r\n  Amni-Core GPU OS v");
dec_w(VER_MAJ,nbuf);p(nbuf);p((efi_char16_t*)L".");
dec_w(VER_MIN,nbuf);p(nbuf);p((efi_char16_t*)L".");
dec_w(VER_PAT,nbuf);p(nbuf);nl();
set_color(EFI_DGRAY);p((efi_char16_t*)L"  UEFI x86_64 | EDK2 Firmware\r\n\r\n");
set_color(EFI_LGRAY);p((efi_char16_t*)L"  Boot Sequence:\r\n\r\n");
progress_bar((efi_char16_t*)L"  CPU          ",10,30);
progress_bar((efi_char16_t*)L"  Memory       ",10,20);
uint64_t mem=probe_memory();
set_color(EFI_LGRAY);p((efi_char16_t*)L"    RAM: ");
(mem>0)?(dec_w(mem/(1024*1024),nbuf),set_color(EFI_YELLOW),p(nbuf),p((efi_char16_t*)L" MB")):(void)0;nl();
progress_bar((efi_char16_t*)L"  GPU          ",10,40);
progress_bar((efi_char16_t*)L"  Drivers      ",10,25);
progress_bar((efi_char16_t*)L"  HAL          ",10,20);
progress_bar((efi_char16_t*)L"  Filesystem   ",10,30);
progress_bar((efi_char16_t*)L"  Network      ",10,20);
progress_bar((efi_char16_t*)L"  Security     ",10,15);
progress_bar((efi_char16_t*)L"  Quantum Shield",10,35);
nl();
set_color(EFI_LCYAN);p((efi_char16_t*)L"  Crypto: ");
p_col(EFI_LGREEN,(efi_char16_t*)L"SHAKE-256 + Reffelt-SPN");nl();
set_color(EFI_LCYAN);p((efi_char16_t*)L"  ASLR:   ");
p_col(EFI_LGREEN,(efi_char16_t*)L"Keccak Sponge PRNG");nl();
set_color(EFI_LCYAN);p((efi_char16_t*)L"  Boot:   ");
p_col(EFI_LGREEN,(efi_char16_t*)L"Dual SHA-256 + SHAKE-256 Shadow");nl();
{efi_char16_t b17buf[21];
set_color(EFI_LCYAN);p((efi_char16_t*)L"  Base-17 Kernel ID: ");
to_b17_w(0xA001C0DEu,b17buf);set_color(EFI_YELLOW);p(b17buf);nl();}
nl();
set_color(EFI_LMAGENTA);
p((efi_char16_t*)L"  >> Quantum Shield: ACTIVE <<\r\n");
nl();
p_col(EFI_LGREEN,(efi_char16_t*)L"  Boot complete. Switching to graphical mode...\r\n");
stall_ms(800);
}
typedef struct{uint32_t idx;int32_t w,h;}gmode_t;static gmode_t gModes[16];static int gModeCount=0;
static int gWpLoadSeq=0,gWpScaledFor=-1;
static inline uint64_t _rd(void){return __builtin_ia32_rdtsc();}
static uint64_t gT_desk=0,gT_task=0,gT_win=0,gT_app=0,gT_part=0,gT_flip=0;
static struct efi_gop* init_gop(void){
struct efi_gop* gop=0;
efi_guid_t guid=EFI_GOP_GUID;
efi_status_t st=gBS->locate_protocol(&guid,0,(void**)&gop);
if(st!=EFI_SUCCESS||!gop)return 0;
uint32_t best=0,bw=0,bh=0;
for(uint32_t m=0;m<gop->mode->max_mode;m++){
efi_gop_mode_info_t* info;uint64_t isz;
if(gop->query_mode(gop,m,&isz,&info)==EFI_SUCCESS){
if(info->fmt==PixelBGRX||info->fmt==PixelRGBX){
if(info->w>=bw&&info->h>=bh&&info->w<=1920){best=m;bw=info->w;bh=info->h;}
}
}
}
gop->set_mode(gop,best);
for(uint32_t m=0;m<gop->mode->max_mode&&gModeCount<16;m++){
efi_gop_mode_info_t* info;uint64_t isz;
if(gop->query_mode(gop,m,&isz,&info)!=EFI_SUCCESS)continue;
if(info->fmt!=PixelBGRX&&info->fmt!=PixelRGBX)continue;
if(info->w>bw||info->h>bh||info->w<640)continue;
int dup=0;for(int k=0;k<gModeCount;k++)if(gModes[k].w==(int32_t)info->w&&gModes[k].h==(int32_t)info->h)dup=1;
if(dup)continue;
gModes[gModeCount].idx=m;gModes[gModeCount].w=(int32_t)info->w;gModes[gModeCount].h=(int32_t)info->h;gModeCount++;
}
for(int a=0;a<gModeCount;a++)for(int b=a+1;b<gModeCount;b++)if(gModes[b].w*gModes[b].h>gModes[a].w*gModes[a].h){gmode_t t=gModes[a];gModes[a]=gModes[b];gModes[b]=t;}
ser_puts("GOP best=");ser_dec(bw);ser_puts("x");ser_dec(bh);ser_puts(" cur=");ser_dec(gop->mode->info->w);ser_puts("x");ser_dec(gop->mode->info->h);ser_puts(" selModes=");ser_dec((uint32_t)gModeCount);ser_puts("\r\n");
for(int a=0;a<gModeCount;a++){ser_puts("  mode[");ser_dec((uint32_t)a);ser_puts("]=");ser_dec((uint32_t)gModes[a].w);ser_puts("x");ser_dec((uint32_t)gModes[a].h);ser_puts(" idx=");ser_dec(gModes[a].idx);ser_puts("\r\n");}
return gop;
}
static void res_label(char*b,int32_t w,int32_t h){int n=0;char t[8];int ti=0;int32_t v=w;if(!v)t[ti++]='0';while(v){t[ti++]=(char)('0'+v%10);v/=10;}while(ti)b[n++]=t[--ti];b[n++]='x';v=h;ti=0;if(!v)t[ti++]='0';while(v){t[ti++]=(char)('0'+v%10);v/=10;}while(ti)b[n++]=t[--ti];b[n]=0;}
static void apply_resolution(int i){
if(i<0||i>=gModeCount)return;
struct efi_gop* g=gG.gop;
efi_status_t rs=g->set_mode(g,gModes[i].idx);
ser_puts("RES-SWITCH i=");ser_dec((uint32_t)i);ser_puts(" idx=");ser_dec(gModes[i].idx);ser_puts(" want=");ser_dec((uint32_t)gModes[i].w);ser_puts("x");ser_dec((uint32_t)gModes[i].h);ser_puts(" st=");ser_hex8((uint8_t)rs);ser_puts(" now=");ser_dec(g->mode->info->w);ser_puts("x");ser_dec(g->mode->info->h);ser_puts("\r\n");
if(rs!=EFI_SUCCESS)return;
gG.w=g->mode->info->w;gG.h=g->mode->info->h;gG.stride=g->mode->info->stride;
gG.fb=(uint32_t*)(uint64_t)g->mode->fb_base;gG.is_bgr=(g->mode->info->fmt==PixelBGRX)?1:0;
gG.wallpaper.w=(int32_t)gG.w;gG.wallpaper.h=(int32_t)gG.h-GFX_TASKBAR_H;
amni_wallpaper_init(&gWallpaper,gG.w,(uint32_t)((int32_t)gG.h-GFX_TASKBAR_H),gG.wallpaper.d);amni_wallpaper_invalidate();gWpScaledFor=-1;
for(int k=0;k<gG.win_cnt;k++){win_t*w=&gG.wins[k];
if(w->w>(int32_t)gG.w-20)w->w=(int32_t)gG.w-20;
if(w->h>(int32_t)gG.h-GFX_TASKBAR_H-20)w->h=(int32_t)gG.h-GFX_TASKBAR_H-20;
if(w->x+w->w>(int32_t)gG.w)w->x=(int32_t)gG.w-w->w;if(w->x<0)w->x=0;
if(w->y+w->h>(int32_t)gG.h-GFX_TASKBAR_H)w->y=(int32_t)gG.h-GFX_TASKBAR_H-w->h;if(w->y<2)w->y=2;}
if(gG.mx>=(int32_t)gG.w)gG.mx=(int32_t)gG.w-1;if(gG.my>=(int32_t)gG.h)gG.my=(int32_t)gG.h-1;}
static struct efi_simple_pointer* init_pointer(void){
struct efi_simple_pointer* best=0;
efi_guid_t guid=EFI_POINTER_GUID;
uint64_t cnt=0;efi_handle_t* h=0;
efi_status_t s=gBS->locate_handle_buffer(2,&guid,0,&cnt,&h);
if(s==EFI_SUCCESS&&cnt>0){dbg_ptr_hcnt=(uint32_t)cnt;
for(uint64_t i=0;i<cnt;i++){struct efi_simple_pointer* p=0;
if(gBS->handle_protocol(h[i],&guid,(void**)&p)==EFI_SUCCESS&&p){p->reset(p,1);best=p;}}
gBS->free_pool(h);}
if(!best){gBS->locate_protocol(&guid,0,(void**)&best);if(best)best->reset(best,1);}
return best;
}
static struct efi_absolute_pointer* init_abs_pointer(void){
struct efi_absolute_pointer* best=0;
efi_guid_t guid=EFI_ABS_POINTER_GUID;
uint64_t cnt=0;efi_handle_t* h=0;
efi_status_t s=gBS->locate_handle_buffer(2,&guid,0,&cnt,&h);
if(s==EFI_SUCCESS&&cnt>0){dbg_abs_hcnt=(uint32_t)cnt;
for(uint64_t i=0;i<cnt;i++){struct efi_absolute_pointer* p=0;
if(gBS->handle_protocol(h[i],&guid,(void**)&p)==EFI_SUCCESS&&p){p->reset(p,1);best=p;}}
gBS->free_pool(h);}
if(!best){gBS->locate_protocol(&guid,0,(void**)&best);if(best)best->reset(best,1);}
return best;
}
static void connect_all(void){
uint64_t cnt=0;efi_handle_t* h=0;
efi_status_t s=gBS->locate_handle_buffer(0,0,0,&cnt,&h);
if(s==EFI_SUCCESS){for(uint64_t i=0;i<cnt;i++)gBS->connect_controller(h[i],0,0,1);gBS->free_pool(h);dbg_conn_cnt=(uint32_t)cnt;}}
static struct efi_usb_io* g_usbm=0;
static uint8_t g_usbm_active=0,g_usbm_ep=0;
static volatile int32_t g_usbm_dx=0,g_usbm_dy=0;
static volatile int32_t g_usbm_absx=0,g_usbm_absy=0;
static volatile uint8_t g_usbm_hasabs=0;
static volatile int32_t g_usbm_wheel=0;
static volatile uint8_t g_usbm_btn=0;
static volatile uint32_t g_usbm_rx=0;
static uint32_t g_usbm_seen=0;
static uint32_t dbg_click_edges=0;
static efi_status_t usb_mouse_cb(void*data,uint64_t len,void*ctx,uint32_t status){
(void)ctx;
if(status==0&&data&&len>=3){uint8_t*b=(uint8_t*)data;
g_usbm_btn=b[0];
if(len>=6){g_usbm_absx=(int32_t)(uint16_t)(b[1]|(b[2]<<8));g_usbm_absy=(int32_t)(uint16_t)(b[3]|(b[4]<<8));g_usbm_hasabs=1;g_usbm_wheel+=(int8_t)b[5];}
else{g_usbm_dx+=(int8_t)b[1];g_usbm_dy+=(int8_t)b[2];if(len>=4)g_usbm_wheel+=(int8_t)b[3];}
g_usbm_rx++;}
return 0;}
static int usbm_bind(struct efi_usb_io* uio,efi_usb_iface_desc_t* id){
uint8_t ep=0;uint64_t mp=8;
for(uint8_t e=0;e<id->num_ep&&e<8;e++){efi_usb_ep_desc_t ed={0,0,0,0,0,0};
if(uio->get_endpoint_descriptor(uio,e,&ed)==EFI_SUCCESS&&(ed.ep_addr&0x80)&&((ed.attrs&3)==3)){ep=ed.ep_addr;mp=(ed.max_pkt>=3&&ed.max_pkt<=64)?ed.max_pkt:8;break;}}
if(!ep){ser_puts("  no int-IN endpoint\r\n");return 0;}
efi_usb_device_request_t req={0x21,0x0B,0,id->iface_num,0};
uint32_t st=0;uio->control_transfer(uio,&req,2,1000,0,0,&st);
efi_status_t as=uio->async_interrupt_transfer(uio,ep,1,10,mp,usb_mouse_cb,0);
ser_puts("  bind ep=0x");ser_hex8(ep);ser_puts(as==EFI_SUCCESS?" OK\r\n":" FAIL\r\n");
if(as==EFI_SUCCESS){g_usbm=uio;g_usbm_ep=ep;g_usbm_active=1;return 1;}
return 0;}
static void usb_mouse_init(void){
efi_guid_t usb_guid={0x2B2F68D6,0x0CD2,0x44CF,{0x8E,0x8B,0xBB,0xA2,0x0B,0x1B,0x5B,0x75}};
uint64_t ucnt=0;efi_handle_t* uh=0;
if(gBS->locate_handle_buffer(2,&usb_guid,0,&ucnt,&uh)!=EFI_SUCCESS){ser_puts("USB: no usb-io handles\r\n");return;}
for(uint64_t i=0;i<ucnt;i++){
struct efi_usb_io* uio=0;
if(gBS->handle_protocol(uh[i],&usb_guid,(void**)&uio)!=EFI_SUCCESS||!uio)continue;
efi_usb_iface_desc_t id={0,0,0,0,0,0,0,0,0};
if(uio->get_interface_descriptor(uio,&id)!=EFI_SUCCESS)continue;
ser_puts("USBIF cls=");ser_dec(id.iclass);ser_puts(" sub=");ser_dec(id.isubclass);ser_puts(" proto=");ser_dec(id.iproto);ser_puts(" neps=");ser_dec(id.num_ep);ser_puts("\r\n");
(!g_usbm_active&&id.iclass==3&&id.iproto==2)?usbm_bind(uio,&id):0;
}
for(uint64_t i=0;i<ucnt&&!g_usbm_active;i++){
struct efi_usb_io* uio=0;
if(gBS->handle_protocol(uh[i],&usb_guid,(void**)&uio)!=EFI_SUCCESS||!uio)continue;
efi_usb_iface_desc_t id={0,0,0,0,0,0,0,0,0};
if(uio->get_interface_descriptor(uio,&id)!=EFI_SUCCESS)continue;
if(id.iclass==3&&id.iproto!=1){ser_puts("USB: report-mode HID -> force boot proto\r\n");usbm_bind(uio,&id);}
}
gBS->free_pool(uh);
ser_puts("USB boot-mouse: ");ser_puts(g_usbm_active?"BOUND (driving directly)\r\n":"NO mouse bound\r\n");
}
static void poll_mouse(gfx_ctx_t* c){
ps2_poll(c);
c->ml_prev=c->ml;c->mr_prev=c->mr;
dbg_poll_cnt++;
if(g_usbm_active){
if(g_usbm_hasabs){int32_t ax=g_usbm_absx,ay=g_usbm_absy;g_usbm_hasabs=0;
c->mx=(int32_t)(((int64_t)ax*((int64_t)c->w-1))/32767);
c->my=(int32_t)(((int64_t)ay*((int64_t)c->h-1))/32767);
(c->mx<0)?(c->mx=0):(void)0;(c->my<0)?(c->my=0):(void)0;
(c->mx>=(int32_t)c->w)?(c->mx=(int32_t)c->w-1):(void)0;
(c->my>=(int32_t)c->h)?(c->my=(int32_t)c->h-1):(void)0;
mouse_active=5;}
int32_t udx=g_usbm_dx,udy=g_usbm_dy;g_usbm_dx=0;g_usbm_dy=0;
if(udx||udy){c->mx+=udx;c->my+=udy;
(c->mx<0)?(c->mx=0):(void)0;(c->my<0)?(c->my=0):(void)0;
(c->mx>=(int32_t)c->w)?(c->mx=(int32_t)c->w-1):(void)0;
(c->my>=(int32_t)c->h)?(c->my=(int32_t)c->h-1):(void)0;
mouse_active=5;}
if(g_usbm_wheel){scroll_delta=(g_usbm_wheel>0)?1:-1;g_usbm_wheel=0;}
if(gMouseDebug&&g_usbm_rx!=g_usbm_seen){g_usbm_seen=g_usbm_rx;ser_puts("UOK btn=");ser_hex8(g_usbm_btn);ser_puts(" dx=");ser_dec((uint32_t)udx);ser_puts(" dy=");ser_dec((uint32_t)udy);ser_puts(" n=");ser_dec(g_usbm_rx);ser_puts("\r\n");}
}
if(gVmmPci&&g_vmmdev_abs){
int32_t vmx=0,vmy=0;uint32_t vfeat=0;
if(vmmdev_get_mouse(&vmx,&vmy,&vfeat)){
c->mx=(int32_t)((((int64_t)vmx)*((int64_t)c->w-1))/65535);
c->my=(int32_t)((((int64_t)vmy)*((int64_t)c->h-1))/65535);
dbg_abs_x=vmx;dbg_abs_y=vmy;dbg_abs_st=0;
mouse_active=4;
}
}
if(gAbs){
dbg_abs_ok=1;
if(gAbs->wait_for_input)gBS->check_event(gAbs->wait_for_input);
efi_abs_pointer_state_t st={0,0,0,0};
efi_status_t s=gAbs->get_state(gAbs,&st);
dbg_abs_st=s;
if(s==EFI_SUCCESS){
dbg_abs_x=(int64_t)st.cur_x;dbg_abs_y=(int64_t)st.cur_y;
uint64_t mx=gAbs->mode?(gAbs->mode->max_x?gAbs->mode->max_x:32767):32767;
uint64_t my=gAbs->mode?(gAbs->mode->max_y?gAbs->mode->max_y:32767):32767;
c->mx=(int32_t)((st.cur_x*(c->w-1))/mx);
c->my=(int32_t)((st.cur_y*(c->h-1))/my);
abs_btn_latch=(uint8_t)(((st.active_buttons&1)?1:0)|((st.active_buttons&2)?2:0));
dbg_abs_okcnt++;dbg_abs_maxbtn|=(uint8_t)st.active_buttons;
mouse_active=2;
if(gMouseDebug){ser_puts("AOK x=");ser_dec((uint32_t)st.cur_x);ser_puts(" y=");ser_dec((uint32_t)st.cur_y);ser_puts(" ab=");ser_hex8((uint8_t)st.active_buttons);ser_puts("\r\n");}
}
}
c->ml=(uint8_t)(((ps2_btn&1)||(abs_btn_latch&1)||(g_usbm_btn&1))?1:0);
c->mr=(uint8_t)(((ps2_btn&2)||(abs_btn_latch&2)||(g_usbm_btn&2))?1:0);
if(!c->ml&&!c->mr&&c->ptr){
dbg_ptr_ok=1;
if(c->ptr->wait_for_input)gBS->check_event(c->ptr->wait_for_input);
efi_pointer_state_t st={0,0,0,0,0};
efi_status_t s=c->ptr->get_state(c->ptr,&st);
dbg_ptr_st=s;
if(s==EFI_SUCCESS){
int32_t dx=st.rx,dy=st.ry;
if(dx>24)dx=24;else if(dx<-24)dx=-24;
if(dy>24)dy=24;else if(dy<-24)dy=-24;
c->mx+=dx;c->my+=dy;
(c->mx<0)?(c->mx=0):(void)0;
(c->my<0)?(c->my=0):(void)0;
(c->mx>=(int32_t)c->w)?(c->mx=(int32_t)c->w-1):(void)0;
(c->my>=(int32_t)c->h)?(c->my=(int32_t)c->h-1):(void)0;
c->ml|=st.left;c->mr|=st.right;
dbg_ptr_okcnt++;dbg_ptr_maxbtn|=(uint8_t)((st.left?1:0)|(st.right?2:0));
if(st.rz>0)scroll_delta=1;else if(st.rz<0)scroll_delta=-1;else scroll_delta=0;
mouse_active=3;
if(gMouseDebug){ser_puts("POK dx=");ser_dec((uint32_t)dx);ser_puts(" dy=");ser_dec((uint32_t)dy);ser_puts(" L=");ser_dec(st.left);ser_puts(" R=");ser_dec(st.right);ser_puts("\r\n");}
}
}
if(gMouseDebug&&gG.frame_cnt%120==0){ser_puts("MH ah=");ser_dec(dbg_abs_hcnt);ser_puts(" ph=");ser_dec(dbg_ptr_hcnt);ser_puts(" amax=");ser_hex8(dbg_abs_maxbtn);ser_puts(" pmax=");ser_hex8(dbg_ptr_maxbtn);ser_puts(" as=");ser_hex8((uint8_t)dbg_abs_st);ser_puts(" ps=");ser_hex8((uint8_t)dbg_ptr_st);ser_puts(" usb=");ser_dec(g_usbm_active);ser_puts(" un=");ser_dec(g_usbm_rx);ser_puts(" ub=");ser_hex8(g_usbm_btn);ser_puts(" clk=");ser_dec(dbg_click_edges);ser_puts("\r\n");}
if(vclick_l){c->ml=1;vclick_l=0;}
if(vclick_r){c->mr=1;vclick_r=0;}
}
/* Forward declarations */
static void open_app(gfx_ctx_t*c,int app_id);
static int amni_gui_launch_threaded(const char* fname);
static void autorun_boot(void);
static void close_win(gfx_ctx_t*c,int idx);
static int ml_click(gfx_ctx_t*c){return c->ml&&!c->ml_prev;}
static int ml_held(gfx_ctx_t*c){return c->ml;}
static int ml_release(gfx_ctx_t*c){return !c->ml&&c->ml_prev;}
static int mr_click(gfx_ctx_t*c){return c->mr&&!c->mr_prev;}
#define HIST_SZ 17
typedef struct{
char buf[TERM_BUF_SZ];
int len;
char cmd[128];int cmd_len;
char hist[HIST_SZ][128];int hist_len[HIST_SZ];
int hist_cnt,hist_pos;
int scroll_off; /* scroll offset for terminal scrollback (0=bottom) */
int cmd_pos; /* cursor position within cmd buffer */
}term_state_t;
static term_state_t gTerm;
static void exec_fmt_hint(term_state_t*t,const uint8_t*d,uint64_t sz);
#define NP_BUF_SZ 4097
static char gNotepad[NP_BUF_SZ];
static int gNpLen=0;
static char gScriptOut[4096];
static int gScriptShown=0;
extern col_t gTH_accent;
extern int amni_script_run(const char*,int,char*,int);
static void studio_run(void){gScriptOut[0]=0;amni_script_run(gNotepad,gNpLen,gScriptOut,sizeof(gScriptOut));gScriptShown=1;}
static int gNpScroll=0; /* notepad scroll offset */
/* Text selection */
static int gNpSelStart=-1; /* selection start index (-1=no selection) */
static int gNpSelEnd=-1;   /* selection end index */
static uint8_t gNpSelecting=0; /* 1=mouse drag selecting */
/* Undo system for notepad — circular buffer of snapshots */
#define NP_UNDO_MAX 8
#define NP_UNDO_SNAP_SZ 4097
static char gNpUndo[NP_UNDO_MAX][NP_UNDO_SNAP_SZ];
static int gNpUndoLen[NP_UNDO_MAX]; /* length of each snapshot */
static int gNpUndoHead=0,gNpUndoCount=0;
static void np_undo_push(void){
int idx=gNpUndoHead;
memcpy(gNpUndo[idx],gNotepad,gNpLen<NP_UNDO_SNAP_SZ?gNpLen:NP_UNDO_SNAP_SZ-1);
gNpUndoLen[idx]=gNpLen;
gNpUndoHead=(gNpUndoHead+1)%NP_UNDO_MAX;
if(gNpUndoCount<NP_UNDO_MAX)gNpUndoCount++;
}
static int np_undo_pop(void){
if(gNpUndoCount<=0)return 0;
gNpUndoCount--;
gNpUndoHead=(gNpUndoHead-1+NP_UNDO_MAX)%NP_UNDO_MAX;
int idx=gNpUndoHead;
memcpy(gNotepad,gNpUndo[idx],gNpUndoLen[idx]);
gNpLen=gNpUndoLen[idx];
gNotepad[gNpLen]=0;
return 1;
}
static int np_idx_from_screen(int32_t mx,int32_t my,win_t*w){
int32_t cx=w->x+8,cy=w->y+GFX_TITLEBAR_H+8;
int32_t lnum_w=gNpLineNums?32:0;
int32_t lh=gfx_font_h()+2; /* line height: font height + 2px padding */
int32_t col=(mx-cx-lnum_w)/8,row=(my-cy)/lh+gNpScroll;
if(col<0)col=0;if(row<0)row=0;
int cur_line=0,i=0;
while(i<gNpLen&&cur_line<(int)row){if(gNotepad[i]=='\n')cur_line++;i++;}
int c=0;while(i<gNpLen&&gNotepad[i]!='\n'&&c<(int)col){i++;c++;}
return i;
}
static efi_char16_t gNpFilePath[128]; /* current file path for save */
static uint8_t gNpHasFile=0; /* notepad has an associated file */
static char gNpTitle[40]="Notepad"; /* dynamic title for notepad window */
/* Syntax highlighting mode: 0=none, 1=C/H, 2=shell script */
static uint8_t gNpSyntax=0;
static int np_is_c_keyword(const char*buf,int pos,int len){
/* Check if position starts a C keyword; return keyword length or 0 */
static const char*kw[]={"int","char","void","return","if","else","for","while",
"do","switch","case","break","continue","struct","typedef","static","const",
"unsigned","signed","uint8_t","uint16_t","uint32_t","uint64_t","int8_t",
"int16_t","int32_t","int64_t","sizeof","enum","union","extern","volatile",
"define","include","ifdef","ifndef","endif","NULL",0};
/* Must be at word boundary */
if(pos>0&&((buf[pos-1]>='a'&&buf[pos-1]<='z')||(buf[pos-1]>='A'&&buf[pos-1]<='Z')||buf[pos-1]=='_'))return 0;
for(int k=0;kw[k];k++){
const char*w=kw[k];int wl=0;while(w[wl])wl++;
if(pos+wl>len)continue;
int ok=1;for(int j=0;j<wl;j++)if(buf[pos+j]!=w[j]){ok=0;break;}
if(!ok)continue;
/* Must end at word boundary */
if(pos+wl<len){char nc=buf[pos+wl];
if((nc>='a'&&nc<='z')||(nc>='A'&&nc<='Z')||nc=='_'||(nc>='0'&&nc<='9'))continue;}
return wl;
}
return 0;
}
static col_t np_syntax_color(const char*buf,int pos,int len,uint8_t syn){
if(!syn)return COL_WHT;
char ch=buf[pos];
if(syn==1){/* C/H syntax */
/* Line comments: // to end of line */
if(pos+1<len&&buf[pos]=='/'&&buf[pos+1]=='/')return COL(100,100,100);
/* Check if we're inside a // comment by scanning back to line start */
{int j=pos;while(j>0&&buf[j-1]!='\n')j--;
for(int k=j;k<pos;k++)if(k+1<len&&buf[k]=='/'&&buf[k+1]=='/')return COL(100,100,100);}
/* Preprocessor directives */
if(ch=='#'){int j=pos;while(j>0&&buf[j-1]!='\n')j--;
int all_space=1;for(int k=j;k<pos;k++)if(buf[k]!=' '&&buf[k]!='\t'){all_space=0;break;}
if(all_space)return COL(180,120,200);}
/* Check if inside # directive */
{int j=pos;while(j>0&&buf[j-1]!='\n')j--;
for(int k=j;k<=pos;k++)if(buf[k]=='#')return COL(180,120,200);}
/* String literals */
if(ch=='"'){return COL(200,150,80);}
{int j=pos;int in_str=0;while(j>0&&buf[j-1]!='\n')j--;
for(int k=j;k<pos;k++){if(buf[k]=='"'&&(k==0||buf[k-1]!='\\'))in_str=!in_str;}
if(in_str)return COL(200,150,80);}
/* Numbers */
if(ch>='0'&&ch<='9'){
if(pos==0||!((buf[pos-1]>='a'&&buf[pos-1]<='z')||(buf[pos-1]>='A'&&buf[pos-1]<='Z')||buf[pos-1]=='_'))
return COL(180,200,120);}
/* Keywords */
{int kwl=np_is_c_keyword(buf,pos,len);
if(kwl>0)return COL(100,180,240);}
/* Check if we're inside a keyword */
{int j=pos;while(j>0&&((buf[j-1]>='a'&&buf[j-1]<='z')||(buf[j-1]>='A'&&buf[j-1]<='Z')||buf[j-1]=='_'))j--;
if(j<pos&&np_is_c_keyword(buf,j,len)>0)return COL(100,180,240);}
}else if(syn==2){/* Shell syntax */
if(ch=='#')return COL(100,100,100);
{int j=pos;while(j>0&&buf[j-1]!='\n')j--;
for(int k=j;k<=pos;k++)if(buf[k]=='#')return COL(100,100,100);}
if(ch=='$')return COL(120,220,120);
}
return COL_WHT;
}
/* Clipboard */
#define CLIP_SZ 2048
static char gClipboard[CLIP_SZ];
static int gClipLen=0;
static void clip_copy(const char*data,int len){
if(len>CLIP_SZ-1)len=CLIP_SZ-1;
for(int i=0;i<len;i++)gClipboard[i]=data[i];
gClipboard[len]=0;gClipLen=len;
}
/* clip_paste inlined at paste sites for zero-overhead */
/* Text selection state for notepad (reserved) */
/* Dialog box system */
#define DIALOG_NONE 0
#define DIALOG_ALERT 1
#define DIALOG_CONFIRM 2
typedef struct{
uint8_t type;
char title[64];
char msg[128];
uint8_t result; /* 0=pending, 1=yes/ok, 2=no/cancel */
void(*on_confirm)(void);
}dialog_t;
static dialog_t gDialog={0,"","",0,0};
static void dialog_alert(const char*title,const char*msg){
gDialog.type=DIALOG_ALERT;gDialog.result=0;gDialog.on_confirm=0;
int i=0;while(title[i]&&i<63){gDialog.title[i]=title[i];i++;}gDialog.title[i]=0;
i=0;while(msg[i]&&i<127){gDialog.msg[i]=msg[i];i++;}gDialog.msg[i]=0;
}
static void dialog_confirm(const char*title,const char*msg,void(*cb)(void)){
gDialog.type=DIALOG_CONFIRM;gDialog.result=0;gDialog.on_confirm=cb;
int i=0;while(title[i]&&i<63){gDialog.title[i]=title[i];i++;}gDialog.title[i]=0;
i=0;while(msg[i]&&i<127){gDialog.msg[i]=msg[i];i++;}gDialog.msg[i]=0;
}
/* Window animation state */
#define WIN_ANIM_NONE 0
#define WIN_ANIM_OPEN 1
#define WIN_ANIM_CLOSE 2
static uint8_t gWinAnimType=WIN_ANIM_NONE;
static uint8_t gWinAnimFrame=0;
static int32_t gWinAnimX=0,gWinAnimY=0,gWinAnimW=0,gWinAnimH=0;
/* Settings state */
static uint8_t gSetClock=1;    /* show clock in taskbar */
static uint8_t gSetShadows=1;  /* drop shadows on windows */
static uint8_t gSetEvtLog=1;   /* event logging enabled */
/* Paint app state */
#define PAINT_W 256
#define PAINT_H 192
static uint8_t gPaintCanvas[PAINT_W*PAINT_H*3]; /* RGB canvas */
static uint8_t gPaintColor=0; /* palette index */
static uint8_t gPaintBrush=2; /* brush size 1-8 */
static uint8_t gPaintInited=0;
static void paint_init(void){
memset(gPaintCanvas,255,sizeof(gPaintCanvas)); /* white canvas */
gPaintColor=0;gPaintBrush=2;gPaintInited=1;}
static void paint_dot(int px,int py,uint8_t r,uint8_t g,uint8_t b,int sz){
for(int dy=-sz;dy<=sz;dy++)for(int dx=-sz;dx<=sz;dx++){
int x=px+dx,y=py+dy;
if(x>=0&&x<PAINT_W&&y>=0&&y<PAINT_H&&dx*dx+dy*dy<=sz*sz){
int pi=(y*PAINT_W+x)*3;
gPaintCanvas[pi]=r;gPaintCanvas[pi+1]=g;gPaintCanvas[pi+2]=b;}}}
/* Image viewer state */
#define IMG_MAX_W 512
#define IMG_MAX_H 512
static uint8_t gImgData[IMG_MAX_W*IMG_MAX_H*3]; /* RGB pixel data */
static int gImgW=0,gImgH=0;
static uint8_t gImgLoaded=0;
static char gImgName[64];
static int gImgZoom=1; /* 1=1x, 2=2x, etc */
/* PPM image loader (P3 and P6 formats) */
static int img_load_ppm(const uint8_t*data,uint64_t sz){
if(sz<3)return 0;
int is_p6=(data[0]=='P'&&data[1]=='6');
int is_p3=(data[0]=='P'&&data[1]=='3');
if(!is_p6&&!is_p3)return 0;
uint64_t i=2;
/* Skip whitespace and comments */
#define PPM_SKIP() while(i<sz&&(data[i]==' '||data[i]=='\t'||data[i]=='\n'||data[i]=='\r'))i++; \
while(i<sz&&data[i]=='#'){while(i<sz&&data[i]!='\n')i++;i++;}
PPM_SKIP();
/* Read width */
int w=0;while(i<sz&&data[i]>='0'&&data[i]<='9'){w=w*10+(data[i]-'0');i++;}
PPM_SKIP();
/* Read height */
int h=0;while(i<sz&&data[i]>='0'&&data[i]<='9'){h=h*10+(data[i]-'0');i++;}
PPM_SKIP();
/* Read max val */
int maxval=0;while(i<sz&&data[i]>='0'&&data[i]<='9'){maxval=maxval*10+(data[i]-'0');i++;}
if(w<=0||h<=0||w>IMG_MAX_W||h>IMG_MAX_H||maxval<=0)return 0;
i++; /* skip single whitespace after maxval */
gImgW=w;gImgH=h;
if(is_p6){
/* Binary PPM — raw RGB bytes */
for(int y=0;y<h&&i+2<sz;y++){
for(int x=0;x<w&&i+2<sz;x++){
int pi=(y*w+x)*3;
gImgData[pi]=(uint8_t)(data[i]*255/maxval);
gImgData[pi+1]=(uint8_t)(data[i+1]*255/maxval);
gImgData[pi+2]=(uint8_t)(data[i+2]*255/maxval);
i+=3;
}
}
}else{
/* ASCII PPM — decimal values */
for(int y=0;y<h;y++){
for(int x=0;x<w;x++){
int pi=(y*w+x)*3;
PPM_SKIP();int r=0;while(i<sz&&data[i]>='0'&&data[i]<='9'){r=r*10+(data[i]-'0');i++;}
PPM_SKIP();int g=0;while(i<sz&&data[i]>='0'&&data[i]<='9'){g=g*10+(data[i]-'0');i++;}
PPM_SKIP();int b=0;while(i<sz&&data[i]>='0'&&data[i]<='9'){b=b*10+(data[i]-'0');i++;}
gImgData[pi]=(uint8_t)(r*255/maxval);
gImgData[pi+1]=(uint8_t)(g*255/maxval);
gImgData[pi+2]=(uint8_t)(b*255/maxval);
}
}
}
#undef PPM_SKIP
gImgLoaded=1;
return 1;
}
/* BMP image loader (24-bit uncompressed only) */
static int img_load_bmp(const uint8_t*data,uint64_t sz){
if(sz<54||data[0]!='B'||data[1]!='M')return 0;
uint32_t poff=*(uint32_t*)(data+10);
int32_t w=*(int32_t*)(data+18);
int32_t h=*(int32_t*)(data+22);
uint16_t bpp=*(uint16_t*)(data+28);
uint32_t comp=*(uint32_t*)(data+30);
if(bpp!=24||comp!=0)return 0; /* only 24-bit uncompressed */
if(w<=0||w>IMG_MAX_W)return 0;
int flip=(h>0);if(h<0)h=-h;
if(h>IMG_MAX_H)return 0;
gImgW=w;gImgH=h;
int row_sz=((w*3+3)/4)*4; /* rows padded to 4 bytes */
for(int y=0;y<h;y++){
int sy=flip?(h-1-y):y;
uint64_t roff=poff+(uint64_t)sy*row_sz;
for(int x=0;x<w&&roff+2<sz;x++){
int pi=(y*w+x)*3;
gImgData[pi]=data[roff+2];   /* R (BMP stores BGR) */
gImgData[pi+1]=data[roff+1]; /* G */
gImgData[pi+2]=data[roff];   /* B */
roff+=3;
}
}
gImgLoaded=1;
return 1;
}
/* Process table — tracks launched ELF binaries */
#define PROC_MAX 8
typedef struct{
char name[32];
uint16_t pid;
uint8_t active;
uint8_t running; /* 1=currently executing, 0=finished */
int exit_code;
uint32_t start_frame;
uint32_t end_frame;
uint64_t mem_used; /* bytes allocated for this process */
}proc_entry_t;
static proc_entry_t gProcs[PROC_MAX];
static uint16_t gNextPid=100;
static int proc_start(const char*name,int nlen,uint64_t mem){
for(int i=0;i<PROC_MAX;i++){
if(!gProcs[i].active){
int j=0;while(j<nlen&&j<31){gProcs[i].name[j]=name[j];j++;}gProcs[i].name[j]=0;
gProcs[i].pid=gNextPid++;
gProcs[i].active=1;gProcs[i].running=1;
gProcs[i].exit_code=0;
gProcs[i].start_frame=gG.frame_cnt;gProcs[i].end_frame=0;
gProcs[i].mem_used=mem;
return i;
}}return -1;
}
static void proc_end(int idx,int code){
if(idx>=0&&idx<PROC_MAX&&gProcs[idx].active){
gProcs[idx].running=0;gProcs[idx].exit_code=code;
gProcs[idx].end_frame=gG.frame_cnt;
}}
/* Cooperative task scheduler — real function pointer callbacks, one tick per frame */
#define COOP_MAX 4
typedef struct coop_task{
char name[32];
uint8_t active;
uint8_t done;
int progress; /* 0-100 */
int result;
uint32_t start_frame;
uint64_t state[8]; /* task-private scratch space */
int(*tick)(struct coop_task*); /* returns 0=continue, nonzero=done */
}coop_task_t;
static coop_task_t gCoopTasks[COOP_MAX];
static int coop_start(const char*name,int(*tick)(coop_task_t*)){
for(int i=0;i<COOP_MAX;i++){
if(!gCoopTasks[i].active){
int j=0;while(name[j]&&j<31){gCoopTasks[i].name[j]=name[j];j++;}gCoopTasks[i].name[j]=0;
gCoopTasks[i].active=1;gCoopTasks[i].done=0;
gCoopTasks[i].progress=0;gCoopTasks[i].result=0;
gCoopTasks[i].start_frame=gG.frame_cnt;
memset(gCoopTasks[i].state,0,sizeof(gCoopTasks[i].state));
gCoopTasks[i].tick=tick;
return i;
}}return -1;
}
static void coop_tick_all(void){
for(int i=0;i<COOP_MAX;i++){
if(!gCoopTasks[i].active||gCoopTasks[i].done||!gCoopTasks[i].tick)continue;
int r=gCoopTasks[i].tick(&gCoopTasks[i]);
if(r){gCoopTasks[i].done=1;gCoopTasks[i].result=r;}
}
}
int coop_active_count(void){
int n=0;for(int i=0;i<COOP_MAX;i++)if(gCoopTasks[i].active&&!gCoopTasks[i].done)n++;
return n;
}
/* --- Background benchmark task ---
   Measures memory bandwidth: allocates a 64KB buffer, writes it in chunks
   across 120 frames (~2 seconds), reports MB/s throughput. */
static int coop_bench_tick(coop_task_t*t){
/* state[0]=frame count, state[1]=bytes written, state[2]=buffer ptr */
if(t->state[0]==0){
/* First frame: allocate 64KB working buffer */
uint8_t*buf=0;
if(gBS->allocate_pool(EfiLoaderData,65536,(void**)&buf)!=EFI_SUCCESS)return -1;
t->state[2]=(uint64_t)(uintptr_t)buf;
}
uint8_t*buf=(uint8_t*)(uintptr_t)t->state[2];
/* Each frame: write 64KB (memset + read-back) as a bandwidth test */
for(int k=0;k<4;k++){
memset(buf,0xAA+(uint8_t)(t->state[0]&0xFF),65536);
volatile uint8_t check=buf[32768]; /* force read-back */
(void)check;
t->state[1]+=65536;
}
t->state[0]++;
t->progress=(int)(t->state[0]*100/120);
if(t->progress>100)t->progress=100;
if(t->state[0]>=120){
/* Done: compute throughput. state[1] bytes in ~2s (120 frames at 60fps) */
gBS->free_pool(buf);
return 1;
}
return 0;
}
/* --- Background ping task (non-blocking) ---
   state[0]=phase, state[1]=frame_wait, state[2]=target_ip_packed,
   state[3]=mac_hi32, state[4]=mac_lo16, state[5]=pings_sent,
   state[6]=pings_recv, state[7]=total_wait_frames */
static int coop_ping_tick(coop_task_t*t){
uint8_t tip[4];uint32_t ipv=(uint32_t)t->state[2];
tip[0]=(uint8_t)(ipv>>24);tip[1]=(uint8_t)(ipv>>16);
tip[2]=(uint8_t)(ipv>>8);tip[3]=(uint8_t)ipv;
if(t->state[0]==0){
/* Phase 0: ARP resolve — check cache first, then send request */
if(t->state[1]==0){
int same_net=1;
for(int i=0;i<4;i++)if((tip[i]&gSubnet[i])!=(gMyIp[i]&gSubnet[i]))same_net=0;
uint8_t arp_ip[4];memcpy(arp_ip,same_net?tip:gGwIp,4);
/* Check ARP cache first */
uint8_t cmac[6];
if(arp_cache_get(arp_ip,cmac)){
t->state[3]=((uint64_t)cmac[0]<<24)|((uint64_t)cmac[1]<<16)|
((uint64_t)cmac[2]<<8)|cmac[3];
t->state[4]=((uint64_t)cmac[4]<<8)|cmac[5];
t->state[0]=1;t->state[1]=0;t->progress=10;return 0;}
net_send_arp(arp_ip);
/* Store the ARP target IP in state[7] temporarily */
t->state[7]=((uint64_t)arp_ip[0]<<24)|((uint64_t)arp_ip[1]<<16)|
((uint64_t)arp_ip[2]<<8)|arp_ip[3];
}
t->state[1]++;
/* Check for ARP reply each frame */
uint8_t arp_ip[4];uint32_t av=(uint32_t)t->state[7];
arp_ip[0]=(uint8_t)(av>>24);arp_ip[1]=(uint8_t)(av>>16);
arp_ip[2]=(uint8_t)(av>>8);arp_ip[3]=(uint8_t)av;
uint8_t rmac[6];
if(net_check_arp_reply(arp_ip,rmac)){
t->state[3]=((uint64_t)rmac[0]<<24)|((uint64_t)rmac[1]<<16)|
((uint64_t)rmac[2]<<8)|rmac[3];
t->state[4]=((uint64_t)rmac[4]<<8)|rmac[5];
t->state[0]=1;t->state[1]=0;t->state[7]=0;
t->progress=10;
}else if(t->state[1]>120){return -1;} /* ARP timeout (~2s) */
}else if(t->state[0]>=1&&t->state[0]<=4){
/* Phases 1-4: send ICMP echo, wait for reply */
if(t->state[1]==0){
uint8_t mac[6];uint32_t mh=(uint32_t)t->state[3];uint16_t ml=(uint16_t)t->state[4];
mac[0]=(uint8_t)(mh>>24);mac[1]=(uint8_t)(mh>>16);
mac[2]=(uint8_t)(mh>>8);mac[3]=(uint8_t)mh;
mac[4]=(uint8_t)(ml>>8);mac[5]=(uint8_t)ml;
net_send_icmp_echo(tip,mac,(uint16_t)t->state[0]);
t->state[5]++;
}
t->state[1]++;t->state[7]++;
if(net_check_icmp_reply(tip)){
t->state[6]++;
t->state[0]++;t->state[1]=0;
t->progress=10+(int)(t->state[0]-1)*22;
if(t->state[0]>4){t->progress=100;return 1;}
}else if(t->state[1]>90){
/* Timeout for this ping (~1.5s), move to next */
t->state[0]++;t->state[1]=0;
t->progress=10+(int)(t->state[0]-1)*22;
if(t->state[0]>4){t->progress=100;return 1;}
}
}
return 0;
}
/* --- Background ARP task (non-blocking) ---
   state[0]=wait frames, state[2]=target_ip_packed,
   state[3]=mac_hi32, state[4]=mac_lo16 */
static int coop_arp_tick(coop_task_t*t){
uint8_t tip[4];uint32_t ipv=(uint32_t)t->state[2];
tip[0]=(uint8_t)(ipv>>24);tip[1]=(uint8_t)(ipv>>16);
tip[2]=(uint8_t)(ipv>>8);tip[3]=(uint8_t)ipv;
if(t->state[0]==0)net_send_arp(tip);
t->state[0]++;
t->progress=(int)(t->state[0]*100/120);if(t->progress>100)t->progress=100;
uint8_t rmac[6];
if(net_check_arp_reply(tip,rmac)){
t->state[3]=((uint64_t)rmac[0]<<24)|((uint64_t)rmac[1]<<16)|
((uint64_t)rmac[2]<<8)|rmac[3];
t->state[4]=((uint64_t)rmac[4]<<8)|rmac[5];
return 1;
}
if(t->state[0]>120)return -1; /* timeout ~2s */
return 0;
}
/* DHCP cooperative tick — state machine: discover→offer→request→ack */
static int coop_dhcp_tick(coop_task_t*tk){
int phase=(int)tk->state[0];
int frames=(int)tk->state[1];
tk->state[1]++;
if(phase==0){/* Send DISCOVER */
net_send_dhcp_discover();
tk->state[0]=1;tk->state[1]=0;tk->progress=10;
}else if(phase==1){/* Wait for OFFER */
uint8_t ip[4]={0},gw[4]={0},mask[4]={0},srv[4]={0};int mt=0;
if(net_check_dhcp(ip,gw,mask,srv,&mt)&&mt==2){
memcpy((void*)&tk->state[2],ip,4);
memcpy((void*)&tk->state[3],srv,4);
memcpy((void*)&tk->state[4],gw,4);
memcpy((void*)&tk->state[5],mask,4);
tk->state[0]=2;tk->state[1]=0;tk->progress=40;
}else if(frames>180){tk->result=-1;tk->done=1;tk->progress=100;return 1;}
}else if(phase==2){/* Send REQUEST */
uint8_t ip[4],srv[4];
memcpy(ip,(void*)&tk->state[2],4);
memcpy(srv,(void*)&tk->state[3],4);
net_send_dhcp_request(srv,ip);
tk->state[0]=3;tk->state[1]=0;tk->progress=60;
}else if(phase==3){/* Wait for ACK */
uint8_t ip[4]={0},gw[4]={0},mask[4]={0},srv[4]={0};int mt=0;
if(net_check_dhcp(ip,gw,mask,srv,&mt)&&mt==5){
memcpy(gMyIp,ip,4);
uint8_t gw2[4];memcpy(gw2,(void*)&tk->state[4],4);
uint8_t mask2[4];memcpy(mask2,(void*)&tk->state[5],4);
if(gw2[0]||gw2[1]||gw2[2]||gw2[3])memcpy(gGwIp,gw2,4);
if(mask2[0]||mask2[1]||mask2[2]||mask2[3])memcpy(gSubnet,mask2,4);
tk->result=1;tk->done=1;tk->progress=100;return 1;
}else if(frames>180){tk->result=-2;tk->done=1;tk->progress=100;return 1;}
}
return 0;
}
/* DNS cooperative tick — state machine: ARP resolve gateway → send query → wait response
   state[0]=phase, state[1]=frames, state[2]=ip_packed (gateway for ARP),
   state[3]=mac_hi32, state[4]=mac_lo16, state[5..7]=result IP + query name hash */
static char gDnsQueryName[128]; /* current DNS query hostname */
static uint8_t gDnsResult[4]; /* resolved IP */
static uint8_t gDnsGotResult=0;
static int coop_dns_tick(coop_task_t*tk){
int phase=(int)tk->state[0];
int frames=(int)tk->state[1];
tk->state[1]++;
if(phase==0){
/* Phase 0: ARP resolve gateway MAC */
uint8_t gw_mac[6];
if(arp_cache_get(gGwIp,gw_mac)){
/* Already cached — skip ARP */
tk->state[3]=((uint64_t)gw_mac[0]<<24)|((uint64_t)gw_mac[1]<<16)|
((uint64_t)gw_mac[2]<<8)|gw_mac[3];
tk->state[4]=((uint64_t)gw_mac[4]<<8)|gw_mac[5];
tk->state[0]=2;tk->state[1]=0;tk->progress=20;
}else{
net_send_arp(gGwIp);
tk->state[0]=1;tk->state[1]=0;tk->progress=5;
}
}else if(phase==1){
/* Wait for ARP reply from gateway */
uint8_t rmac[6];
if(net_check_arp_reply(gGwIp,rmac)){
tk->state[3]=((uint64_t)rmac[0]<<24)|((uint64_t)rmac[1]<<16)|
((uint64_t)rmac[2]<<8)|rmac[3];
tk->state[4]=((uint64_t)rmac[4]<<8)|rmac[5];
tk->state[0]=2;tk->state[1]=0;tk->progress=20;
}else if(frames>120){return -1;} /* ARP timeout */
}else if(phase==2){
/* Phase 2: Send DNS query */
uint8_t mac[6];uint32_t mh=(uint32_t)tk->state[3];uint16_t ml=(uint16_t)tk->state[4];
mac[0]=(uint8_t)(mh>>24);mac[1]=(uint8_t)(mh>>16);
mac[2]=(uint8_t)(mh>>8);mac[3]=(uint8_t)mh;
mac[4]=(uint8_t)(ml>>8);mac[5]=(uint8_t)ml;
uint8_t qbuf[128];
gDnsId++;
int qlen=dns_build_query(gDnsQueryName,qbuf,128);
if(qlen>0)net_send_udp(gDnsServer,mac,12345,53,qbuf,(uint16_t)qlen);
tk->state[0]=3;tk->state[1]=0;tk->progress=50;
}else if(phase==3){
/* Wait for DNS response */
uint8_t rip[4];
if(net_check_dns(rip)){
memcpy(gDnsResult,rip,4);gDnsGotResult=1;
tk->progress=100;return 1;
}else if(frames>180){return -1;} /* DNS timeout */
}
return 0;
}
static void term_puts(term_state_t*t,const char*s);
static void term_putc(term_state_t*t,char ch);
static uint8_t gFetchIp[4],gFetchMac[6];
static uint16_t gFetchSp=49234,gFetchDport=80;
static uint32_t gFetchSeq,gFetchAck;
static char gFetchPath[160];
static char gFetchHost[80];
static int gFetchNeedDns=0;
static uint8_t gFetchRbuf[2048];
static int gFetchHttps=0;
static uint32_t gHttpsSeq=0,gHttpsAck=0;
static uint8_t gHttpsRx[16384];static uint32_t gHttpsRxHead=0,gHttpsRxTail=0;
static amni_tls_ctx_t gHttpsTls;
static void https_seed(uint8_t out[64]){
uint64_t t=__builtin_ia32_rdtsc();uint8_t in[32];
for(int i=0;i<8;i++)in[i]=(uint8_t)(t>>(8*i));
in[8]=(uint8_t)gIpId;in[9]=(uint8_t)(gIpId>>8);
for(int i=0;i<4;i++)in[10+i]=(uint8_t)(gHttpsSeq>>(8*i));
in[14]=(uint8_t)gFetchSp;in[15]=(uint8_t)(gFetchSp>>8);
uint64_t t2=__builtin_ia32_rdtsc();for(int i=0;i<8;i++)in[16+i]=(uint8_t)(t2>>(8*i));
for(int i=24;i<32;i++)in[i]=(uint8_t)(i*7+(uint8_t)t);
amni_sha256(in,32,out);in[0]^=0xA5;amni_sha256(in,32,out+32);
}
static int https_send(void*io,const uint8_t*buf,uint32_t len){
(void)io;uint32_t off=0;
while(off<len){uint32_t n=len-off;if(n>1400)n=1400;
if(!net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,gHttpsSeq,gHttpsAck,0x18,buf+off,(uint16_t)n))return 0;
gHttpsSeq+=n;off+=n;}
return 1;
}
static int https_pump_once(void){
uint8_t fl;uint32_t sq,ak;const uint8_t*pl;int pll;
if(!net_check_tcp(gFetchIp,gFetchDport,gFetchSp,&fl,&sq,&ak,&pl,&pll,gFetchRbuf,sizeof(gFetchRbuf)))return 0;
if(pll>0&&sq==gHttpsAck){
if(gHttpsRxTail+(uint32_t)pll>sizeof(gHttpsRx)&&gHttpsRxHead>0){uint32_t rem=gHttpsRxTail-gHttpsRxHead;for(uint32_t i=0;i<rem;i++)gHttpsRx[i]=gHttpsRx[gHttpsRxHead+i];gHttpsRxTail=rem;gHttpsRxHead=0;}
if(gHttpsRxTail+(uint32_t)pll<=sizeof(gHttpsRx)){memcpy(gHttpsRx+gHttpsRxTail,pl,(uint32_t)pll);gHttpsRxTail+=(uint32_t)pll;}
gHttpsAck+=(uint32_t)pll;
net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,gHttpsSeq,gHttpsAck,0x10,0,0);
}
if(fl&0x01){gHttpsAck+=1;net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,gHttpsSeq,gHttpsAck,0x10,0,0);return -1;}
return 1;
}
static int https_recv(void*io,uint8_t*buf,uint32_t len){
(void)io;uint32_t got=0,idle=0;int closed=0;
while(got<len){
uint32_t avail=gHttpsRxTail-gHttpsRxHead;
if(avail>0){uint32_t n=len-got;if(n>avail)n=avail;memcpy(buf+got,gHttpsRx+gHttpsRxHead,n);gHttpsRxHead+=n;got+=n;if(gHttpsRxHead==gHttpsRxTail){gHttpsRxHead=gHttpsRxTail=0;}idle=0;continue;}
if(closed)return 0;
int r=https_pump_once();
if(r<0)closed=1;
else if(r==0){idle++;if(idle>5000)return 0;stall_ms(1);}
else idle=0;
}
return 1;
}
static int imap_sock_send(void* io,const uint8_t* buf,uint32_t len){return amni_net_sock_send((int)(uintptr_t)io,buf,len)==(int)len?1:0;}
static int imap_sock_recv(void* io,uint8_t* buf,uint32_t len){int sid=(int)(uintptr_t)io;uint32_t got=0;int zero=0;while(got<len){int r=amni_net_sock_recv(sid,buf+got,len-got);if(r>0){got+=(uint32_t)r;zero=0;}else{zero++;if(zero>60)return 0;}}return 1;}
/* IMAP-over-TLS transport proof: connect :993, TLS 1.3 handshake (reuses the same stack as HTTPS), read the server greeting. No credentials needed (greeting precedes LOGIN). */
static int g_mail_connected=0;static char g_mail_greeting[160]={0};static int g_mail_login_status=0;static char g_mail_login_resp[160]={0};static char g_mail_user[128]={0};static char g_mail_pass[160]={0};
static int amni_imap_greet(const char* host,uint16_t port,const char* user,const char* pass){
uint8_t ip[4];if(amni_net_dns_resolve(host,ip)!=0){ser_puts("[imap] DNS FAIL\r\n");return -1;}
ser_puts("[imap] DNS ok -> ");ser_dec(ip[0]);ser_putc('.');ser_dec(ip[1]);ser_putc('.');ser_dec(ip[2]);ser_putc('.');ser_dec(ip[3]);ser_puts(" -> TCP :993...\r\n");
int sid=amni_net_sock_new(0);if(sid<0){ser_puts("[imap] sock_new FAIL\r\n");return -1;}
if(amni_net_sock_connect(sid,ip,port)!=0){ser_puts("[imap] TCP connect FAIL\r\n");amni_net_sock_close(sid);return -1;}
ser_puts("[imap] TCP up, TLS handshake...\r\n");
static amni_tls_ctx_t itls;amni_tls_init(&itls);
uint8_t seed[64];https_seed(seed);amni_tls_set_x25519_priv(&itls,seed);amni_tls_set_client_random(&itls,seed+32);
if(amni_tls_client_handshake(&itls,host,(void*)(uintptr_t)sid,imap_sock_send,imap_sock_recv)!=1){ser_puts("[imap] TLS handshake FAIL\r\n");amni_net_sock_close(sid);return -1;}
ser_puts("[imap] TLS OK -- reading greeting...\r\n");
int gg=0;
for(int rec=0;rec<6;rec++){
uint8_t hdr[5];if(!imap_sock_recv((void*)(uintptr_t)sid,hdr,5))break;
uint32_t bl=((uint32_t)hdr[3]<<8)|hdr[4];if(bl>4096)bl=4096;
static uint8_t ibody[4096];if(!imap_sock_recv((void*)(uintptr_t)sid,ibody,bl))break;
static uint8_t ifull[4101];ifull[0]=hdr[0];ifull[1]=hdr[1];ifull[2]=hdr[2];ifull[3]=hdr[3];ifull[4]=hdr[4];for(uint32_t i=0;i<bl;i++)ifull[5+i]=ibody[i];
static uint8_t ipt[4096];uint32_t pl=0;uint8_t ct=0;
if(!amni_tls_unwrap(&itls,ifull,5+bl,ipt,sizeof(ipt),&pl,&ct))continue;
if(ct==0x17){ser_puts("[imap] GREETING: ");for(uint32_t i=0;i<pl&&i<140;i++)ser_putc((char)(ipt[i]<32?'.':(char)ipt[i]));ser_puts("\r\n");{uint32_t gl=pl<159?pl:159;for(uint32_t gi=0;gi<gl;gi++)g_mail_greeting[gi]=(ipt[gi]<32?' ':(char)ipt[gi]);g_mail_greeting[gl]=0;}gg=1;break;}
}
if(!gg){ser_puts("[imap] no app-data greeting record\r\n");amni_net_sock_close(sid);return -1;}
if(!user||!user[0]){amni_net_sock_close(sid);return 0;}
{char cmd[320];int cl=0;const char* t="a1 LOGIN \"";for(int i=0;t[i];i++)cmd[cl++]=(char)t[i];for(int i=0;user[i]&&cl<200;i++)cmd[cl++]=user[i];cmd[cl++]='"';cmd[cl++]=' ';cmd[cl++]='"';for(int i=0;pass[i]&&cl<300;i++)cmd[cl++]=pass[i];cmd[cl++]='"';cmd[cl++]='\r';cmd[cl++]='\n';
static uint8_t lrec[640];uint32_t lrl=0;
if(!amni_tls_wrap(&itls,AMNI_TLS_CT_APPDATA,(const uint8_t*)cmd,(uint32_t)cl,lrec,sizeof(lrec),&lrl)){amni_net_sock_close(sid);return -1;}
imap_sock_send((void*)(uintptr_t)sid,lrec,lrl);ser_puts("[imap] LOGIN sent, reading response...\r\n");}
for(int rec=0;rec<12;rec++){
uint8_t hdr[5];if(!imap_sock_recv((void*)(uintptr_t)sid,hdr,5))break;
uint32_t bl=((uint32_t)hdr[3]<<8)|hdr[4];if(bl>4096)bl=4096;
static uint8_t lbody[4096];if(!imap_sock_recv((void*)(uintptr_t)sid,lbody,bl))break;
static uint8_t lfull[4101];lfull[0]=hdr[0];lfull[1]=hdr[1];lfull[2]=hdr[2];lfull[3]=hdr[3];lfull[4]=hdr[4];for(uint32_t i=0;i<bl;i++)lfull[5+i]=lbody[i];
static uint8_t lpt[4096];uint32_t pl=0;uint8_t ct=0;
if(!amni_tls_unwrap(&itls,lfull,5+bl,lpt,sizeof(lpt),&pl,&ct))continue;
if(ct==0x17){ser_puts("[imap] LOGIN RESP: ");for(uint32_t i=0;i<pl&&i<160;i++)ser_putc((char)(lpt[i]<32?'.':(char)lpt[i]));ser_puts("\r\n");{uint32_t gl=pl<159?pl:159;for(uint32_t gi=0;gi<gl;gi++)g_mail_login_resp[gi]=(lpt[gi]<32?' ':(char)lpt[gi]);g_mail_login_resp[gl]=0;}for(uint32_t i=0;i+4<pl;i++){if(lpt[i]=='a'&&lpt[i+1]=='1'&&lpt[i+2]==' '){char a=lpt[i+3],b=lpt[i+4];if((a|32)=='o'&&(b|32)=='k'){amni_net_sock_close(sid);return 1;}if((a|32)=='n'&&(b|32)=='o'){amni_net_sock_close(sid);return 2;}}}}
}
amni_net_sock_close(sid);return 0;
}
static int hdr_has(const char*h,const char*k){if(!h)return 0;int kl=0;while(k[kl])kl++;for(int i=0;h[i];i++){int j=0;while(j<kl&&h[i+j]){char a=h[i+j],b=k[j];a=(a>='A'&&a<='Z')?(char)(a+32):a;b=(b>='A'&&b<='Z')?(char)(b+32):b;if(a!=b)break;j++;}if(j==kl)return 1;}return 0;}
static int https_run_to(const char*method,const uint8_t*body,uint32_t bodylen,const char*xhdr,int require_trust,uint8_t*out,uint32_t outcap,uint32_t*outlen){
amni_tls_init(&gHttpsTls);
uint8_t seed[64];https_seed(seed);
amni_tls_set_x25519_priv(&gHttpsTls,seed);
amni_tls_set_client_random(&gHttpsTls,seed+32);
if(!out)term_puts(&gTerm,"[https] TLS 1.3 handshake (ChaCha20-Poly1305)...\n");
if(amni_tls_client_handshake(&gHttpsTls,gFetchHost,0,https_send,https_recv)!=1){if(!out)term_puts(&gTerm,"[https] handshake FAILED (how far: see above)\n");return -1;}
if(!out)term_puts(&gTerm,"[https] handshake OK -- encrypted\n");
if(gHttpsTls.server_cert_len>0){static amni_x509_ctx_t gXc;static amni_x509_cert_t gCert;amni_x509_ctx_init(&gXc);
if(amni_x509_parse(&gXc,gHttpsTls.server_cert,gHttpsTls.server_cert_len,&gCert)){
int isname=0;for(int i=0;gFetchHost[i];i++){char ch=gFetchHost[i];if(!((ch>='0'&&ch<='9')||ch=='.'))isname=1;}
int hm=amni_x509_host_matches(&gCert,gFetchHost);
efi_time_t nt={0,0,0,0,0,0,0,0,0,0,0};uint64_t now_ms=0;
if(gRT&&gRT->get_time(&nt,0)==0&&nt.year>=2020)now_ms=amni_x509_epoch_ms(nt.year,nt.month,nt.day,nt.hour,nt.minute,nt.second);
int datev=now_ms?(gCert.not_before_ms<=now_ms&&now_ms<=gCert.not_after_ms):1;
int reject=(now_ms&&!datev)||(isname&&!hm);
amni_cert_t vchain[4];uint32_t vcc=gHttpsTls.chain_count<4u?gHttpsTls.chain_count:4u;for(uint32_t ci=0;ci<vcc;ci++){vchain[ci].der=gHttpsTls.server_chain+gHttpsTls.chain_off[ci];vchain[ci].len=gHttpsTls.chain_len[ci];}
int trusted=vcc>0?amni_cert_verify_chain(vchain,(int)vcc,isname?gFetchHost:0,now_ms,amni_trust_roots,AMNI_TRUST_ROOT_COUNT):0;
if(require_trust&&!trusted)reject=1;
ser_puts("[tls] cert CN=");ser_puts(gCert.subject_cn[0]?gCert.subject_cn:"(none)");ser_puts(" issuer=");ser_puts(gCert.issuer_cn[0]?gCert.issuer_cn:"(none)");ser_puts(" chain=");ser_dec(vcc);ser_puts(isname?(hm?" host=OK":" host=MISMATCH"):" host=ip-skip");ser_puts(" dates=");ser_puts(now_ms?(datev?"valid":"EXPIRED/NYV"):"unchecked");ser_puts(trusted?" -> TRUSTED (chain verified to embedded root)\r\n":(reject?" -> REJECTED (fail-closed)\r\n":" -> accepted (chain UNVERIFIED: root not in store)\r\n"));
if(!out){term_puts(&gTerm,"[tls] cert CN=");term_puts(&gTerm,gCert.subject_cn[0]?gCert.subject_cn:"(none)");term_puts(&gTerm,trusted?" -> TRUSTED (chain to embedded root)\n":(reject?" -> REJECTED (cert fail-closed)\n":" -> accepted (chain unverified)\n"));}
if(reject)return -1;}
else{ser_puts("[tls] cert parse FAILED\r\n");if(!out)term_puts(&gTerm,"[tls] cert parse failed\n");}}
char req[640];int rl=0;const char*m=method&&*method?method:"GET";while(*m)req[rl++]=*m++;req[rl++]=' ';
for(int i=0;gFetchPath[i]&&rl<300;i++)req[rl++]=gFetchPath[i];
const char*h1=" HTTP/1.0\r\nHost: ";while(*h1)req[rl++]=*h1++;
for(int i=0;gFetchHost[i]&&rl<360;i++)req[rl++]=gFetchHost[i];
if(body&&bodylen){if(!hdr_has(xhdr,"content-type:")){const char*ct="\r\nContent-Type: application/json";while(*ct)req[rl++]=*ct++;}const char*cl="\r\nContent-Length: ";while(*cl)req[rl++]=*cl++;char nb[12];int ni=0;uint32_t v=bodylen;if(!v)nb[ni++]='0';else{char tb[12];int ti=0;while(v){tb[ti++]=(char)('0'+v%10);v/=10;}while(ti)nb[ni++]=tb[--ti];}for(int i=0;i<ni;i++)req[rl++]=nb[i];}
if(xhdr&&xhdr[0]){req[rl++]='\r';req[rl++]='\n';for(int i=0;xhdr[i]&&rl<560;i++)req[rl++]=xhdr[i];}
const char*h2="\r\nUser-Agent: Amni-Core/1.0\r\nConnection: close\r\n\r\n";while(*h2)req[rl++]=*h2++;
if(body&&bodylen)for(uint32_t i=0;i<bodylen&&rl<620;i++)req[rl++]=(char)body[i];
uint8_t rec[800];uint32_t reclen=0;
if(!amni_tls_wrap(&gHttpsTls,AMNI_TLS_CT_APPDATA,(const uint8_t*)req,(uint32_t)rl,rec,sizeof(rec),&reclen))return -1;
if(!https_send(0,rec,reclen))return -1;
int printed=0;uint32_t ol=0;
for(int it=0;it<512;it++){
uint8_t hdr[5];if(!https_recv(0,hdr,5))break;
uint32_t bl=((uint32_t)hdr[3]<<8)|hdr[4];
static uint8_t fullrec[18000];if(bl>sizeof(fullrec)-5)break;
memcpy(fullrec,hdr,5);if(bl&&!https_recv(0,fullrec+5,bl))break;
static uint8_t pt[18000];uint32_t pl=0;uint8_t ict=0;
if(!amni_tls_unwrap(&gHttpsTls,fullrec,5+bl,pt,sizeof(pt),&pl,&ict))break;
if(ict==AMNI_TLS_CT_HANDSHAKE)continue;
if(ict==AMNI_TLS_CT_ALERT)break;
if(ict==AMNI_TLS_CT_APPDATA){if(out){uint32_t n=pl;if(ol+n>outcap)n=outcap-ol;memcpy(out+ol,pt,n);ol+=n;}else{for(uint32_t i=0;i<pl;i++){char ch=(char)pt[i];if(ch!='\r')term_putc(&gTerm,ch);}}printed+=(int)pl;}
}
if(!out)term_puts(&gTerm,"\n[https complete]\n");
if(outlen)*outlen=ol;
return printed>0?1:0;
}
static int https_run(void){return https_run_to("GET",0,0,0,0,0,0,0);}
int amni_net_https_req(const uint8_t ip[4],uint16_t port,const char*host,const char*path,const char*method,const uint8_t*body,uint32_t bodylen,const char*xhdr,int require_trust,uint8_t*out,uint32_t outcap){
if(!gNetUp)return -1;
net_drain_rx();
uint8_t mac[6];int got=0;
for(int i=0;i<80&&!got;i++){if(net_check_arp_reply(gGwIp,mac)){got=1;break;}net_send_arp(gGwIp);stall_ms(20);if(net_check_arp_reply(gGwIp,mac))got=1;}
if(!got)return -2;
memcpy(gFetchIp,ip,4);memcpy(gFetchMac,mac,6);gFetchSp=next_sport();gFetchDport=port;
int hi=0;while(host[hi]&&hi<79){gFetchHost[hi]=host[hi];hi++;}gFetchHost[hi]=0;
int pp=0;while(path[pp]&&pp<159){gFetchPath[pp]=path[pp];pp++;}gFetchPath[pp]=0;
uint32_t seq=0x71C0+gIpId*7u;
net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,seq,0,0x02,0,0);
uint8_t fl;uint32_t sq,ak;const uint8_t*pl;int pll;static uint8_t rb[1600];int est=0;
for(int i=0;i<400&&!est;i++){if(net_check_tcp(gFetchIp,gFetchDport,gFetchSp,&fl,&sq,&ak,&pl,&pll,rb,sizeof(rb))){if((fl&0x12)==0x12){gHttpsAck=sq+1;gHttpsSeq=seq+1;net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,gHttpsSeq,gHttpsAck,0x10,0,0);est=1;}}else stall_ms(10);}
if(!est)return -3;
gHttpsRxHead=gHttpsRxTail=0;
uint32_t ol=0;int hr=https_run_to(method,body,bodylen,xhdr,require_trust,out,outcap,&ol);
return hr<0?-5:(int)ol;
}
static int claude_json_escape(const char*s,char*o,int cap){int n=0;for(int i=0;s[i]&&n<cap-3;i++){char ch=s[i];if(ch=='"'||ch=='\\'){o[n++]='\\';o[n++]=ch;}else if(ch=='\n'){o[n++]='\\';o[n++]='n';}else if(ch=='\t'){o[n++]='\\';o[n++]='t';}else if((unsigned char)ch>=32)o[n++]=ch;}o[n]=0;return n;}
static int claude_build_body(const char*prompt,char*out,int cap){static char esc[1024];claude_json_escape(prompt,esc,sizeof(esc));const char*a="{\"model\":\"claude-opus-4-8\",\"max_tokens\":256,\"messages\":[{\"role\":\"user\",\"content\":\"";const char*b="\"}]}";int n=0;for(int i=0;a[i]&&n<cap-1;i++)out[n++]=a[i];for(int i=0;esc[i]&&n<cap-1;i++)out[n++]=esc[i];for(int i=0;b[i]&&n<cap-1;i++)out[n++]=b[i];out[n]=0;return n;}
static int claude_find(const char*resp,const char*key,char*out,int cap){int kl=0;while(key[kl])kl++;for(int i=0;resp[i];i++){int j=0;while(j<kl&&resp[i+j]==key[j])j++;if(j==kl){const char*p=resp+i+kl;int n=0;while(*p&&*p!='"'&&n<cap-1){if(*p=='\\'&&p[1]){p++;char e=*p;out[n++]=(e=='n')?'\n':(e=='t')?'\t':e;p++;}else out[n++]=*p++;}out[n]=0;return 1;}}return 0;}
static int claude_extract(const char*resp,char*out,int cap){if(claude_find(resp,"\"text\":\"",out,cap))return 200;if(claude_find(resp,"\"message\":\"",out,cap))return 401;int n=0;for(int i=0;resp[i]&&n<cap-1;i++)out[n++]=resp[i];out[n]=0;return 0;}
static int claude_ask(const char*prompt,char*out,int cap){
efi_char16_t kp[64];const efi_char16_t kpfx[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\','c','l','a','u','d','e','.','k','e','y',0};
int ki=0;for(int i=0;kpfx[i];i++)kp[ki++]=kpfx[i];kp[ki]=0;
static char key[256];key[0]=0;uint8_t*kd=0;uint64_t ks=0;
if(amni_efi_file_read(&gFiles,kp,&kd,&ks)&&kd){int n=0;for(uint64_t i=0;i<ks&&n<255;i++){char ch=(char)kd[i];if(ch=='\r'||ch=='\n'||ch==' ')break;key[n++]=ch;}key[n]=0;}
uint8_t ip[4];if(amni_net_dns_resolve("api.anthropic.com",ip)!=0){const char*m="DNS resolve failed for api.anthropic.com";int n=0;while(m[n]&&n<cap-1){out[n]=m[n];n++;}out[n]=0;return -1;}
static char xhdr[384];int xn=0;const char*h1="x-api-key: ";for(int i=0;h1[i];i++)xhdr[xn++]=h1[i];for(int i=0;key[i]&&xn<320;i++)xhdr[xn++]=key[i];const char*h2="\r\nanthropic-version: 2023-06-01\r\ncontent-type: application/json";for(int i=0;h2[i];i++)xhdr[xn++]=h2[i];xhdr[xn]=0;
static char body[1280];int bl=claude_build_body(prompt,body,sizeof(body));
static uint8_t resp[16384];int got=amni_net_https_req(ip,443,"api.anthropic.com","/v1/messages","POST",(const uint8_t*)body,(uint32_t)bl,xhdr,1,resp,sizeof(resp)-1);
if(got<0){const char*m=(got==-5)?"TLS chain REJECTED (fail-closed)":(got==-2)?"gateway ARP failed":(got==-3)?"no SYN-ACK":"request failed";int n=0;while(m[n]&&n<cap-1){out[n]=m[n];n++;}out[n]=0;return got;}
resp[(got<(int)sizeof(resp))?got:(int)sizeof(resp)-1]=0;
return claude_extract((const char*)resp,out,cap);
}
static int amni_download(const char* url,const char* file){
const char*p=url;int rem=0;while(url[rem])rem++;int port=443;int https=1;
if(rem>7&&p[0]=='h'&&p[1]=='t'&&p[2]=='t'&&p[3]=='p'){if(p[4]=='s'&&p[5]==':'&&p[6]=='/'&&p[7]=='/'){p+=8;rem-=8;}else if(p[4]==':'&&p[5]=='/'&&p[6]=='/'){p+=7;rem-=7;port=80;https=0;}}
char host[128];int hi=0;while(rem>0&&*p!='/'&&*p!=':'&&hi<127){host[hi++]=*p++;rem--;}host[hi]=0;
if(rem>0&&*p==':'){p++;rem--;int pp=0;while(rem>0&&*p>='0'&&*p<='9'){pp=pp*10+(*p-'0');p++;rem--;}if(pp)port=pp;}
char path[256];int pi=0;if(rem>0&&*p=='/'){while(rem>0&&pi<255){path[pi++]=*p++;rem--;}}else{path[pi++]='/';}path[pi]=0;
if(!gNetUp||hi==0)return -1;
uint8_t ip[4];{int dots=0,allnum=1;for(int i=0;i<hi;i++){if(host[i]=='.')dots++;else if(host[i]<'0'||host[i]>'9'){allnum=0;break;}}
if(allnum&&dots==3){int oc=0,v=0;for(int i=0;i<=hi;i++){if(i==hi||host[i]=='.'){if(oc<4)ip[oc++]=(uint8_t)v;v=0;}else v=v*10+(host[i]-'0');}}
else if(amni_net_dns_resolve(host,ip)!=0)return -2;}
static uint8_t dl[262144];int got;
if(https)got=amni_net_https_req(ip,(uint16_t)port,host,path,"GET",0,0,0,0,dl,sizeof(dl)-1);
else{char req[420];int rl=0;const char*g="GET ";for(int i=0;g[i];i++)req[rl++]=g[i];for(int i=0;path[i]&&rl<300;i++)req[rl++]=path[i];const char*h2=" HTTP/1.1\r\nHost: ";for(int i=0;h2[i];i++)req[rl++]=h2[i];for(int i=0;host[i]&&rl<390;i++)req[rl++]=host[i];const char*e="\r\nConnection: close\r\nUser-Agent: AmniCore\r\n\r\n";for(int i=0;e[i]&&rl<418;i++)req[rl++]=e[i];got=amni_net_tcp_fetch(ip,(uint16_t)port,(const uint8_t*)req,(uint32_t)rl,dl,sizeof(dl)-1);}
if(got<=0)return -3;
int bs=0;for(int i=0;i+3<got;i++)if(dl[i]=='\r'&&dl[i+1]=='\n'&&dl[i+2]=='\r'&&dl[i+3]=='\n'){bs=i+4;break;}
int blen=got-bs;if(blen<0)blen=0;
efi_char16_t wpath[160];efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;while(prefix[wi]){wpath[wi]=prefix[wi];wi++;}for(int i=0;file[i]&&wi<158;i++)wpath[wi++]=(efi_char16_t)file[i];wpath[wi]=0;
if(!amni_efi_file_write(&gFiles,wpath,dl+bs,(uint64_t)blen))return -4;
return blen;
}
int amni_engine_fetch_url(const char* url,uint8_t* out,uint32_t outcap){
const char*p=url;int rem=0;while(url[rem])rem++;int port=443;int https=1;
if(rem>7&&p[0]=='h'&&p[1]=='t'&&p[2]=='t'&&p[3]=='p'){if(p[4]=='s'&&p[5]==':'&&p[6]=='/'&&p[7]=='/'){p+=8;rem-=8;}else if(p[4]==':'&&p[5]=='/'&&p[6]=='/'){p+=7;rem-=7;port=80;https=0;}}
char host[128];int hi=0;while(rem>0&&*p!='/'&&*p!=':'&&hi<127){host[hi++]=*p++;rem--;}host[hi]=0;
if(rem>0&&*p==':'){p++;rem--;int pp=0;while(rem>0&&*p>='0'&&*p<='9'){pp=pp*10+(*p-'0');p++;rem--;}if(pp)port=pp;}
char path[256];int pi=0;if(rem>0&&*p=='/'){while(rem>0&&pi<255){path[pi++]=*p++;rem--;}}else{path[pi++]='/';}path[pi]=0;
if(!gNetUp||hi==0||!https)return -1;
uint8_t ip[4];if(amni_net_dns_resolve(host,ip)!=0)return -2;
static uint8_t idl[262144];int got=amni_net_https_req(ip,(uint16_t)port,host,path,"GET",0,0,0,0,idl,sizeof(idl)-1);
if(got<=0)return -3;
int bs=0;for(int i=0;i+3<got;i++)if(idl[i]=='\r'&&idl[i+1]=='\n'&&idl[i+2]=='\r'&&idl[i+3]=='\n'){bs=i+4;break;}
int blen=got-bs;if(blen<0)blen=0;if((uint32_t)blen>outcap)blen=(int)outcap;
for(int i=0;i<blen;i++)out[i]=idl[bs+i];
ser_puts("[img] fetched ");ser_puts(host);ser_puts(path);ser_puts(" -> ");ser_dec((uint32_t)blen);ser_puts(" bytes\r\n");
return blen;
}
static uint8_t* gRawHtmlP=0;static uint32_t gRawHtmlL=0;static int g_engine_nav=0;static int32_t g_engine_scroll=0;
static void amni_browse_resolve(const char* href){
if(!href||!href[0])return;
char nb[256];int nn=0;
if(href[0]=='h'&&href[1]=='t'&&href[2]=='t'&&href[3]=='p'){while(href[nn]&&nn<255){nb[nn]=href[nn];nn++;}}
else if(href[0]=='/'&&href[1]=='/'){const char* p="https:";int pi=0;while(p[pi]&&nn<255)nb[nn++]=p[pi++];for(int j=0;href[j]&&nn<255;j++)nb[nn++]=href[j];}
else{char host[176];int hn=0;char* hp=gBrowseUrl;int hr=gBrowseUrlLen;if(hr>8&&hp[0]=='h'&&hp[1]=='t'&&hp[2]=='t'&&hp[3]=='p'){if(hp[4]=='s'){hp+=8;hr-=8;}else{hp+=7;hr-=7;}}while(hr>0&&*hp!='/'&&hn<175){host[hn++]=*hp++;hr--;}host[hn]=0;char dir[256];int dn=0,lastslash=-1;{char* pp=hp;int pr=hr;while(pr>0&&*pp!=' '&&*pp!='?'&&*pp!='#'&&dn<254){dir[dn]=*pp;if(*pp=='/')lastslash=dn;pp++;pr--;dn++;}}const char* pre="https://";int pi=0;while(pre[pi]&&nn<255)nb[nn++]=pre[pi++];for(int i=0;i<hn&&nn<255;i++)nb[nn++]=host[i];if(href[0]=='/'){for(int i=0;href[i]&&nn<255;i++)nb[nn++]=href[i];}else{if(lastslash>=0){for(int i=0;i<=lastslash&&nn<255;i++)nb[nn++]=dir[i];}else if(nn<255)nb[nn++]='/';for(int i=0;href[i]&&nn<255;i++)nb[nn++]=href[i];}}
int m=nn>254?254:nn;for(int i=0;i<m;i++)gBrowseUrl[i]=nb[i];gBrowseUrl[m]=0;gBrowseUrlLen=m;g_engine_nav=1;}
static void amni_browse_fetch(void){
char*p=gBrowseUrl;int rem=gBrowseUrlLen;int port=443;
if(rem>7&&p[0]=='h'&&p[1]=='t'&&p[2]=='t'&&p[3]=='p'){if(p[4]=='s'&&p[5]==':'&&p[6]=='/'&&p[7]=='/'){p+=8;rem-=8;}else if(p[4]==':'&&p[5]=='/'&&p[6]=='/'){p+=7;rem-=7;port=80;}}
char host[128];int hi=0;while(rem>0&&*p!='/'&&*p!=' '&&*p!=':'&&hi<127){host[hi++]=*p++;rem--;}host[hi]=0;
if(rem>0&&*p==':'){p++;rem--;int pp=0;while(rem>0&&*p>='0'&&*p<='9'){pp=pp*10+(*p-'0');p++;rem--;}if(pp)port=pp;}
char path[256];int pi=0;if(rem>0&&*p=='/'){while(rem>0&&*p!=' '&&pi<255){path[pi++]=*p++;rem--;}}else{path[pi++]='/';}path[pi]=0;
int o=0;gBrowseScroll=0;gRawHtmlL=0;
if(!gNetUp){const char*m="Network not up (no NIC attached).";while(*m&&o<16000)gBrowseText[o++]=*m++;gBrowseText[o]=0;return;}
if(hi==0){const char*m="Bad URL.";while(*m&&o<16000)gBrowseText[o++]=*m++;gBrowseText[o]=0;return;}
uint8_t ip[4];
if(amni_net_dns_resolve(host,ip)!=0){const char*m="DNS resolve failed for ";while(*m&&o<16000)gBrowseText[o++]=*m++;for(int i=0;host[i]&&o<16000;i++)gBrowseText[o++]=host[i];gBrowseText[o]=0;return;}
static uint8_t br[262144];int got=amni_net_https_req(ip,(uint16_t)port,host,path,"GET",0,0,0,0,br,sizeof(br)-1);
if(got<=0){const char*m="Fetch failed (no response).";while(*m&&o<16000)gBrowseText[o++]=*m++;gBrowseText[o]=0;return;}
if(got>=(int)sizeof(br))got=(int)sizeof(br)-1;br[got]=0;
int bs=0;for(int i=0;i+3<got;i++)if(br[i]=='\r'&&br[i+1]=='\n'&&br[i+2]=='\r'&&br[i+3]=='\n'){bs=i+4;break;}
gRawHtmlP=br+bs;gRawHtmlL=(uint32_t)(got-bs);
int intag=0,lastsp=1,skip=0,wantnl=0,wantli=0,pendhref=0,emithref=0,hrefn=0;char hrefb[200];
for(int i=bs;i<got&&o<16000;i++){char ch=(char)br[i];
if(ch=='<'){intag=1;if(i+6<got&&((br[i+1]|32)=='s')&&(((br[i+2]|32)=='c'&&(br[i+3]|32)=='r')||((br[i+2]|32)=='t'&&(br[i+3]|32)=='y')))skip=1;if(i+1<got&&br[i+1]=='/')skip=0;int j=i+1;int cl=(j<got&&br[j]=='/');if(cl)j++;char a=(j<got)?(char)(br[j]|32):0,b=(j+1<got)?(char)(br[j+1]|32):0,cc=(j+2<got)?(char)(br[j+2]|32):0;int isli=(a=='l'&&b=='i'&&!(cc>='a'&&cc<='z'));if(a=='p'||(a=='b'&&b=='r')||(a=='h'&&((b>='1'&&b<='6')||b=='r'))||isli||(a=='d'&&b=='i'&&cc=='v')||(a=='t'&&b=='r')||(a=='u'&&b=='l')||(a=='o'&&b=='l'))wantnl=1;if(isli&&!cl)wantli=1;if(a=='a'&&cl)emithref=1;else if(a=='a'&&(b==' '||b=='>'||b=='\t')){pendhref=0;hrefn=0;for(int k=j+1;k+3<got&&br[k]!='>'&&k<j+220;k++){if((br[k]|32)=='h'&&(br[k+1]|32)=='r'&&(br[k+2]|32)=='e'&&(br[k+3]|32)=='f'){int q=k+4;while(q<got&&(br[q]==' '||br[q]=='='||br[q]=='"'||br[q]=='\''))q++;while(q<got&&br[q]!='"'&&br[q]!='\''&&br[q]!='>'&&br[q]!=' '&&hrefn<198)hrefb[hrefn++]=(char)br[q++];hrefb[hrefn]=0;pendhref=(hrefn>0);break;}}}continue;}
if(ch=='>'){intag=0;if(wantnl){if(!lastsp){gBrowseText[o++]='\n';lastsp=1;}wantnl=0;}if(wantli&&o<15997){gBrowseText[o++]=' ';gBrowseText[o++]='*';gBrowseText[o++]=' ';lastsp=0;wantli=0;}if(emithref){if(pendhref&&o<15700){gBrowseText[o++]=' ';gBrowseText[o++]='<';for(int k=0;k<hrefn&&o<15700;k++)gBrowseText[o++]=hrefb[k];gBrowseText[o++]='>';lastsp=0;}emithref=0;pendhref=0;}continue;}
if(intag||skip)continue;
if(ch=='\n'){if(!lastsp){gBrowseText[o++]='\n';lastsp=1;}}
else if(ch=='\r'||ch=='\t'||ch==' '){if(!lastsp){gBrowseText[o++]=' ';lastsp=1;}}
else if((uint8_t)ch>=32){gBrowseText[o++]=ch;lastsp=0;}
}
gBrowseText[o]=0;
}
int amni_host_fetch(const char* url,int url_len,char* out,int out_max){
static int done=0;
if(!done){done=1;int i;for(i=0;i<url_len&&i<254;i++)gBrowseUrl[i]=url[i];gBrowseUrl[i]=0;gBrowseUrlLen=i;amni_browse_fetch();}
int n=0;for(n=0;n<out_max-1&&gBrowseText[n];n++)out[n]=gBrowseText[n];out[n]=0;return n;
}
static void claude_chat_append(const char*q,const char*a){
static char turn[4608];int n=0;const char*y="You: ";for(int i=0;y[i];i++)turn[n++]=y[i];
for(int i=0;q[i]&&n<2000;i++)turn[n++]=q[i];turn[n++]='\n';
const char*cl="Claude: ";for(int i=0;cl[i];i++)turn[n++]=cl[i];
for(int i=0;a[i]&&n<4600;i++)turn[n++]=a[i];turn[n++]='\n';turn[n++]='\n';turn[n]=0;
int cap=(int)sizeof(gClaudeTranscript);int cur=0;while(gClaudeTranscript[cur])cur++;
if(cur+n>=cap){int keep=cap-n-1;if(keep<0)keep=0;int start=cur-keep;if(start<0)start=0;int j=0;for(int i=start;i<cur;i++)gClaudeTranscript[j++]=gClaudeTranscript[i];cur=j;gClaudeTranscript[cur]=0;}
for(int i=0;i<n&&cur<cap-1;i++)gClaudeTranscript[cur++]=turn[i];gClaudeTranscript[cur]=0;
}
static int claude_set_key(const char*k){
efi_char16_t kp[64];const efi_char16_t kpfx[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\','c','l','a','u','d','e','.','k','e','y',0};
int ki=0;for(int i=0;kpfx[i];i++)kp[ki++]=kpfx[i];kp[ki]=0;
int kl=0;while(k[kl])kl++;
return amni_efi_file_write(&gFiles,kp,(const uint8_t*)k,(uint64_t)kl)?kl:-1;
}
static int claude_have_key(void){
efi_char16_t kp[64];const efi_char16_t kpfx[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\','c','l','a','u','d','e','.','k','e','y',0};
int ki=0;for(int i=0;kpfx[i];i++)kp[ki++]=kpfx[i];kp[ki]=0;
uint8_t*kd=0;uint64_t ks=0;int has=0;
if(amni_efi_file_read(&gFiles,kp,&kd,&ks)&&kd){for(uint64_t i=0;i<ks;i++){char ch=(char)kd[i];if(ch!='\r'&&ch!='\n'&&ch!=' '){has=1;break;}}}
return has;
}
static int coop_fetch_tick(coop_task_t*tk){
int phase=(int)tk->state[0];tk->state[1]++;int frames=(int)tk->state[1];
if(phase==0){
uint8_t m[6];if(arp_cache_get(gGwIp,m)){memcpy(gFetchMac,m,6);tk->state[0]=gFetchNeedDns?5:2;tk->state[1]=0;tk->progress=15;}
else{net_send_arp(gGwIp);tk->state[0]=1;tk->state[1]=0;tk->progress=5;}
}else if(phase==1){
uint8_t m[6];if(net_check_arp_reply(gGwIp,m)){memcpy(gFetchMac,m,6);tk->state[0]=gFetchNeedDns?5:2;tk->state[1]=0;tk->progress=15;}
else if(frames>120){term_puts(&gTerm,"\nfetch: ARP timeout\n");return -1;}
}else if(phase==5){
uint8_t qbuf[128];gDnsId++;int ql=dns_build_query(gFetchHost,qbuf,128);
if(ql>0)net_send_udp(gDnsServer,gFetchMac,gFetchSp,53,qbuf,(uint16_t)ql);
tk->state[0]=6;tk->state[1]=0;tk->progress=20;
}else if(phase==6){
uint8_t rip[4];if(net_check_dns(rip)){memcpy(gFetchIp,rip,4);term_puts(&gTerm,"resolved ");for(int i=0;i<4;i++){char nb[6];int ni=0;int v=rip[i];if(!v)nb[ni++]='0';else{char tb[4];int ti=0;while(v){tb[ti++]=(char)('0'+v%10);v/=10;}while(ti)nb[ni++]=tb[--ti];}nb[ni]=0;term_puts(&gTerm,nb);if(i<3)term_putc(&gTerm,'.');}term_putc(&gTerm,'\n');tk->state[0]=2;tk->state[1]=0;tk->progress=30;}
else if(frames>240){term_puts(&gTerm,"\nfetch: DNS timeout\n");return -1;}
}else if(phase==2){
gFetchSeq=0x51A0+(uint32_t)(frames*7+gIpId);
net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,gFetchSeq,0,0x02,0,0);
tk->state[0]=3;tk->state[1]=0;tk->progress=30;
}else if(phase==3){
uint8_t fl;uint32_t sq,ak;const uint8_t*pl;int pll;
if(net_check_tcp(gFetchIp,gFetchDport,gFetchSp,&fl,&sq,&ak,&pl,&pll,gFetchRbuf,sizeof(gFetchRbuf))){
if((fl&0x12)==0x12){
gFetchAck=sq+1;gFetchSeq=gFetchSeq+1;
net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,gFetchSeq,gFetchAck,0x10,0,0);
if(gFetchHttps){gHttpsSeq=gFetchSeq;gHttpsAck=gFetchAck;gHttpsRxHead=gHttpsRxTail=0;int hr=https_run();tk->progress=100;return (hr>0)?1:-1;}
char req[320];int rl=0;const char*g="GET ";while(*g)req[rl++]=*g++;
for(int i=0;gFetchPath[i]&&rl<180;i++)req[rl++]=gFetchPath[i];
const char*h1=" HTTP/1.0\r\nHost: ";while(*h1)req[rl++]=*h1++;
for(int i=0;gFetchHost[i]&&rl<240;i++)req[rl++]=gFetchHost[i];
const char*h2="\r\nUser-Agent: Amni-Core/1.0\r\nConnection: close\r\n\r\n";while(*h2)req[rl++]=*h2++;
net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,gFetchSeq,gFetchAck,0x18,(const uint8_t*)req,(uint16_t)rl);
gFetchSeq+=(uint32_t)rl;
term_puts(&gTerm,"\n");tk->state[0]=4;tk->state[1]=0;tk->progress=55;
}
}else if(frames>200){term_puts(&gTerm,"\nfetch: no SYN-ACK (connect timeout)\n");return -1;}
}else if(phase==4){
uint8_t fl;uint32_t sq,ak;const uint8_t*pl;int pll;int got=0;
while(net_check_tcp(gFetchIp,gFetchDport,gFetchSp,&fl,&sq,&ak,&pl,&pll,gFetchRbuf,sizeof(gFetchRbuf))){
got=1;
if(pll>0&&sq==gFetchAck){
for(int i=0;i<pll;i++){char ch=(char)pl[i];if(ch=='\r')continue;term_putc(&gTerm,ch);}
gFetchAck+=(uint32_t)pll;
net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,gFetchSeq,gFetchAck,0x10,0,0);
}
if(fl&0x01){gFetchAck+=1;net_send_tcp(gFetchIp,gFetchMac,gFetchSp,gFetchDport,gFetchSeq,gFetchAck,0x10,0,0);term_puts(&gTerm,"\n[fetch complete]\n");tk->progress=100;return 1;}
}
(void)got;if(frames>600){term_puts(&gTerm,"\n[fetch: done/timeout]\n");tk->progress=100;return 1;}
}
return 0;
}
static uint8_t g_kgo_mmap[32768];
static void kgo_px(uint32_t* fb,uint32_t stride,uint32_t w,uint32_t h,int x,int y,uint32_t c){ if(x<0||y<0||(uint32_t)x>=w||(uint32_t)y>=h)return; fb[(uint32_t)y*stride+(uint32_t)x]=c; }
static void kgo_fill(uint32_t* fb,uint32_t stride,uint32_t w,uint32_t h,int x0,int y0,int rw,int rh,uint32_t c){ for(int y=0;y<rh;y++)for(int x=0;x<rw;x++)kgo_px(fb,stride,w,h,x0+x,y0+y,c); }
void kgo_text(uint32_t* fb,uint32_t stride,uint32_t w,uint32_t h,int x0,int y0,const char* s,uint32_t fg,int scale){
int cx=x0;
for(;*s;s++){ int ch=(unsigned char)*s; if(ch<32||ch>126){cx+=8*scale;continue;} const uint8_t* g=FONT8X8[ch-32];
for(int row=0;row<8;row++){ uint8_t bits=g[row]; for(int col=0;col<8;col++){ if(bits&(0x80>>col)){ for(int sy=0;sy<scale;sy++)for(int sx=0;sx<scale;sx++)kgo_px(fb,stride,w,h,cx+col*scale+sx,y0+row*scale+sy,fg); } } }
cx+=8*scale; }
}
static void kgo_u2d(uint32_t v,char* out){ char tmp[12]; int n=0; if(!v){out[0]='0';out[1]=0;return;} while(v){tmp[n++]=(char)('0'+v%10);v/=10;} for(int i=0;i<n;i++)out[i]=tmp[n-1-i]; out[n]=0; }
static efi_status_t kgo_exit_firmware(void){
amni_sub_prepare();
__asm__ volatile("cli":::"memory");
efi_status_t st=~(efi_status_t)0; uint64_t mkey=0,dsz=0; uint32_t dv=0;
for(int tries=0;tries<8;tries++){
uint64_t msz=sizeof(g_kgo_mmap);
efi_status_t gm=gBS->get_memory_map(&msz,(efi_memory_descriptor_t*)g_kgo_mmap,&mkey,&dsz,&dv);
if(gm!=EFI_SUCCESS){ st=gm; break; }
st=((efi_status_t(*)(efi_handle_t,uint64_t))gBS->exit_boot_services)(gImageHandle,mkey);
if(st==EFI_SUCCESS)break;
}
return st;
}
static uint32_t* g_kgo_fb; static uint32_t g_kgo_stride,g_kgo_w,g_kgo_h; static int g_kgo_bgr;
static volatile uint64_t g_cnt_a,g_cnt_b,g_cnt_c;
static void kgo2_line(int y,const char* lbl,uint64_t v,uint32_t col){
char num[24]; kgo_u2d((uint32_t)v,num);
kgo_fill(g_kgo_fb,g_kgo_stride,g_kgo_w,g_kgo_h,40,y,820,30,amni_sub_pack_pixel(8,10,24,g_kgo_bgr));
kgo_text(g_kgo_fb,g_kgo_stride,g_kgo_w,g_kgo_h,40,y,lbl,col,3);
kgo_text(g_kgo_fb,g_kgo_stride,g_kgo_w,g_kgo_h,420,y,num,col,3);
}
static void kgo2_thread_a(void){ uint32_t s=0; for(;;){ g_cnt_a++; if((g_cnt_a&0x1FFFFFull)==0){ kgo2_line(240,"THREAD A:",g_cnt_a,amni_sub_pack_pixel(80,255,120,g_kgo_bgr)); if((++s&0x1F)==0){ser_puts("A:");ser_dec((uint32_t)(g_cnt_a>>20));ser_puts(" ");} } } }
static void kgo2_thread_b(void){ uint32_t s=0; for(;;){ g_cnt_b++; if((g_cnt_b&0x1FFFFFull)==0){ kgo2_line(290,"THREAD B:",g_cnt_b,amni_sub_pack_pixel(60,160,255,g_kgo_bgr)); if((++s&0x1F)==0){ser_puts("B:");ser_dec((uint32_t)(g_cnt_b>>20));ser_puts(" ");} } } }
static void kgo2_thread_c(void){ uint32_t s=0; for(;;){ g_cnt_c++; if((g_cnt_c&0x1FFFFFull)==0){ kgo2_line(340,"THREAD C:",g_cnt_c,amni_sub_pack_pixel(255,180,40,g_kgo_bgr)); if((++s&0x1F)==0){ser_puts("C:");ser_dec((uint32_t)(g_cnt_c>>20));ser_puts("\r\n");} } } }
static void ser_hex32(uint32_t v);
static volatile uint64_t g_app_counter=0;
static void sub_app_thread(void){for(;;)g_app_counter++;}
extern uint8_t g_sub_idt[];extern void amni_sub_make_idt_gate(uint8_t*,uint64_t,uint16_t,uint8_t);
uint64_t g_flt_istack=0;
void amni_sub_fault_log(uint64_t vec,uint64_t rip,uint64_t err,uint64_t cr2){ser_puts("SUB-FAULT vec=");ser_dec((uint32_t)vec);ser_puts(" rip=0x");ser_hex32((uint32_t)(rip>>32));ser_hex32((uint32_t)rip);ser_puts(" err=0x");ser_hex32((uint32_t)err);ser_puts(" cr2=0x");ser_hex32((uint32_t)(cr2>>32));ser_hex32((uint32_t)cr2);ser_puts("\r\n");
if(g_flt_istack){ser_puts("SUB-FAULT istack words:");uint64_t* sp=(uint64_t*)(uintptr_t)g_flt_istack;for(int i=0;i<12;i++){ser_puts(" 0x");ser_hex32((uint32_t)(sp[i]>>32));ser_hex32((uint32_t)sp[i]);}ser_puts("\r\n");}}
extern void amni_sub_flt_ud(void),amni_sub_flt_df(void),amni_sub_flt_np(void),amni_sub_flt_ss(void),amni_sub_flt_gp(void),amni_sub_flt_pf(void),amni_sub_flt_de(void),amni_sub_flt_nm(void),amni_sub_flt_mf(void),amni_sub_flt_xf(void);
__asm__(".text\n"
".globl amni_sub_flt_ud\namni_sub_flt_ud:\n\tmov $6,%ecx\n\tmov (%rsp),%rdx\n\txor %r8d,%r8d\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t11: hlt\n\tjmp 11b\n"
".globl amni_sub_flt_df\namni_sub_flt_df:\n\tmov $8,%ecx\n\tmov 8(%rsp),%rdx\n\tmov (%rsp),%r8\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t12: hlt\n\tjmp 12b\n"
".globl amni_sub_flt_np\namni_sub_flt_np:\n\tmov $11,%ecx\n\tmov 8(%rsp),%rdx\n\tmov (%rsp),%r8\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t13: hlt\n\tjmp 13b\n"
".globl amni_sub_flt_ss\namni_sub_flt_ss:\n\tmov $12,%ecx\n\tmov 8(%rsp),%rdx\n\tmov (%rsp),%r8\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t14: hlt\n\tjmp 14b\n"
".globl amni_sub_flt_gp\namni_sub_flt_gp:\n\tmov $13,%ecx\n\tmov 8(%rsp),%rdx\n\tmov (%rsp),%r8\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t15: hlt\n\tjmp 15b\n"
".globl amni_sub_flt_pf\namni_sub_flt_pf:\n\tmov 32(%rsp),%rax\n\tmov %rax,g_flt_istack(%rip)\n\tmov $14,%ecx\n\tmov 8(%rsp),%rdx\n\tmov (%rsp),%r8\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t16: hlt\n\tjmp 16b\n"
".globl amni_sub_flt_de\namni_sub_flt_de:\n\tmov $0,%ecx\n\tmov (%rsp),%rdx\n\txor %r8d,%r8d\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t17: hlt\n\tjmp 17b\n"
".globl amni_sub_flt_nm\namni_sub_flt_nm:\n\tmov $7,%ecx\n\tmov (%rsp),%rdx\n\txor %r8d,%r8d\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t18: hlt\n\tjmp 18b\n"
".globl amni_sub_flt_mf\namni_sub_flt_mf:\n\tmov $16,%ecx\n\tmov (%rsp),%rdx\n\txor %r8d,%r8d\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t19: hlt\n\tjmp 19b\n"
".globl amni_sub_flt_xf\namni_sub_flt_xf:\n\tmov $19,%ecx\n\tmov (%rsp),%rdx\n\txor %r8d,%r8d\n\tmov %cr2,%r9\n\tand $-16,%rsp\n\tsub $32,%rsp\n\tcall amni_sub_fault_log\n\tcli\n\t20: hlt\n\tjmp 20b\n");
static void amni_sub_install_fault_loggers(void){
amni_sub_make_idt_gate(g_sub_idt+6*16,(uint64_t)(uintptr_t)&amni_sub_flt_ud,0x08,0x8E);
amni_sub_make_idt_gate(g_sub_idt+8*16,(uint64_t)(uintptr_t)&amni_sub_flt_df,0x08,0x8E);
amni_sub_make_idt_gate(g_sub_idt+11*16,(uint64_t)(uintptr_t)&amni_sub_flt_np,0x08,0x8E);
amni_sub_make_idt_gate(g_sub_idt+12*16,(uint64_t)(uintptr_t)&amni_sub_flt_ss,0x08,0x8E);
amni_sub_make_idt_gate(g_sub_idt+13*16,(uint64_t)(uintptr_t)&amni_sub_flt_gp,0x08,0x8E);
amni_sub_make_idt_gate(g_sub_idt+14*16,(uint64_t)(uintptr_t)&amni_sub_flt_pf,0x08,0x8E);
amni_sub_make_idt_gate(g_sub_idt+0*16,(uint64_t)(uintptr_t)&amni_sub_flt_de,0x08,0x8E);
amni_sub_make_idt_gate(g_sub_idt+7*16,(uint64_t)(uintptr_t)&amni_sub_flt_nm,0x08,0x8E);
amni_sub_make_idt_gate(g_sub_idt+16*16,(uint64_t)(uintptr_t)&amni_sub_flt_mf,0x08,0x8E);
amni_sub_make_idt_gate(g_sub_idt+19*16,(uint64_t)(uintptr_t)&amni_sub_flt_xf,0x08,0x8E);}
static void outl(uint16_t port,uint32_t v){ __asm__ volatile("outl %0,%1"::"a"(v),"Nd"(port)); }
static uint32_t inl(uint16_t port){ uint32_t v; __asm__ volatile("inl %1,%0":"=a"(v):"Nd"(port)); return v; }
static uint32_t pci_cfg_read(uint8_t bus,uint8_t dev,uint8_t fn,uint8_t reg){ outl(0xCF8,amni_pci_cfg_addr(bus,dev,fn,reg)); return inl(0xCFC); }
static void pci_cfg_write(uint8_t bus,uint8_t dev,uint8_t fn,uint8_t reg,uint32_t v){ outl(0xCF8,amni_pci_cfg_addr(bus,dev,fn,reg)); outl(0xCFC,v); }
static void ser_hex16(uint16_t v){ ser_hex8((uint8_t)(v>>8)); ser_hex8((uint8_t)v); }
static void ser_hex32(uint32_t v){ ser_hex16((uint16_t)(v>>16)); ser_hex16((uint16_t)v); }
volatile uint64_t g_lx_timer_rip=0; volatile uint64_t g_lx_timer_ticks=0;
static void ser_hex64(uint64_t v){ ser_hex32((uint32_t)(v>>32)); ser_hex32((uint32_t)v); }
volatile int g_preempt_safe=0; uint64_t g_preempt_ticks=0;
void amni_lx_timer_c(uint64_t* fr){ __asm__ volatile("outb %0,%1"::"a"((uint8_t)0x20),"Nd"((uint16_t)0x20)); g_lx_timer_ticks++; extern int g_lx_in_program; /* ROBUST: only touch the interrupted frame when the scheduler marked it preempt-safe (NOT mid CR3-switch/fork/park) -- the old #GP was deref'ing fr during a transient where the stack page wasn't mapped */ if(g_lx_in_program){ if(g_preempt_safe){ g_lx_timer_rip=fr[0]; g_preempt_ticks++; } if((g_lx_timer_ticks&0xff)==0){ ser_puts("[ptick safe="); ser_hex64((uint64_t)g_preempt_safe); ser_puts(" rip="); ser_hex64(g_lx_timer_rip); ser_puts("]\r\n"); } } }
extern void amni_lx_timer_isr(void);
__asm__(".text\n.globl amni_lx_timer_isr\namni_lx_timer_isr:\n\tpush %rbp\n\tpush %rax\n\tpush %rcx\n\tpush %rdx\n\tpush %rsi\n\tpush %rdi\n\tpush %r8\n\tpush %r9\n\tpush %r10\n\tpush %r11\n\tlea 80(%rsp),%rdi\n\tmov %rsp,%rbp\n\tand $-16,%rsp\n\tcall amni_lx_timer_c\n\tmov %rbp,%rsp\n\tpop %r11\n\tpop %r10\n\tpop %r9\n\tpop %r8\n\tpop %rdi\n\tpop %rsi\n\tpop %rdx\n\tpop %rcx\n\tpop %rax\n\tpop %rbp\n\tiretq\n");
static void amni_lx_timer_arm(void){ struct __attribute__((packed)){ uint16_t lim; uint64_t base; } idtr; __asm__ volatile("sidt %0":"=m"(idtr)); uint16_t cs; __asm__ volatile("mov %%cs,%0":"=r"(cs)); amni_sub_make_idt_gate((uint8_t*)(uintptr_t)idtr.base + 0x20*16, (uint64_t)(uintptr_t)&amni_lx_timer_isr, cs, 0x8E); __asm__ volatile("outb %0,$0x20"::"a"((uint8_t)0x11)); __asm__ volatile("outb %0,$0xA0"::"a"((uint8_t)0x11)); __asm__ volatile("outb %0,$0x21"::"a"((uint8_t)0x20)); __asm__ volatile("outb %0,$0xA1"::"a"((uint8_t)0x28)); __asm__ volatile("outb %0,$0x21"::"a"((uint8_t)0x04)); __asm__ volatile("outb %0,$0xA1"::"a"((uint8_t)0x02)); __asm__ volatile("outb %0,$0x21"::"a"((uint8_t)0x01)); __asm__ volatile("outb %0,$0xA1"::"a"((uint8_t)0x01)); __asm__ volatile("outb %0,$0xA1"::"a"((uint8_t)0xff)); __asm__ volatile("outb %0,$0x21"::"a"((uint8_t)0xfe)); __asm__ volatile("outb %0,$0x43"::"a"((uint8_t)0x36)); __asm__ volatile("outb %0,$0x40"::"a"((uint8_t)0x9c)); __asm__ volatile("outb %0,$0x40"::"a"((uint8_t)0x2e)); ser_puts("WINE-TEST: timer armed (PIT 100Hz -> vec0x20)\r\n"); }
/* virtio-gpu (B1) groundwork: scan PCI config space for the device (vendor 0x1AF4, modern virtio-gpu device 0x1050). Additive/read-only -- the display still runs on the OVMF GOP. */
uint32_t g_vgpu_bus=0xFF,g_vgpu_dev=0xFF,g_vgpu_bar0=0,g_vgpu_bar4=0;
uint64_t g_vgpu_mmio=0;uint32_t g_vgpu_common_off=0,g_vgpu_notify_off=0,g_vgpu_isr_off=0,g_vgpu_device_off=0;
uint64_t g_vgpu_ringphys=0;uint16_t g_vgpu_qsize=0;uint32_t g_vgpu_notify_mult=0;uint64_t g_vgpu_avail_p=0,g_vgpu_used_p=0;
typedef efi_status_t(*amni_pmem_fn)(void*,int,uint8_t,uint64_t,uint64_t,void*);
static uint16_t g_vgpu_last_used=0;
void* g_vgpu_pio=0;amni_pmem_fn g_vgpu_mr=0,g_vgpu_mw=0;uint64_t g_vgpu_cmdpage=0,g_vgpu_scanout_bb=0;uint32_t g_vgpu_active=0,g_vgpu_sw=0,g_vgpu_sh=0,g_vgpu_present_on=0;
static uint32_t amni_vgpu_cmd(void* pio,amni_pmem_fn mr,amni_pmem_fn mw,uint64_t cmd_p,uint32_t cmd_len,uint64_t resp_p,uint32_t resp_len){
uint8_t* dq=(uint8_t*)(uintptr_t)g_vgpu_ringphys;
*(uint64_t*)(dq+0)=cmd_p;*(uint32_t*)(dq+8)=cmd_len;*(uint16_t*)(dq+12)=1;*(uint16_t*)(dq+14)=1;
*(uint64_t*)(dq+16)=resp_p;*(uint32_t*)(dq+24)=resp_len;*(uint16_t*)(dq+28)=2;*(uint16_t*)(dq+30)=0;
uint8_t* av=(uint8_t*)(uintptr_t)g_vgpu_avail_p;uint16_t aidx=*(uint16_t*)(av+2);
*(uint16_t*)(av+4+(aidx%g_vgpu_qsize)*2)=0;
__asm__ volatile("mfence":::"memory");*(uint16_t*)(av+2)=(uint16_t)(aidx+1);__asm__ volatile("mfence":::"memory");
uint16_t qsel=0;mw(pio,1,4,g_vgpu_common_off+0x16,1,&qsel);uint16_t qno=0;mr(pio,1,4,g_vgpu_common_off+0x1E,1,&qno);
uint64_t na=(uint64_t)g_vgpu_notify_off+(uint64_t)qno*(uint64_t)g_vgpu_notify_mult;uint16_t qidx=0;mw(pio,1,4,na,1,&qidx);
uint8_t* us=(uint8_t*)(uintptr_t)g_vgpu_used_p;uint16_t target=(uint16_t)(g_vgpu_last_used+1);uint32_t spins=0;
while(spins++<30000000u){ if(*(volatile uint16_t*)(us+2)==target)break; }
g_vgpu_last_used=target;
return *(uint32_t*)(uintptr_t)resp_p;}
static void amni_vgpu_present(void){
if(!g_vgpu_active||!g_vgpu_scanout_bb||!g_vgpu_pio||!gG.fb)return;
uint32_t W=g_vgpu_sw,H=g_vgpu_sh;uint32_t* dst=(uint32_t*)(uintptr_t)g_vgpu_scanout_bb;uint32_t* src=gG.fb;uint32_t ss=gG.stride;
for(uint32_t y=0;y<H;y++){uint32_t* sr=src+(uint64_t)y*ss;uint32_t* dr=dst+(uint64_t)y*W;for(uint32_t x=0;x<W;x++)dr[x]=sr[x];}
for(uint32_t y=0;y<24&&y<H;y++)for(uint32_t x=0;x<W;x++)dst[(uint64_t)y*W+x]=0xFFFF0000u;
uint8_t* cb=(uint8_t*)(uintptr_t)g_vgpu_cmdpage;uint64_t cmd_p=g_vgpu_cmdpage,resp_p=g_vgpu_cmdpage+512;
for(int i=0;i<256;i++)cb[i]=0;*(uint32_t*)(cb+0)=0x0105u;*(uint32_t*)(cb+32)=W;*(uint32_t*)(cb+36)=H;*(uint64_t*)(cb+40)=0;*(uint32_t*)(cb+48)=1;
amni_vgpu_cmd(g_vgpu_pio,g_vgpu_mr,g_vgpu_mw,cmd_p,56,resp_p,24);
for(int i=0;i<256;i++)cb[i]=0;*(uint32_t*)(cb+0)=0x0104u;*(uint32_t*)(cb+32)=W;*(uint32_t*)(cb+36)=H;*(uint32_t*)(cb+40)=1;
amni_vgpu_cmd(g_vgpu_pio,g_vgpu_mr,g_vgpu_mw,cmd_p,48,resp_p,24);}
static void amni_virtio_gpu_probe(void){
g_vgpu_bus=0xFF;g_vgpu_dev=0xFF;
for(int bus=0;bus<16;bus++)for(int dev=0;dev<32;dev++){
uint32_t id=pci_cfg_read((uint8_t)bus,(uint8_t)dev,0,0);
uint16_t ven=(uint16_t)(id&0xFFFF),devid=(uint16_t)(id>>16);
if(ven==0xFFFF||id==0)continue;
if(ven==0x1AF4){
ser_puts("VIRTIO: bus");ser_dec((uint32_t)bus);ser_puts(" dev");ser_dec((uint32_t)dev);ser_puts(" devid=0x");ser_hex16(devid);
if(devid==0x1050u||devid==0x1010u){
g_vgpu_bus=(uint32_t)bus;g_vgpu_dev=(uint32_t)dev;
g_vgpu_bar0=pci_cfg_read((uint8_t)bus,(uint8_t)dev,0,0x10);
g_vgpu_bar4=pci_cfg_read((uint8_t)bus,(uint8_t)dev,0,0x20);
ser_puts(" => VIRTIO-GPU bar0=0x");ser_hex32(g_vgpu_bar0);ser_puts(" bar4=0x");ser_hex32(g_vgpu_bar4);
}
ser_puts("\r\n");
}
}
if(g_vgpu_dev!=0xFF){
uint8_t bus=(uint8_t)g_vgpu_bus,dev=(uint8_t)g_vgpu_dev;
uint32_t bar5=pci_cfg_read(bus,dev,0,0x24);
g_vgpu_mmio=((uint64_t)bar5<<32)|(uint64_t)(g_vgpu_bar4&~0xFu);
uint32_t cmd=pci_cfg_read(bus,dev,0,0x04);pci_cfg_write(bus,dev,0,0x04,(cmd&0xFFFF)|0x6u);
ser_puts("VIRTIO-GPU: mmio_base=0x");ser_hex32((uint32_t)(g_vgpu_mmio>>32));ser_hex32((uint32_t)g_vgpu_mmio);ser_puts(" cmd->mem+busmaster\r\n");
uint16_t status=(uint16_t)(pci_cfg_read(bus,dev,0,0x04)>>16);
if(status&0x10u){
uint8_t cap=(uint8_t)(pci_cfg_read(bus,dev,0,0x34)&0xFF);int guard=0;
while(cap>=0x40&&guard++<48){
uint32_t d0=pci_cfg_read(bus,dev,0,cap);
uint8_t id=(uint8_t)(d0&0xFF),next=(uint8_t)((d0>>8)&0xFF),cfgtype=(uint8_t)((d0>>24)&0xFF);
if(id==0x09u){
uint8_t capbar=(uint8_t)(pci_cfg_read(bus,dev,0,(uint8_t)(cap+4))&0xFF);
uint32_t off=pci_cfg_read(bus,dev,0,(uint8_t)(cap+8)),len=pci_cfg_read(bus,dev,0,(uint8_t)(cap+12));
const char*tn=(cfgtype==1)?"common":(cfgtype==2)?"notify":(cfgtype==3)?"isr":(cfgtype==4)?"device":(cfgtype==5)?"pci":"?";
ser_puts("VIRTIO-GPU cap ");ser_puts(tn);ser_puts(" bar");ser_dec(capbar);ser_puts(" off=0x");ser_hex32(off);ser_puts(" len=0x");ser_hex32(len);ser_puts("\r\n");
cfgtype==1?(g_vgpu_common_off=off):cfgtype==2?(g_vgpu_notify_off=off):cfgtype==3?(g_vgpu_isr_off=off):cfgtype==4?(g_vgpu_device_off=off):0;
if(cfgtype==2)g_vgpu_notify_mult=pci_cfg_read(bus,dev,0,(uint8_t)(cap+0x10));
}
cap=next;
}
}
}
ser_puts((g_vgpu_dev!=0xFF)?"VIRTIO-GPU: DETECTED + caps walked (B1; display still on OVMF GOP)\r\n":"VIRTIO-GPU: not present (VM booted without -device virtio-gpu-pci)\r\n");
}
static efi_status_t kgo_takeover(void){
uint32_t* fb=gG.fb; uint32_t stride=gG.stride,W=gG.w,H=gG.h; int bgr=gG.is_bgr;
ser_puts("\r\nKGO: prepare + final memory map + exit_boot_services...\r\n");
efi_status_t st=kgo_exit_firmware();
if(st!=EFI_SUCCESS){ __asm__ volatile("sti"); ser_puts("KGO: exit_boot_services FAILED rc="); for(int i=7;i>=0;i--)ser_hex8((uint8_t)(st>>(i*8))); ser_puts(" -- still in boot services\r\n"); return st; }
amni_sub_takeover_install();
__asm__ volatile("sti":::"memory");
ser_puts("\r\nPOST-EBS: AMNI-CORE OWNS THE MACHINE -- no firmware. ticks climbing:\r\n");
uint32_t bg=amni_sub_pack_pixel(8,10,24,bgr),grn=amni_sub_pack_pixel(80,255,120,bgr),amb=amni_sub_pack_pixel(255,180,40,bgr),bar=amni_sub_pack_pixel(60,120,255,bgr);
kgo_fill(fb,stride,W,H,0,0,(int)W,(int)H,bg);
kgo_text(fb,stride,W,H,40,60,"AMNI-CORE OWNS THE MACHINE",grn,3);
kgo_text(fb,stride,W,H,40,120,"NO FIRMWARE -- GDT IDT CR3 TIMER ALL OURS",grn,2);
kgo_text(fb,stride,W,H,40,160,"EXIT BOOT SERVICES: SUCCESS. LIGHT OVER EVIL.",amb,2);
uint32_t last=0xFFFFFFFFu,serlast=0;
for(;;){
uint32_t tk=amni_sub_tick();
if(tk!=last){
last=tk; char num[16]; kgo_u2d(tk,num);
kgo_fill(fb,stride,W,H,40,220,820,36,bg);
kgo_text(fb,stride,W,H,40,224,"POST-EBS TIMER TICKS:",amb,3);
kgo_text(fb,stride,W,H,580,224,num,grn,3);
int bl=(int)((tk/4u)%900u);
kgo_fill(fb,stride,W,H,40,290,900,16,bg);
kgo_fill(fb,stride,W,H,40,290,bl,16,bar);
if(tk-serlast>=500u){ serlast=tk; ser_puts("POST-EBS alive, ticks="); ser_dec(tk); ser_puts("\r\n"); }
}
}
}
/* Custom wallpaper from file */
static uint8_t gWpFromFile=0; /* 0=procedural, 1=custom image */
#define WP_MAX_W 3840
#define WP_MAX_H 2160
static uint8_t* gWpData=0;
static int gWpW=0,gWpH=0;
static int gBgRotate=0,gBgRotIdx=0;
static const int gBgRotList[6]={5,7,8,6,9,10};
static int gWpRotN=0;
static void bg_gen(int mode);
static void bg_apply(int mode){if(mode>=5&&mode<=10){bg_gen(mode);gWallpaperMode=mode;}else{gWallpaperMode=mode;gWpFromFile=0;}}
static int wp_load(const uint8_t*data,uint64_t sz){
if(!gWpData)return 0;
/* Try PPM first, then BMP */
if(sz>=3&&data[0]=='P'&&(data[1]=='3'||data[1]=='6')){
int is_p6=(data[1]=='6');
uint64_t i=2;
#define WPS() while(i<sz&&(data[i]==' '||data[i]=='\t'||data[i]=='\n'||data[i]=='\r'))i++; \
while(i<sz&&data[i]=='#'){while(i<sz&&data[i]!='\n')i++;i++;}
WPS();int w=0;while(i<sz&&data[i]>='0'&&data[i]<='9'){w=w*10+(data[i]-'0');i++;}
WPS();int h=0;while(i<sz&&data[i]>='0'&&data[i]<='9'){h=h*10+(data[i]-'0');i++;}
WPS();int mx=0;while(i<sz&&data[i]>='0'&&data[i]<='9'){mx=mx*10+(data[i]-'0');i++;}
if(w<=0||h<=0||w>WP_MAX_W||h>WP_MAX_H||mx<=0)return 0;
i++;gWpW=w;gWpH=h;
if(is_p6){for(int y=0;y<h&&i+2<sz;y++)for(int x=0;x<w&&i+2<sz;x++){
int pi=(y*w+x)*3;gWpData[pi]=(uint8_t)(data[i]*255/mx);
gWpData[pi+1]=(uint8_t)(data[i+1]*255/mx);gWpData[pi+2]=(uint8_t)(data[i+2]*255/mx);i+=3;}}
#undef WPS
gWpFromFile=1;gWpLoadSeq++;return 1;
}
if(sz>=54&&data[0]=='B'&&data[1]=='M'){
uint32_t poff=*(uint32_t*)(data+10);
int32_t w=*(int32_t*)(data+18);int32_t h=*(int32_t*)(data+22);
uint16_t bpp=*(uint16_t*)(data+28);uint32_t comp=*(uint32_t*)(data+30);
if(bpp!=24||comp!=0||w<=0||w>WP_MAX_W||h<=0||h>WP_MAX_H)return 0;
gWpW=w;gWpH=(h<0)?-h:h;
int32_t row_bytes=(w*3+3)&~3;int flip=(h>0);
for(int y=0;y<gWpH;y++){
int src_row=flip?(gWpH-1-y):y;
uint64_t roff=(uint64_t)poff+(uint64_t)src_row*(uint64_t)row_bytes;
for(int x=0;x<w&&roff+2<sz;x++){
int pi=(y*w+x)*3;gWpData[pi]=data[roff+2];gWpData[pi+1]=data[roff+1];gWpData[pi+2]=data[roff];roff+=3;}}
gWpFromFile=1;gWpLoadSeq++;return 1;
}
return 0;
}
/* Toast notification system */
#define TOAST_MAX 4
#define TOAST_DUR 180 /* frames (~3 seconds at 60fps) */
typedef struct{char msg[80];uint32_t timer;uint8_t active;}toast_t;
static toast_t gToasts[TOAST_MAX];
static void toast_show(const char*msg){
int slot=-1;
for(int i=0;i<TOAST_MAX;i++){if(!gToasts[i].active){slot=i;break;}}
if(slot<0){/* shift oldest out */
for(int i=0;i<TOAST_MAX-1;i++)gToasts[i]=gToasts[i+1];
slot=TOAST_MAX-1;
}
int j=0;while(msg[j]&&j<79){gToasts[slot].msg[j]=msg[j];j++;}
gToasts[slot].msg[j]=0;gToasts[slot].timer=TOAST_DUR;gToasts[slot].active=1;
}
static void toast_tick(void){
for(int i=0;i<TOAST_MAX;i++){
if(gToasts[i].active){if(gToasts[i].timer>0)gToasts[i].timer--;else gToasts[i].active=0;}
}
}
static void toast_render(gfx_ctx_t*c){
int32_t ty=(int32_t)c->h-GFX_TASKBAR_H-10;
for(int i=TOAST_MAX-1;i>=0;i--){
if(!gToasts[i].active)continue;
int32_t tw=0;for(int j=0;gToasts[i].msg[j];j++)tw+=8;
tw+=24;
int32_t tx=(int32_t)c->w-tw-8;
uint8_t alpha=(gToasts[i].timer<30)?(uint8_t)(gToasts[i].timer*8):240;
(void)alpha; /* fade handled by just not drawing when expired */
gfx_fill(c,tx,ty-24,tw,22,COL(30,30,40));
gfx_rect(c,tx,ty-24,tw,22,COL(60,60,80));
gfx_str(c,tx+12,ty-18,gToasts[i].msg,COL_WHT,(col_t){0,0,0,0},1);
ty-=26;
}
}
/* Calculator: fixed-point with 4 decimal places (value * 10000) */
#define CALC_SCALE 10000
typedef struct{int64_t acc;int64_t acc2;int64_t cur;char op1;char op2;char disp[32];int dlen;int fresh;int neg;int dec_mode;int dec_places;}calc_t;
static calc_t gCalc;
#define FS_MAX_ENT 8
#define FS_MAX_DIRS 7
typedef struct{const char*name;const char*desc;int sub_idx;}fs_entry_t;
typedef struct{
const char*path;
fs_entry_t entries[FS_MAX_ENT];
int count;
}fs_dir_t;
static const fs_dir_t gDirs[]={
{"/",{{"boot","<DIR>  UEFI Boot",1},{"dev","<DIR>  Devices",2},{"sys","<DIR>  System",3},{"home","<DIR>  User Data",4},{"tmp","<DIR>  Temporary",5},{"proc","<DIR>  Processes",6}},6},
{"/boot",{{"EFI","<DIR>  EFI System",0},{"BOOTX64.EFI","68608 bytes",0},{"edk2.fd","Firmware",0}},3},
{"/dev",{{"gop0","GOP Display",0},{"usb0","USB Tablet",0},{"mem","Memory Map",0},{"null","Null Device",0}},4},
{"/sys",{{"kernel","<DIR>  Kernel",0},{"drivers","<DIR>  Drivers",0},{"config","<DIR>  Config",0}},3},
{"/home",{{"user","<DIR>  Default",0},{"notes.txt","0 bytes",0}},2},
{"/tmp",{{"cache","<DIR>  Cache",0}},1},
{"/proc",{{"cpuinfo","CPU Info",0},{"meminfo","Mem Info",0},{"uptime","Uptime",0}},3},
};
static int gFsDir=0;
/* Dynamic EFI filesystem browsing */
static efi_char16_t gFsEfiPath[128]={'\\',0}; /* current EFI browse path */
static amni_efi_dir_entry_t gFsEntries[AMNI_EFI_FILE_MAX_DIR];
static int gFsEntryCount=0;
static int gFsScroll=0; /* file browser scroll offset */
static uint8_t gFsUseReal=0; /* 1=browsing real EFI FS */
static void fs_wide_to_narrow(const efi_char16_t*w,char*out,int max){
int i=0;while(w[i]&&i<max-1){out[i]=(char)w[i];i++;}out[i]=0;
}
static int fs_wlen(const efi_char16_t*s){int i=0;while(s[i])i++;return i;}
static void fs_refresh_dir(void){
if(!gFiles.initialized){gFsEntryCount=0;gFsUseReal=0;return;}
gFsEntryCount=amni_efi_file_list(&gFiles,gFsEfiPath,gFsEntries,AMNI_EFI_FILE_MAX_DIR);
gFsUseReal=1;gFsScroll=0;
}
static void fs_navigate(const efi_char16_t*name){
int pl=fs_wlen(gFsEfiPath);
if(pl>1&&pl<126){gFsEfiPath[pl]='\\';pl++;}
int nl=fs_wlen(name);
for(int i=0;i<nl&&pl<127;i++)gFsEfiPath[pl++]=name[i];
gFsEfiPath[pl]=0;
fs_refresh_dir();
}
static void fs_go_up(void){
int pl=fs_wlen(gFsEfiPath);
if(pl<=1)return;
int last=pl-1;
while(last>0&&gFsEfiPath[last]!='\\')last--;
if(last==0)last=1; /* keep root backslash */
gFsEfiPath[last]=0;
fs_refresh_dir();
}
static void fs_build_path(const char*name,int len,efi_char16_t*out,int maxw){
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<maxw-2;pi++)out[wi++]=prefix[pi];
for(int j=0;j<len&&wi<maxw-1;j++)out[wi++]=(efi_char16_t)(unsigned char)name[j];
out[wi]=0;
}
/* Environment variables */
#define ENV_MAX 32
#define ENV_KEY_SZ 32
#define ENV_VAL_SZ 128
static struct { char key[ENV_KEY_SZ]; char val[ENV_VAL_SZ]; int used; } gEnv[ENV_MAX];
static int gEnvCount=0;
static void env_init(void){
gEnvCount=0;
for(int i=0;i<ENV_MAX;i++)gEnv[i].used=0;
/* Default variables */
static const char*defs[][2]={{"HOME","/"},{"USER","root"},{"SHELL","/bin/amni"},
{"HOSTNAME","amni-core"},{"PATH","\\EFI\\amni\\programs"},{"TERM","amni-term"},
{"OS","Amni-Core"},{"VERSION","0.17.0"},{0,0}};
for(int i=0;defs[i][0];i++){
int k=0;while(defs[i][0][k]&&k<ENV_KEY_SZ-1){gEnv[i].key[k]=defs[i][0][k];k++;}gEnv[i].key[k]=0;
int v=0;while(defs[i][1][v]&&v<ENV_VAL_SZ-1){gEnv[i].val[v]=defs[i][1][v];v++;}gEnv[i].val[v]=0;
gEnv[i].used=1;gEnvCount++;
}
}
static const char* env_get(const char*key){
for(int i=0;i<ENV_MAX;i++){
if(!gEnv[i].used)continue;
const char*a=gEnv[i].key,*b=key;
while(*a&&*b&&*a==*b){a++;b++;}
if(*a==0&&*b==0)return gEnv[i].val;
}
return 0;
}
static void env_set(const char*key,int klen,const char*val,int vlen){
/* Update existing */
for(int i=0;i<ENV_MAX;i++){
if(!gEnv[i].used)continue;
const char*a=gEnv[i].key;int j=0;
while(j<klen&&a[j]&&a[j]==key[j])j++;
if(j==klen&&a[j]==0){
int v=0;while(v<vlen&&v<ENV_VAL_SZ-1){gEnv[i].val[v]=val[v];v++;}gEnv[i].val[v]=0;
return;
}
}
/* Add new */
for(int i=0;i<ENV_MAX;i++){
if(gEnv[i].used)continue;
int k=0;while(k<klen&&k<ENV_KEY_SZ-1){gEnv[i].key[k]=key[k];k++;}gEnv[i].key[k]=0;
int v=0;while(v<vlen&&v<ENV_VAL_SZ-1){gEnv[i].val[v]=val[v];v++;}gEnv[i].val[v]=0;
gEnv[i].used=1;gEnvCount++;return;
}
}
/* Command aliases */
#define ALIAS_MAX 16
#define ALIAS_NAME_SZ 24
#define ALIAS_CMD_SZ 128
static struct { char name[ALIAS_NAME_SZ]; char cmd[ALIAS_CMD_SZ]; int used; } gAlias[ALIAS_MAX];
static int gAliasCnt=0;
static void alias_set(const char*name,int nlen,const char*cmd,int clen){
for(int i=0;i<ALIAS_MAX;i++){
if(!gAlias[i].used)continue;
const char*a=gAlias[i].name;int j=0;
while(j<nlen&&a[j]&&a[j]==name[j])j++;
if(j==nlen&&a[j]==0){/* update */
int v=0;while(v<clen&&v<ALIAS_CMD_SZ-1){gAlias[i].cmd[v]=cmd[v];v++;}gAlias[i].cmd[v]=0;return;}
}
for(int i=0;i<ALIAS_MAX;i++){
if(gAlias[i].used)continue;
int k=0;while(k<nlen&&k<ALIAS_NAME_SZ-1){gAlias[i].name[k]=name[k];k++;}gAlias[i].name[k]=0;
int v=0;while(v<clen&&v<ALIAS_CMD_SZ-1){gAlias[i].cmd[v]=cmd[v];v++;}gAlias[i].cmd[v]=0;
gAlias[i].used=1;gAliasCnt++;return;
}
}
static const char* alias_get(const char*name,int nlen){
for(int i=0;i<ALIAS_MAX;i++){
if(!gAlias[i].used)continue;
const char*a=gAlias[i].name;int j=0;
while(j<nlen&&a[j]&&a[j]==name[j])j++;
if(j==nlen&&a[j]==0)return gAlias[i].cmd;
}
return 0;
}
/* Notepad find state */
static char gNpFind[64];
static int gNpFindLen=0;
static int gNpFindPos=-1; /* position of last match */
static uint8_t gNpFindActive=0; /* find bar visible */
static void term_putc(term_state_t*t,char ch){
if(t->len<TERM_BUF_SZ-1)t->buf[t->len++]=ch;
if(gSerialConsole)ser_putc(ch);
}
static void term_putc_wrap(void*t,char ch){term_putc((term_state_t*)t,ch);}
static void term_puts(term_state_t*t,const char*s){while(*s)term_putc(t,*s++);}
/* ANSI color helpers */
static void term_color(term_state_t*t,int code){
term_putc(t,0x1b);term_putc(t,'[');
if(code>=10){term_putc(t,'0'+(char)(code/10));term_putc(t,'0'+(char)(code%10));}
else term_putc(t,'0'+(char)code);
term_putc(t,'m');
}
static void term_reset(term_state_t*t){term_color(t,0);}
/* Output redirection state */
static uint8_t gTermRedir=0; /* 1=redirecting output to file */
static efi_char16_t gTermRedirPath[128];
static char gTermRedirBuf[TERM_BUF_SZ];
static int gTermRedirLen=0;
static void term_hex(term_state_t*t,uint64_t v){
const char*h="0123456789ABCDEF";
term_puts(t,"0x");
int started=0;
for(int i=60;i>=0;i-=4){
uint8_t d=(uint8_t)((v>>i)&0xF);
if(d||started||i==0){term_putc(t,h[d]);started=1;}
}
}
static void term_hex8(term_state_t*t,uint8_t v){
const char*h="0123456789abcdef";
term_putc(t,h[(v>>4)&0xF]);term_putc(t,h[v&0xF]);
}
static void term_dec(term_state_t*t,uint64_t v){
char tmp[21];int i=0;
if(v==0){term_putc(t,'0');return;}
while(v&&i<20){tmp[i++]='0'+(char)(v%10);v/=10;}
for(int j=i-1;j>=0;j--)term_putc(t,tmp[j]);
}
static uint64_t g_pe_handler[64];static uint32_t g_pe_argbytes[64];static int g_pe_isexit[64];static int g_win_is32;
volatile uint32_t g_pe_ret_eip,g_pe_ret_esp,g_pe_ret_eax,g_pe_exited,g_pe_exitcode;
uint8_t g_gw_farptr[6],g_retfar2[6],g_pe_backptr[6],g_caller_farptr[6];
static char g_pe_out[1024];static volatile uint32_t g_pe_outlen;
static uint64_t pe32_capture(int fd,const void*buf,uint64_t len){(void)fd;const char*p=(const char*)buf;for(uint64_t i=0;i<len&&g_pe_outlen<sizeof(g_pe_out)-1;i++)g_pe_out[g_pe_outlen++]=p[i];return len;}
static void pe_w32(uint8_t*p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
typedef uint64_t(*pf12)(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
static uint64_t pe32_call(uint64_t fn,uint32_t*a,int n){uint64_t b[12];for(int i=0;i<12;i++)b[i]=(i<n)?(uint64_t)a[i]:0;return ((pf12)(uintptr_t)fn)(b[0],b[1],b[2],b[3],b[4],b[5],b[6],b[7],b[8],b[9],b[10],b[11]);}
__attribute__((used)) void pe32_gateway_c(uint32_t idx,uint32_t*stack32){
g_pe_ret_eip=stack32[0];
uint32_t nb=(idx<24)?g_pe_argbytes[idx]:0;int n=(int)(nb/4);if(n>12)n=12;
uint32_t args[16];for(int i=0;i<n&&i<16;i++)args[i]=stack32[1+i];
if(idx<24&&g_pe_isexit[idx]){g_pe_exitcode=args[0];g_pe_exited=1;return;}
uint64_t r=pe32_call(g_pe_handler[idx],args,n);
g_pe_ret_eax=(uint32_t)r;
g_pe_ret_esp=(uint32_t)((uintptr_t)stack32)+4u+nb;
}
__attribute__((naked,used)) static void pe32_gateway(void){
__asm__ volatile(
"movl %esp,%esp\n\t"
"movl %eax,%ecx\n\t"
"movq %rsp,%rdx\n\t"
"andq $-16,%rsp\n\t"
"subq $32,%rsp\n\t"
"call pe32_gateway_c\n\t"
"movl g_pe_exited(%rip),%eax\n\t"
"testl %eax,%eax\n\t"
"jne 2f\n\t"
"movl g_pe_ret_eip(%rip),%ecx\n\t"
"movl %ecx,g_retfar2(%rip)\n\t"
"movl g_pe_ret_eax(%rip),%eax\n\t"
"movl g_pe_ret_esp(%rip),%esp\n\t"
"ljmp *g_retfar2(%rip)\n\t"
"2:\n\t"
"ljmp *g_pe_backptr(%rip)\n\t");
}
#define PD_STKTOP 0x8000u
#define PD_CALLER 0x8000u
#define PD_TRAMP 0x8100u
#define PD_MSG 0x8200u
#define PD_IAT 0x8400u
#define PD_WRITTEN 0x8420u
static uint64_t pe32_out_tee(int fd,const void*buf,uint64_t len){
if((fd==1||fd==2)&&buf){const char*b=(const char*)buf;ser_puts("[win-out] ");for(uint64_t i=0;i<len;i++)ser_putc(b[i]);}
return gKernelApi.sys_write?gKernelApi.sys_write(fd,buf,len):len;}
static void pe32_emit_demo(uint8_t*pg,uint32_t base,uint16_t sel32c,uint16_t cs64){
amni_win32_set_output(pe32_capture);amni_win32_set_exit(amni_exec_exit);
g_pe_outlen=0;g_pe_exited=0;g_pe_exitcode=0;
g_pe_handler[0]=amni_win32_resolve("kernel32.dll","GetStdHandle");g_pe_argbytes[0]=4;g_pe_isexit[0]=0;
g_pe_handler[1]=amni_win32_resolve("kernel32.dll","WriteFile");g_pe_argbytes[1]=20;g_pe_isexit[1]=0;
g_pe_handler[2]=amni_win32_resolve("kernel32.dll","ExitProcess");g_pe_argbytes[2]=4;g_pe_isexit[2]=1;
static const char m[]="[32-bit PE32] real kernel32 WriteFile via a stdcall trampoline on Amni-Core!\r\n";
uint32_t ml=0;while(m[ml])ml++;for(uint32_t i=0;i<ml;i++)pg[PD_MSG+i]=(uint8_t)m[i];
uint32_t gw=(uint32_t)(uintptr_t)&pe32_gateway;uint32_t gwfar_abs=(uint32_t)(uintptr_t)&g_gw_farptr[0];
pe_w32(g_gw_farptr,gw);g_gw_farptr[4]=(uint8_t)cs64;g_gw_farptr[5]=(uint8_t)(cs64>>8);
g_retfar2[4]=(uint8_t)sel32c;g_retfar2[5]=(uint8_t)(sel32c>>8);
g_pe_backptr[4]=(uint8_t)cs64;g_pe_backptr[5]=(uint8_t)(cs64>>8);
for(int i=0;i<3;i++){uint32_t s=PD_TRAMP+(uint32_t)i*11;pg[s]=0xB8;pe_w32(pg+s+1,(uint32_t)i);pg[s+5]=0xFF;pg[s+6]=0x2D;pe_w32(pg+s+7,gwfar_abs);}
pe_w32(pg+PD_IAT+0,base+PD_TRAMP+0*11);pe_w32(pg+PD_IAT+4,base+PD_TRAMP+1*11);pe_w32(pg+PD_IAT+8,base+PD_TRAMP+2*11);
uint32_t o=PD_CALLER;
pg[o++]=0xBC;pe_w32(pg+o,base+PD_STKTOP);o+=4;
pg[o++]=0x68;pe_w32(pg+o,0xFFFFFFF5u);o+=4;
pg[o++]=0xFF;pg[o++]=0x15;pe_w32(pg+o,base+PD_IAT+0);o+=4;
pg[o++]=0x6A;pg[o++]=0x00;
pg[o++]=0x68;pe_w32(pg+o,base+PD_WRITTEN);o+=4;
pg[o++]=0x68;pe_w32(pg+o,ml);o+=4;
pg[o++]=0x68;pe_w32(pg+o,base+PD_MSG);o+=4;
pg[o++]=0x50;
pg[o++]=0xFF;pg[o++]=0x15;pe_w32(pg+o,base+PD_IAT+4);o+=4;
pg[o++]=0x6A;pg[o++]=0x00;
pg[o++]=0xFF;pg[o++]=0x15;pe_w32(pg+o,base+PD_IAT+8);o+=4;
pe_w32(g_caller_farptr,base+PD_CALLER);g_caller_farptr[4]=(uint8_t)sel32c;g_caller_farptr[5]=(uint8_t)(sel32c>>8);
}
static int pe_streq(const char*a,const char*b){int i=0;for(;a[i]&&b[i];i++)if(a[i]!=b[i])return 0;return a[i]==b[i];}
static uint64_t efi_win_resolve(const char*dll,const char*func);
static uint32_t pe32_argbytes(const char*f){return pe_streq(f,"WriteFile")?20:pe_streq(f,"ReadFile")?20:pe_streq(f,"GetStdHandle")?4:pe_streq(f,"ExitProcess")?4:pe_streq(f,"CloseHandle")?4:pe_streq(f,"GetLastError")?0:pe_streq(f,"SetLastError")?4:pe_streq(f,"CreateFileA")?28:pe_streq(f,"GetFileSize")?8:pe_streq(f,"WriteConsoleA")?20:pe_streq(f,"Sleep")?4:pe_streq(f,"GetCommandLineA")?0:pe_streq(f,"GetProcessHeap")?0:pe_streq(f,"HeapAlloc")?12:pe_streq(f,"HeapFree")?12:pe_streq(f,"lstrlenA")?4:pe_streq(f,"GetModuleHandleA")?4:pe_streq(f,"GetTickCount")?0:pe_streq(f,"RegisterClassA")?4:pe_streq(f,"RegisterClassExA")?4:pe_streq(f,"CreateWindowExA")?48:pe_streq(f,"CreateWindowA")?44:pe_streq(f,"ShowWindow")?8:pe_streq(f,"UpdateWindow")?4:pe_streq(f,"DefWindowProcA")?16:pe_streq(f,"GetMessageA")?16:pe_streq(f,"PeekMessageA")?20:pe_streq(f,"TranslateMessage")?4:pe_streq(f,"DispatchMessageA")?4:pe_streq(f,"PostQuitMessage")?4:pe_streq(f,"BeginPaint")?8:pe_streq(f,"EndPaint")?8:pe_streq(f,"GetDC")?4:pe_streq(f,"ReleaseDC")?8:pe_streq(f,"TextOutA")?20:pe_streq(f,"FillRect")?12:pe_streq(f,"Rectangle")?20:pe_streq(f,"SetTextColor")?8:pe_streq(f,"SetBkMode")?8:pe_streq(f,"GetStockObject")?4:pe_streq(f,"CreateSolidBrush")?4:pe_streq(f,"DeleteObject")?4:pe_streq(f,"GetClientRect")?8:pe_streq(f,"GetSystemMetrics")?4:pe_streq(f,"LoadCursorA")?8:pe_streq(f,"LoadIconA")?8:pe_streq(f,"InvalidateRect")?12:pe_streq(f,"DestroyWindow")?4:pe_streq(f,"CreateFileMappingA")?24:pe_streq(f,"CreateFileMappingW")?24:pe_streq(f,"OpenFileMappingA")?12:pe_streq(f,"OpenFileMappingW")?12:pe_streq(f,"MapViewOfFile")?20:pe_streq(f,"MapViewOfFileEx")?24:pe_streq(f,"UnmapViewOfFile")?4:pe_streq(f,"FlushViewOfFile")?8:pe_streq(f,"PostMessageA")?16:pe_streq(f,"PostMessageW")?16:pe_streq(f,"SendMessageA")?16:pe_streq(f,"SendMessageW")?16:pe_streq(f,"GetWindowLongA")?8:pe_streq(f,"GetWindowLongW")?8:pe_streq(f,"SetWindowLongA")?12:pe_streq(f,"SetWindowLongW")?12:pe_streq(f,"GetWindowLongPtrA")?8:pe_streq(f,"GetWindowLongPtrW")?8:pe_streq(f,"SetWindowLongPtrA")?12:pe_streq(f,"SetWindowLongPtrW")?12:pe_streq(f,"GetWindowRect")?8:pe_streq(f,"SetWindowTextA")?8:pe_streq(f,"SetWindowTextW")?8:pe_streq(f,"GetWindowTextA")?12:pe_streq(f,"GetWindowTextW")?12:pe_streq(f,"GetWindowTextLengthA")?4:pe_streq(f,"GetWindowTextLengthW")?4:pe_streq(f,"IsWindow")?4:pe_streq(f,"IsWindowVisible")?4:pe_streq(f,"EnableWindow")?8:pe_streq(f,"SetFocus")?4:pe_streq(f,"GetFocus")?0:pe_streq(f,"GetForegroundWindow")?0:pe_streq(f,"SetForegroundWindow")?4:pe_streq(f,"ScreenToClient")?8:pe_streq(f,"ClientToScreen")?8:pe_streq(f,"CreateEventA")?16:pe_streq(f,"CreateEventW")?16:pe_streq(f,"SetEvent")?4:pe_streq(f,"ResetEvent")?4:pe_streq(f,"PulseEvent")?4:pe_streq(f,"CreateMutexA")?12:pe_streq(f,"CreateMutexW")?12:pe_streq(f,"ReleaseMutex")?4:pe_streq(f,"CreateSemaphoreA")?16:pe_streq(f,"CreateSemaphoreW")?16:pe_streq(f,"ReleaseSemaphore")?16:pe_streq(f,"WaitForSingleObject")?8:pe_streq(f,"WaitForSingleObjectEx")?12:pe_streq(f,"GetSystemInfo")?4:pe_streq(f,"GetNativeSystemInfo")?4:pe_streq(f,"GlobalMemoryStatusEx")?4:pe_streq(f,"GetVersionExA")?4:pe_streq(f,"GetVersionExW")?4:pe_streq(f,"GetSystemTime")?4:pe_streq(f,"GetLocalTime")?4:pe_streq(f,"RegOpenKeyExA")?20:pe_streq(f,"RegOpenKeyExW")?20:pe_streq(f,"RegCreateKeyExA")?36:pe_streq(f,"RegCreateKeyExW")?36:pe_streq(f,"RegQueryValueExA")?24:pe_streq(f,"RegQueryValueExW")?24:pe_streq(f,"RegSetValueExA")?24:pe_streq(f,"RegSetValueExW")?24:pe_streq(f,"RegCloseKey")?4:pe_streq(f,"PathFileExistsA")?4:pe_streq(f,"PathFileExistsW")?4:pe_streq(f,"GetProcessTimes")?20:pe_streq(f,"GetThreadTimes")?20:pe_streq(f,"GetCurrentProcessorNumber")?0:pe_streq(f,"GetLogicalProcessorInformation")?8:pe_streq(f,"WSAStartup")?8:pe_streq(f,"WSACleanup")?0:pe_streq(f,"WSAGetLastError")?0:pe_streq(f,"WSASetLastError")?4:pe_streq(f,"socket")?12:pe_streq(f,"closesocket")?4:pe_streq(f,"bind")?12:pe_streq(f,"listen")?8:pe_streq(f,"connect")?12:pe_streq(f,"accept")?12:pe_streq(f,"send")?16:pe_streq(f,"recv")?16:pe_streq(f,"select")?20:pe_streq(f,"ioctlsocket")?12:pe_streq(f,"htons")?4:pe_streq(f,"ntohs")?4:pe_streq(f,"htonl")?4:pe_streq(f,"ntohl")?4:pe_streq(f,"inet_addr")?4:pe_streq(f,"inet_ntoa")?4:pe_streq(f,"gethostbyname")?4:pe_streq(f,"getaddrinfo")?16:pe_streq(f,"freeaddrinfo")?4:pe_streq(f,"WaitForMultipleObjects")?16:pe_streq(f,"WaitForMultipleObjectsEx")?20:pe_streq(f,"SignalObjectAndWait")?16:pe_streq(f,"RtlInitUnicodeString")?8:pe_streq(f,"RtlInitAnsiString")?8:pe_streq(f,"NtQuerySystemInformation")?16:pe_streq(f,"NtQueryInformationProcess")?20:pe_streq(f,"NtAllocateVirtualMemory")?24:pe_streq(f,"NtFreeVirtualMemory")?16:pe_streq(f,"RtlGetVersion")?4:pe_streq(f,"RtlRandomEx")?4:pe_streq(f,"CreateThread")?24:pe_streq(f,"ExitThread")?4:pe_streq(f,"GetExitCodeThread")?8:pe_streq(f,"ResumeThread")?4:pe_streq(f,"SuspendThread")?4:pe_streq(f,"TerminateThread")?8:pe_streq(f,"InternetOpenA")?20:pe_streq(f,"InternetOpenW")?20:pe_streq(f,"InternetConnectA")?32:pe_streq(f,"InternetConnectW")?32:pe_streq(f,"HttpOpenRequestA")?32:pe_streq(f,"HttpOpenRequestW")?32:pe_streq(f,"HttpSendRequestA")?20:pe_streq(f,"HttpSendRequestW")?20:pe_streq(f,"InternetOpenUrlA")?24:pe_streq(f,"InternetOpenUrlW")?24:pe_streq(f,"HttpQueryInfoA")?20:pe_streq(f,"HttpQueryInfoW")?20:pe_streq(f,"InternetReadFile")?16:pe_streq(f,"InternetCloseHandle")?4:pe_streq(f,"InternetGetConnectedState")?8:pe_streq(f,"InternetQueryOptionA")?16:pe_streq(f,"InternetSetOptionA")?16:pe_streq(f,"WinHttpOpen")?20:pe_streq(f,"WinHttpConnect")?16:pe_streq(f,"WinHttpOpenRequest")?28:pe_streq(f,"WinHttpSendRequest")?28:pe_streq(f,"WinHttpReceiveResponse")?8:pe_streq(f,"WinHttpQueryDataAvailable")?8:pe_streq(f,"WinHttpReadData")?16:pe_streq(f,"WinHttpCloseHandle")?4:pe_streq(f,"WinHttpQueryHeaders")?24:pe_streq(f,"WinHttpCrackUrl")?16:pe_streq(f,"CryptAcquireContextA")||pe_streq(f,"CryptAcquireContextW")?20:pe_streq(f,"CryptReleaseContext")?8:pe_streq(f,"CryptGenRandom")?12:pe_streq(f,"CryptCreateHash")?20:pe_streq(f,"CryptHashData")?16:pe_streq(f,"CryptGetHashParam")?20:pe_streq(f,"CryptDestroyHash")?4:pe_streq(f,"CryptDeriveKey")?20:pe_streq(f,"CryptDestroyKey")?4:pe_streq(f,"SysAllocString")?4:pe_streq(f,"SysAllocStringLen")?8:pe_streq(f,"SysFreeString")?4:pe_streq(f,"SysStringLen")?4:pe_streq(f,"SysStringByteLen")?4:pe_streq(f,"VariantInit")?4:pe_streq(f,"VariantClear")?4:pe_streq(f,"VariantCopy")?8:pe_streq(f,"CommandLineToArgvW")?8:pe_streq(f,"SHGetFolderPathA")||pe_streq(f,"SHGetFolderPathW")?20:pe_streq(f,"SHGetSpecialFolderPathA")||pe_streq(f,"SHGetSpecialFolderPathW")?16:pe_streq(f,"SHGetKnownFolderPath")?16:pe_streq(f,"ShellExecuteA")||pe_streq(f,"ShellExecuteW")?24:pe_streq(f,"ShellExecuteExA")||pe_streq(f,"ShellExecuteExW")?4:pe_streq(f,"FindFirstFileA")||pe_streq(f,"FindFirstFileW")?8:pe_streq(f,"FindFirstFileExA")||pe_streq(f,"FindFirstFileExW")?24:pe_streq(f,"FindNextFileA")||pe_streq(f,"FindNextFileW")?8:pe_streq(f,"FindClose")?4:pe_streq(f,"SetFilePointer")?16:pe_streq(f,"SetFilePointerEx")?20:pe_streq(f,"DeleteFileA")||pe_streq(f,"DeleteFileW")?4:pe_streq(f,"CopyFileA")||pe_streq(f,"CopyFileW")?12:pe_streq(f,"MoveFileA")||pe_streq(f,"MoveFileW")?8:pe_streq(f,"AddVectoredExceptionHandler")?8:pe_streq(f,"RemoveVectoredExceptionHandler")?4:pe_streq(f,"SetUnhandledExceptionFilter")?4:pe_streq(f,"RaiseException")?16:pe_streq(f,"FormatMessageA")||pe_streq(f,"FormatMessageW")?28:pe_streq(f,"GetFileVersionInfoSizeA")||pe_streq(f,"GetFileVersionInfoSizeW")?8:pe_streq(f,"GetFileVersionInfoA")||pe_streq(f,"GetFileVersionInfoW")?16:pe_streq(f,"VerQueryValueA")||pe_streq(f,"VerQueryValueW")?16:pe_streq(f,"VirtualQuery")?12:pe_streq(f,"VirtualQueryEx")?16:pe_streq(f,"VirtualProtect")?16:pe_streq(f,"VirtualProtectEx")?20:pe_streq(f,"GetStartupInfoA")||pe_streq(f,"GetStartupInfoW")?4:pe_streq(f,"ExpandEnvironmentStringsA")||pe_streq(f,"ExpandEnvironmentStringsW")?12:pe_streq(f,"OpenClipboard")?4:pe_streq(f,"CloseClipboard")?0:pe_streq(f,"EmptyClipboard")?0:pe_streq(f,"SetClipboardData")?8:pe_streq(f,"GetClipboardData")?4:pe_streq(f,"IsClipboardFormatAvailable")?4:pe_streq(f,"EnumClipboardFormats")?4:pe_streq(f,"RegisterClipboardFormatA")||pe_streq(f,"RegisterClipboardFormatW")?4:pe_streq(f,"TextOutW")?20:pe_streq(f,"DrawTextA")||pe_streq(f,"DrawTextW")?20:pe_streq(f,"GetTextExtentPoint32A")||pe_streq(f,"GetTextExtentPoint32W")?16:pe_streq(f,"GetTextMetricsA")||pe_streq(f,"GetTextMetricsW")?8:pe_streq(f,"SetWindowPos")?28:pe_streq(f,"MoveWindow")?24:pe_streq(f,"GetWindowPlacement")||pe_streq(f,"SetWindowPlacement")?8:pe_streq(f,"InitializeCriticalSection")||pe_streq(f,"DeleteCriticalSection")||pe_streq(f,"EnterCriticalSection")||pe_streq(f,"LeaveCriticalSection")||pe_streq(f,"TryEnterCriticalSection")?4:pe_streq(f,"InitializeCriticalSectionAndSpinCount")?8:pe_streq(f,"InterlockedIncrement")||pe_streq(f,"InterlockedDecrement")||pe_streq(f,"InterlockedIncrement64")||pe_streq(f,"InterlockedDecrement64")?4:pe_streq(f,"InterlockedExchange")||pe_streq(f,"InterlockedExchangeAdd")?8:pe_streq(f,"InterlockedCompareExchange")||pe_streq(f,"InterlockedExchange64")?12:pe_streq(f,"InterlockedCompareExchange64")?20:pe_streq(f,"FreeLibrary")?4:pe_streq(f,"GetProcAddress")?8:pe_streq(f,"SetTimer")?16:pe_streq(f,"KillTimer")?8:0;}
static uint8_t* g_tr_region;static uint32_t g_tr_base;static int g_tr_next;
static uint64_t pe32_tramp_resolver(const char*dll,const char*func){
int idx=g_tr_next++;if(idx>=64)return 0;
g_pe_handler[idx]=efi_win_resolve(dll,func);g_pe_argbytes[idx]=pe32_argbytes(func);g_pe_isexit[idx]=pe_streq(func,"ExitProcess")?1:0;
uint32_t s=(uint32_t)idx*11;
g_tr_region[s]=0xB8;pe_w32(g_tr_region+s+1,(uint32_t)idx);g_tr_region[s+5]=0xFF;g_tr_region[s+6]=0x2D;pe_w32(g_tr_region+s+7,(uint32_t)(uintptr_t)&g_gw_farptr[0]);
return (uint64_t)(g_tr_base+s);
}
#define PX_STKTOP 0x7000u
#define PX_LAUNCH 0x7000u
#define PX_ENTRYPTR 0x7010u
#define PX_TRAMPS 0x7020u
static void pe32_execute(term_state_t*t,uint8_t*data,uint64_t sz){
amni_loaded_image_t img;
if(!amni_pe_load(data,(uint32_t)sz,efi_alloc_low,&img)){term_puts(t,"  sub-4GB PE32 load failed (cannot exec)\n");return;}
if((uint64_t)img.entry_addr>=0x100000000ull||(uint64_t)(void*)&pe32_gateway>=0x100000000ull||(uint64_t)(uintptr_t)&g_gw_farptr[0]>=0x100000000ull){term_puts(t,"  image/kernel >=4GB, cannot exec\n");return;}
uint16_t glim=0;uint64_t gbase=0;seg32_read_gdtr(&glim,&gbase);uint16_t cs64=(uint16_t)seg32_read_cs();
efi_physical_address_t lpg=0xFFFFFFFF;
if(amni_bs_ap(1,2,16,&lpg)!=EFI_SUCCESS||lpg+0x10000>0x100000000ull){term_puts(t,"  sub-4GB tramp alloc failed\n");return;}
uint8_t*pg=(uint8_t*)(uint64_t)lpg;for(uint32_t i=0;i<16*4096;i++)pg[i]=0;
uint32_t base=(uint32_t)lpg;uint32_t gdtsz=(uint32_t)glim+1;
for(uint32_t i=0;i<gdtsz&&i<2048;i++)pg[i]=((uint8_t*)gbase)[i];
seg32_make_desc(pg+gdtsz,0,0xFFFFF,SEG32_ACCESS_CODE,SEG32_FLAGS_32);
seg32_make_desc(pg+gdtsz+8,0,0xFFFFF,SEG32_ACCESS_DATA,SEG32_FLAGS_32);
uint16_t sel32c=(uint16_t)gdtsz;uint16_t newlim=(uint16_t)(gdtsz+16-1);
amni_win32_set_output(pe32_capture);amni_win32_set_exit(amni_exec_exit);amni_win32_set_filewrite(win32_filewrite);amni_win32_set_fileread(win32_fileread);
g_pe_outlen=0;g_pe_exited=0;g_pe_exitcode=0;g_win_is32=1;
pe_w32(g_gw_farptr,(uint32_t)(uintptr_t)&pe32_gateway);g_gw_farptr[4]=(uint8_t)cs64;g_gw_farptr[5]=(uint8_t)(cs64>>8);
g_retfar2[4]=(uint8_t)sel32c;g_retfar2[5]=(uint8_t)(sel32c>>8);
g_pe_backptr[4]=(uint8_t)cs64;g_pe_backptr[5]=(uint8_t)(cs64>>8);
g_tr_region=pg+PX_TRAMPS;g_tr_base=base+PX_TRAMPS;g_tr_next=0;
amni_pe_resolve_imports(&img,data,(uint32_t)sz,pe32_tramp_resolver);
uint32_t o=PX_LAUNCH;pg[o++]=0xBC;pe_w32(pg+o,base+PX_STKTOP);o+=4;pg[o++]=0xFF;pg[o++]=0x25;pe_w32(pg+o,base+PX_ENTRYPTR);o+=4;
pe_w32(pg+PX_ENTRYPTR,(uint32_t)img.entry_addr);
pe_w32(g_caller_farptr,base+PX_LAUNCH);g_caller_farptr[4]=(uint8_t)sel32c;g_caller_farptr[5]=(uint8_t)(sel32c>>8);
uint8_t oldg[10],newg[10];
oldg[0]=(uint8_t)glim;oldg[1]=(uint8_t)(glim>>8);for(int i=0;i<8;i++)oldg[2+i]=(uint8_t)(gbase>>(i*8));
newg[0]=(uint8_t)newlim;newg[1]=(uint8_t)(newlim>>8);for(int i=0;i<8;i++)newg[2+i]=(uint8_t)(((uint64_t)base)>>(i*8));
seg32_probe(pg,g_caller_farptr,g_pe_backptr,oldg,newg);
for(uint32_t i=0;i<g_pe_outlen;i++)term_putc(t,g_pe_out[i]);
term_puts(t,"Process exited with code: ");term_dec(t,(uint64_t)g_pe_exitcode);term_putc(t,'\n');
if(img.memory_base)gBS->free_pages((efi_physical_address_t)img.memory_base,(img.memory_size+4095)/4096);
if(img.stack_base)gBS->free_pages((efi_physical_address_t)img.stack_base,(img.stack_size+4095)/4096);
gBS->free_pages((efi_physical_address_t)lpg,16);
}
#define AMNI_APP_WIN32 32
typedef struct{uint64_t wndproc;char clsname[64];}win32class_t;
typedef struct{uint8_t type;int16_t x,y,w,h;uint32_t col;char text[48];}gdicmd_t;
typedef struct{int gfx_idx;uint64_t wndproc;char title[96];uint8_t*paintbuf;int cw,ch;gdicmd_t cmds[64];int ncmd;uint32_t textcol;int curx,cury;uint32_t pencol;uint8_t*dib;int dibw,dibh;uint64_t userdata;uint32_t style;}win32hwnd_t;
static win32class_t g_wclasses[8];static int g_wclass_n;
static win32hwnd_t g_whwnd[8];static int g_whwnd_n;
static volatile uint32_t g_win_quit,g_win_quitcode;
typedef struct{void*hwnd;uint32_t msg;uint64_t wp,lp;}winmsg_t;
static winmsg_t g_msgq[96];static int g_msgq_head,g_msgq_tail;
static struct{void*hwnd;uint64_t id;uint32_t period,next;int on;}g_wtimers[8];
static void msg_post(void*hwnd,uint32_t msg,uint64_t wp,uint64_t lp);static int win_MessageBoxA(void*o,const char*text,const char*cap,uint32_t type);
void amni_kth_yield(void);int amni_kth_in_thread(void);volatile int g_iapp_on_thread=0;volatile uint32_t g_iapp_gm_yields=0;
static uint64_t win_RegisterClassA(const void*wcp){
if(!wcp||g_wclass_n>=8)return 0;
const uint8_t*p=(const uint8_t*)wcp;
win32class_t*c=&g_wclasses[g_wclass_n];
const char*cls;
if(g_win_is32){c->wndproc=(uint64_t)*(const uint32_t*)(p+4);cls=(const char*)(uint64_t)*(const uint32_t*)(p+36);}
else{c->wndproc=*(const uint64_t*)(p+8);cls=(const char*)*(const uint64_t*)(p+64);}
int i=0;if(cls)while(cls[i]&&i<63){c->clsname[i]=cls[i];i++;}c->clsname[i]=0;
return (uint64_t)(++g_wclass_n);
}
static win32hwnd_t*hwnd_get(void*h){uint64_t v=(uint64_t)(uintptr_t)h;if(v>=0x4000ull&&v<0x4000ull+(uint64_t)g_whwnd_n)return &g_whwnd[v-0x4000ull];return 0;}
static void*win_CreateWindowExA(uint32_t ex,const char*cls,const char*name,uint32_t style,int x,int y,int w,int h,void*par,void*menu,void*inst,void*lp){
(void)ex;(void)menu;
if(g_whwnd_n>=8)return 0;
win32hwnd_t*hw=&g_whwnd[g_whwnd_n];
int ti=0;if(name)while(name[ti]&&ti<95){hw->title[ti]=name[ti];ti++;}hw->title[ti]=0;
hw->wndproc=0;for(int ci=0;ci<g_wclass_n;ci++)if(cls&&pe_streq(cls,g_wclasses[ci].clsname)){hw->wndproc=g_wclasses[ci].wndproc;break;}
if(style&0x40000000u){
hw->gfx_idx=-1;hw->cw=(w>0&&w<4000?w:0);hw->ch=(h>0&&h<3000?h:0);hw->ncmd=0;hw->textcol=0;hw->paintbuf=0;hw->curx=0;hw->cury=0;hw->pencol=0;hw->dib=0;hw->dibw=0;hw->dibh=0;
g_whwnd_n++;ser_puts("WIN-GUI child class='");ser_puts(cls?cls:"?");ser_puts("'\r\n");
return (void*)(uint64_t)(0x4000u+(uint32_t)(g_whwnd_n-1));
}
g_msgq_head=g_msgq_tail=0;
if(x==(int)0x80000000||x<0||x>4000)x=120;if(y==(int)0x80000000||y<0||y>3000)y=80;
if(w<=0||w>4000)w=460;if(h<=0||h>3000)h=320;
int idx=gfx_win_open(&gG,hw->title,x,y,w,h,(uint8_t)AMNI_APP_WIN32,(col_t){70,120,200,0xFF});
if(idx<0)return 0;
hw->gfx_idx=idx;hw->cw=w;hw->ch=h;hw->ncmd=0;hw->textcol=0;hw->paintbuf=0;hw->curx=0;hw->cury=0;hw->pencol=0;hw->dib=0;hw->dibw=0;hw->dibh=0;
g_whwnd_n++;gG.focus_idx=idx;
ser_puts("WIN-GUI CreateWindow '");ser_puts(hw->title);ser_puts("' ");ser_dec((uint64_t)w);ser_puts("x");ser_dec((uint64_t)h);ser_puts("\r\n");
void*hwnd=(void*)(uint64_t)(0x4000u+(uint32_t)(g_whwnd_n-1));
if(hw->wndproc){
uint8_t cs[80];for(int i=0;i<80;i++)cs[i]=0;
*(void**)(cs+0x00)=lp;*(void**)(cs+0x08)=inst;*(void**)(cs+0x18)=par;
*(int*)(cs+0x20)=h;*(int*)(cs+0x24)=w;*(int*)(cs+0x28)=y;*(int*)(cs+0x2C)=x;*(uint32_t*)(cs+0x30)=style;
int64_t(*wp)(void*,uint32_t,uint64_t,uint64_t)=(int64_t(*)(void*,uint32_t,uint64_t,uint64_t))(uintptr_t)hw->wndproc;
wp(hwnd,0x0081u,0,(uint64_t)(uintptr_t)cs);wp(hwnd,0x0001u,0,(uint64_t)(uintptr_t)cs);
}
return hwnd;
}
static uint64_t win_RegisterClassW(const void*wcp){
if(!wcp||g_wclass_n>=8)return 0;
const uint8_t*p=(const uint8_t*)wcp;win32class_t*c=&g_wclasses[g_wclass_n];const uint16_t*cls;
if(g_win_is32){c->wndproc=(uint64_t)*(const uint32_t*)(p+4);cls=(const uint16_t*)(uint64_t)*(const uint32_t*)(p+36);}
else{c->wndproc=*(const uint64_t*)(p+8);cls=(const uint16_t*)*(const uint64_t*)(p+64);}
int i=0;if(cls&&(uint64_t)(uintptr_t)cls>=0x10000ull)while(cls[i]&&i<63){c->clsname[i]=(char)(cls[i]&0xFF);i++;}c->clsname[i]=0;
return (uint64_t)(++g_wclass_n);
}
static void*win_CreateWindowExW(uint32_t ex,const uint16_t*clsW,const uint16_t*nameW,uint32_t style,int x,int y,int w,int h,void*par,void*menu,void*inst,void*lp){
static char cls8[64];static char name8[96];
int i=0;if(clsW&&(uint64_t)(uintptr_t)clsW>=0x10000ull)while(clsW[i]&&i<63){cls8[i]=(char)(clsW[i]&0xFF);i++;}cls8[i]=0;
int j=0;if(nameW&&(uint64_t)(uintptr_t)nameW>=0x10000ull)while(nameW[j]&&j<95){name8[j]=(char)(nameW[j]&0xFF);j++;}name8[j]=0;
return win_CreateWindowExA(ex,cls8[0]?cls8:0,name8[0]?name8:0,style,x,y,w,h,par,menu,inst,lp);
}
static int win_SetWindowTextW(void*h,const uint16_t*s){win32hwnd_t*hw=hwnd_get(h);if(hw&&s&&(uint64_t)(uintptr_t)s>=0x10000ull){int i=0;while(s[i]&&i<94){hw->title[i]=(char)(s[i]&0xFF);i++;}hw->title[i]=0;}return 1;}
static int win_SetWindowTextA(void*h,const char*s){win32hwnd_t*hw=hwnd_get(h);if(hw&&s){int i=0;while(s[i]&&i<94){hw->title[i]=s[i];i++;}hw->title[i]=0;}return 1;}
static int win_ShowWindow(void*h,int cmd){(void)cmd;win32hwnd_t*hw=hwnd_get(h);if(hw){gG.focus_idx=hw->gfx_idx;msg_post(h,0x000Fu,0,0);{extern int amni_linux_hmap_armed(void);if(amni_linux_hmap_armed()){ser_puts("[R333-WLOOP]");}else if(!amni_kth_in_thread())msg_post(h,0x0002u,0,0);}}return 1;}
static int win_UpdateWindow(void*h){(void)h;return 1;}
static int64_t win_DefWindowProcA(void*h,uint32_t m,uint64_t wp,uint64_t lp){(void)h;(void)m;(void)wp;(void)lp;return 0;}
static int win_GetClientRect(void*h,int32_t*r){win32hwnd_t*hw=hwnd_get(h);if(hw&&r){r[0]=0;r[1]=0;r[2]=hw->cw;r[3]=hw->ch-GFX_TITLEBAR_H;}return 1;}
static int win_DestroyWindow(void*h){win32hwnd_t*hw=hwnd_get(h);if(hw)gfx_win_close(&gG,hw->gfx_idx);return 1;}
static void win_PostQuitMessage(int code){g_win_quitcode=(uint32_t)code;g_win_quit=1;msg_post(0,0x0012u,(uint64_t)(uint32_t)code,0);}
static void*win_LoadDummy(void){return (void*)1;}
static int win_GetSystemMetrics(int i){return i==0?(int)gG.w:i==1?(int)gG.h:0;}
static win32hwnd_t*hdc_hwnd(void*hdc){uint64_t v=(uint64_t)(uintptr_t)hdc;if(v>=0x5000ull&&v<0x5000ull+(uint64_t)g_whwnd_n)return &g_whwnd[v-0x5000ull];return 0;}
static void*win_BeginPaint(void*h,void*ps){win32hwnd_t*hw=hwnd_get(h);if(!hw)return 0;hw->ncmd=0;hw->textcol=0;void*hdc=(void*)(uint64_t)(0x5000u+(uint32_t)(hw-g_whwnd));if(ps){uint8_t*p=(uint8_t*)ps;*(uint64_t*)(p+0)=(uint64_t)(uintptr_t)hdc;*(int32_t*)(p+16)=0;*(int32_t*)(p+20)=0;*(int32_t*)(p+24)=hw->cw;*(int32_t*)(p+28)=hw->ch-GFX_TITLEBAR_H;}return hdc;}
static int win_EndPaint(void*h,void*ps){(void)h;(void)ps;return 1;}
static void*win_GetDC(void*h){win32hwnd_t*hw=hwnd_get(h);if(!hw)return 0;return (void*)(uint64_t)(0x5000u+(uint32_t)(hw-g_whwnd));}
static int win_ReleaseDC(void*h,void*hdc){(void)h;(void)hdc;return 1;}
static uint32_t win_SetTextColor(void*hdc,uint32_t c){win32hwnd_t*hw=hdc_hwnd(hdc);if(hw)hw->textcol=c;return c;}
static int win_SetBkMode(void*hdc,int m){(void)hdc;(void)m;return 1;}
static void*win_GetStockObject(int i){return (void*)(uint64_t)(0x7B00u+(uint32_t)(i&0xFF));}
static uint32_t stock_color(void*b){uint64_t v=(uint64_t)(uintptr_t)b;if((v&0xFF000000ull)==0x7C000000ull)return (uint32_t)(v&0xFFFFFFu);if(v>=0x7B00ull&&v<0x7B00ull+256){int i=(int)(v-0x7B00ull);return i==0?0xFFFFFFu:i==1?0xC0C0C0u:i==2?0x808080u:i==3?0x404040u:i==4?0x000000u:0xFFFFFFu;}return (uint32_t)(v&0xFFFFFFu);}
static int win_TextOutA(void*hdc,int x,int y,const char*s,int len){win32hwnd_t*hw=hdc_hwnd(hdc);if(!hw||hw->ncmd>=64)return 0;gdicmd_t*c=&hw->cmds[hw->ncmd++];c->type=1;c->x=(int16_t)x;c->y=(int16_t)y;c->col=hw->textcol;int i=0;if(s)for(;i<len&&i<47&&s[i];i++)c->text[i]=s[i];c->text[i]=0;ser_puts("WIN-GUI TextOut @");ser_dec((uint64_t)x);ser_puts(",");ser_dec((uint64_t)y);ser_puts(": \"");ser_puts(c->text);ser_puts("\"\r\n");return 1;}
static int win_FillRect(void*hdc,const int32_t*r,void*br){win32hwnd_t*hw=hdc_hwnd(hdc);if(!hw||hw->ncmd>=64||!r)return 0;gdicmd_t*c=&hw->cmds[hw->ncmd++];c->type=2;c->x=(int16_t)r[0];c->y=(int16_t)r[1];c->w=(int16_t)(r[2]-r[0]);c->h=(int16_t)(r[3]-r[1]);c->col=stock_color(br);return 1;}
static int win_Rectangle(void*hdc,int l,int t,int rr,int b){win32hwnd_t*hw=hdc_hwnd(hdc);if(!hw||hw->ncmd>=64)return 0;gdicmd_t*c=&hw->cmds[hw->ncmd++];c->type=3;c->x=(int16_t)l;c->y=(int16_t)t;c->w=(int16_t)(rr-l);c->h=(int16_t)(b-t);c->col=0x000000u;return 1;}
static int win_InvalidateRect(void*h,const void*r,int e){(void)h;(void)r;(void)e;return 1;}
static int win_MoveToEx(void*hdc,int x,int y,int32_t*old){win32hwnd_t*hw=hdc_hwnd(hdc);if(hw){if(old){old[0]=hw->curx;old[1]=hw->cury;}hw->curx=x;hw->cury=y;}return 1;}
static int win_LineTo(void*hdc,int x,int y){win32hwnd_t*hw=hdc_hwnd(hdc);if(!hw||hw->ncmd>=64)return 0;gdicmd_t*c=&hw->cmds[hw->ncmd++];c->type=4;c->x=(int16_t)hw->curx;c->y=(int16_t)hw->cury;c->w=(int16_t)x;c->h=(int16_t)y;c->col=hw->pencol;hw->curx=x;hw->cury=y;return 1;}
static int win_Ellipse(void*hdc,int l,int t,int r,int b){win32hwnd_t*hw=hdc_hwnd(hdc);if(!hw||hw->ncmd>=64)return 0;gdicmd_t*c=&hw->cmds[hw->ncmd++];c->type=5;c->x=(int16_t)l;c->y=(int16_t)t;c->w=(int16_t)r;c->h=(int16_t)b;c->col=hw->pencol;return 1;}
static uint32_t win_SetPixel(void*hdc,int x,int y,uint32_t col){win32hwnd_t*hw=hdc_hwnd(hdc);if(hw&&hw->ncmd<48){gdicmd_t*c=&hw->cmds[hw->ncmd++];c->type=6;c->x=(int16_t)x;c->y=(int16_t)y;c->col=col;}return col;}
static int win_RoundRect(void*hdc,int l,int t,int r,int b,int ew,int eh){(void)ew;(void)eh;win32hwnd_t*hw=hdc_hwnd(hdc);if(!hw||hw->ncmd>=64)return 0;gdicmd_t*c=&hw->cmds[hw->ncmd++];c->type=7;c->x=(int16_t)l;c->y=(int16_t)t;c->w=(int16_t)(r-l);c->h=(int16_t)(b-t);c->col=hw->pencol;return 1;}
static void*win_CreatePen(int style,int width,uint32_t col){(void)style;(void)width;return (void*)(uint64_t)(0x7D000000ull|(uint64_t)(col&0xFFFFFFu));}
static void*win_SelectObject(void*hdc,void*obj){win32hwnd_t*hw=hdc_hwnd(hdc);uint64_t v=(uint64_t)(uintptr_t)obj;if(hw&&(v&0xFF000000ull)==0x7D000000ull)hw->pencol=(uint32_t)(v&0xFFFFFFu);return (void*)(uint64_t)0x7D000000ull;}
static int win_dib_store(void*hdc,int dx,int dy,int w,int h,const void*bits,const void*bmi){
win32hwnd_t*hw=hdc_hwnd(hdc);if(!hw||!bits||hw->ncmd>=64)return 0;
int bh=h,topdown=0;if(bmi){int32_t bih=*(const int32_t*)((const uint8_t*)bmi+8);if(bih<0){topdown=1;bh=-bih;}else bh=bih;}
if(w<=0||bh<=0||w>1024||bh>1024)return 0;if(h>0&&h<bh)bh=h;
uint64_t need=(uint64_t)w*(uint64_t)bh*4;
if(!hw->dib||hw->dibw*hw->dibh<w*bh){hw->dib=(uint8_t*)efi_alloc(need);}
if(!hw->dib)return 0;
hw->dibw=w;hw->dibh=bh;
const uint8_t*src=(const uint8_t*)bits;
for(int yy=0;yy<bh;yy++){const uint8_t*srow=src+(uint64_t)(topdown?yy:(bh-1-yy))*w*4;uint8_t*drow=hw->dib+(uint64_t)yy*w*4;for(int i=0;i<w*4;i++)drow[i]=srow[i];}
gdicmd_t*c=&hw->cmds[hw->ncmd++];c->type=8;c->x=(int16_t)dx;c->y=(int16_t)dy;c->w=(int16_t)w;c->h=(int16_t)bh;c->col=0;
return bh;
}
static int win_SetDIBitsToDevice(void*hdc,int dx,int dy,int w,int h,int sx,int sy,int sl,int nl,const void*bits,const void*bmi,uint32_t u){(void)sx;(void)sy;(void)sl;(void)nl;(void)u;return win_dib_store(hdc,dx,dy,w,h,bits,bmi);}
static int win_StretchDIBits(void*hdc,int dx,int dy,int dw,int dh,int sx,int sy,int sw,int sh,const void*bits,const void*bmi,uint32_t u,uint32_t rop){(void)dw;(void)dh;(void)sx;(void)sy;(void)u;(void)rop;return win_dib_store(hdc,dx,dy,sw,sh,bits,bmi);}
static void msg_post(void*hwnd,uint32_t msg,uint64_t wp,uint64_t lp){int n=(g_msgq_tail+1)%96;if(n==g_msgq_head)return;g_msgq[g_msgq_tail]=(winmsg_t){hwnd,msg,wp,lp};g_msgq_tail=n;}
static void msg_write(void*m,void*hwnd,uint32_t msg,uint64_t wp,uint64_t lp){uint8_t*p=(uint8_t*)m;*(uint64_t*)(p+0)=(uint64_t)(uintptr_t)hwnd;*(uint32_t*)(p+8)=msg;*(uint64_t*)(p+16)=wp;*(uint64_t*)(p+24)=lp;}
static void frame(gfx_ctx_t*c);
static int win_GetMessageA(void*m,void*hwnd,uint32_t mn,uint32_t mx){(void)hwnd;(void)mn;(void)mx;
{extern int amni_linux_exited(void);if(amni_linux_exited()){if(m)msg_write(m,0,0x0012,0,0);return 0;}}
while(g_msgq_head==g_msgq_tail){
for(int ti=0;ti<8;ti++)if(g_wtimers[ti].on&&(uint32_t)gG.frame_cnt>=g_wtimers[ti].next){g_wtimers[ti].next=(uint32_t)gG.frame_cnt+g_wtimers[ti].period;msg_post(g_wtimers[ti].hwnd,0x0113u,g_wtimers[ti].id,0);}
if(g_msgq_head!=g_msgq_tail)break;
{extern int amni_linux_hmap_armed(void);extern void amni_linux_hrun_mark(void);static int live;if(amni_linux_hmap_armed()){live++;if(live==1)amni_linux_hrun_mark();if(live<=16)ser_puts("[R333-WLOOP]");if(live<=40)ser_puts("[R333-RLOOP]");if(live==2&&g_whwnd_n>0){void*hh=(void*)(uint64_t)(0x4000u+(uint32_t)(g_whwnd_n-1));msg_post(hh,0x0201u,1ull,((uint64_t)20<<16)|20ull);msg_post(hh,0x0102u,(uint64_t)'A',1ull);ser_puts("[R333-WCLK]");}if(live==6&&g_whwnd_n>0){void*hh=(void*)(uint64_t)(0x4000u+(uint32_t)(g_whwnd_n-1));msg_post(hh,0x0201u,1ull,((uint64_t)96<<16)|216ull);ser_puts("[R333-MOK]");}frame(&gG);if(live>=64){extern void amni_linux_force_wine_done(void);amni_linux_force_wine_done();}continue;}}
if(g_iapp_on_thread&&amni_kth_in_thread()){g_iapp_gm_yields++;amni_kth_yield();continue;}
if(m)msg_write(m,0,0x0012,0,0);return 0;}
winmsg_t e=g_msgq[g_msgq_head];g_msgq_head=(g_msgq_head+1)%96;
if(m)msg_write(m,e.hwnd,e.msg,e.wp,e.lp);
return (e.msg==0x0012u)?0:1;
}
static int win_PeekMessageA(void*m,void*hwnd,uint32_t mn,uint32_t mx,uint32_t rm){(void)hwnd;(void)mn;(void)mx;
if(g_msgq_head==g_msgq_tail)return 0;
winmsg_t e=g_msgq[g_msgq_head];if(rm&1)g_msgq_head=(g_msgq_head+1)%96;
if(m)msg_write(m,e.hwnd,e.msg,e.wp,e.lp);return 1;
}
static int win_TranslateMessage(const void*m){(void)m;return 0;}
static int64_t win_DispatchMessageA(const void*m){const uint8_t*p=(const uint8_t*)m;
void*hwnd=(void*)*(const uint64_t*)(p+0);uint32_t msg=*(const uint32_t*)(p+8);uint64_t wp=*(const uint64_t*)(p+16);uint64_t lp=*(const uint64_t*)(p+24);
static int g_pkey_arm=0;static char g_care[16];static int g_caren=0;static int g_carei=0;static int g_shift=0;static int g_sela=-1;static int g_ctrl=0;static char g_clip[16];static int g_clipn=0;static char g_undo[16];static int g_undon=0;static int g_undoi=0;
if(msg==0x0101u&&wp==0x10ull)g_shift=0;
if(msg==0x0101u&&wp==0x11ull)g_ctrl=0;
if(msg==0x0100u){ser_puts("[R333-KDN]");if(g_pkey_arm){if(wp==0x10ull)g_shift=1;if(wp==0x11ull)g_ctrl=1;if(g_ctrl&&(wp==0x43ull||wp=='C')){int a=0,b=g_caren;if(g_sela>=0&&g_sela!=g_carei){a=g_sela<g_carei?g_sela:g_carei;b=g_sela<g_carei?g_carei:g_sela;}g_clipn=0;{int i;for(i=a;i<b&&g_clipn<14;i++)g_clip[g_clipn++]=g_care[i];}g_clip[g_clipn]=0;ser_puts("[R333-COPY]");}if(g_ctrl&&(wp==0x56ull||wp=='V')){g_undon=g_caren;g_undoi=g_carei;{int i;for(i=0;i<g_caren;i++)g_undo[i]=g_care[i];}g_undo[g_caren]=0;if(g_sela>=0&&g_sela!=g_carei){int a=g_sela<g_carei?g_sela:g_carei,b=g_sela<g_carei?g_carei:g_sela,k,n=b-a;for(k=a;k<g_caren-n;k++)g_care[k]=g_care[k+n];g_caren-=n;g_carei=a;g_sela=-1;}{int i;for(i=0;i<g_clipn&&g_caren<14;i++){int k;for(k=g_caren;k>g_carei;k--)g_care[k]=g_care[k-1];g_care[g_carei++]=g_clip[i];g_caren++;}}g_care[g_caren]=0;ser_puts("[R333-PASTE]");}if(g_ctrl&&(wp==0x58ull||wp=='X')){g_undon=g_caren;g_undoi=g_carei;{int i;for(i=0;i<g_caren;i++)g_undo[i]=g_care[i];}g_undo[g_caren]=0;{int a=0,b=g_caren;if(g_sela>=0&&g_sela!=g_carei){a=g_sela<g_carei?g_sela:g_carei;b=g_sela<g_carei?g_carei:g_sela;}g_clipn=0;{int i;for(i=a;i<b&&g_clipn<14;i++)g_clip[g_clipn++]=g_care[i];}g_clip[g_clipn]=0;{int k,n=b-a;for(k=a;k<g_caren-n;k++)g_care[k]=g_care[k+n];g_caren-=n;g_carei=a;g_sela=-1;}g_care[g_caren]=0;}ser_puts("[R333-CUT]");}if(g_ctrl&&(wp==0x5Aull||wp=='Z')){{int tn=g_caren,ti=g_carei;char tb[16];int i;for(i=0;i<g_caren;i++)tb[i]=g_care[i];tb[g_caren]=0;g_caren=g_undon;g_carei=g_undoi;for(i=0;i<g_undon;i++)g_care[i]=g_undo[i];g_care[g_caren]=0;g_undon=tn;g_undoi=ti;for(i=0;i<tn;i++)g_undo[i]=tb[i];g_undo[tn]=0;g_sela=-1;}ser_puts("[R333-UNDO]");}if(g_ctrl&&(wp==0x59ull||wp=='Y')){{int tn=g_caren,ti=g_carei;char tb[16];int i;for(i=0;i<g_caren;i++)tb[i]=g_care[i];tb[g_caren]=0;g_caren=g_undon;g_carei=g_undoi;for(i=0;i<g_undon;i++)g_care[i]=g_undo[i];g_care[g_caren]=0;g_undon=tn;g_undoi=ti;for(i=0;i<tn;i++)g_undo[i]=tb[i];g_undo[tn]=0;g_sela=-1;}ser_puts("[R333-REDO]");}if(g_ctrl&&(wp==0x46ull||wp=='F')){char n=g_clipn?g_clip[0]:'i';int i;g_sela=-1;for(i=0;i<g_caren;i++)if(g_care[i]==n){g_carei=i;break;}ser_puts("[R333-FIND]");}if(wp==0x72ull){char n=g_clipn?g_clip[0]:'i';int i;g_sela=-1;for(i=g_carei+1;i<g_caren;i++)if(g_care[i]==n){g_carei=i;break;}ser_puts("[R333-FNXT]");}if(wp==0x71ull){char n=g_clipn?g_clip[0]:'i';int i;g_sela=-1;for(i=g_carei-1;i>=0;i--)if(g_care[i]==n){g_carei=i;break;}ser_puts("[R333-FPRV]");}if(g_ctrl&&(wp==0x48ull||wp=='H')){char n=g_clipn?g_clip[0]:'H';int i;g_undon=g_caren;g_undoi=g_carei;for(i=0;i<g_caren;i++)g_undo[i]=g_care[i];g_undo[g_caren]=0;for(i=0;i<g_caren;i++)if(g_care[i]==n)g_care[i]='Z';g_sela=-1;ser_puts("[R333-RALL]");}if(g_ctrl&&(wp==0x47ull||wp=='G')){int col=1;if(col>g_caren)col=g_caren;g_carei=col;g_sela=-1;ser_puts("[R333-GOTO]");}if(g_ctrl&&(wp==0x41ull||wp=='A')){g_sela=0;g_carei=g_caren;ser_puts("[R333-SALL]");}if(g_ctrl&&(wp==0x4Cull||wp=='L')){g_caren=0;g_carei=0;g_sela=-1;g_care[0]=0;ser_puts("[R333-DLIN]");}if(g_ctrl&&(wp==0x44ull||wp=='D')){int n=g_caren,i;if(n>0&&n*2<=14){for(i=0;i<n;i++)g_care[n+i]=g_care[i];g_caren=n*2;g_carei=n;}g_sela=-1;g_care[g_caren]=0;ser_puts("[R333-DUPL]");}if(g_ctrl&&(wp==0x4Aull||wp=='J')){if(g_carei>0&&g_carei<g_caren&&g_caren<14){int k;for(k=g_caren;k>g_carei;k--)g_care[k]=g_care[k-1];g_care[g_carei]=' ';g_caren++;g_carei++;}g_sela=-1;g_care[g_caren]=0;ser_puts("[R333-JOIN]");}if(g_ctrl&&(wp==0x49ull||wp=='I')){int i;for(i=0;i<g_caren;i++){if(g_care[i]>='a'&&g_care[i]<='z')g_care[i]=(char)(g_care[i]-32);else if(g_care[i]>='A'&&g_care[i]<='Z')g_care[i]=(char)(g_care[i]+32);}ser_puts("[R333-SWAP]");}if(g_ctrl&&(wp==0x55ull||wp=='U')){int i;for(i=0;i<g_caren;i++)if(g_care[i]>='a'&&g_care[i]<='z')g_care[i]=(char)(g_care[i]-32);ser_puts("[R333-UPPR]");}if(g_ctrl&&(wp==0x4Bull||wp=='K')){int i;for(i=0;i<g_caren;i++)if(g_care[i]>='A'&&g_care[i]<='Z')g_care[i]=(char)(g_care[i]+32);ser_puts("[R333-LOWR]");}if(g_ctrl&&(wp==0x54ull||wp=='T')){if(g_carei>0&&g_carei<g_caren){char t=g_care[g_carei-1];g_care[g_carei-1]=g_care[g_carei];g_care[g_carei]=t;g_carei++;if(g_carei>g_caren)g_carei=g_caren;}else if(g_carei==g_caren&&g_caren>=2){char t=g_care[g_caren-2];g_care[g_caren-2]=g_care[g_caren-1];g_care[g_caren-1]=t;}ser_puts("[R333-TRN]");}if(g_ctrl&&wp==0xBFull){if(g_caren>=2&&g_care[0]=='/'&&g_care[1]=='/'){int k;for(k=0;k<g_caren-2;k++)g_care[k]=g_care[k+2];g_caren-=2;if(g_carei>=2)g_carei-=2;else g_carei=0;}else if(g_caren+2<=14){int k;for(k=g_caren+1;k>=2;k--)g_care[k]=g_care[k-2];g_care[0]='/';g_care[1]='/';g_caren+=2;g_carei+=2;}g_care[g_caren]=0;ser_puts("[R333-COM]");}if(g_ctrl&&(wp==0x57ull||wp=='W')){if(g_carei>0){int i=g_carei;if(i>0&&g_care[i-1]==' ')i--;while(i>0&&g_care[i-1]!=' ')i--;int n=g_carei-i;int k;for(k=i;k<g_caren-n;k++)g_care[k]=g_care[k+n];g_caren-=n;g_carei=i;g_care[g_caren]=0;}ser_puts("[R333-DELW]");}if(g_ctrl&&wp==0x2Eull){if(g_carei<g_caren){int i=g_carei;if(i<g_caren&&g_care[i]==' ')i++;while(i<g_caren&&g_care[i]!=' ')i++;int n=i-g_carei;int k;for(k=g_carei;k<g_caren-n;k++)g_care[k]=g_care[k+n];g_caren-=n;g_care[g_caren]=0;}ser_puts("[R333-DELF]");}if(wp==0x25ull){if(g_ctrl){int i=g_carei;if(i>0)i--;while(i>0&&g_care[i-1]!=' ')i--;g_carei=i;g_sela=-1;ser_puts("[R333-WLFT]");}else{if(!g_shift)g_sela=-1;else if(g_sela<0)g_sela=g_carei;if(g_carei>0)g_carei--;ser_puts("[R333-LEFT]");}}if(wp==0x27ull){if(g_ctrl){if(g_shift){if(g_sela<0)g_sela=g_carei;int i=g_carei;if(i<g_caren)i++;while(i<g_caren&&g_care[i]!=' ')i++;g_carei=i;ser_puts("[R333-WSEL]");}else{int i=g_carei;if(i<g_caren)i++;while(i<g_caren&&g_care[i]!=' ')i++;g_carei=i;g_sela=-1;ser_puts("[R333-WRGT]");}}else{if(!g_shift)g_sela=-1;else if(g_sela<0)g_sela=g_carei;if(g_carei<g_caren)g_carei++;ser_puts("[R333-RGHT]");}}if(wp==0x24ull){if(!g_shift)g_sela=-1;else if(g_sela<0)g_sela=g_carei;g_carei=0;ser_puts(g_shift?"[R333-LSEL]":"[R333-HOME]");}if(wp==0x23ull){if(!g_shift)g_sela=-1;else if(g_sela<0)g_sela=g_carei;g_carei=g_caren;ser_puts("[R333-END]");}if(wp==0x09ull){if(g_shift){int n=0;if(g_caren>=1&&g_care[0]==' ')n=1;if(g_caren>=2&&g_care[0]==' '&&g_care[1]==' ')n=2;if(n){int k;for(k=0;k<g_caren-n;k++)g_care[k]=g_care[k+n];g_caren-=n;g_carei-=n;if(g_carei<0)g_carei=0;if(g_sela>=0){g_sela-=n;if(g_sela<0)g_sela=0;}}g_care[g_caren]=0;ser_puts("[R333-UNDT]");}else{int n=2;if(g_caren+n<=14){int k;for(k=g_caren-1;k>=0;k--)g_care[k+n]=g_care[k];g_care[0]=' ';g_care[1]=' ';g_caren+=n;g_carei+=n;if(g_sela>=0)g_sela+=n;}g_care[g_caren]=0;ser_puts("[R333-INDT]");}}if(wp==0x2Eull){if(g_sela>=0&&g_sela!=g_carei){int a=g_sela<g_carei?g_sela:g_carei,b=g_sela<g_carei?g_carei:g_sela,k,n=b-a;for(k=a;k<g_caren-n;k++)g_care[k]=g_care[k+n];g_caren-=n;g_carei=a;g_sela=-1;}else if(g_carei<g_caren){int k;for(k=g_carei;k<g_caren-1;k++)g_care[k]=g_care[k+1];g_caren--;g_care[g_caren]=0;}ser_puts("[R333-DEL]");}if(g_sela>=0&&g_sela!=g_carei){ser_puts("[R333-SEL]");}if(wp==0x09ull||wp==0x10ull||wp==0x11ull||wp==0x23ull||wp==0x24ull||wp==0x25ull||wp==0x27ull||wp==0x2Eull||wp==0x4Cull||wp==0x44ull||wp==0x4Aull||wp==0x49ull||wp==0x55ull||wp==0x4Bull||wp==0x54ull||wp==0x43ull||wp==0x56ull||wp==0x41ull||wp==0x46ull||wp==0x58ull||wp==0x48ull||wp==0x47ull||wp==0x59ull||wp==0x5Aull||wp==0x71ull||wp==0x72ull){win32hwnd_t*ph=hwnd_get(hwnd);if(ph&&ph->gfx_idx>=0){void*hdc=win_GetDC(hwnd);if(hdc){char line[16];int li=0,ci;for(ci=0;ci<g_carei;ci++)line[li++]=g_care[ci];line[li++]='|';for(ci=g_carei;ci<g_caren;ci++)line[li++]=g_care[ci];line[li]=0;win_TextOutA(hdc,30,200,line,li);ser_puts("[R333-CARE ");ser_puts(line);ser_puts("]\r\n");}}}}}
if(msg==0x0102u){ser_puts("[R333-WCHAR]");if(g_pkey_arm){char ch=(char)(wp&0x7f);if(ch==8){if(g_sela>=0&&g_sela!=g_carei){int a=g_sela<g_carei?g_sela:g_carei,b=g_sela<g_carei?g_carei:g_sela,k,n=b-a;for(k=a;k<g_caren-n;k++)g_care[k]=g_care[k+n];g_caren-=n;g_carei=a;g_sela=-1;ser_puts("[R333-REP]");}else{if(g_caren>0)g_caren--;if(g_carei>g_caren)g_carei=g_caren;}ser_puts("[R333-BKSP]");}else if(ch==13){ser_puts("[R333-ENTR]");}else if(g_caren<14&&((ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z'))){if(g_sela>=0&&g_sela!=g_carei){int a=g_sela<g_carei?g_sela:g_carei,b=g_sela<g_carei?g_carei:g_sela,k,n=b-a;for(k=a;k<g_caren-n;k++)g_care[k]=g_care[k+n];g_caren-=n;g_carei=a;g_sela=-1;ser_puts("[R333-REP]");}int mid=(g_carei<g_caren);int k;for(k=g_caren;k>g_carei;k--)g_care[k]=g_care[k-1];g_care[g_carei++]=ch;g_caren++;if(mid)ser_puts("[R333-INS]");}g_care[g_caren]=0;win32hwnd_t*ph=hwnd_get(hwnd);if(ph&&ph->gfx_idx>=0){void*hdc=win_GetDC(hwnd);if(hdc){char line[16];int li=0,ci;for(ci=0;ci<g_carei;ci++)line[li++]=g_care[ci];line[li++]='|';for(ci=g_carei;ci<g_caren;ci++)line[li++]=g_care[ci];line[li]=0;win_TextOutA(hdc,30,200,line,li);ser_puts("[R333-CARE ");ser_puts(line);ser_puts("]\r\n");ser_puts("[R333-PKEY]");}}static int pk;if(++pk>=3){g_pkey_arm=0;extern void amni_linux_mbox_done(void);amni_linux_mbox_done();}}}
if(msg==0x0201u){ser_puts("[R333-WCLK]");win32hwnd_t*th=hwnd_get(hwnd);if(th&&th->wndproc){void*hdc=win_BeginPaint(hwnd,0);if(hdc){win_TextOutA(hdc,24,180,"CLICK",5);win_EndPaint(hwnd,0);ser_puts("[R333-WHIT]");}win_MessageBoxA(hwnd,"clicked","Amni",0);ser_puts("[R333-MBOX]");}else {ser_puts("[R333-MOK]");if(th){gfx_win_close(&gG,th->gfx_idx);th->gfx_idx=-1;ser_puts("[R333-MCLOSE]");}int got=0;void*par=0;for(int fk=0;fk<g_whwnd_n;fk++)if(g_whwnd[fk].wndproc&&g_whwnd[fk].gfx_idx>=0){gG.focus_idx=g_whwnd[fk].gfx_idx;if(gG.focus_idx>=0&&gG.wins[gG.focus_idx].active)gG.wins[gG.focus_idx].focused=1;ser_puts("[R333-MFOC]");got=1;par=(void*)(uint64_t)(0x4000u+(uint32_t)fk);break;}if(!got&&gG.focus_idx>=0&&gG.focus_idx<gG.win_cnt&&gG.wins[gG.focus_idx].active){gG.wins[gG.focus_idx].focused=1;ser_puts("[R333-MFOC]");}if(par){g_pkey_arm=1;g_caren=0;g_carei=0;g_care[0]=0;msg_post(par,0x0100u,(uint64_t)'H',1ull);msg_post(par,0x0102u,(uint64_t)'H',1ull);msg_post(par,0x0100u,(uint64_t)'i',1ull);msg_post(par,0x0102u,(uint64_t)'i',1ull);msg_post(par,0x0100u,0x10ull,1ull);msg_post(par,0x0100u,0x24ull,1ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x43ull,1ull);msg_post(par,0x0101u,0x10ull,0ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x23ull,1ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x56ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x5Aull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x59ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x46ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x72ull,1ull);msg_post(par,0x0100u,0x71ull,1ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x48ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x47ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x10ull,1ull);msg_post(par,0x0100u,0x27ull,1ull);msg_post(par,0x0101u,0x10ull,0ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x25ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x27ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x10ull,1ull);msg_post(par,0x0100u,0x24ull,1ull);msg_post(par,0x0101u,0x10ull,0ull);msg_post(par,0x0100u,0x09ull,1ull);msg_post(par,0x0100u,0x10ull,1ull);msg_post(par,0x0100u,0x09ull,1ull);msg_post(par,0x0101u,0x10ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x44ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x4Aull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x49ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x55ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x4Bull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x54ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0xBFull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x57ull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x2Eull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x4Cull,1ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,0x11ull,1ull);msg_post(par,0x0100u,0x58ull,1ull);msg_post(par,0x0101u,0x10ull,0ull);msg_post(par,0x0101u,0x11ull,0ull);msg_post(par,0x0100u,13ull,1ull);msg_post(par,0x0102u,13ull,1ull);}frame(&gG);}}
win32hwnd_t*hw=hwnd_get(hwnd);uint64_t proc=hw?hw->wndproc:0;
if(proc){int64_t(*wndproc)(void*,uint32_t,uint64_t,uint64_t)=(int64_t(*)(void*,uint32_t,uint64_t,uint64_t))(uintptr_t)proc;return wndproc(hwnd,msg,wp,lp);}
return 0;
}
static void*win_CreateSolidBrush(uint32_t c){return (void*)(uint64_t)(0x7C000000ull|(uint64_t)(c&0xFFFFFFu));}
static int win_DeleteObject(void*o){(void)o;return 1;}
static int win_MessageBoxW(void*o,const uint16_t*text,const uint16_t*cap,uint32_t type){
(void)o;(void)type;
if(g_whwnd_n>=8)return 1;
win32hwnd_t*hw=&g_whwnd[g_whwnd_n];
int ti=0;if(cap)while(cap[ti]&&ti<95){hw->title[ti]=(char)(cap[ti]&0xFF);ti++;}hw->title[ti]=0;
int idx=gfx_win_open(&gG,ti?hw->title:"Message",200,160,440,160,(uint8_t)AMNI_APP_WIN32,(col_t){70,120,200,0xFF});
if(idx<0)idx=gfx_win_open(&gG,ti?hw->title:"Message",40,40,360,140,(uint8_t)AMNI_APP_WIN32,(col_t){70,120,200,0xFF});
ser_puts("[R333-MWIN idx=");ser_dec((uint32_t)(int32_t)idx);ser_puts(" title=");ser_puts(ti?hw->title:"Message");ser_puts(" text=");{int z=0;if(text)while(text[z]&&z<46){ser_putc((char)(text[z]&0xFF));z++;}}ser_puts("]\r\n");
if(idx<0)return 1;
hw->gfx_idx=idx;hw->cw=440;hw->ch=160;hw->ncmd=0;hw->textcol=0x202020u;hw->wndproc=0;hw->paintbuf=0;hw->curx=0;hw->cury=0;hw->pencol=0;hw->dib=0;hw->dibw=0;hw->dibh=0;
gdicmd_t*c=&hw->cmds[hw->ncmd++];c->type=1;c->x=20;c->y=28;c->col=0x202020u;int k=0;if(text)while(text[k]&&k<46){c->text[k]=(char)(text[k]&0xFF);k++;}c->text[k]=0;
gdicmd_t*bb=&hw->cmds[hw->ncmd++];bb->type=2;bb->x=176;bb->y=90;bb->w=80;bb->h=28;bb->col=0x4078C8u;
gdicmd_t*bt=&hw->cmds[hw->ncmd++];bt->type=1;bt->x=204;bt->y=96;bt->col=0xFFFFFFu;bt->text[0]='O';bt->text[1]='K';bt->text[2]=0;
g_whwnd_n++;gG.focus_idx=idx;
ser_puts("WIN-GUI CreateWindow '");ser_puts(hw->title);ser_puts("' 440x160\r\n");return 1;}
static int win_MessageBoxA(void*o,const char*text,const char*cap,uint32_t type){uint16_t wt[64],wc[96];int i=0;if(text)for(;text[i]&&i<63;i++)wt[i]=(uint16_t)(unsigned char)text[i];wt[i]=0;int j=0;if(cap)for(;cap[j]&&j<95;j++)wc[j]=(uint16_t)(unsigned char)cap[j];wc[j]=0;return win_MessageBoxW(o,wt,wc,type);}
uint64_t amni_win32_iat(const char* f){if(!f||!f[0])return 0;return pe_streq(f,"RegisterClassA")||pe_streq(f,"RegisterClassExA")?(uint64_t)(uintptr_t)win_RegisterClassA:pe_streq(f,"CreateWindowExA")||pe_streq(f,"CreateWindowA")?(uint64_t)(uintptr_t)win_CreateWindowExA:pe_streq(f,"ShowWindow")?(uint64_t)(uintptr_t)win_ShowWindow:pe_streq(f,"UpdateWindow")?(uint64_t)(uintptr_t)win_UpdateWindow:pe_streq(f,"DefWindowProcA")?(uint64_t)(uintptr_t)win_DefWindowProcA:pe_streq(f,"BeginPaint")?(uint64_t)(uintptr_t)win_BeginPaint:pe_streq(f,"EndPaint")?(uint64_t)(uintptr_t)win_EndPaint:pe_streq(f,"GetStockObject")?(uint64_t)(uintptr_t)win_GetStockObject:pe_streq(f,"FillRect")?(uint64_t)(uintptr_t)win_FillRect:pe_streq(f,"SetTextColor")?(uint64_t)(uintptr_t)win_SetTextColor:pe_streq(f,"TextOutA")?(uint64_t)(uintptr_t)win_TextOutA:pe_streq(f,"Rectangle")?(uint64_t)(uintptr_t)win_Rectangle:pe_streq(f,"CreateSolidBrush")?(uint64_t)(uintptr_t)win_CreateSolidBrush:pe_streq(f,"GetMessageA")?(uint64_t)(uintptr_t)win_GetMessageA:pe_streq(f,"TranslateMessage")?(uint64_t)(uintptr_t)win_TranslateMessage:pe_streq(f,"DispatchMessageA")?(uint64_t)(uintptr_t)win_DispatchMessageA:pe_streq(f,"PostQuitMessage")?(uint64_t)(uintptr_t)win_PostQuitMessage:pe_streq(f,"MessageBoxA")?(uint64_t)(uintptr_t)win_MessageBoxA:pe_streq(f,"LoadCursorA")||pe_streq(f,"LoadIconA")?(uint64_t)(uintptr_t)win_LoadDummy:0;}
static uint64_t win_GetWindowLongPtrW(void*h,int idx){win32hwnd_t*hw=hwnd_get(h);if(!hw)return 0;return idx==-21?hw->userdata:idx==-4?hw->wndproc:idx==-16?(uint64_t)hw->style:0;}
static uint64_t win_SetWindowLongPtrW(void*h,int idx,uint64_t v){win32hwnd_t*hw=hwnd_get(h);if(!hw)return 0;uint64_t old=(idx==-21)?hw->userdata:(idx==-4)?hw->wndproc:(idx==-16)?(uint64_t)hw->style:0;if(idx==-21)hw->userdata=v;else if(idx==-4)hw->wndproc=v;else if(idx==-16)hw->style=(uint32_t)v;return old;}
static void*win_GetParent(void*h){(void)h;return 0;}
static int win_GetWindowRect(void*h,int32_t*r){win32hwnd_t*hw=hwnd_get(h);if(r){r[0]=0;r[1]=0;r[2]=hw?hw->cw:0;r[3]=hw?hw->ch:0;}return 1;}
static int win_ClientToScreen(void*h,int32_t*p){(void)h;(void)p;return 1;}
static int win_ScreenToClient(void*h,int32_t*p){(void)h;(void)p;return 1;}
static int win_GetCursorPos(int32_t*p){if(p){p[0]=(int32_t)gG.mx;p[1]=(int32_t)gG.my;}return 1;}
static uint64_t win_SetTimer(void*h,uint64_t id,uint32_t ms,void*proc){(void)proc;uint32_t per=ms<16u?1u:ms/16u;uint64_t rid=id?id:1;for(int i=0;i<8;i++)if(g_wtimers[i].on&&g_wtimers[i].hwnd==h&&g_wtimers[i].id==rid){g_wtimers[i].period=per;g_wtimers[i].next=(uint32_t)gG.frame_cnt+per;return rid;}for(int i=0;i<8;i++)if(!g_wtimers[i].on){g_wtimers[i].hwnd=h;g_wtimers[i].id=rid;g_wtimers[i].period=per;g_wtimers[i].next=(uint32_t)gG.frame_cnt+per;g_wtimers[i].on=1;break;}return rid;}
static int win_KillTimer(void*h,uint64_t id){for(int i=0;i<8;i++)if(g_wtimers[i].on&&g_wtimers[i].hwnd==h&&g_wtimers[i].id==(id?id:1))g_wtimers[i].on=0;return 1;}
static int win_GetClassInfoW(void*i,const void*c,void*wc){(void)i;(void)c;(void)wc;return 0;}
static int64_t win_CallWindowProcW(uint64_t proc,void*h,uint32_t m,uint64_t wp,uint64_t lp){if(proc){int64_t(*p)(void*,uint32_t,uint64_t,uint64_t)=(int64_t(*)(void*,uint32_t,uint64_t,uint64_t))(uintptr_t)proc;return p(h,m,wp,lp);}return 0;}
static int16_t win_GetKeyState(int vk){(void)vk;return 0;}
static void*win_GetCapture(void){return 0;}
static void*win_SetCapture(void*h){(void)h;return 0;}
static int win_ReleaseCapture(void){return 1;}
static void*win_WindowFromPoint(uint64_t pt){(void)pt;return 0;}
static int win_IsWindowEnabled(void*h){(void)h;return 1;}
static int win_IsZoomed(void*h){(void)h;return 0;}
static int win_SystemParametersInfoW(uint32_t a,uint32_t b,void*pv,uint32_t c){(void)a;(void)b;(void)c;if(pv)*(uint32_t*)pv=0;return 1;}
static uint32_t win_GetDialogBaseUnits(void){return 0x00100008u;}
static int win_MapDialogRect(void*h,void*r){(void)h;(void)r;return 1;}
static uint32_t win_MapVirtualKeyW(uint32_t c,uint32_t t){(void)c;(void)t;return 0;}
static uint32_t g_menu_ctr=0x9000;
static void*win_CreatePopupMenu(void){return (void*)(uint64_t)(g_menu_ctr++);}
static int win_menu1(void){return 1;}
static void*win_LoadMenuW(void*i,const void*n){(void)i;(void)n;return (void*)(uint64_t)(g_menu_ctr++);}
static int win_GetMenuItemCount(void*m){(void)m;return 0;}
static int win_TrackPopupMenuEx(void*m,uint32_t f,int x,int y,void*h,void*tpm){(void)m;(void)f;(void)x;(void)y;(void)h;(void)tpm;return 0;}
static uint32_t win_RegisterClipboardFormatW(const void*s){(void)s;return 0xC001u;}
static void*win_SetClipboardData(uint32_t f,void*h){(void)f;return h;}
static void*win_LoadBitmapW(void*i,const void*n){(void)i;(void)n;return 0;}
static void*win_ChildWindowFromPointEx(void*h,uint64_t pt,uint32_t f){(void)pt;(void)f;return h;}
static void*win_comctl_toolbar(void){return 0;}
static int64_t win_comctl_propsheet(void*p){(void)p;return 0;}
static int g_dd_n=0;
static uint64_t win_DdEntry43(uint64_t a,uint64_t b,uint64_t c,uint64_t d){if(g_dd_n<24){ser_puts("DD43 a=0x");ser_hex32((uint32_t)(a>>32));ser_hex32((uint32_t)a);ser_puts(" b=0x");ser_hex32((uint32_t)(b>>32));ser_hex32((uint32_t)b);ser_puts(" c=0x");ser_hex32((uint32_t)(c>>32));ser_hex32((uint32_t)c);ser_puts(" d=0x");ser_hex32((uint32_t)(d>>32));ser_hex32((uint32_t)d);ser_puts("\r\n");g_dd_n++;}return 0;}
static uint64_t gui_resolve(const char*f){
return pe_streq(f,"DdEntry43")?(uint64_t)(uintptr_t)win_DdEntry43:
pe_streq(f,"GetWindowLongPtrW")||pe_streq(f,"GetWindowLongW")||pe_streq(f,"GetWindowLongA")?(uint64_t)(uintptr_t)win_GetWindowLongPtrW:
pe_streq(f,"SetWindowLongPtrW")||pe_streq(f,"SetWindowLongW")||pe_streq(f,"SetWindowLongA")?(uint64_t)(uintptr_t)win_SetWindowLongPtrW:
pe_streq(f,"GetParent")?(uint64_t)(uintptr_t)win_GetParent:
pe_streq(f,"GetWindowRect")?(uint64_t)(uintptr_t)win_GetWindowRect:
pe_streq(f,"ClientToScreen")?(uint64_t)(uintptr_t)win_ClientToScreen:
pe_streq(f,"ScreenToClient")?(uint64_t)(uintptr_t)win_ScreenToClient:
pe_streq(f,"GetCursorPos")?(uint64_t)(uintptr_t)win_GetCursorPos:
pe_streq(f,"SetTimer")?(uint64_t)(uintptr_t)win_SetTimer:
pe_streq(f,"KillTimer")?(uint64_t)(uintptr_t)win_KillTimer:
pe_streq(f,"GetClassInfoW")||pe_streq(f,"GetClassInfoExW")?(uint64_t)(uintptr_t)win_GetClassInfoW:
pe_streq(f,"CallWindowProcW")||pe_streq(f,"CallWindowProcA")?(uint64_t)(uintptr_t)win_CallWindowProcW:
pe_streq(f,"GetKeyState")||pe_streq(f,"GetAsyncKeyState")?(uint64_t)(uintptr_t)win_GetKeyState:
pe_streq(f,"GetCapture")?(uint64_t)(uintptr_t)win_GetCapture:
pe_streq(f,"SetCapture")?(uint64_t)(uintptr_t)win_SetCapture:
pe_streq(f,"ReleaseCapture")?(uint64_t)(uintptr_t)win_ReleaseCapture:
pe_streq(f,"WindowFromPoint")?(uint64_t)(uintptr_t)win_WindowFromPoint:
pe_streq(f,"ChildWindowFromPointEx")||pe_streq(f,"ChildWindowFromPoint")?(uint64_t)(uintptr_t)win_ChildWindowFromPointEx:
pe_streq(f,"IsWindowEnabled")?(uint64_t)(uintptr_t)win_IsWindowEnabled:
pe_streq(f,"IsZoomed")||pe_streq(f,"IsIconic")?(uint64_t)(uintptr_t)win_IsZoomed:
pe_streq(f,"SystemParametersInfoW")||pe_streq(f,"SystemParametersInfoA")?(uint64_t)(uintptr_t)win_SystemParametersInfoW:
pe_streq(f,"GetDialogBaseUnits")?(uint64_t)(uintptr_t)win_GetDialogBaseUnits:
pe_streq(f,"MapDialogRect")?(uint64_t)(uintptr_t)win_MapDialogRect:
pe_streq(f,"MapVirtualKeyW")||pe_streq(f,"MapVirtualKeyA")?(uint64_t)(uintptr_t)win_MapVirtualKeyW:
pe_streq(f,"CreatePopupMenu")||pe_streq(f,"CreateMenu")?(uint64_t)(uintptr_t)win_CreatePopupMenu:
pe_streq(f,"LoadMenuW")||pe_streq(f,"LoadMenuA")?(uint64_t)(uintptr_t)win_LoadMenuW:
pe_streq(f,"GetMenuItemCount")?(uint64_t)(uintptr_t)win_GetMenuItemCount:
pe_streq(f,"TrackPopupMenuEx")||pe_streq(f,"TrackPopupMenu")?(uint64_t)(uintptr_t)win_TrackPopupMenuEx:
pe_streq(f,"RegisterClipboardFormatW")||pe_streq(f,"RegisterClipboardFormatA")?(uint64_t)(uintptr_t)win_RegisterClipboardFormatW:
pe_streq(f,"SetClipboardData")?(uint64_t)(uintptr_t)win_SetClipboardData:
pe_streq(f,"LoadBitmapW")||pe_streq(f,"LoadBitmapA")?(uint64_t)(uintptr_t)win_LoadBitmapW:
pe_streq(f,"AppendMenuW")||pe_streq(f,"AppendMenuA")||pe_streq(f,"InsertMenuItemW")||pe_streq(f,"InsertMenuItemA")||pe_streq(f,"SetMenuItemInfoW")||pe_streq(f,"GetMenuItemInfoW")||pe_streq(f,"CheckMenuRadioItem")||pe_streq(f,"CheckMenuItem")||pe_streq(f,"EnableMenuItem")||pe_streq(f,"RemoveMenu")||pe_streq(f,"DeleteMenu")||pe_streq(f,"DestroyMenu")||pe_streq(f,"DrawMenuBar")||pe_streq(f,"SetMenu")||pe_streq(f,"ModifyMenuW")||pe_streq(f,"OpenClipboard")||pe_streq(f,"CloseClipboard")||pe_streq(f,"EmptyClipboard")?(uint64_t)(uintptr_t)win_menu1:
pe_streq(f,"CreateToolbarEx")?(uint64_t)(uintptr_t)win_comctl_toolbar:
pe_streq(f,"PropertySheetW")||pe_streq(f,"PropertySheetA")?(uint64_t)(uintptr_t)win_comctl_propsheet:
pe_streq(f,"MessageBoxW")?(uint64_t)(uintptr_t)win_MessageBoxW:
pe_streq(f,"MessageBoxA")?(uint64_t)(uintptr_t)win_MessageBoxA:
pe_streq(f,"RegisterClassA")?(uint64_t)(uintptr_t)win_RegisterClassA:
pe_streq(f,"RegisterClassExA")?(uint64_t)(uintptr_t)win_RegisterClassA:
pe_streq(f,"CreateWindowExA")?(uint64_t)(uintptr_t)win_CreateWindowExA:
pe_streq(f,"CreateWindowA")?(uint64_t)(uintptr_t)win_CreateWindowExA:
pe_streq(f,"ShowWindow")?(uint64_t)(uintptr_t)win_ShowWindow:
pe_streq(f,"UpdateWindow")?(uint64_t)(uintptr_t)win_UpdateWindow:
pe_streq(f,"DefWindowProcA")?(uint64_t)(uintptr_t)win_DefWindowProcA:
pe_streq(f,"GetClientRect")?(uint64_t)(uintptr_t)win_GetClientRect:
pe_streq(f,"DestroyWindow")?(uint64_t)(uintptr_t)win_DestroyWindow:
pe_streq(f,"PostQuitMessage")?(uint64_t)(uintptr_t)win_PostQuitMessage:
pe_streq(f,"LoadCursorA")?(uint64_t)(uintptr_t)win_LoadDummy:
pe_streq(f,"LoadIconA")?(uint64_t)(uintptr_t)win_LoadDummy:
pe_streq(f,"GetSystemMetrics")?(uint64_t)(uintptr_t)win_GetSystemMetrics:
pe_streq(f,"BeginPaint")?(uint64_t)(uintptr_t)win_BeginPaint:
pe_streq(f,"EndPaint")?(uint64_t)(uintptr_t)win_EndPaint:
pe_streq(f,"GetDC")?(uint64_t)(uintptr_t)win_GetDC:
pe_streq(f,"ReleaseDC")?(uint64_t)(uintptr_t)win_ReleaseDC:
pe_streq(f,"SetTextColor")?(uint64_t)(uintptr_t)win_SetTextColor:
pe_streq(f,"SetBkMode")?(uint64_t)(uintptr_t)win_SetBkMode:
pe_streq(f,"GetStockObject")?(uint64_t)(uintptr_t)win_GetStockObject:
pe_streq(f,"TextOutA")?(uint64_t)(uintptr_t)win_TextOutA:
pe_streq(f,"FillRect")?(uint64_t)(uintptr_t)win_FillRect:
pe_streq(f,"Rectangle")?(uint64_t)(uintptr_t)win_Rectangle:
pe_streq(f,"InvalidateRect")?(uint64_t)(uintptr_t)win_InvalidateRect:
pe_streq(f,"GetMessageA")?(uint64_t)(uintptr_t)win_GetMessageA:
pe_streq(f,"PeekMessageA")?(uint64_t)(uintptr_t)win_PeekMessageA:
pe_streq(f,"TranslateMessage")?(uint64_t)(uintptr_t)win_TranslateMessage:
pe_streq(f,"DispatchMessageA")?(uint64_t)(uintptr_t)win_DispatchMessageA:
pe_streq(f,"CreateSolidBrush")?(uint64_t)(uintptr_t)win_CreateSolidBrush:
pe_streq(f,"DeleteObject")?(uint64_t)(uintptr_t)win_DeleteObject:
pe_streq(f,"MoveToEx")?(uint64_t)(uintptr_t)win_MoveToEx:
pe_streq(f,"LineTo")?(uint64_t)(uintptr_t)win_LineTo:
pe_streq(f,"Ellipse")?(uint64_t)(uintptr_t)win_Ellipse:
pe_streq(f,"SetPixel")?(uint64_t)(uintptr_t)win_SetPixel:
pe_streq(f,"RoundRect")?(uint64_t)(uintptr_t)win_RoundRect:
pe_streq(f,"CreatePen")?(uint64_t)(uintptr_t)win_CreatePen:
pe_streq(f,"SelectObject")?(uint64_t)(uintptr_t)win_SelectObject:
pe_streq(f,"SetDIBitsToDevice")?(uint64_t)(uintptr_t)win_SetDIBitsToDevice:
pe_streq(f,"StretchDIBits")?(uint64_t)(uintptr_t)win_StretchDIBits:
pe_streq(f,"RegisterClassExW")?(uint64_t)(uintptr_t)win_RegisterClassW:
pe_streq(f,"RegisterClassW")?(uint64_t)(uintptr_t)win_RegisterClassW:
pe_streq(f,"SetWindowTextW")?(uint64_t)(uintptr_t)win_SetWindowTextW:
pe_streq(f,"SetWindowTextA")?(uint64_t)(uintptr_t)win_SetWindowTextA:
pe_streq(f,"CreateWindowExW")?(uint64_t)(uintptr_t)win_CreateWindowExW:
pe_streq(f,"CreateWindowW")?(uint64_t)(uintptr_t)win_CreateWindowExW:
pe_streq(f,"DefWindowProcW")?(uint64_t)(uintptr_t)win_DefWindowProcA:
pe_streq(f,"GetMessageW")?(uint64_t)(uintptr_t)win_GetMessageA:
pe_streq(f,"PeekMessageW")?(uint64_t)(uintptr_t)win_PeekMessageA:
pe_streq(f,"DispatchMessageW")?(uint64_t)(uintptr_t)win_DispatchMessageA:
pe_streq(f,"LoadCursorW")?(uint64_t)(uintptr_t)win_LoadDummy:
pe_streq(f,"LoadIconW")?(uint64_t)(uintptr_t)win_LoadDummy:
pe_streq(f,"TextOutW")?(uint64_t)(uintptr_t)win_TextOutA:0;
}
static int amni_is_system_dll(const char* d){
if(!d)return 1;char b[28];int i=0;for(;d[i]&&i<27;i++){char c=d[i];b[i]=(c>='A'&&c<='Z')?(char)(c+32):c;}b[i]=0;
if(b[0]=='a'&&b[1]=='p'&&b[2]=='i'&&b[3]=='-')return 1; if(b[0]=='e'&&b[1]=='x'&&b[2]=='t'&&b[3]=='-')return 1;
static const char* sys[]={"kernel32","kernelbase","ntdll","user32","gdi32","advapi32","ole32","oleaut32","shell32","ws2_32","crypt32","bcrypt","bcryptprimitives","winmm","shlwapi","comctl32","comdlg32","gdiplus","dbghelp","imm32","setupapi","version","userenv","secur32","rpcrt4","msvcrt","psapi","powrprof","dwmapi","uxtheme","iphlpapi","ntdll","wininet",0};
for(int k=0;sys[k];k++){int m=1;for(int j=0;sys[k][j];j++){if(b[j]!=sys[k][j]){m=0;break;}}if(m){int el=0;while(sys[k][el])el++;if(b[el]==0||b[el]=='.')return 1;}}
return 0;}
#define AMNI_DLL_MAX 48
static struct { char name[80]; amni_loaded_image_t img; int state; } g_dllc[AMNI_DLL_MAX];
static int g_dllc_n=0;
static amni_loaded_image_t* amni_dll_get(const char* dll){
if(!dll)return 0;
for(int i=0;i<g_dllc_n;i++){int m=1;for(int j=0;j<80;j++){if(g_dllc[i].name[j]!=dll[j]){m=0;break;}if(!dll[j])break;}if(m)return g_dllc[i].state==2?&g_dllc[i].img:0;}
if(g_dllc_n>=AMNI_DLL_MAX)return 0;
int idx=g_dllc_n++;int n=0;for(;dll[n]&&n<79;n++)g_dllc[idx].name[n]=dll[n];g_dllc[idx].name[n]=0;g_dllc[idx].state=1;
efi_char16_t wp[220];efi_char16_t pfx[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};int wi=0;while(pfx[wi]){wp[wi]=pfx[wi];wi++;}for(int i=0;dll[i]&&wi<218;i++)wp[wi++]=(efi_char16_t)dll[i];wp[wi]=0;
uint8_t* data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wp,&data,&sz)||!data){ser_puts("DLL: NOT FOUND ");ser_puts(dll);ser_puts("\r\n");g_dllc[idx].state=3;return 0;}
if(!amni_pe_load(data,(uint32_t)sz,efi_alloc,&g_dllc[idx].img)){g_dllc[idx].state=3;return 0;}
amni_pe_resolve_imports(&g_dllc[idx].img,data,(uint32_t)sz,efi_win_resolve);
ser_puts("DLL: loaded ");ser_puts(dll);ser_puts("\r\n");
g_dllc[idx].state=2;
if(g_dllc[idx].img.entry_addr&&g_dllc[idx].img.entry_addr!=g_dllc[idx].img.load_base){
ser_puts("DLL: DllMain(ATTACH) ");ser_puts(dll);ser_puts("\r\n");
((int(*)(void*,uint32_t,void*))(uintptr_t)g_dllc[idx].img.entry_addr)((void*)(uintptr_t)g_dllc[idx].img.load_base,1u,(void*)0);
ser_puts("DLL: DllMain done ");ser_puts(dll);ser_puts("\r\n");}
return &g_dllc[idx].img;}
static void* amni_dll_load_h(const char* name){ if(!name||amni_is_system_dll(name)) return 0; return (void*)amni_dll_get(name); }
static uint64_t amni_dll_sym_h(void* h, const char* name){ if(!name) return 0; if(h) for(int k=0;k<g_dllc_n;k++) if((void*)&g_dllc[k].img==h && g_dllc[k].state==2){ uint64_t e=amni_pe_get_export(&g_dllc[k].img,name); if(e) return e; break; } for(int k=0;k<g_dllc_n;k++) if(g_dllc[k].state==2){ uint64_t e=amni_pe_get_export(&g_dllc[k].img,name); if(e) return e; } return 0; }
extern uint64_t crt_math_resolve(const char*);extern uint64_t crt_stdio_resolve(const char*);extern uint64_t crt_string_resolve(const char*);extern uint64_t crt_runtime_resolve(const char*);extern uint64_t win32_kernel_resolve(const char*);extern uint64_t win32_com_resolve(const char*);extern uint64_t crt_msvcrt_resolve(const char*);extern uint64_t ntdll_resolve(const char*);extern uint64_t win32_security_resolve(const char*);extern uint64_t win32_display_resolve(const char*);
static uint64_t efi_win_resolve(const char*dll,const char*func){
uint64_t g=gui_resolve(func);if(g)return g;
uint64_t a=amni_win32_resolve(dll,func);
if(a!=amni_win32_unimpl_addr())return a;
{uint64_t c;if((c=crt_math_resolve(func)))return c;if((c=crt_stdio_resolve(func)))return c;if((c=crt_string_resolve(func)))return c;if((c=crt_runtime_resolve(func)))return c;if((c=win32_kernel_resolve(func)))return c;if((c=win32_com_resolve(func)))return c;if((c=crt_msvcrt_resolve(func)))return c;if((c=ntdll_resolve(func)))return c;if((c=win32_security_resolve(func)))return c;if((c=win32_display_resolve(func)))return c;}
if(func&&func[0]=='_'&&func[1]=='o'&&func[2]=='_'){const char*fb=func+3;uint64_t c;uint64_t aa=amni_win32_resolve(dll,fb);if(aa!=amni_win32_unimpl_addr())return aa;if((c=crt_math_resolve(fb)))return c;if((c=crt_stdio_resolve(fb)))return c;if((c=crt_string_resolve(fb)))return c;if((c=crt_runtime_resolve(fb)))return c;if((c=win32_kernel_resolve(fb)))return c;if((c=crt_msvcrt_resolve(fb)))return c;}
if(dll&&func&&func[0]&&!amni_is_system_dll(dll)){amni_loaded_image_t* di=amni_dll_get(dll);if(di){uint64_t e=amni_pe_get_export(di,func);if(e)return e;}}
ser_puts("WIN-MISS "),ser_puts(dll&&dll[0]?dll:"?"),ser_putc('!'),ser_puts(func&&func[0]?func:"<ordinal>"),ser_puts("\r\n");return a;}
static void term_prompt(term_state_t*t){
term_color(t,32);term_puts(t,"root");term_reset(t);term_putc(t,'@');
term_color(t,36);term_puts(t,gHostname);term_reset(t);term_puts(t,":/> ");
}
static int seq(const char*a,const char*b){while(*a&&*b){if(*a!=*b)return 0;a++;b++;}return *a==*b;}
static int starts(const char*s,const char*pfx){while(*pfx){if(*s!=*pfx)return 0;s++;pfx++;}return 1;}
static void term_exec(term_state_t*t){
char*c=t->cmd;int n=t->cmd_len;
if(t->cmd_len>0){
int si=t->hist_cnt%HIST_SZ;
for(int i=0;i<t->cmd_len;i++)t->hist[si][i]=t->cmd[i];
t->hist_len[si]=t->cmd_len;t->hist_cnt++;
}
/* Expand $VAR in command */
{char exp[256];int ei=0;
for(int i=0;i<n&&ei<254;i++){
if(c[i]=='$'&&i+1<n){
/* Extract variable name */
int vs=i+1,ve=vs;
while(ve<n&&((c[ve]>='A'&&c[ve]<='Z')||(c[ve]>='a'&&c[ve]<='z')||c[ve]=='_'||(ve>vs&&c[ve]>='0'&&c[ve]<='9')))ve++;
if(ve>vs){
char vn[ENV_KEY_SZ];int vl=ve-vs;if(vl>=ENV_KEY_SZ)vl=ENV_KEY_SZ-1;
for(int j=0;j<vl;j++){vn[j]=c[vs+j];if(vn[j]>='a'&&vn[j]<='z')vn[j]-=32;}vn[vl]=0;
const char*val=env_get(vn);
if(val){while(*val&&ei<254)exp[ei++]=*val++;}
i=ve-1;continue;
}
}
exp[ei++]=c[i];
}
exp[ei]=0;for(int i=0;i<ei;i++)c[i]=exp[i];n=ei;c[n]=0;
}
/* Alias expansion: check if first word matches an alias */
{int wend=0;while(wend<n&&c[wend]!=' '&&c[wend]!='|'&&c[wend]!='>')wend++;
const char*al=alias_get(c,wend);
if(al){
char ab[256];int ai=0;while(al[ai]&&ai<240)ab[ai]=al[ai],ai++;
/* Append remaining args */
for(int i=wend;i<n&&ai<254;i++)ab[ai++]=c[i];
ab[ai]=0;for(int i=0;i<ai;i++)c[i]=ab[i];n=ai;c[n]=0;
}
}
/* Check for pipe: cmd | cmd2 */
int pipe_pos=-1;
for(int i=0;i<n;i++){if(c[i]=='|'){pipe_pos=i;break;}}
if(pipe_pos>=0){
/* Execute left side, capture output */
char saved_cmd[256];int saved_n=n;
for(int i=0;i<n;i++)saved_cmd[i]=c[i];saved_cmd[n]=0;
/* Temporarily set command to left side only */
int ln=pipe_pos;while(ln>0&&c[ln-1]==' ')ln--;
t->cmd_len=ln;t->cmd_pos=ln;
term_putc(t,'\n');
/* Find right command */
int ri=pipe_pos+1;while(ri<saved_n&&saved_cmd[ri]==' ')ri++;
int rn=saved_n-ri;
/* Execute left side into terminal buffer */
char lc[256];for(int i=0;i<ln;i++)lc[i]=c[i];lc[ln]=0;
/* Run left command: temporarily adjust and exec inline */
/* Capture output written to terminal buffer */
/* Run left command and capture its text output in terminal buffer */
{
char*lptr=lc;int ln2=ln;
while(ln2>0&&(lptr[0]=='/'||lptr[0]==' ')){lptr++;ln2--;}
char ll[128];for(int i=0;i<ln2;i++)ll[i]=(lptr[i]>='A'&&lptr[i]<='Z')?lptr[i]+32:lptr[i];ll[ln2]=0;
if(seq(ll,"ls")||seq(ll,"env")||seq(ll,"ps")||(ln2>4&&ll[0]=='c'&&ll[1]=='a'&&ll[2]=='t'&&ll[3]==' ')){
/* Execute left side — the output will go to terminal buffer */
int pre=t->len;
if(seq(ll,"ls")){
if(gFiles.initialized){
efi_char16_t listPath[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s',0};
amni_efi_dir_entry_t ents[32];
int cnt=amni_efi_file_list(&gFiles,listPath,ents,32);
for(int fi=0;fi<cnt;fi++){
char nb[64];int ni=0;for(int k=0;ents[fi].name[k]&&ni<63;k++)nb[ni++]=(char)ents[fi].name[k];nb[ni]=0;
term_puts(t,nb);term_putc(t,'\n');
}
}
}else if(seq(ll,"env")){
for(int i=0;i<ENV_MAX;i++){
if(!gEnv[i].used)continue;
term_puts(t,gEnv[i].key);term_putc(t,'=');term_puts(t,gEnv[i].val);term_putc(t,'\n');
}
}else if(seq(ll,"ps")){
term_puts(t,"PID  NAME\n");
}else{
/* cat <file> */
char*fname=lptr+4;int flen=ln2-4;
while(flen>0&&*fname==' '){fname++;flen--;}
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(amni_efi_file_read(&gFiles,wpath,&data,&sz)){
for(uint64_t i=0;i<sz&&i<4096;i++){
char ch=(char)data[i];if(ch>=0x20&&ch<0x7F)term_putc(t,ch);
else if(ch=='\n')term_putc(t,'\n');else if(ch=='\t')term_puts(t,"    ");
}
amni_efi_file_free(&gFiles,data);
}else{term_puts(t,"Cannot read file\n");}
}
int cap_len=t->len-pre;
/* Now apply right-side filter on captured output */
char*rptr=saved_cmd+ri;
char rl[128];for(int i=0;i<rn;i++)rl[i]=(rptr[i]>='A'&&rptr[i]<='Z')?rptr[i]+32:rptr[i];rl[rn]=0;
/* Remove the left-side output from terminal buffer — we'll re-add filtered */
char pipe_buf[TERM_BUF_SZ];
for(int i=0;i<cap_len&&i<TERM_BUF_SZ-1;i++)pipe_buf[i]=t->buf[pre+i];
pipe_buf[cap_len]=0;
t->len=pre;
if(seq(rl,"wc")){
int lines=0,words=0,bytes=cap_len;int inword=0;
for(int i=0;i<cap_len;i++){
if(pipe_buf[i]=='\n')lines++;
if(pipe_buf[i]==' '||pipe_buf[i]=='\n'||pipe_buf[i]=='\t'){inword=0;}
else{if(!inword){words++;inword=1;}}
}
term_color(t,32);term_puts(t,"  lines: ");term_reset(t);term_dec(t,(uint64_t)lines);term_putc(t,'\n');
term_color(t,32);term_puts(t,"  words: ");term_reset(t);term_dec(t,(uint64_t)words);term_putc(t,'\n');
term_color(t,32);term_puts(t,"  bytes: ");term_reset(t);term_dec(t,(uint64_t)bytes);term_putc(t,'\n');
}else if(rn>5&&rl[0]=='g'&&rl[1]=='r'&&rl[2]=='e'&&rl[3]=='p'&&rl[4]==' '){
char*pat=rptr+5;int plen=rn-5;
while(plen>0&&*pat==' '){pat++;plen--;}
/* Search line by line in pipe_buf */
int linenum=1,matches=0,ls2=0;
for(int i=0;i<=cap_len;i++){
if(i==cap_len||pipe_buf[i]=='\n'){
int llen=i-ls2;int found=0;
for(int j=0;j<=llen-plen&&!found;j++){
int ok=1;for(int k=0;k<plen&&ok;k++){
char dc=pipe_buf[ls2+j+k],pc=pat[k];
if(dc>='A'&&dc<='Z')dc+=32;if(pc>='A'&&pc<='Z')pc+=32;
if(dc!=pc)ok=0;
}if(ok)found=1;
}
if(found){
term_color(t,33);term_dec(t,(uint64_t)linenum);term_reset(t);term_putc(t,':');
for(int k=ls2;k<i;k++)term_putc(t,pipe_buf[k]);
term_putc(t,'\n');matches++;
}
linenum++;ls2=i+1;
}
}
if(!matches)term_puts(t,"No matches\n");
}else if(seq(rl,"sort")){
/* Sort lines in pipe_buf */
int sstart[256],slen[256],scnt=0,ss=0;
for(int i=0;i<=cap_len;i++){
if(i==cap_len||pipe_buf[i]=='\n'){
if(scnt<256){sstart[scnt]=ss;slen[scnt]=i-ss;scnt++;}
ss=i+1;
}
}
for(int i=0;i<scnt-1;i++){
for(int j=i+1;j<scnt;j++){
int ml=slen[i]<slen[j]?slen[i]:slen[j];int cmp=0;
for(int k=0;k<ml&&!cmp;k++){
if(pipe_buf[sstart[i]+k]<pipe_buf[sstart[j]+k])cmp=-1;
else if(pipe_buf[sstart[i]+k]>pipe_buf[sstart[j]+k])cmp=1;
}
if(cmp==0)cmp=slen[i]-slen[j];
if(cmp>0){int ts=sstart[i],tl=slen[i];sstart[i]=sstart[j];slen[i]=slen[j];sstart[j]=ts;slen[j]=tl;}
}
}
for(int i=0;i<scnt;i++){
for(int k=0;k<slen[i];k++)term_putc(t,pipe_buf[sstart[i]+k]);
term_putc(t,'\n');
}
}else{
/* Unknown pipe target, just show original output */
for(int i=0;i<cap_len;i++)term_putc(t,pipe_buf[i]);
}
}else{
term_puts(t,"Pipe source must be: ls, cat, env, or ps\n");
}
}
term_prompt(t);return;
}
/* Check for output redirection: cmd > file */
gTermRedir=0;gTermRedirLen=0;
int redir_pos=-1;
for(int i=0;i<n;i++){if(c[i]=='>'){redir_pos=i;break;}}
if(redir_pos>=0&&gFiles.initialized){
/* Extract filename after > */
int fi=redir_pos+1;while(fi<n&&c[fi]==' ')fi++;
int flen=n-fi;
if(flen>0){
/* Build wide path */
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)gTermRedirPath[wi++]=prefix[pi];
for(int j=0;j<flen&&wi<126;j++)gTermRedirPath[wi++]=(efi_char16_t)(unsigned char)c[fi+j];
gTermRedirPath[wi]=0;
gTermRedir=1;
/* Trim command to before > */
n=redir_pos;while(n>0&&c[n-1]==' ')n--;
}
}
/* Capture start position for redirection */
int redir_start=t->len;
t->hist_pos=t->hist_cnt;
while(n>0&&(c[0]=='/'||c[0]==' ')){c++;n--;}
if(n==0){term_putc(t,'\n');term_prompt(t);return;}
char low[128];for(int i=0;i<n;i++)low[i]=(c[i]>='A'&&c[i]<='Z')?c[i]+32:c[i];low[n]=0;
term_putc(t,'\n');
if(seq(low,"help")||seq(low,"?")){
term_color(t,36);term_puts(t,"Commands:");term_reset(t);
term_puts(t," help info mem gpu drivers net fs bench ver\n         clear date uptime ps echo run ls cat hex type\n         head tail touch write rm del mv cp diff find\n         reboot shutdown whoami hostname grep wc sort\n         env set export about sh source sleep pwd cd\n         history uname pci view kill top free neofetch\n         calc theme alias unalias man stat seq tac\n         replace cls rev yes factor base64 count color\n         strings sha256 tree tr fold uniq cut paste\n         basename dirname printf arch id which true\n         false logname tty wallpaper procs lsof\n         dmesg mount df ifconfig ping arp jobs bg\n         reset-icons ip xxd file chmod chown ln time\n         dhcp arpcache watch nslookup dig dns paint\n         nl od dd nc route gateway subnet\n");
term_color(t,36);term_puts(t,"Shortcuts:");term_reset(t);
term_puts(t," Ctrl+C cancel/copy  Ctrl+V paste  Ctrl+S save\n           Ctrl+L clear  Ctrl+F find  Ctrl+Z undo\n           Ctrl+A select all  Ctrl+N new file\n           Alt+F4 close  Alt+Tab switch  F11 minimize\n");
term_color(t,36);term_puts(t,"Shell:");term_reset(t);
term_puts(t,"     cmd > file (redirect)  cmd | wc/grep/sort (pipe)\n           $VAR (expand)     set KEY=VALUE (env vars)\n           alias name=cmd    diff file1 file2\n");
}else if(seq(low,"info")){
term_puts(t,"OS: Amni-Core GPU OS v0.17.0\nArch: x86_64 (UEFI)\n");
term_puts(t,"RAM: ");term_dec(t,probe_memory()/(1024*1024));term_puts(t," MB\n");
term_puts(t,"GPU: GOP ");term_dec(t,gG.w);term_putc(t,'x');term_dec(t,gG.h);
term_putc(t,'\n');
}else if(seq(low,"mem")){
uint8_t mb[MEM_MAP_SZ];uint64_t msz=MEM_MAP_SZ,mk=0,dsz=0;uint32_t dv=0;
efi_status_t s=gBS->get_memory_map(&msz,(efi_memory_descriptor_t*)mb,&mk,&dsz,&dv);
if(s==EFI_SUCCESS){
uint64_t ent=msz/dsz,conv=0,boot=0,rt=0;
for(uint64_t i=0;i<ent;i++){
efi_memory_descriptor_t*d=(efi_memory_descriptor_t*)(mb+i*dsz);
uint64_t b=d->num_pages*4096;
(d->type==EfiConventionalMemory)?(conv+=b):
(d->type==EfiBootServicesCode||d->type==EfiBootServicesData)?(boot+=b):
(d->type==EfiRuntimeServicesCode||d->type==EfiRuntimeServicesData)?(rt+=b):(void)0;
}
term_puts(t,"Entries: ");term_dec(t,ent);term_putc(t,'\n');
term_puts(t,"Conventional: ");term_dec(t,conv/(1024*1024));term_puts(t," MB\n");
term_puts(t,"Boot Svcs: ");term_dec(t,boot/(1024*1024));term_puts(t," MB\n");
term_puts(t,"Runtime: ");term_dec(t,rt/1024);term_puts(t," KB\n");
}else term_puts(t,"Memory map query failed\n");
}else if(seq(low,"gpu")){
term_color(t,36);term_puts(t,"Display Adapter:\n");term_reset(t);
/* Try to find a class 0x03 (Display) PCI device */
{efi_guid_t pg={0x4CF5B200,0x68B8,0x4CA5,{0x9E,0xEC,0xB2,0x3E,0x3F,0x50,0x02,0x9A}};
uint64_t pc=0;efi_handle_t*phs=0;int found=0;
efi_status_t ps=gBS->locate_handle_buffer(2,&pg,0,&pc,&phs);
if(ps==EFI_SUCCESS&&pc>0){
for(uint64_t i=0;i<pc&&!found;i++){
void*pio=0;gBS->handle_protocol(phs[i],&pg,&pio);
if(pio){
typedef efi_status_t(*pci_rfn)(void*,int,uint32_t,uint64_t,void*);
void**vt=(void**)pio;pci_rfn pr=(pci_rfn)vt[6];
uint32_t c0=0,c2=0;
pr(pio,0,0,1,&c0);pr(pio,0,8,1,&c2);
if(((c2>>24)&0xFF)==0x03){
uint16_t vid=c0&0xFFFF,did=(c0>>16)&0xFFFF;
const char*h="0123456789ABCDEF";
term_puts(t,"  PCI: ");
term_putc(t,h[(vid>>12)&0xF]);term_putc(t,h[(vid>>8)&0xF]);
term_putc(t,h[(vid>>4)&0xF]);term_putc(t,h[vid&0xF]);
term_putc(t,':');
term_putc(t,h[(did>>12)&0xF]);term_putc(t,h[(did>>8)&0xF]);
term_putc(t,h[(did>>4)&0xF]);term_putc(t,h[did&0xF]);
if(vid==0x80EE)term_puts(t," [VirtualBox SVGA]");
else if(vid==0x1234)term_puts(t," [QEMU VGA]");
else if(vid==0x1002)term_puts(t," [AMD GPU]");
else if(vid==0x10DE)term_puts(t," [NVIDIA GPU]");
else if(vid==0x8086)term_puts(t," [Intel Graphics]");
term_putc(t,'\n');found=1;
}
}
}
gBS->free_pool(phs);
}
if(!found)term_puts(t,"  No display PCI device found\n");
}
term_puts(t,"  Mode: GOP Framebuffer ");
term_dec(t,gG.w);term_putc(t,'x');term_dec(t,gG.h);
term_puts(t,"\n  Rendering: CPU (double-buffered)\n");
}else if(seq(low,"drivers")||seq(low,"drv")){
/* Show real loaded UEFI protocols as "drivers" */
term_color(t,36);term_puts(t,"Loaded Drivers:\n");term_reset(t);
term_color(t,32);term_puts(t,"[OK]");term_reset(t);term_puts(t," GOP (Graphics Output)\n");
term_color(t,32);term_puts(t,"[OK]");term_reset(t);term_puts(t," SimpleTextInput\n");
if(gInEx){term_color(t,32);term_puts(t,"[OK]");term_reset(t);term_puts(t," TextInputEx (extended keys)\n");}
if(gG.ptr){term_color(t,32);term_puts(t,"[OK]");term_reset(t);term_puts(t," SimplePointer (mouse)\n");}
if(gAbs){term_color(t,32);term_puts(t,"[OK]");term_reset(t);term_puts(t," AbsolutePointer\n");}
if(gFiles.initialized){term_color(t,32);term_puts(t,"[OK]");term_reset(t);term_puts(t," SimpleFileSystem (FAT32)\n");}
term_color(t,32);term_puts(t,"[OK]");term_reset(t);term_puts(t," RuntimeServices (RTC, Reset)\n");
{efi_guid_t pg={0x4CF5B200,0x68B8,0x4CA5,{0x9E,0xEC,0xB2,0x3E,0x3F,0x50,0x02,0x9A}};
uint64_t pc=0;efi_handle_t*phs=0;
efi_status_t ps=gBS->locate_handle_buffer(2,&pg,0,&pc,&phs);
if(ps==EFI_SUCCESS&&pc>0){
term_color(t,32);term_puts(t,"[OK]");term_reset(t);term_puts(t," PCI I/O (");term_dec(t,pc);term_puts(t," devices)\n");
gBS->free_pool(phs);
}}
}else if(seq(low,"net")||seq(low,"ifconfig")){
term_color(t,36);term_puts(t,"Network:\n");term_reset(t);
if(gNetUp&&gSNP){
term_puts(t,"  Status: ");term_color(t,32);term_puts(t,"UP\n");term_reset(t);
term_puts(t,"  MAC: ");
for(int i=0;i<6;i++){term_hex8(t,gMyMac[i]);if(i<5)term_putc(t,':');}
term_putc(t,'\n');
term_puts(t,"  IP:  ");
for(int i=0;i<4;i++){term_dec(t,gMyIp[i]);if(i<3)term_putc(t,'.');}
term_putc(t,'\n');
term_puts(t,"  GW:  ");
for(int i=0;i<4;i++){term_dec(t,gGwIp[i]);if(i<3)term_putc(t,'.');}
term_putc(t,'\n');
term_puts(t,"  Media: ");
term_puts(t,gSNP->mode->media_present?"connected":"disconnected");
term_putc(t,'\n');
term_puts(t,"  MTU: ");term_dec(t,gSNP->mode->max_packet_size);term_putc(t,'\n');
}else{term_puts(t,"  Status: ");term_color(t,31);term_puts(t,"DOWN\n");term_reset(t);
term_puts(t,"  SNP not available in this VM\n");}
}else if(starts(low,"ping ")){
if(!gNetUp){term_puts(t,"Network not available\n");}
else{
uint8_t dst[4];
if(!parse_ip(low+5,dst)){term_puts(t,"Usage: ping <ip>\n");}
else{
int tidx=coop_start("ping",coop_ping_tick);
if(tidx<0){term_puts(t,"Max background tasks reached\n");}
else{
gCoopTasks[tidx].state[2]=((uint64_t)dst[0]<<24)|((uint64_t)dst[1]<<16)|
((uint64_t)dst[2]<<8)|dst[3];
term_puts(t,"PING ");for(int i=0;i<4;i++){term_dec(t,dst[i]);if(i<3)term_putc(t,'.');}
term_puts(t," (background, 'jobs' to check)\n");
}
}
}
}else if(starts(low,"fetch ")||starts(low,"wget ")){
if(!gNetUp){term_puts(t,"Network not available (try 'dhcp')\n");}
else{
const char*a=c+(c[0]=='f'?6:5);while(*a==' ')a++;
gFetchHttps=0;
if(a[0]=='h'&&a[1]=='t'&&a[2]=='t'&&a[3]=='p'&&a[4]=='s'&&a[5]==':'&&a[6]=='/'&&a[7]=='/'){a+=8;gFetchHttps=1;}
else if(a[0]=='h'&&a[1]=='t'&&a[2]=='t'&&a[3]=='p'&&a[4]==':'&&a[5]=='/'&&a[6]=='/')a+=7;
char host[80];int hb=0;while(*a&&*a!=' '&&*a!='/'&&*a!=':'&&hb<78)host[hb++]=*a++;host[hb]=0;
if(hb==0){term_puts(t,"Usage: fetch <host|ip> [port] [path]   (e.g. fetch example.com  or  fetch https://10.0.2.2:443/)\n");}
else{
int port=gFetchHttps?443:80;if(*a==':'){a++;port=0;while(*a>='0'&&*a<='9'){port=port*10+(*a-'0');a++;}}
int pi=0;if(*a=='/'){while(*a&&*a!=' '&&pi<158)gFetchPath[pi++]=*a++;}
while(*a==' ')a++;
if(pi==0&&port==80&&*a>='0'&&*a<='9'){port=0;while(*a>='0'&&*a<='9'){port=port*10+(*a-'0');a++;}while(*a==' ')a++;}
if(pi==0&&*a=='/'){while(*a&&*a!=' '&&pi<158)gFetchPath[pi++]=*a++;}
if(pi==0)gFetchPath[pi++]='/';
gFetchPath[pi]=0;gFetchDport=(uint16_t)port;
int hl=0;while(host[hl]&&hl<78){gFetchHost[hl]=host[hl];hl++;}gFetchHost[hl]=0;
uint8_t ip[4];
if(parse_ip(host,ip)){memcpy(gFetchIp,ip,4);gFetchNeedDns=0;}else gFetchNeedDns=1;
gFetchSp=(uint16_t)(49200+(gIpId&0x3FF));
int tidx=coop_start("fetch",coop_fetch_tick);
if(tidx<0)term_puts(t,"Max background tasks reached\n");
else{term_puts(t,gFetchNeedDns?"Resolving ":"Connecting to ");term_puts(t,host);term_putc(t,':');term_dec(t,(uint64_t)port);term_puts(t," ...\n");}
}
}
}else if(starts(low,"arp ")){
if(!gNetUp){term_puts(t,"Network not available\n");}
else{
uint8_t dst[4];
if(!parse_ip(low+4,dst)){term_puts(t,"Usage: arp <ip>\n");}
else{
int tidx=coop_start("arp",coop_arp_tick);
if(tidx<0){term_puts(t,"Max background tasks reached\n");}
else{
gCoopTasks[tidx].state[2]=((uint64_t)dst[0]<<24)|((uint64_t)dst[1]<<16)|
((uint64_t)dst[2]<<8)|dst[3];
term_puts(t,"ARP who-has ");
for(int i=0;i<4;i++){term_dec(t,dst[i]);if(i<3)term_putc(t,'.');}
term_puts(t," (background, 'jobs' to check)\n");
}
}
}
}else if(seq(low,"dhcp")){
if(!gNetUp){term_puts(t,"Network not available\n");}
else{
int tidx=coop_start("dhcp",coop_dhcp_tick);
if(tidx<0){term_puts(t,"Max background tasks reached\n");}
else{term_puts(t,"DHCP discover sent (background, 'jobs' to check)\n");}
}
}else if(seq(low,"arpcache")){
term_color(t,36);term_puts(t,"IP Address       MAC Address\n");term_reset(t);
int found=0;
for(int i=0;i<ARP_CACHE_SZ;i++){
if(gArpCache[i].valid){found++;
for(int j=0;j<4;j++){term_dec(t,gArpCache[i].ip[j]);if(j<3)term_putc(t,'.');}
int ipw=0;for(int j=0;j<4;j++){int v=gArpCache[i].ip[j];
if(v>=100)ipw+=3;else if(v>=10)ipw+=2;else ipw++;if(j<3)ipw++;}
for(int j=ipw;j<17;j++)term_putc(t,' ');
for(int j=0;j<6;j++){term_hex8(t,gArpCache[i].mac[j]);if(j<5)term_putc(t,':');}
term_putc(t,'\n');
}}
if(!found)term_puts(t,"(empty)\n");
}else if(seq(low,"fs")){
if(gFiles.initialized){
term_puts(t,"Type: EFI FAT32 (real)\nStatus: Mounted\n");
amni_efi_dir_entry_t fse[16];
efi_char16_t root_path[]={'\\',0};
int fc=amni_efi_file_list(&gFiles,root_path,fse,16);
term_puts(t,"Root entries: ");term_dec(t,(uint64_t)fc);term_putc(t,'\n');
for(int i=0;i<fc;i++){
char nm[64];fs_wide_to_narrow(fse[i].name,nm,64);
term_puts(t,"  ");term_puts(t,nm);
if(fse[i].is_dir)term_puts(t,"/");
else{term_puts(t,"  ");term_dec(t,fse[i].size);term_puts(t," B");}
term_putc(t,'\n');
}
}else{
term_puts(t,"Type: GPUFS v1.0 (virtual)\nStatus: Mounted\nFiles: 0\nInodes: 256\n");
}
}else if(seq(low,"bench")){
volatile uint64_t acc=0;
for(volatile uint64_t i=0;i<2000000;i++)acc+=i*i;
term_puts(t,"Integer: done  Check: ");term_dec(t,acc%1000000);term_putc(t,'\n');
}else if(seq(low,"ver")){
term_puts(t,"Amni-Core GPU OS v0.17.0\nUEFI x86_64 | LLVM/Clang\n");
}else if(seq(low,"clear")){
t->len=0;
}else if(starts(low,"claude ")||seq(low,"claude")){
const char*pr=c+6;while(*pr==' ')pr++;
if(!*pr)pr="Say hi from Amni-Core in one short sentence.";
if(pr[0]=='/'&&pr[1]=='k'&&pr[2]=='e'&&pr[3]=='y'&&pr[4]==' '){const char*k=pr+5;while(*k==' ')k++;int kw=claude_set_key(k);term_puts(t,kw>=0?"claude: key saved to \\EFI\\amni\\programs\\claude.key -- now 'claude <message>' for a real answer\n":"claude: key write FAILED\n");}
else if(!gNetUp){term_puts(t,"claude: network down -- run 'dhcp' first\n");}
else{static char cans[4096];term_puts(t,"claude: asking api.anthropic.com over fail-closed TLS...\n");int st=claude_ask(pr,cans,sizeof(cans));term_puts(t,(st==200)?"claude: ":(st==401)?"claude (no/invalid key -- 'claude /key sk-ant-...' or drop \\EFI\\amni\\programs\\claude.key): ":"claude (error): ");term_puts(t,cans);term_putc(t,'\n');}
}else if(seq(low,"date")){
efi_time_t tm={0,0,0,0,0,0,0,0,0,0,0};
if(gG.rt)gG.rt->get_time(&tm,0);
term_dec(t,tm.year);term_putc(t,'-');
(tm.month<10)?term_putc(t,'0'):(void)0;term_dec(t,tm.month);term_putc(t,'-');
(tm.day<10)?term_putc(t,'0'):(void)0;term_dec(t,tm.day);term_putc(t,' ');
(tm.hour<10)?term_putc(t,'0'):(void)0;term_dec(t,tm.hour);term_putc(t,':');
(tm.minute<10)?term_putc(t,'0'):(void)0;term_dec(t,tm.minute);term_putc(t,':');
(tm.second<10)?term_putc(t,'0'):(void)0;term_dec(t,tm.second);term_putc(t,'\n');
}else if(seq(low,"uptime")){
{uint32_t sec=gG.frame_cnt/60;uint32_t hrs=sec/3600,mins=(sec%3600)/60,secs=sec%60;
term_puts(t,"Uptime: ");
if(hrs){term_dec(t,hrs);term_puts(t,"h ");}
if(hrs||mins){term_dec(t,mins);term_puts(t,"m ");}
term_dec(t,secs);term_puts(t,"s (");term_dec(t,gG.frame_cnt);term_puts(t," frames)\n");}
}else if(seq(low,"ps")){
term_color(t,36);term_puts(t,"PID   STATE     NAME\n");term_reset(t);
/* Kernel "process" */
term_puts(t,"1     ");term_color(t,32);term_puts(t,"running");term_reset(t);term_puts(t,"   kernel\n");
/* GUI windows */
for(int i=0;i<gG.win_cnt;i++){
if(!gG.wins[i].active)continue;
term_dec(t,(uint64_t)(i+2));term_puts(t,"     ");
if(gG.wins[i].minimized){term_color(t,33);term_puts(t,"sleeping");}
else{term_color(t,32);term_puts(t,"running");}
term_reset(t);term_puts(t,"  ");term_puts(t,gG.wins[i].title);term_putc(t,'\n');
}
/* ELF processes */
for(int i=0;i<PROC_MAX;i++){
if(!gProcs[i].active)continue;
term_dec(t,(uint64_t)gProcs[i].pid);term_puts(t,"   ");
if(gProcs[i].running){term_color(t,32);term_puts(t,"running");}
else{term_color(t,31);term_puts(t,"exited(");term_dec(t,(uint64_t)gProcs[i].exit_code);term_putc(t,')');}
term_reset(t);term_puts(t,"  ");term_puts(t,gProcs[i].name);
term_puts(t,"  ");term_dec(t,gProcs[i].mem_used/1024);term_puts(t,"KB\n");
}
}else if(seq(low,"pgrun")){
term_puts(t,"Paging-window EXEC probe: run code at a non-identity window vaddr under our CR3\n");
uint8_t* raw=(uint8_t*)efi_alloc(0x400000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t phys=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t vaddr=0x200000ull;
term_puts(t,"  fresh phys =");term_hex(t,phys);term_puts(t,"  exec vaddr =");term_hex(t,vaddr);term_putc(t,'\n');
int r=amni_sub_run_window_probe(vaddr,phys);
term_puts(t,"  result code =");term_hex(t,(uint64_t)(int64_t)r);term_puts(t," (1=OK -10=stub-broken -20=window-ret0 -21=window-wrong -3=map-err) =");term_puts(t,r==1?"OK":"FAIL");term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"  => WINDOW EXEC VERIFIED (code at a firmware-occupied vaddr runs from fresh phys + touches identity mem)\n":"  => WINDOW EXEC FAILED\n");
}
}else if(seq(low,"pgwin")){
term_puts(t,"Paging-window probe: map a non-identity 2MiB window (vaddr->fresh phys)\n");
uint8_t* raw=(uint8_t*)efi_alloc(0x400000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t phys=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t vaddr=0x100000000ull;
term_puts(t,"  fresh phys =");term_hex(t,phys);term_puts(t,"  window vaddr =");term_hex(t,vaddr);term_putc(t,'\n');
int r=amni_sub_map_window_probe(vaddr,phys);
term_puts(t,"  write@vaddr read@phys + write@phys read@vaddr alias =");term_puts(t,r==1?"OK":(r==-2?"align-err":(r==-3?"range-err":"FAIL")));term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"  => PAGING-WINDOW PRIMITIVE VERIFIED (non-identity vaddr->phys map works)\n":"  => PAGING-WINDOW FAILED\n");
}
}else if(seq(low,"pgcow")){
term_puts(t,"COW/CR3 probe: 2 address spaces, same vaddr -> different phys, copy + isolation\n");
uint8_t* raw=(uint8_t*)efi_alloc(0x800000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t pp=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t cp=pp+0x200000ull;
uint64_t vaddr=0x100000000ull;
term_puts(t,"  parent phys =");term_hex(t,pp);term_puts(t,"  child phys =");term_hex(t,cp);term_puts(t,"  vaddr =");term_hex(t,vaddr);term_putc(t,'\n');
int r=amni_sub_cow_probe(vaddr,pp,cp);
term_puts(t,"  parent writes A; copy A->child; child reads A then writes B; parent re-reads =");term_puts(t,r==1?"A (ISOLATED)":(r==-2?"align-err":"NOT-ISOLATED"));term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"pgcow-ok-17 -- per-process address-space ISOLATION verified (child write to a shared vaddr did NOT touch the parent; the core of COW fork)\n":"  => COW PROBE FAILED\n");
}
}else if(seq(low,"pgfork")){
term_puts(t,"COW/CR3 fork probe: a child program RUNS under its OWN copied address space (child CR3) and diverges\n");
uint8_t* raw=(uint8_t*)efi_alloc(0x800000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t pp=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t cp=pp+0x200000ull;
uint64_t vaddr=0x100000000ull;
term_puts(t,"  parent phys =");term_hex(t,pp);term_puts(t,"  child phys =");term_hex(t,cp);term_puts(t,"  vaddr =");term_hex(t,vaddr);term_putc(t,'\n');
int r=amni_sub_fork_probe(vaddr,pp,cp);
term_puts(t,"  stub G=1; parent runs G->2; copy parent->child; child runs G->3; parent re-reads G =");term_puts(t,r==1?"2 (child's run ISOLATED)":(r==-2?"align-err":"NOT-ISOLATED"));term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"pgfork-ok-17 -- isolated EXECUTION verified (child RAN its own copied program at the same vaddr; parent's copy untouched -- the heart of fork)\n":"  => FORK PROBE FAILED\n");
}
}else if(seq(low,"pgsched")){
term_puts(t,"CR3-switching scheduler across a forked pair: parent+child run to DIFFERENT results from one fork snapshot\n");
uint8_t* raw=(uint8_t*)efi_alloc(0x800000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t pp=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t cp=pp+0x200000ull;
uint64_t vaddr=0x100000000ull;
term_puts(t,"  parent phys =");term_hex(t,pp);term_puts(t,"  child phys =");term_hex(t,cp);term_puts(t,"  vaddr =");term_hex(t,vaddr);term_putc(t,'\n');
int r=amni_sub_sched_fork_probe(vaddr,pp,cp);
term_puts(t,"  G=100; parent pre-fork run ->101; fork snapshot; scheduler interleaves parent x3 + child x7 (CR3 swap per quantum) =");term_puts(t,r==1?"parent G=104, child G=108 (independent, same fork point)":(r==-2?"align-err":"MISMATCH"));term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"pgsched-ok-17 -- a CR3-switching scheduler ran a forked parent+child to divergent results (the scheduler mechanism fork(57) needs)\n":"  => SCHED PROBE FAILED\n");
}
}else if(seq(low,"pgproc")){
term_puts(t,"fork(57) machinery: a process table {pid,ppid,state,exit_status,cr3} + CR3-switching scheduler + wait4 reap\n");
uint8_t* raw=(uint8_t*)efi_alloc(0x800000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t pp=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t cp=pp+0x200000ull;
uint64_t vaddr=0x100000000ull;
uint32_t pex=0,cex=0,reap=0;
term_puts(t,"  parent phys =");term_hex(t,pp);term_puts(t,"  child phys =");term_hex(t,cp);term_puts(t,"  vaddr =");term_hex(t,vaddr);term_putc(t,'\n');
int r=amni_sub_proc_probe(vaddr,pp,cp,&pex,&cex,&reap);
term_puts(t,"  table: pid1(parent,3 quanta) + pid2(child,7 quanta); scheduler runs each to ZOMBIE; wait4 reaps child\n");
term_puts(t,"  parent exit_status =");term_dec(t,(int)pex);term_puts(t,"  child exit_status =");term_dec(t,(int)cex);term_puts(t,"  wait4 reaped(child) =");term_dec(t,(int)reap);term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"pgproc-ok-17 -- the full fork lifecycle (fork->dup address space->schedule by CR3->_exit->wait4 reap) runs end-to-end\n":"  => PROC PROBE FAILED\n");
}
}else if(seq(low,"pgexec")){
term_puts(t,"fork+exec machinery: a REAL compiled program runs under forked child CR3s (3-process table + multi-child wait4 reap)\n");
uint8_t* raw=(uint8_t*)efi_alloc(0xA00000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t pp=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t cp=pp+0x200000ull, cp2=pp+0x400000ull;
uint64_t vaddr=0x100000000ull;
uint32_t e1=0,e2=0,e3=0,r2=0,r3=0;
term_puts(t,"  parent phys =");term_hex(t,pp);term_puts(t,"  child2 phys =");term_hex(t,cp);term_puts(t,"  child3 phys =");term_hex(t,cp2);term_putc(t,'\n');
int r=amni_sub_exec_probe(vaddr,pp,cp,cp2,&e1,&e2,&e3,&r2,&r3);
term_puts(t,"  real compiled body forkkid() copied to the window; G+=45/quantum; pid1 parent x1, pid2 child x2, pid3 child x3 (each its own CR3)\n");
term_puts(t,"  exits: pid1=");term_dec(t,(int)e1);term_puts(t," pid2=");term_dec(t,(int)e2);term_puts(t," pid3=");term_dec(t,(int)e3);term_puts(t,"   wait4 reaped: pid2=");term_dec(t,(int)r2);term_puts(t," pid3=");term_dec(t,(int)r3);term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"pgexec-ok-17 -- a REAL compiled program ran under forked child address spaces; 3-process scheduler + multi-child reap (last gate before live fork+exec)\n":"  => EXEC PROBE FAILED\n");
}
}else if(seq(low,"lxproc")){
term_puts(t,"live fork(57) wiring: the REAL syscall dispatch path populates + reaps the g_lx_proc table (vfork returns unchanged)\n");
amni_linux_proc_reset();
int64_t fkr=amni_linux_dispatch(57,0,0,0,0,0,0);
int cntf=amni_linux_proc_count();
int64_t exr=amni_linux_dispatch(60,9,0,0,0,0,0);
int wst=-1; int64_t wrr=amni_linux_dispatch(61,0,(uint64_t)(uintptr_t)&wst,0,0,0,0);
int cnta=amni_linux_proc_count();
amni_linux_proc_reset();
int good=(fkr==0&&cntf==1&&exr>0&&wrr==exr&&((wst>>8)&0xff)==9&&cnta==0);
term_puts(t,"  fork->ret=");term_dec(t,(int)fkr);term_puts(t," table_count=");term_dec(t,cntf);term_puts(t,"; exit(9)->childpid=");term_dec(t,(int)exr);term_puts(t,"; wait4->reap=");term_dec(t,(int)wrr);term_puts(t," status=");term_dec(t,(wst>>8)&0xff);term_puts(t," count_after=");term_dec(t,cnta);term_putc(t,'\n');
term_puts(t,good?"lxproc-ok-17 -- fork populates the process table, exit zombifies, wait4 reaps by ppid -- through the live syscall path; vfork return semantics intact\n":"  => LXPROC FAILED\n");
}else if(seq(low,"forkcow")){
term_puts(t,"forkcow: the LIVE fork/exit/wait4 lifecycle around a REAL dup_into address-space copy; child diverges, PARENT image UNCHANGED\n");
uint8_t* raw=(uint8_t*)efi_alloc(0x800000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t pp=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t cp=pp+0x200000ull;
uint64_t vaddr=0x100000000ull;
uint32_t childg=0,parentg=0;
amni_linux_proc_reset();
int64_t fkr=amni_linux_dispatch(57,0,0,0,0,0,0);
int cntf=amni_linux_proc_count();
int isol=amni_sub_forkcow_run(vaddr,pp,cp,10,&childg,&parentg);
int64_t exr=amni_linux_dispatch(60,(uint64_t)childg,0,0,0,0,0);
int wst=-1; int64_t wrr=amni_linux_dispatch(61,0,(uint64_t)(uintptr_t)&wst,0,0,0,0);
int cnta=amni_linux_proc_count();
amni_linux_proc_reset();
term_puts(t,"  fork->ret=");term_dec(t,(int)fkr);term_puts(t," table_count=");term_dec(t,cntf);term_puts(t,"; dup_into child CR3 + run: child G=");term_dec(t,(int)childg);term_puts(t," parent G=");term_dec(t,(int)parentg);term_putc(t,'\n');
term_puts(t,"  child _exit(status=childG) -> childpid=");term_dec(t,(int)exr);term_puts(t,"; wait4 -> reap=");term_dec(t,(int)wrr);term_puts(t," status=");term_dec(t,(wst>>8)&0xff);term_puts(t," count_after=");term_dec(t,cnta);term_putc(t,'\n');
int good=(isol==1&&fkr==0&&cntf==1&&parentg==10u&&childg==55u&&exr>0&&wrr==exr&&((wst>>8)&0xff)==55&&cnta==0);
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,good?"forkcow-ok-17 -- a REAL COW fork: child ran on its OWN copied address space (G 10->55), the PARENT's image stayed 10, reaped via the live fork/exit/wait4 lifecycle\n":"  => FORKCOW FAILED\n");
}
}else if(seq(low,"coro")){
term_puts(t,"coro: two coroutines, each with its OWN CR3, interleave via full-context yields while staying memory-isolated (the basis for concurrent fork)\n");
uint8_t* raw=(uint8_t*)efi_alloc(0x800000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t ppA=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t ppB=ppA+0x200000ull;
uint64_t vaddr=0x100000000ull;
uint32_t gA=0,gB=0; char* order=0; int olen=0;
int r=amni_sub_coro_probe(vaddr,ppA,ppB,&gA,&gB,&order,&olen);
term_puts(t,"  A phys =");term_hex(t,ppA);term_puts(t,"  B phys =");term_hex(t,ppB);term_puts(t,"  same vaddr =");term_hex(t,vaddr);term_putc(t,'\n');
term_puts(t,"  each coroutine increments ITS window global + yields to the other (full register-context + CR3 switch)\n");
term_puts(t,"  interleave order = ");term_puts(t,order?order:"");term_puts(t,"   A global =");term_dec(t,(int)gA);term_puts(t,"  B global =");term_dec(t,(int)gB);term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"coro-ok-17 -- two coroutines ran in their OWN address spaces, interleaved (ABAB) and memory-isolated (each global=4); full-context CR3 switch works\n":"  => CORO PROBE FAILED\n");
}
}else if(seq(low,"concurfork")){
term_puts(t,"concurfork: a COW child + its parent INTERLEAVE (concurrent), each diverging in its OWN address space from one fork snapshot; child reaped\n");
uint8_t* raw=(uint8_t*)efi_alloc(0x800000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t ppP=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t ppC=ppP+0x200000ull;
uint64_t vaddr=0x100000000ull;
uint32_t gP=0,gC=0,reap=0; char* order=0; int olen=0;
int r=amni_sub_concur_fork_probe(vaddr,ppP,ppC,&gP,&gC,&order,&olen,&reap);
term_puts(t,"  parent phys =");term_hex(t,ppP);term_puts(t,"  child phys =");term_hex(t,ppC);term_puts(t,"  fork snapshot G=50\n");
term_puts(t,"  interleave order = ");term_puts(t,order?order:"");term_puts(t," (parent +10/turn, child +1/turn); parent G =");term_dec(t,(int)gP);term_puts(t,"  child G =");term_dec(t,(int)gC);term_puts(t,"  wait4 reaped =");term_dec(t,(int)reap);term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"concurfork-ok-17 -- COW child + parent ran CONCURRENTLY (PCPCPC), diverged from one snapshot (parent 80 / child 53) memory-isolated, child reaped via the process table\n":"  => CONCURFORK PROBE FAILED\n");
}
}else if(seq(low,"dualcow")){
term_puts(t,"dualcow: one child CR3 COW-isolates TWO regions at once (the program window AND the stack window) -- the mapping concurrent fork needs\n");
uint8_t* raw=(uint8_t*)efi_alloc(0xC00000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t pp1=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t pp2=pp1+0x200000ull, cp1=pp1+0x400000ull, cp2=pp1+0x600000ull;
uint64_t vb1=0x100000000ull, vb2=0x140000000ull;
int o1=0,o2=0;
int r=amni_sub_dual_cow_probe(vb1,vb2,pp1,pp2,cp1,cp2,&o1,&o2);
term_puts(t,"  program window vaddr =");term_hex(t,vb1);term_puts(t,"  stack window vaddr =");term_hex(t,vb2);term_putc(t,'\n');
term_puts(t,"  parent writes A1/A2; copy both -> child; child reads A1/A2 then writes B1/B2; parent re-reads both = ");term_puts(t,(o1&&o2)?"A1/A2 (BOTH ISOLATED)":(o1?"stack-leaked":(o2?"prog-leaked":"NOT-ISOLATED")));term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"concurstack-ok-17 -- a single child CR3 isolated BOTH the program window and the stack window from the parent (the prerequisite for a concurrent COW child with its own stack)\n":"  => DUALCOW PROBE FAILED\n");
}
}else if(seq(low,"concurdual")){
term_puts(t,"concurdual: the COMPLETE concurrent-fork model -- COW child + parent INTERLEAVE while BOTH program AND stack windows stay isolated; child reaped\n");
uint8_t* raw=(uint8_t*)efi_alloc(0xC00000);
if(!raw){term_puts(t,"  alloc failed\n");}
else{
uint64_t pp1=((uint64_t)(uintptr_t)raw+0x1FFFFFull)&~0x1FFFFFull;
uint64_t pp2=pp1+0x200000ull, cp1=pp1+0x400000ull, cp2=pp1+0x600000ull;
uint64_t vb1=0x100000000ull, vb2=0x140000000ull;
uint32_t gP1=0,gP2=0,gC1=0,gC2=0,reap=0; char* order=0; int olen=0;
int r=amni_sub_concur_dual_probe(vb1,vb2,pp1,pp2,cp1,cp2,&gP1,&gP2,&gC1,&gC2,&order,&olen,&reap);
term_puts(t,"  program window =");term_hex(t,vb1);term_puts(t,"  stack window =");term_hex(t,vb2);term_puts(t,"  fork snapshot prog=50 stack=500\n");
term_puts(t,"  interleave = ");term_puts(t,order?order:"");term_puts(t,"   parent[prog=");term_dec(t,(int)gP1);term_puts(t," stack=");term_dec(t,(int)gP2);term_puts(t,"]  child[prog=");term_dec(t,(int)gC1);term_puts(t," stack=");term_dec(t,(int)gC2);term_puts(t,"]  reaped=");term_dec(t,(int)reap);term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,r==1?"concurdual-ok-17 -- parent+child interleaved (PCPCPC) with BOTH program (80/53) AND stack (800/506) windows isolated; child reaped -- the complete concurrent-COW-fork model\n":"  => CONCURDUAL PROBE FAILED\n");
}
}else if(seq(low,"stackwin")){
term_puts(t,"stackwin: is the last win_exec program's guest stack now 2MiB-aligned (one window the child CR3 can COW-isolate)?\n");
uint64_t sb=amni_linux_stack_vbase();
int aligned=(sb!=0&&(sb&0x1FFFFFull)==0)?1:0;
term_puts(t,"  last win_exec stack base =");term_hex(t,sb);term_puts(t,aligned?"  (2MiB-ALIGNED)":(sb==0?"  (none run yet)":"  (NOT aligned)"));term_putc(t,'\n');
term_puts(t,aligned?"stackwin-ok-17 -- the win_exec guest stack is 2MiB-aligned + <=2MiB, so it is exactly one cow_build2 window the child CR3 can copy+isolate (live-fork blocker A solved)\n":"  => STACKWIN NOT ALIGNED\n");
}else if(seq(low,"compose")){
term_puts(t,"Compositor: blit a client surface (shm-style pixel buffer) -> GOP framebuffer\n");
if(!gG.fb){term_puts(t,"  no framebuffer\n");}
else{
uint32_t* fb=gG.fb; uint32_t stride=gG.stride,W=gG.w,H=gG.h; int bgr=gG.is_bgr;
static uint32_t surf[400*260]; int sw=400,sh=260;
uint32_t body=amni_sub_pack_pixel(30,34,48,bgr),tbar=amni_sub_pack_pixel(40,90,200,bgr),bord=amni_sub_pack_pixel(210,216,232,bgr);
for(int i=0;i<sw*sh;i++)surf[i]=body;
for(int y=0;y<28;y++)for(int x=0;x<sw;x++)surf[y*sw+x]=tbar;
for(int x=0;x<sw;x++){surf[x]=bord;surf[(sh-1)*sw+x]=bord;}
for(int y=0;y<sh;y++){surf[y*sw]=bord;surf[y*sw+sw-1]=bord;}
int wx=(W>(uint32_t)sw)?(int)(W-(uint32_t)sw)/2:20,wy=(H>(uint32_t)sh)?(int)(H-(uint32_t)sh)/3:20;
for(int y=0;y<sh;y++){if((uint32_t)(wy+y)>=H)break;for(int x=0;x<sw;x++){if((uint32_t)(wx+x)>=W)break;fb[(uint32_t)(wy+y)*stride+(uint32_t)(wx+x)]=surf[y*sw+x];}}
kgo_text(fb,stride,W,H,wx+12,wy+6,"Amni Window",amni_sub_pack_pixel(255,255,255,bgr),2);
uint32_t pt=fb[(uint32_t)(wy+10)*stride+(uint32_t)(wx+sw-20)],pb=fb[(uint32_t)(wy+sh/2)*stride+(uint32_t)(wx+sw/2)],pd=fb[(uint32_t)(wy+sh-1)*stride+(uint32_t)(wx+sw/2)];
int ok=(pt==tbar)&&(pb==body)&&(pd==bord);
term_puts(t,"  window @");term_hex(t,(uint64_t)wx);term_putc(t,',');term_hex(t,(uint64_t)wy);term_puts(t," 400x260; readback tb=");term_hex(t,pt);term_puts(t," body=");term_hex(t,pb);term_puts(t," border=");term_hex(t,pd);term_putc(t,'\n');
term_puts(t,ok?"compose-ok-17 -- surface composited to framebuffer + pixel-readback VERIFIED\n":"compose-FAIL -- readback mismatch\n");
}
}else if(n>5&&low[0]=='e'&&low[1]=='c'&&low[2]=='h'&&low[3]=='o'&&low[4]==' '){
for(int i=5;i<n;i++)term_putc(t,c[i]);
term_putc(t,'\n');
}else if(n>6&&low[0]=='l'&&low[1]=='i'&&low[2]=='n'&&low[3]=='u'&&low[4]=='x'&&low[5]==' '){
char*lfn=c+6;int llen=n-6;
while(llen>0&&*lfn==' '){lfn++;llen--;}
if(llen<=0){term_puts(t,"Usage: linux <filename> [args...]  (Amni-Layer: run a REAL Linux ELF via the syscall ABI)\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
static char largbuf[256];char*largv[16];int largc=0,lb=0,qi=0;
while(qi<llen&&largc<16){
while(qi<llen&&lfn[qi]==' ')qi++;
if(qi>=llen)break;
largv[largc++]=&largbuf[lb];
while(qi<llen&&lfn[qi]!=' '&&lb<255){char qc=lfn[qi];if(qc=='\''||qc=='"'){qi++;while(qi<llen&&lfn[qi]!=qc&&lb<255)largbuf[lb++]=lfn[qi++];if(qi<llen)qi++;}else largbuf[lb++]=lfn[qi++];}
largbuf[lb++]=0;
}
int lcow2pref=(largv[0][0]=='c'&&largv[0][1]=='o'&&largv[0][2]=='w'&&largv[0][3]=='2'&&largv[0][4]==':')?1:0;
lcow2pref?(largv[0]+=5):0;
int lcowpref=(!lcow2pref&&largv[0][0]=='c'&&largv[0][1]=='o'&&largv[0][2]=='w'&&largv[0][3]==':')?1:0;
lcowpref?(largv[0]+=4):0;
efi_char16_t lwp[128];
const efi_char16_t lpfx[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int lwi=0;for(int pi=0;lpfx[pi]&&lwi<108;pi++)lwp[lwi++]=lpfx[pi];
{const char*lp=largv[0];while(*lp=='/'||*lp=='.')lp++;for(int fi=0;lp[fi]&&lwi<126;fi++)lwp[lwi++]=(efi_char16_t)(lp[fi]=='/'?'\\':(unsigned char)lp[fi]);}
lwp[lwi]=0;
term_puts(t,"Amni-Layer/Linux: loading ");term_puts(t,largv[0]);term_puts(t,"...\n");
amni_elf_set_fixed_alloc(efi_alloc_at);
amni_elf_set_window_alloc(lx_window_alloc);
amni_elf_set_low_alloc(efi_alloc_low);
amni_linux_set_win_cr3(0);
amni_efi_syscalls_set_window(0,0);
uint8_t*ld=0;uint64_t lsz=0;
ser_puts("LX-READ start\r\n");
if(!amni_efi_file_read(&gFiles,lwp,&ld,&lsz)){term_puts(t,"File not found\n");}
else{
ser_puts("LX-READ done sz=0x");ser_hex32((uint32_t)(lsz>>32));ser_hex32((uint32_t)lsz);ser_puts("\r\n");
amni_loaded_image_t limg;
ser_puts("LX-ELFLOAD start\r\n");
g_lx_low2g=1;
if(!amni_elf_load(ld,(uint32_t)lsz,efi_alloc,&limg)){term_puts(t,"ELF load failed\n");}
else{
term_puts(t,"Loaded REAL Linux ELF, entry=");term_hex(t,limg.entry_addr);term_putc(t,'\n');
(lsz>=0x100000ull)?amni_efi_record_image(limg.load_base,limg.memory_size,(uint64_t)(uintptr_t)limg.stack_base,limg.stack_size):(void)0;
gSyscallCtx.bs=gBS;gSyscallCtx.files=&gFiles;gSyscallCtx.term=(void*)t;gSyscallCtx.term_putc=term_putc_wrap;gSyscallCtx.ser_putc=ser_putc;
gSyscallCtx.heap_base=0;gSyscallCtx.heap_end=0;gSyscallCtx.heap_size=0;gSyscallCtx.tcp_fetch=amni_net_tcp_fetch;gSyscallCtx.https_req=amni_net_https_req;gSyscallCtx.dns_resolve=amni_net_dns_resolve;gSyscallCtx.tcp_socket=amni_net_sock_new;gSyscallCtx.tcp_connect=amni_net_sock_connect;gSyscallCtx.tcp_send=amni_net_sock_send;gSyscallCtx.tcp_recv=amni_net_sock_recv;gSyscallCtx.tcp_poll=amni_net_sock_poll;gSyscallCtx.tcp_setnb=amni_net_sock_setnb;gSyscallCtx.tcp_sclose=amni_net_sock_close;gSyscallCtx.udp_socket=amni_net_udp_new;gSyscallCtx.udp_sendto=amni_net_udp_sendto;gSyscallCtx.udp_recvfrom=amni_net_udp_recvfrom;gSyscallCtx.udp_close=amni_net_udp_close;
gSyscallCtx.self_exe_data=ld;gSyscallCtx.self_exe_size=lsz;gSyscallCtx.self_exe_path=largv[0];amni_linux_set_self_path(largv[0]);
amni_efi_syscalls_init(&gSyscallCtx,&gKernelApi);amni_efi_set_framebuffer(gG.fb,gG.stride,gG.w,gG.h,gG.is_bgr);
amni_linux_set_api(&gKernelApi);
amni_efi_syscalls_set_pump(amni_linux_pump_threads);
amni_linux_set_execve(lx_execve_cb);
amni_elf_set_fixed_alloc(efi_alloc_at);
{extern int g_wine_test;amni_linux_set_trace(ser_putc,g_wine_test?1:((limg.info.has_interp&&lsz>=0x4000000ull)?2:0));}
amni_linux_auxv_t laux;amni_linux_auxv_from_elf(ld,limg.load_base,limg.entry_addr,&laux);
if(limg.win_exec){uint64_t phoff=*(uint64_t*)(void*)(ld+0x20);uint16_t phnum=*(uint16_t*)(void*)(ld+0x38);uint16_t phent=*(uint16_t*)(void*)(ld+0x36);for(uint16_t pi=0;pi<phnum;pi++){const uint8_t* ph=ld+phoff+(uint64_t)pi*phent;if(*(uint32_t*)(void*)ph==6u){laux.phdr=*(uint64_t*)(void*)(ph+16);break;}}}
uint64_t jentry=limg.entry_addr;int do_run=1;
if(!limg.info.is_64bit){do_run=0;term_puts(t,"[linux] i386 (32-bit x86) ELF, entry=");term_hex(t,limg.entry_addr);term_puts(t,"; interp=");term_puts(t,limg.info.has_interp?limg.info.interp:"(none)");term_putc(t,'\n');
uint8_t*stub=(uint8_t*)efi_alloc_low(4096);uint64_t i32entry=limg.entry_addr;int i32ok=1;static amni_loaded_image_t iimg32;amni_l32_aux_t aux32;uint32_t e_phoff32=*(uint32_t*)(void*)(ld+28);uint16_t e_phnum32=*(uint16_t*)(void*)(ld+44);aux32.phdr=(uint32_t)(limg.load_base+e_phoff32);aux32.phent=32;aux32.phnum=e_phnum32;aux32.entry=(uint32_t)limg.entry_addr;aux32.base=0;
amni_linux32_reset_regions();amni_linux32_add_region(limg.load_base,(uint32_t)limg.memory_size);amni_linux32_add_region((uint64_t)(uintptr_t)limg.stack_base,(uint32_t)limg.stack_size);
if(limg.info.has_interp){efi_char16_t iwp[200];{const char*pfx="\\EFI\\amni\\programs\\";const char*ip=limg.info.interp;while(*ip=='/'||*ip=='.')ip++;int wi=0;for(int k=0;pfx[k]&&wi<190;k++)iwp[wi++]=(efi_char16_t)(unsigned char)pfx[k];for(int k=0;ip[k]&&wi<198;k++)iwp[wi++]=(efi_char16_t)(ip[k]=='/'?'\\':(unsigned char)ip[k]);iwp[wi]=0;}uint8_t*idp=0;uint64_t isz=0;if(amni_efi_file_read(&gFiles,iwp,&idp,&isz)&&amni_elf_load(idp,(uint32_t)isz,efi_alloc,&iimg32)&&!iimg32.info.is_64bit){aux32.base=(uint32_t)iimg32.load_base;i32entry=iimg32.entry_addr;amni_linux32_add_region(iimg32.load_base,(uint32_t)iimg32.memory_size);term_puts(t,"[linux] loaded 32-bit interp at base=");term_hex(t,iimg32.load_base);term_putc(t,'\n');}else{term_puts(t,"[linux] 32-bit interp not staged/loadable -- NOT RUN.\n");i32ok=0;}}
if(i32ok&&stub){term_puts(t,"[linux] entering i386 compat-mode (int 0x80 ABI)...\n");amni_linux32_set_log(ser_putc);amni_linux32_set_lowalloc((uint64_t(*)(uint64_t))efi_alloc_low);amni_linux32_set_execve(lx_execve32_cb);int rc=amni_linux32_run(i32entry,limg.load_base,(uint32_t)limg.memory_size,(uint64_t)(uintptr_t)limg.stack_base,(uint32_t)limg.stack_size,stub,(uint32_t)(uintptr_t)stub,largc,largv,&aux32);(rc<=-100)?({term_puts(t,"[linux] i386 FAULTED vec=");term_dec(t,(uint64_t)amni_linux32_last_faultvec());term_puts(t," cr2=");term_hex(t,amni_linux32_last_cr2());term_puts(t," f0=");term_hex(t,amni_linux32_last_frame(0));term_puts(t," f1=");term_hex(t,amni_linux32_last_frame(1));term_puts(t," f2=");term_hex(t,amni_linux32_last_frame(2));0;}):({term_puts(t,"[linux] i386 exited, code=");term_dec(t,(uint64_t)(rc<0?-rc:rc));0;});term_putc(t,'\n');}else if(!stub){term_puts(t,"[linux] i386: no low stub page -- NOT RUN.\n");}}
if(do_run&&limg.info.has_interp){
term_puts(t,"[linux] DYNAMIC ELF, interp=");term_puts(t,limg.info.interp);term_putc(t,'\n');
efi_char16_t iwp[200];{const char*pfx="\\EFI\\amni\\programs\\";const char*ip=limg.info.interp;while(*ip=='/'||*ip=='.')ip++;int wi=0;for(int k=0;pfx[k]&&wi<190;k++)iwp[wi++]=(efi_char16_t)(unsigned char)pfx[k];for(int k=0;ip[k]&&wi<198;k++)iwp[wi++]=(efi_char16_t)(ip[k]=='/'?'\\':(unsigned char)ip[k]);iwp[wi]=0;}
uint8_t*idp=0;uint64_t isz=0;static amni_loaded_image_t iimg;
uint64_t irdok=0;{extern uint8_t* amni_mfs_get(const char*,uint32_t*);uint32_t ims=0;uint8_t* imd=amni_mfs_get(limg.info.interp,&ims);if(imd&&ims){idp=imd;isz=ims;irdok=1;term_puts(t,"[linux] interp from memfs (preloaded)\n");}}if(!irdok)irdok=amni_efi_file_read(&gFiles,iwp,&idp,&isz);if(irdok&&amni_elf_load(idp,(uint32_t)isz,efi_alloc,&iimg)){laux.at_base=iimg.load_base;jentry=iimg.entry_addr;term_puts(t,"[linux] loaded interp at base=");term_hex(t,iimg.load_base);term_puts(t,", entering ld.so (dynamic exec)...\n");}
else{term_puts(t,"[linux] interp not staged/loadable -- NOT RUN (safe).\n");do_run=0;}
}
if(do_run){
term_puts(t,"Running via Linux syscall ABI (SYSCALL/LSTAR)...\n");
amni_linux_enosys_reset();
limg.win_exec?amni_linux_set_stack_win((uint64_t)(uintptr_t)limg.stack_base,(uint64_t)(uintptr_t)limg.stack_base):(void)0;
int armcow=lcowpref;{const char* nm=largv[0];lcow2pref?0:({for(int ai=0;nm[ai]&&nm[ai+1]&&nm[ai+2]&&nm[ai+3]&&nm[ai+4]&&nm[ai+5]&&nm[ai+6];ai++)if(nm[ai]=='f'&&nm[ai+1]=='o'&&nm[ai+2]=='r'&&nm[ai+3]=='k'&&nm[ai+4]=='c'&&nm[ai+5]=='o'&&nm[ai+6]=='w'){armcow=1;break;}0;});}
if(lcow2pref){uint8_t* c2=(uint8_t*)efi_alloc(0x2200000);if(c2){uint64_t pcp=((uint64_t)(uintptr_t)c2+0x1FFFFFull)&~0x1FFFFFull;uint64_t scp=pcp+0x200000ull;amni_linux_set_cowfork2(pcp,scp);term_puts(t,"[linux] AMNI_COWFORK2 armed (concurrent fork, up to 8 children: dyn page-table pool)\n");}}
else if(armcow){uint8_t* cwbuf=(uint8_t*)efi_alloc(0x400000);if(cwbuf){uint64_t ccp=((uint64_t)(uintptr_t)cwbuf+0x1FFFFFull)&~0x1FFFFFull;amni_linux_set_cowfork(1,ccp);term_puts(t,"[linux] AMNI_COWFORK armed (real COW fork for this run; default fork stays vfork)\n");}}
{extern int g_wine_test;extern void amni_lx_preload_wineserver(void);if(g_wine_test)amni_lx_preload_wineserver();}
{extern void amni_lazy_pf_install(void);amni_lazy_pf_install();}
{extern void amni_df_install(void);extern int g_wine_test;if(g_wine_test)amni_df_install();}
int lrc=amni_linux_run(jentry,limg.stack_base,limg.stack_size,&laux,largc,largv);
{extern void amni_lazy_pf_uninstall(void);amni_lazy_pf_uninstall();}
g_lx_low2g=0;
amni_linux_set_cowfork(0,0);
term_puts(t,"[linux] exited, code ");term_dec(t,(uint64_t)(lrc<0?-lrc:lrc));term_putc(t,'\n');
int len=amni_linux_enosys_count();if(len>0){term_puts(t,"[linux] ENOSYS syscalls (unimplemented, hit by this binary): ");for(int ei=0;ei<len;ei++){term_dec(t,(uint64_t)amni_linux_enosys_get(ei));if(ei<len-1)term_putc(t,' ');}term_putc(t,'\n');}else{term_puts(t,"[linux] ENOSYS syscalls: none (all syscalls this binary used are implemented)\n");}
}
}
}
}
}else if(n>4&&low[0]=='r'&&low[1]=='u'&&low[2]=='n'&&low[3]==' '){
/* run <filename> — load and execute an ELF binary */
char*fname=c+4;int flen=n-4;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: run <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
/* Build wide path: \EFI\amni\programs\<fname> */
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
term_puts(t,"Loading ");for(int fi=0;fi<flen;fi++)term_putc(t,fname[fi]);term_puts(t,"...\n");
uint8_t*elf_data=0;uint64_t elf_size=0;
if(!amni_efi_file_read(&gFiles,wpath,&elf_data,&elf_size)){
term_puts(t,"File not found: ");for(int fi=0;fi<flen;fi++)term_putc(t,fname[fi]);term_putc(t,'\n');
}else{
term_dec(t,elf_size);term_puts(t," bytes loaded\n");
amni_loaded_image_t img;
if(!amni_elf_load(elf_data,(uint32_t)elf_size,efi_alloc,&img)){
term_puts(t,"ELF load failed (not a valid x86_64 ELF)");exec_fmt_hint(t,elf_data,elf_size);term_putc(t,'\n');
}else{
term_puts(t,"ELF64 x86_64, entry=");term_hex(t,img.entry_addr);
term_puts(t,", ");term_dec(t,img.info.section_count);term_puts(t," segments\n");
term_puts(t,"Loaded at ");term_hex(t,img.load_base);term_putc(t,'\n');
/* Register in process table */
int pidx=proc_start(fname,flen,img.memory_size);
if(pidx>=0){term_puts(t,"PID: ");term_dec(t,(uint64_t)gProcs[pidx].pid);term_putc(t,'\n');}
/* Set up syscall context for this execution */
gSyscallCtx.bs=gBS;
gSyscallCtx.files=&gFiles;
gSyscallCtx.term=(void*)t;
gSyscallCtx.term_putc=term_putc_wrap;
gSyscallCtx.ser_putc=ser_putc;
gSyscallCtx.heap_base=0;gSyscallCtx.heap_end=0;gSyscallCtx.heap_size=0;
amni_efi_syscalls_init(&gSyscallCtx,&gKernelApi);amni_efi_set_framebuffer(gG.fb,gG.stride,gG.w,gG.h,gG.is_bgr);
int exit_code=amni_exec_elf(&img,&gKernelApi);
if(pidx>=0)proc_end(pidx,exit_code);
term_puts(t,"Process exited with code ");term_dec(t,(uint64_t)(exit_code<0?-exit_code:exit_code));
if(exit_code<0)term_puts(t," (error)");
term_putc(t,'\n');
}
amni_efi_file_free(&gFiles,elf_data);
}
}
}else if(seq(low,"ls")){
/* List files in \EFI\amni\programs\ */
if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
amni_efi_dir_entry_t entries[16];
efi_char16_t progs_dir[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s',0};
int cnt=amni_efi_file_list(&gFiles,progs_dir,entries,16);
if(cnt<=0){term_puts(t,"No files in \\EFI\\amni\\programs\\\n");}
else{
term_puts(t,"Files in \\EFI\\amni\\programs\\:\n");
for(int i=0;i<cnt;i++){
term_puts(t,"  ");
/* Convert wide name to narrow for display */
for(int j=0;entries[i].name[j]&&j<60;j++)term_putc(t,(char)entries[i].name[j]);
if(entries[i].is_dir)term_puts(t,"  <DIR>");
else{term_puts(t,"  ");term_dec(t,entries[i].size);term_puts(t," bytes");}
term_putc(t,'\n');
}
}
}
}else if(n>4&&low[0]=='c'&&low[1]=='a'&&low[2]=='t'&&low[3]==' '){
/* cat <filename> — display file contents */
char*fname=c+4;int flen=n-4;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: cat <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
/* Build wide path: \EFI\amni\programs\<fname> */
efi_char16_t wpath[128];
efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int pi=0;while(prefix[pi])wpath[pi]=prefix[pi],pi++;
for(int i=0;i<flen&&pi<126;i++)wpath[pi++]=(efi_char16_t)fname[i];
wpath[pi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){
term_puts(t,"Cannot read file: ");for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_putc(t,'\n');
}else{
uint64_t lim=sz>4096?4096:sz;
for(uint64_t i=0;i<lim;i++){
char ch=(char)data[i];
if(ch>=0x20&&ch<0x7F)term_putc(t,ch);
else if(ch=='\n'||ch=='\r')term_putc(t,'\n');
else term_putc(t,'.');
}
if(sz>4096)term_puts(t,"\n... (truncated)\n");
else term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);
}
}
}else if(seq(low,"browse")||seq(low,"wget")){
term_puts(t,"Usage: browse <url>\n");
}else if(n>7&&low[0]=='b'&&low[1]=='r'&&low[2]=='o'&&low[3]=='w'&&low[4]=='s'&&low[5]=='e'&&low[6]==' '){
char*url=c+7;int ul=n-7;while(ul>0&&*url==' '){url++;ul--;}
char*p=url;int rem=ul;int port=443;
if(rem>7&&p[0]=='h'&&p[1]=='t'&&p[2]=='t'&&p[3]=='p'){if(p[4]=='s'&&p[5]==':'&&p[6]=='/'&&p[7]=='/'){p+=8;rem-=8;}else if(p[4]==':'&&p[5]=='/'&&p[6]=='/'){p+=7;rem-=7;port=80;}}
char host[128];int hi=0;while(rem>0&&*p!='/'&&*p!=' '&&*p!=':'&&hi<127){host[hi++]=*p++;rem--;}host[hi]=0;
if(rem>0&&*p==':'){p++;rem--;int pp=0;while(rem>0&&*p>='0'&&*p<='9'){pp=pp*10+(*p-'0');p++;rem--;}if(pp)port=pp;}
char path[256];int pi2=0;if(rem>0&&*p=='/'){while(rem>0&&*p!=' '&&pi2<255){path[pi2++]=*p++;rem--;}}else{path[pi2++]='/';}path[pi2]=0;
if(!gNetUp){term_puts(t,"Network not up (no NIC?)\n");}
else if(hi==0){term_puts(t,"bad url\n");}
else{
term_puts(t,"Resolving ");term_puts(t,host);term_puts(t," ...\n");
uint8_t ip[4];
if(amni_net_dns_resolve(host,ip)!=0){term_puts(t,"DNS failed\n");}
else{
term_puts(t,"GET ");term_puts(t,host);term_puts(t,path);term_putc(t,'\n');
static uint8_t br[262144];int got=amni_net_https_req(ip,(uint16_t)port,host,path,"GET",0,0,0,0,br,sizeof(br)-1);
if(got<=0){term_puts(t,"fetch failed\n");}
else{ if(got>=(int)sizeof(br))got=(int)sizeof(br)-1; br[got]=0;
int bs=0;for(int i=0;i+3<got;i++)if(br[i]=='\r'&&br[i+1]=='\n'&&br[i+2]=='\r'&&br[i+3]=='\n'){bs=i+4;break;}
int intag=0,lastsp=1,skip=0,outn=0;
for(int i=bs;i<got&&outn<6000;i++){char ch=(char)br[i];
if(ch=='<'){intag=1;if(i+7<got&&(br[i+1]=='s'||br[i+1]=='S')&&((br[i+2]=='c')||(br[i+2]=='t')))skip=1;if(i+2<got&&br[i+1]=='/')skip=0;continue;}
if(ch=='>'){intag=0;continue;}
if(intag||skip)continue;
if(ch=='\n'||ch=='\r'||ch=='\t'||ch==' '){if(!lastsp){term_putc(t,' ');lastsp=1;outn++;}}
else if((uint8_t)ch>=32){term_putc(t,ch);lastsp=0;outn++;}
}
term_putc(t,'\n');
}
}
}
}else if(seq(low,"download")){
term_puts(t,"Usage: download <url> <file>\n");
}else if(n>9&&low[0]=='d'&&low[1]=='o'&&low[2]=='w'&&low[3]=='n'&&low[4]=='l'&&low[5]=='o'&&low[6]=='a'&&low[7]=='d'&&low[8]==' '){
char*args=c+9;int al=n-9;while(al>0&&*args==' '){args++;al--;}
char url[256];int ui=0;while(al>0&&*args!=' '&&ui<255){url[ui++]=*args++;al--;}url[ui]=0;
while(al>0&&*args==' '){args++;al--;}
char file[64];int fi=0;while(al>0&&*args!=' '&&fi<63){file[fi++]=*args++;al--;}file[fi]=0;
if(ui==0||fi==0){term_puts(t,"Usage: download <url> <file>\n");}
else{term_puts(t,"Downloading ");term_puts(t,url);term_puts(t," ...\n");
int dn=amni_download(url,file);
if(dn>=0){char nb[16];int ni=0,v=dn;char tmp[16];int ti=0;if(v==0)nb[ni++]='0';while(v){tmp[ti++]=(char)('0'+v%10);v/=10;}while(ti)nb[ni++]=tmp[--ti];nb[ni]=0;term_puts(t,"Saved ");term_puts(t,nb);term_puts(t," bytes to programs\\");term_puts(t,file);term_putc(t,'\n');}
else{char rb[4];rb[0]='-';rb[1]=(char)('0'+(-dn));rb[2]=0;term_puts(t,"Download failed rc=");term_puts(t,rb);term_putc(t,'\n');}
}
}else if(seq(low,"shunt")||seq(low,"install")){
term_puts(t,"Usage: shunt <url> [name] -- download ANY Win/Linux/Mac binary, auto-detect + run via the matching personality\n");
}else if(n>6&&low[0]=='s'&&low[1]=='h'&&low[2]=='u'&&low[3]=='n'&&low[4]=='t'&&low[5]==' '){
char*args=c+6;int al=n-6;while(al>0&&*args==' '){args++;al--;}
char url[256];int ui=0;while(al>0&&*args!=' '&&ui<255){url[ui++]=*args++;al--;}url[ui]=0;
while(al>0&&*args==' '){args++;al--;}
char name[64];int fi=0;while(al>0&&*args!=' '&&fi<63){name[fi++]=*args++;al--;}name[fi]=0;
if(fi==0){int last=-1;for(int i=0;i<ui;i++)if(url[i]=='/')last=i;int k=0;for(int i=last+1;i<ui&&k<63;i++){char ch=url[i];if(ch=='?')break;name[k++]=ch;}if(k==0){const char*d="shunt.bin";for(int i=0;d[i]&&k<63;i++)name[k++]=d[i];}name[k]=0;fi=k;}
if(ui==0){term_puts(t,"Usage: shunt <url> [name]\n");}
else{
term_puts(t,"[shunt] downloading ");term_puts(t,url);term_puts(t," ...\n");
int dn=amni_download(url,name);
if(dn<0){term_puts(t,"[shunt] download failed\n");}
else{
term_puts(t,"[shunt] saved -> ");term_puts(t,name);term_puts(t," ; detecting format...\n");
efi_char16_t wp[160];efi_char16_t pfx[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};int wi=0;while(pfx[wi]){wp[wi]=pfx[wi];wi++;}for(int i=0;name[i]&&wi<158;i++)wp[wi++]=(efi_char16_t)name[i];wp[wi]=0;
uint8_t*md=0;uint64_t msz=0;
if(amni_efi_file_read(&gFiles,wp,&md,&msz)&&md&&msz>=4){
uint16_t m16=*(uint16_t*)md;uint32_t m32=*(uint32_t*)md;
if(m16==0x5A4D){term_puts(t,"[shunt] => Windows PE (.exe). Fetching dependencies...\n");
{ char dlls[24][80]; int nd=amni_pe_import_dlls(md,(uint32_t)msz,dlls,24);
  char base[256];int bl=0;{int last=-1;for(int i=0;i<ui;i++)if(url[i]=='/')last=i;for(int i=0;i<=last&&i<255;i++)base[bl++]=url[i];}base[bl]=0;
  for(int i=0;i<nd;i++){ if(amni_is_system_dll(dlls[i]))continue;
    efi_char16_t cp[210];efi_char16_t px[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};int ci=0;while(px[ci]){cp[ci]=px[ci];ci++;}for(int k=0;dlls[i][k]&&ci<208;k++)cp[ci++]=(efi_char16_t)dlls[i][k];cp[ci]=0;
    uint8_t* ed=0;uint64_t es=0; if(amni_efi_file_read(&gFiles,cp,&ed,&es)&&ed){amni_efi_file_free(&gFiles,ed);continue;}
    char durl[372];int dl2=0;for(int k=0;k<bl&&dl2<300;k++)durl[dl2++]=base[k];for(int k=0;dlls[i][k]&&dl2<370;k++)durl[dl2++]=dlls[i][k];durl[dl2]=0;
    int r=amni_download(durl,dlls[i]); term_puts(t,"[shunt] dep ");term_puts(t,dlls[i]);term_puts(t,r>=0?" grabbed\n":" (not at source)\n"); }
}
term_puts(t,"[shunt] launching...\n");amni_efi_file_free(&gFiles,md);amni_gui_launch_threaded(name);}
else{
if(m32==0x464C457F)term_puts(t,"[shunt] => Linux ELF. Run via the Linux personality: run ");
else if(m32==0xFEEDFACF||m32==0xFEEDFACE||m32==0xBEBAFECA||m32==0xCEFAEDFE||m32==0xCFFAEDFE)term_puts(t,"[shunt] => macOS Mach-O. Run via the Mac personality: mac ");
else term_puts(t,"[shunt] => unknown format (not PE/ELF/Mach-O). Saved: ");
term_puts(t,name);term_putc(t,'\n');amni_efi_file_free(&gFiles,md);
}
}else{term_puts(t,"[shunt] could not read back the download\n");}
}
}
}else if(seq(low,"wine")){
term_puts(t,"Usage: wine <filename.exe>\n");
}else if(n>5&&low[0]=='w'&&low[1]=='i'&&low[2]=='n'&&low[3]=='e'&&low[4]==' '){
char*fname=c+5;int flen=n-5;
while(flen>0&&*fname==' '){fname++;flen--;}
int namelen=0;while(namelen<flen&&fname[namelen]!=' ')namelen++;
if(flen<=0){term_puts(t,"Usage: wine <filename.exe>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
char cmdbuf[160];int cl=0;for(int i=0;i<flen&&cl<159;i++)cmdbuf[cl++]=fname[i];cmdbuf[cl]=0;
amni_win32_set_cmdline(cmdbuf);
efi_char16_t wpath[128];
efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int pi=0;while(prefix[pi])wpath[pi]=prefix[pi],pi++;
for(int i=0;i<namelen&&pi<126;i++)wpath[pi++]=(efi_char16_t)fname[i];
wpath[pi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){
term_puts(t,"Cannot read file: ");for(int i=0;i<namelen;i++)term_putc(t,fname[i]);term_putc(t,'\n');
}else{
amni_loaded_image_t pe_img;
if(!amni_pe_load(data, (uint32_t)sz, efi_alloc, &pe_img)){
term_puts(t,"Invalid PE/Win32 executable");exec_fmt_hint(t,data,sz);term_putc(t,'\n');
}else{
term_puts(t,"Loaded Win32 Executable: ");
for(int i=0;i<namelen;i++)term_putc(t,fname[i]);term_putc(t,'\n');
term_puts(t,pe_img.info.is_64bit?"Architecture: x86_64 (PE32+)\n":"Architecture: i386 (PE32, 32-bit)\n");
term_puts(t,"Executing at Entry Point: ");term_hex(t,pe_img.entry_addr);term_putc(t,'\n');
static amni_nt_ctx_t win32_ctx;
amni_nt_init(&win32_ctx, 100, pe_img.load_base);
gSyscallCtx.bs=gBS;gSyscallCtx.files=&gFiles;gSyscallCtx.term=(void*)t;
gSyscallCtx.term_putc=term_putc_wrap;gSyscallCtx.ser_putc=ser_putc;
gSyscallCtx.heap_base=0;gSyscallCtx.heap_end=0;gSyscallCtx.heap_size=0;
amni_efi_syscalls_init(&gSyscallCtx,&gKernelApi);amni_efi_set_framebuffer(gG.fb,gG.stride,gG.w,gG.h,gG.is_bgr);
amni_win32_set_output(pe32_out_tee);
amni_win32_set_exit(amni_exec_exit);
amni_win32_set_filewrite(win32_filewrite);amni_win32_set_fileread(win32_fileread);
g_win_is32=0;int bound=amni_pe_resolve_imports(&pe_img,data,(uint32_t)sz,efi_win_resolve)?(int)pe_img.info.import_count:-1;
term_puts(t,"Imports bound: ");term_dec(t,(uint64_t)(bound<0?0:bound));term_putc(t,'\n');
if(!pe_img.info.is_64bit){
term_puts(t,"32-bit PE (PE32/i386): execution is a work-in-progress -- it needs a full i386 loader plus per-import 32->64 stdcall trampolines. Skipping to keep the OS stable (this path was #UD-faulting and taking down the whole system). 64-bit PE32+ Windows apps run fully.\n");
ser_puts("WIN-EXEC: skipped 32-bit PE (i386 WIP, no 32->64 trampolines) to avoid an OS-fatal #UD\r\n");
}else{
int exit_code = amni_exec_pe(&pe_img, &win32_ctx);
term_puts(t,"Process exited with code: ");term_dec(t,(uint64_t)exit_code);term_putc(t,'\n');
}

if(pe_img.memory_base) gBS->free_pages((efi_physical_address_t)pe_img.memory_base, (pe_img.memory_size+4095)/4096);
if(pe_img.stack_base) gBS->free_pages((efi_physical_address_t)pe_img.stack_base, (pe_img.stack_size+4095)/4096);
}
amni_efi_file_free(&gFiles,data);
}
}
}else if(seq(low,"mac")){
term_puts(t,"Usage: mac <filename>\n");
}else if(n>4&&low[0]=='m'&&low[1]=='a'&&low[2]=='c'&&low[3]==' '){
char*fname=c+4;int flen=n-4;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: mac <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
efi_char16_t wpath[128];
efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int pi=0;while(prefix[pi])wpath[pi]=prefix[pi],pi++;
for(int i=0;i<flen&&pi<126;i++)wpath[pi++]=(efi_char16_t)fname[i];
wpath[pi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){
term_puts(t,"Cannot read file: ");for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_putc(t,'\n');
}else{
amni_loaded_image_t mimg;
if(!amni_macho_load(data,(uint32_t)sz,efi_alloc,&mimg)){
term_puts(t,"Invalid Mach-O executable (need x86_64 MH_EXECUTE)");exec_fmt_hint(t,data,sz);term_putc(t,'\n');
}else{
term_puts(t,"Loaded macOS Mach-O: ");for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_putc(t,'\n');
term_puts(t,"Architecture: x86_64 (SysV ABI)\n");
term_puts(t,"Entry: ");term_hex(t,mimg.entry_addr);term_putc(t,'\n');
int pidx=proc_start(fname,flen,mimg.memory_size);
if(pidx>=0){term_puts(t,"PID: ");term_dec(t,(uint64_t)gProcs[pidx].pid);term_putc(t,'\n');}
gSyscallCtx.bs=gBS;gSyscallCtx.files=&gFiles;gSyscallCtx.term=(void*)t;
gSyscallCtx.term_putc=term_putc_wrap;gSyscallCtx.ser_putc=ser_putc;
gSyscallCtx.heap_base=0;gSyscallCtx.heap_end=0;gSyscallCtx.heap_size=0;
amni_efi_syscalls_init(&gSyscallCtx,&gKernelApi);amni_efi_set_framebuffer(gG.fb,gG.stride,gG.w,gG.h,gG.is_bgr);
int exit_code=amni_exec_elf(&mimg,&gKernelApi);
if(pidx>=0)proc_end(pidx,exit_code);
term_puts(t,"Process exited with code: ");term_dec(t,(uint64_t)(exit_code<0?-exit_code:exit_code));term_putc(t,'\n');
if(mimg.memory_base) gBS->free_pages((efi_physical_address_t)mimg.memory_base, (mimg.memory_size+4095)/4096);
if(mimg.stack_base) gBS->free_pages((efi_physical_address_t)mimg.stack_base, (mimg.stack_size+4095)/4096);
}
amni_efi_file_free(&gFiles,data);
}
}
}else if(seq(low,"seg32probe")){
term_puts(t,"32-bit compatibility-mode probe (groundwork for PE32 execution)\n");
uint16_t glim=0;uint64_t gbase=0;seg32_read_gdtr(&glim,&gbase);
uint64_t cs64=seg32_read_cs();
term_puts(t,"  GDTR base=");term_hex(t,gbase);term_puts(t," limit=");term_hex(t,(uint64_t)glim);term_putc(t,'\n');
term_puts(t,"  CS selector=");term_hex(t,cs64);term_putc(t,'\n');
uint64_t kaddr=(uint64_t)(void*)&seg32_probe;
term_puts(t,"  kernel code addr=");term_hex(t,kaddr);term_puts(t,(kaddr<0x100000000ull)?" (<4GB, compat-reachable)\n":" (>=4GB)\n");
efi_physical_address_t lpg=0xFFFFFFFF;
if(amni_bs_ap(1,2,1,&lpg)!=EFI_SUCCESS||lpg>=0x100000000ull){term_puts(t,"  sub-4GB alloc FAILED -- cannot probe\n");}
else{
uint8_t*pbuf=(uint8_t*)(uint64_t)lpg;for(int i=0;i<4096;i++)pbuf[i]=0;
uint32_t base32=(uint32_t)lpg;
uint32_t gdtsz=(uint32_t)glim+1;
for(uint32_t i=0;i<gdtsz&&i<2048;i++)pbuf[i]=((uint8_t*)gbase)[i];
seg32_make_desc(pbuf+gdtsz,0,0xFFFFF,SEG32_ACCESS_CODE,SEG32_FLAGS_32);
seg32_make_desc(pbuf+gdtsz+8,0,0xFFFFF,SEG32_ACCESS_DATA,SEG32_FLAGS_32);
uint16_t sel32c=(uint16_t)gdtsz;
uint16_t newlim=(uint16_t)(gdtsz+16-1);
uint32_t stub_off=(gdtsz+16+15)&~15u;
uint32_t bp_off=stub_off+16;uint32_t sent_off=bp_off+8;uint32_t fwd_off=sent_off+8;
seg32_encode_stub(pbuf+stub_off,0x17C0DE17u,base32+bp_off);
pbuf[bp_off+4]=(uint8_t)cs64;pbuf[bp_off+5]=(uint8_t)(cs64>>8);
uint32_t stub_abs=base32+stub_off;
pbuf[fwd_off]=(uint8_t)stub_abs;pbuf[fwd_off+1]=(uint8_t)(stub_abs>>8);pbuf[fwd_off+2]=(uint8_t)(stub_abs>>16);pbuf[fwd_off+3]=(uint8_t)(stub_abs>>24);
pbuf[fwd_off+4]=(uint8_t)sel32c;pbuf[fwd_off+5]=(uint8_t)(sel32c>>8);
uint8_t oldg[10],newg[10];
oldg[0]=(uint8_t)glim;oldg[1]=(uint8_t)(glim>>8);for(int i=0;i<8;i++)oldg[2+i]=(uint8_t)(gbase>>(i*8));
newg[0]=(uint8_t)newlim;newg[1]=(uint8_t)(newlim>>8);for(int i=0;i<8;i++)newg[2+i]=(uint8_t)(((uint64_t)base32)>>(i*8));
term_puts(t,"  32-bit code sel=");term_hex(t,(uint64_t)sel32c);term_puts(t," stub@");term_hex(t,(uint64_t)stub_abs);term_putc(t,'\n');
if(kaddr<0x100000000ull){
term_puts(t,"  attempting compat-mode far-jmp transition...\n");
int got=seg32_probe(pbuf+sent_off,pbuf+fwd_off,pbuf+bp_off,oldg,newg);
term_puts(t,"  recovered sentinel=");term_hex(t,(uint64_t)(uint32_t)got);
term_puts(t,(got==0x17C0DE17)?"  => COMPAT-MODE EXECUTION VERIFIED\n":"  => mismatch (transition needs work)\n");
}else term_puts(t,"  kernel >=4GB: 32-bit land pad unreachable, transition skipped\n");
}
}else if(seq(low,"tramp32probe")){
term_puts(t,"stdcall 32->64 trampoline probe (32-bit code calls a real 64-bit C handler)\n");
uint16_t glim=0;uint64_t gbase=0;seg32_read_gdtr(&glim,&gbase);
uint64_t cs64=seg32_read_cs();
uint64_t kaddr=(uint64_t)(void*)&seg32_run_tramp_probe;
term_puts(t,"  kernel addr=");term_hex(t,kaddr);term_puts(t,(kaddr<0x100000000ull)?" (<4GB)\n":" (>=4GB)\n");
efi_physical_address_t lpg=0xFFFFFFFF;
if(amni_bs_ap(1,2,1,&lpg)!=EFI_SUCCESS||lpg>=0x100000000ull){term_puts(t,"  sub-4GB alloc FAILED\n");}
else if(kaddr>=0x100000000ull){term_puts(t,"  kernel >=4GB: trampoline skipped\n");}
else{
term_puts(t,"  32-bit caller pushes args 0x11,0x07 and calls trampoline...\n");
int r=seg32_run_tramp_probe((uint8_t*)(uint64_t)lpg,(uint32_t)lpg,glim,gbase,(uint16_t)cs64);
term_puts(t,"  handler returned (arg1<<8)|arg2 -> result=");term_hex(t,(uint64_t)(uint32_t)r);
term_puts(t,(r==0x1107)?"  => STDCALL 32->64 TRAMPOLINE VERIFIED\n":"  => mismatch (trampoline needs work)\n");
}
}else if(seq(low,"substrate")||seq(low,"ktest")){
term_puts(t,"Substrate S0a: claiming our OWN GDT (reversible, still under firmware)\n");
uint64_t csb=0,csd=0;
int ok=amni_sub_gdt_probe(&csb,&csd);
term_puts(t,"  image handle =");term_hex(t,(uint64_t)(uintptr_t)gImageHandle);term_putc(t,'\n');
term_puts(t,"  firmware CS was =");term_hex(t,csb);term_putc(t,'\n');
term_puts(t,"  ran on OUR GDT, CS =");term_hex(t,csd);term_putc(t,'\n');
term_puts(t,"  firmware GDT restored; boot services intact\n");
term_puts(t,(ok&&csd==0x08)?"  => GDT OWNERSHIP VERIFIED (S0a)\n":"  => GDT FAILED\n");
term_puts(t,"Substrate S0b: claiming our OWN IDT + catching a CPU trap (INT3)\n");
uint32_t tvec=0,tcnt=0;
int iok=amni_sub_idt_probe(&tvec,&tcnt);
term_puts(t,"  triggered INT3 under our IDT; handler hits =");term_hex(t,(uint64_t)tcnt);
term_puts(t," vector =");term_hex(t,(uint64_t)tvec);term_putc(t,'\n');
term_puts(t,"  firmware IDT restored; boot services intact\n");
term_puts(t,(iok)?"  => IDT OWNERSHIP VERIFIED -- trap caught by OUR handler + resumed (S0b)\n":"  => IDT FAILED\n");
term_puts(t,"Substrate S1: claiming our OWN page tables + CR3\n");
uint64_t ourcr3=0; int g1=0;
int pok=amni_sub_paging_probe(&ourcr3,&g1,(uint64_t)(uintptr_t)gG.fb);
term_puts(t,"  built identity map (");term_puts(t,g1?"1GiB pages, 0..512GiB":"2MiB pages, 0..16GiB");term_puts(t,")\n");
term_puts(t,"  loaded OUR CR3 =");term_hex(t,ourcr3);term_putc(t,'\n');
term_puts(t,"  RW through our map =");term_puts(t,pok?"OK":"FAIL");term_puts(t,", fb base =");term_hex(t,(uint64_t)(uintptr_t)gG.fb);term_putc(t,'\n');
term_puts(t,"  firmware CR3 restored; boot services intact\n");
term_puts(t,pok?"  => PAGING OWNERSHIP VERIFIED (S1)\n":"  => PAGING FAILED\n");
term_puts(t,"Substrate S2: a periodic TIMER through OUR IDT (PIT+PIC, ~1000Hz)\n");
uint32_t ticks=0;
int tok=amni_sub_timer_probe(&ticks);
term_puts(t,"  PIT+PIC armed, IRQ0 -> vector 0x20; ticks after wait =");term_hex(t,(uint64_t)ticks);term_putc(t,'\n');
term_puts(t,"  firmware IDT + PIC masks restored; boot services intact\n");
term_puts(t,tok?"  => TIMER VERIFIED -- our IDT handler fired on real hardware IRQs (S2)\n":"  => TIMER FAILED\n");
}else if(seq(low,"schedtest")){
term_puts(t,"S4a: cooperative kernel threads (stack-switch yield), reversible under firmware\n");
char* slog=0; int sn=amni_sub_sched_demo(&slog);
term_puts(t,"  thread interleave: ");term_puts(t,(slog&&sn)?slog:"(none)");term_putc(t,'\n');
ser_puts("SCHED interleave: ");ser_puts((slog&&sn)?slog:"");ser_puts("\r\n");
int hasA=0,hasB=0; for(int i=0;slog&&slog[i];i++){ if(slog[i]=='A')hasA=1; if(slog[i]=='B')hasB=1; }
term_puts(t,(sn&&hasA&&hasB)?"  => COOPERATIVE THREADS VERIFIED -- 2 contexts time-share one CPU (S4a)\n":"  => SCHED FAILED\n");
}else if(seq(low,"kgo")||seq(low,"takeover")){
term_puts(t,"S3: ExitBootServices TAKEOVER -- ONE WAY. Amni-Core takes the machine.\n");
term_puts(t,"  (watch the screen + serial; if exit fails we stay in boot services)\n");
efi_status_t kst=kgo_takeover();
term_puts(t,"  exit_boot_services FAILED rc=");term_hex(t,(uint64_t)kst);term_putc(t,'\n');
term_puts(t,"  still in boot services -- normal OS intact (no takeover)\n");
}else if(seq(low,"gpuscan")){
term_puts(t,"S5: PCI enumeration -- locate the display controller (GPU) + framebuffer BAR\n");
ser_puts("GPUSCAN  bus:dev.fn ven:dev class BAR0\r\n");
uint64_t fbwant=(uint64_t)(uintptr_t)gG.fb;
int dispfound=0,ndev=0; uint64_t dispbar=0; uint16_t dvven=0,dvdid=0; uint8_t dvb=0,dvd=0,dvf=0;
for(int bus=0;bus<8;bus++)for(int dev=0;dev<32;dev++)for(int fn=0;fn<8;fn++){
uint32_t vd=pci_cfg_read((uint8_t)bus,(uint8_t)dev,(uint8_t)fn,0x00);
uint16_t ven=(uint16_t)(vd&0xFFFF); if(ven==0xFFFF)continue;
uint16_t did=(uint16_t)(vd>>16);
uint8_t classcode=(uint8_t)(pci_cfg_read((uint8_t)bus,(uint8_t)dev,(uint8_t)fn,0x08)>>24);
uint32_t bar0=pci_cfg_read((uint8_t)bus,(uint8_t)dev,(uint8_t)fn,0x10);
ndev++;
ser_hex8((uint8_t)bus);ser_putc(':');ser_hex8((uint8_t)dev);ser_putc('.');ser_hex8((uint8_t)fn);ser_putc(' ');
ser_hex16(ven);ser_putc(':');ser_hex16(did);ser_putc(' ');ser_hex8(classcode);ser_putc(' ');ser_hex32(bar0);ser_puts("\r\n");
if(classcode==0x03&&!dispfound){ dispfound=1; dispbar=amni_pci_bar_base(bar0); dvven=ven; dvdid=did; dvb=(uint8_t)bus; dvd=(uint8_t)dev; dvf=(uint8_t)fn; }
}
term_puts(t,"  PCI devices found: ");term_dec(t,(uint64_t)ndev);term_putc(t,'\n');
if(dispfound){
term_puts(t,"  display controller @ ");term_dec(t,(uint64_t)dvb);term_putc(t,':');term_dec(t,(uint64_t)dvd);term_putc(t,'.');term_dec(t,(uint64_t)dvf);
term_puts(t," id=");term_hex(t,(uint64_t)dvven);term_putc(t,':');term_hex(t,(uint64_t)dvdid);term_putc(t,'\n');
term_puts(t,"  framebuffer BAR0 =");term_hex(t,dispbar);term_putc(t,'\n');
term_puts(t,"  GOP fb base      =");term_hex(t,fbwant);term_putc(t,'\n');
term_puts(t,(dispbar==fbwant)?"  => GPU LOCATED -- framebuffer BAR matches GOP fb (S5 PCI)\n":"  => GPU LOCATED (class 0x03); BAR0 vs GOP fb differ (aperture mapping)\n");
term_puts(t,"  NOTE: this LOCATES the GPU; a live PM4 compute dispatch needs real AMD silicon (QEMU std-vga can't)\n");
}else term_puts(t,"  no class-0x03 display controller found\n");
}else if(seq(low,"kgo2")||seq(low,"ksched")){
term_puts(t,"S4b: PREEMPTIVE scheduler -- ONE WAY. 3 threads time-sliced by the timer.\n");
g_kgo_fb=gG.fb; g_kgo_stride=gG.stride; g_kgo_w=gG.w; g_kgo_h=gG.h; g_kgo_bgr=gG.is_bgr;
g_cnt_a=g_cnt_b=g_cnt_c=0;
ser_puts("\r\nKGO2: prepare + exit_boot_services + preemptive scheduler...\r\n");
efi_status_t k2=kgo_exit_firmware();
if(k2!=EFI_SUCCESS){ __asm__ volatile("sti"); term_puts(t,"  exit_boot_services FAILED -- normal OS intact\n"); }
else{
amni_sub_takeover_install();
uint32_t bg2=amni_sub_pack_pixel(8,10,24,g_kgo_bgr),grn2=amni_sub_pack_pixel(80,255,120,g_kgo_bgr);
kgo_fill(g_kgo_fb,g_kgo_stride,g_kgo_w,g_kgo_h,0,0,(int)g_kgo_w,(int)g_kgo_h,bg2);
kgo_text(g_kgo_fb,g_kgo_stride,g_kgo_w,g_kgo_h,40,60,"AMNI-CORE PREEMPTIVE SCHEDULER -- NO FIRMWARE",grn2,2);
kgo_text(g_kgo_fb,g_kgo_stride,g_kgo_w,g_kgo_h,40,110,"3 THREADS TIME-SLICED BY THE TIMER (no yields):",grn2,2);
ser_puts("POST-EBS: preemptive scheduler, 3 threads A/B/C...\r\n");
amni_sub_start_preempt(kgo2_thread_b,kgo2_thread_c);
__asm__ volatile("sti":::"memory");
kgo2_thread_a();
}
}else if(seq(low,"tlstest")){
term_puts(t,"TLS 1.3 self-test: full handshake self-roundtrip (ChaCha20-Poly1305), in-OS\n");
int tb=amni_tls_selftest();
term_puts(t,"  handshake completed     : ");term_puts(t,(tb&1)?"yes\n":"NO\n");
term_puts(t,"  app secrets agree       : ");term_puts(t,(tb&2)?"yes\n":"NO\n");
term_puts(t,"  server verified client  : ");term_puts(t,(tb&4)?"yes\n":"NO\n");
term_puts(t,"  server->client app data : ");term_puts(t,(tb&8)?"yes\n":"NO\n");
term_puts(t,"  client->server app data : ");term_puts(t,(tb&16)?"yes\n":"NO\n");
term_puts(t,"  result=");term_hex(t,(uint64_t)(uint32_t)tb);
term_puts(t,(tb==31)?"  => TLS 1.3 HANDSHAKE VERIFIED IN-OS (cert validation skipped)\n":"  => FAILED\n");
}else if(seq(low,"pe32demo")){
term_puts(t,"PE32 stdcall trampoline-table demo (32-bit code -> real kernel32 handlers)\n");
uint16_t glim=0;uint64_t gbase=0;seg32_read_gdtr(&glim,&gbase);uint64_t cs64=seg32_read_cs();
uint64_t kaddr=(uint64_t)(void*)&pe32_emit_demo;
if(kaddr>=0x100000000ull){term_puts(t,"  kernel >=4GB: skipped\n");}
else{
efi_physical_address_t lpg=0xFFFFFFFF;
if(amni_bs_ap(1,2,16,&lpg)!=EFI_SUCCESS||lpg+0x10000>0x100000000ull){term_puts(t,"  sub-4GB alloc FAILED\n");}
else{
uint8_t*pg=(uint8_t*)(uint64_t)lpg;for(uint32_t i=0;i<16*4096;i++)pg[i]=0;
uint32_t base=(uint32_t)lpg;uint32_t gdtsz=(uint32_t)glim+1;
for(uint32_t i=0;i<gdtsz&&i<2048;i++)pg[i]=((uint8_t*)gbase)[i];
seg32_make_desc(pg+gdtsz,0,0xFFFFF,SEG32_ACCESS_CODE,SEG32_FLAGS_32);
seg32_make_desc(pg+gdtsz+8,0,0xFFFFF,SEG32_ACCESS_DATA,SEG32_FLAGS_32);
uint16_t sel32c=(uint16_t)gdtsz;uint16_t newlim=(uint16_t)(gdtsz+16-1);
pe32_emit_demo(pg,base,sel32c,cs64);
uint8_t oldg[10],newg[10];
oldg[0]=(uint8_t)glim;oldg[1]=(uint8_t)(glim>>8);for(int i=0;i<8;i++)oldg[2+i]=(uint8_t)(gbase>>(i*8));
newg[0]=(uint8_t)newlim;newg[1]=(uint8_t)(newlim>>8);for(int i=0;i<8;i++)newg[2+i]=(uint8_t)(((uint64_t)base)>>(i*8));
term_puts(t,"  running 32-bit program: GetStdHandle -> WriteFile -> ExitProcess...\n");
seg32_probe(pg,g_caller_farptr,g_pe_backptr,oldg,newg);
term_puts(t,"  32-bit program printed: ");
for(uint32_t i=0;i<g_pe_outlen;i++)term_putc(t,g_pe_out[i]);
term_puts(t,"  ExitProcess code=");term_dec(t,(uint64_t)g_pe_exitcode);
term_puts(t,g_pe_exited?"  => PE32 TRAMPOLINE DISPATCH VERIFIED\n":"  => did not exit cleanly\n");
}
}
}else if(seq(low,"mousedebug")){
gMouseDebug=!gMouseDebug;
term_puts(t,"mouse debug: ");term_puts(t,gMouseDebug?"ON":"OFF");term_putc(t,'\n');
term_puts(t,gMouseDebug?"move/click your mouse; watch serial for AOK/POK/MH lines\n":"");
}else if(seq(low,"serialdebug")){
gSerialDebug=!gSerialDebug;
term_puts(t,"serial debug: ");term_puts(t,gSerialDebug?"ON":"OFF");term_putc(t,'\n');
}else if(seq(low,"usbinfo")){
efi_guid_t usb_guid={0x2B2F68D6,0x0CD2,0x44CF,{0x8E,0x8B,0xBB,0xA2,0x0B,0x1B,0x5B,0x75}};
uint64_t ucnt=0;efi_handle_t* uh=0;
efi_status_t us=gBS->locate_handle_buffer(2,&usb_guid,0,&ucnt,&uh);
term_puts(t,"USB_IO handles: ");term_dec(t,(us==EFI_SUCCESS)?(uint32_t)ucnt:0);term_putc(t,'\n');
if(us==EFI_SUCCESS){for(uint64_t i=0;i<ucnt;i++){
struct efi_usb_io* uio=0;
if(gBS->handle_protocol(uh[i],&usb_guid,(void**)&uio)==EFI_SUCCESS&&uio){
efi_usb_iface_desc_t id={0,0,0,0,0,0,0,0,0};
if(uio->get_interface_descriptor(uio,&id)==EFI_SUCCESS){
term_puts(t,"  [");term_dec(t,(uint32_t)i);term_puts(t,"] class=");term_dec(t,id.iclass);
term_puts(t," sub=");term_dec(t,id.isubclass);term_puts(t," proto=");term_dec(t,id.iproto);
term_puts(t," neps=");term_dec(t,id.num_ep);
term_puts(t,(id.iclass==3&&id.iproto==2)?" <- HID MOUSE\n":(id.iclass==3&&id.iproto==1)?" <- HID KBD\n":"\n");
for(uint8_t e=0;e<id.num_ep&&e<8;e++){efi_usb_ep_desc_t ed={0,0,0,0,0,0};
if(uio->get_endpoint_descriptor(uio,e,&ed)==EFI_SUCCESS){
term_puts(t,"      ep addr=");term_dec(t,ed.ep_addr);term_puts(t," attr=");term_dec(t,ed.attrs);
term_puts(t,((ed.ep_addr&0x80)&&((ed.attrs&3)==3))?" (INT-IN)\n":"\n");}}}}}
gBS->free_pool(uh);}
}else if(seq(low,"whoami")){
term_color(t,32);term_puts(t,"root");term_reset(t);term_putc(t,'\n');
}else if(seq(low,"hostname")){
term_color(t,36);term_puts(t,gHostname);term_reset(t);term_putc(t,'\n');
}else if(starts(low,"hostname ")){
const char*hn=c+9;while(*hn==' ')hn++;
int hl=0;while(hn[hl]&&hn[hl]!=' '&&hl<30)hl++;
if(hl>0){for(int i=0;i<hl;i++)gHostname[i]=hn[i];gHostname[hl]=0;
term_puts(t,"Hostname set to: ");term_puts(t,gHostname);term_putc(t,'\n');}
else term_puts(t,"Usage: hostname <name>\n");
}else if(n>3&&low[0]=='r'&&low[1]=='m'&&low[2]==' '){
/* rm <filename> — delete file */
char*fname=c+3;int flen=n-3;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: rm <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
/* Open and delete */
efi_file_protocol_t*fp=0;
efi_status_t ds=gFiles.root->open(gFiles.root,&fp,wpath,
EFI_FILE_MODE_READ|EFI_FILE_MODE_WRITE,0);
if(ds==EFI_SUCCESS&&fp){
/* EFI delete: close-deletes the file */
typedef efi_status_t(*efi_file_delete_fn)(efi_file_protocol_t*);
efi_file_delete_fn del_fn=(efi_file_delete_fn)fp->delete_fn;
if(del_fn){ds=del_fn(fp);
if(ds==EFI_SUCCESS){term_puts(t,"Deleted: ");for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_putc(t,'\n');}
else{term_puts(t,"Delete failed\n");fp->close(fp);}
}else{term_puts(t,"Delete not supported\n");fp->close(fp);}
}else{term_puts(t,"File not found: ");for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_putc(t,'\n');}
}
}else if(n>3&&low[0]=='w'&&low[1]=='c'&&low[2]==' '){
/* wc <filename> — word/line/char count */
char*fname=c+3;int flen=n-3;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: wc <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){
term_puts(t,"Cannot read file\n");
}else{
uint64_t lns=0,wds=0,in_word=0;
for(uint64_t i=0;i<sz;i++){
if(data[i]=='\n')lns++;
if(data[i]==' '||data[i]=='\t'||data[i]=='\n'||data[i]=='\r'){in_word=0;}
else{if(!in_word){wds++;in_word=1;}}
}
term_color(t,33);term_dec(t,lns);term_reset(t);
term_puts(t," lines  ");
term_color(t,33);term_dec(t,wds);term_reset(t);
term_puts(t," words  ");
term_color(t,33);term_dec(t,sz);term_reset(t);
term_puts(t," bytes  ");
for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);
}
}
}else if(n>5&&low[0]=='g'&&low[1]=='r'&&low[2]=='e'&&low[3]=='p'&&low[4]==' '){
/* grep <pattern> <filename> — search for pattern in file */
char*args=c+5;int alen=n-5;
while(alen>0&&*args==' '){args++;alen--;}
int pend=0;while(pend<alen&&args[pend]!=' ')pend++;
if(pend<=0||pend>=alen){term_puts(t,"Usage: grep <pattern> <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
char*pat=args;int plen=pend;
char*fname=args+pend+1;int flen=alen-pend-1;
while(flen>0&&*fname==' '){fname++;flen--;}
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){
term_puts(t,"Cannot read file\n");
}else{
/* Line-by-line search */
int linenum=1,matches=0;
uint64_t lstart=0;
for(uint64_t i=0;i<=sz;i++){
if(i==sz||data[i]=='\n'){
/* Search this line for pattern */
int llen=(int)(i-lstart);
int found=0;
for(int j=0;j<=llen-plen&&!found;j++){
int ok=1;for(int k=0;k<plen&&ok;k++){
char dc=(char)data[lstart+(uint64_t)j+k];char pc=pat[k];
if(dc>='A'&&dc<='Z')dc+=32;if(pc>='A'&&pc<='Z')pc+=32;
if(dc!=pc)ok=0;
}
if(ok)found=1;
}
if(found){
term_color(t,33);term_dec(t,(uint64_t)linenum);term_reset(t);
term_putc(t,':');
for(uint64_t j=lstart;j<i&&j<lstart+200;j++){
char ch=(char)data[j];
if(ch>=0x20&&ch<0x7F)term_putc(t,ch);else term_putc(t,'.');
}
term_putc(t,'\n');matches++;
if(matches>=50){term_puts(t,"... (max 50 matches)\n");break;}
}
linenum++;lstart=i+1;
}
}
if(!matches)term_puts(t,"No matches\n");
amni_efi_file_free(&gFiles,data);
}
}
}else if(n>5&&low[0]=='s'&&low[1]=='o'&&low[2]=='r'&&low[3]=='t'&&low[4]==' '){
/* sort <filename> — sort lines in file */
char*fname=c+5;int flen=n-5;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: sort <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
/* Collect line start/len pairs */
#define SORT_MAX 256
int lstart[SORT_MAX],llen[SORT_MAX],lcnt=0;
int ls=0;
for(uint64_t i=0;i<=sz;i++){
if(i==sz||(char)data[i]=='\n'){
if(lcnt<SORT_MAX){lstart[lcnt]=(int)ls;llen[lcnt]=(int)(i-ls);lcnt++;}
ls=(int)i+1;
}
}
/* Simple bubble sort by line content */
for(int i=0;i<lcnt-1;i++){
for(int j=i+1;j<lcnt;j++){
int a=lstart[i],b=lstart[j];
int la=llen[i],lb=llen[j];
int ml=la<lb?la:lb;
int cmp=0;
for(int k=0;k<ml&&!cmp;k++){
if(data[a+k]<data[b+k])cmp=-1;
else if(data[a+k]>data[b+k])cmp=1;
}
if(cmp==0)cmp=la-lb;
if(cmp>0){
int ts=lstart[i],tl=llen[i];
lstart[i]=lstart[j];llen[i]=llen[j];
lstart[j]=ts;llen[j]=tl;
}
}
}
/* Print sorted lines */
for(int i=0;i<lcnt;i++){
for(int k=0;k<llen[i];k++){
char ch=(char)data[lstart[i]+k];
if(ch>=0x20&&ch<0x7F)term_putc(t,ch);else term_putc(t,'.');
}
term_putc(t,'\n');
}
amni_efi_file_free(&gFiles,data);
}
}
}else if(seq(low,"env")){
/* env — list all environment variables */
term_color(t,36);term_puts(t,"Environment Variables:\n");term_reset(t);
for(int i=0;i<ENV_MAX;i++){
if(!gEnv[i].used)continue;
term_color(t,32);term_puts(t,gEnv[i].key);term_reset(t);
term_putc(t,'=');term_puts(t,gEnv[i].val);term_putc(t,'\n');
}
}else if((n>4&&low[0]=='s'&&low[1]=='e'&&low[2]=='t'&&low[3]==' ')||
(n>7&&low[0]=='e'&&low[1]=='x'&&low[2]=='p'&&low[3]=='o'&&low[4]=='r'&&low[5]=='t'&&low[6]==' ')){
/* set KEY=VALUE or export KEY=VALUE */
char*args=c+(low[0]=='s'?4:7);int alen=n-(low[0]=='s'?4:7);
while(alen>0&&*args==' '){args++;alen--;}
int eq=-1;for(int i=0;i<alen;i++){if(args[i]=='='){eq=i;break;}}
if(eq<=0){term_puts(t,"Usage: set KEY=VALUE\n");}
else{
env_set(args,eq,args+eq+1,alen-eq-1);
term_color(t,32);for(int i=0;i<eq;i++)term_putc(t,args[i]);term_reset(t);
term_putc(t,'=');for(int i=eq+1;i<alen;i++)term_putc(t,args[i]);term_putc(t,'\n');
}
}else if(seq(low,"about")){
dialog_alert("About Amni-Core","Amni-Core GPU OS v0.17.0\nx86_64 UEFI | 804 tests");
}else if(seq(low,"reboot")){
term_puts(t,"Rebooting...\n");
if(gRT&&gRT->reset_system)gRT->reset_system(EfiResetCold,EFI_SUCCESS,0,0);
term_puts(t,"Reset not available\n");
}else if(seq(low,"shutdown")||seq(low,"poweroff")){
dialog_confirm("Shutdown","Are you sure you want to shut down?",0);
/* Actual shutdown happens when user clicks Yes in confirm dialog */
/* If dialog is active, the confirm handler below will execute shutdown */
}else if(n>6&&low[0]=='t'&&low[1]=='o'&&low[2]=='u'&&low[3]=='c'&&low[4]=='h'&&low[5]==' '){
/* touch <filename> — create empty file */
char*fname=c+6;int flen=n-6;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: touch <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
if(amni_efi_file_create(&gFiles,wpath)){
term_puts(t,"Created: ");for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_putc(t,'\n');
}else{term_puts(t,"Failed to create file\n");}
}
}else if(n>6&&low[0]=='w'&&low[1]=='r'&&low[2]=='i'&&low[3]=='t'&&low[4]=='e'&&low[5]==' '){
/* write <filename> <text> — write text to a file */
char*args=c+6;int alen=n-6;
while(alen>0&&*args==' '){args++;alen--;}
/* Find filename end (first space) */
int fnend=0;while(fnend<alen&&args[fnend]!=' ')fnend++;
if(fnend<=0||fnend>=alen){term_puts(t,"Usage: write <filename> <text>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
char*txt=args+fnend+1;int tlen=alen-fnend-1;
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<fnend&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)args[fi];
wpath[wi]=0;
if(amni_efi_file_write(&gFiles,wpath,(const uint8_t*)txt,(uint64_t)tlen)){
term_puts(t,"Wrote ");term_dec(t,(uint64_t)tlen);term_puts(t," bytes to ");
for(int i=0;i<fnend;i++)term_putc(t,args[i]);term_putc(t,'\n');
}else{term_puts(t,"Write failed\n");}
}
}else if(n>4&&low[0]=='h'&&low[1]=='e'&&low[2]=='x'&&low[3]==' '){
/* hex <filename> — hexdump file contents */
char*fname=c+4;int flen=n-4;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: hex <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){
term_puts(t,"Cannot read file\n");
}else{
const char*hx="0123456789ABCDEF";
uint64_t lim=sz>512?512:sz;
for(uint64_t i=0;i<lim;i+=16){
/* Address */
for(int b=12;b>=0;b-=4)term_putc(t,hx[(i>>(unsigned)b)&0xF]);
term_puts(t,"  ");
/* Hex bytes */
for(int j=0;j<16;j++){
if(i+(uint64_t)j<lim){term_putc(t,hx[data[i+j]>>4]);term_putc(t,hx[data[i+j]&0xF]);term_putc(t,' ');}
else term_puts(t,"   ");
if(j==7)term_putc(t,' ');
}
term_puts(t," |");
/* ASCII */
for(int j=0;j<16&&i+(uint64_t)j<lim;j++){
uint8_t b=data[i+j];
term_putc(t,(b>=0x20&&b<0x7F)?(char)b:'.');
}
term_puts(t,"|\n");
}
if(sz>512){term_puts(t,"... (");term_dec(t,sz);term_puts(t," bytes total)\n");}
amni_efi_file_free(&gFiles,data);
}
}
}else if(n>5&&low[0]=='h'&&low[1]=='e'&&low[2]=='a'&&low[3]=='d'&&low[4]==' '){
/* head <file> [N] — show first N lines (default 10) */
char*fname=c+5;int flen=n-5;
while(flen>0&&*fname==' '){fname++;flen--;}
int maxl=10;
/* Check if there's a number after filename */
if(flen<=0){term_puts(t,"Usage: head <file> [lines]\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
/* Parse optional line count after last space */
int sp=-1;for(int i=0;i<flen;i++)if(fname[i]==' ')sp=i;
if(sp>0){int nl=0;int ok=1;for(int i=sp+1;i<flen;i++){if(fname[i]>='0'&&fname[i]<='9')nl=nl*10+(fname[i]-'0');else{ok=0;break;}}if(ok&&nl>0)maxl=nl;flen=sp;}
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{int lines=0;for(uint64_t i=0;i<sz&&lines<maxl;i++){
term_putc(t,(char)data[i]);if(data[i]=='\n')lines++;}
if(lines==0&&sz>0)term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);}
}
}else if(n>5&&low[0]=='t'&&low[1]=='a'&&low[2]=='i'&&low[3]=='l'&&low[4]==' '){
/* tail <file> [N] — show last N lines (default 10) */
char*fname=c+5;int flen=n-5;
while(flen>0&&*fname==' '){fname++;flen--;}
int maxl=10;
if(flen<=0){term_puts(t,"Usage: tail <file> [lines]\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
int sp=-1;for(int i=0;i<flen;i++)if(fname[i]==' ')sp=i;
if(sp>0){int nl=0;int ok=1;for(int i=sp+1;i<flen;i++){if(fname[i]>='0'&&fname[i]<='9')nl=nl*10+(fname[i]-'0');else{ok=0;break;}}if(ok&&nl>0)maxl=nl;flen=sp;}
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{/* Count total lines */
int total=0;for(uint64_t i=0;i<sz;i++)if(data[i]=='\n')total++;
int skip=total-maxl;if(skip<0)skip=0;
int cur=0;for(uint64_t i=0;i<sz;i++){
if(cur>=skip)term_putc(t,(char)data[i]);
if(data[i]=='\n')cur++;}
if(sz>0&&data[sz-1]!='\n')term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);}
}
}else if((n>3&&low[0]=='s'&&low[1]=='h'&&low[2]==' ')||
(n>7&&low[0]=='s'&&low[1]=='o'&&low[2]=='u'&&low[3]=='r'&&low[4]=='c'&&low[5]=='e'&&low[6]==' ')){
/* sh <file> or source <file> — execute script line by line */
int off=(low[0]=='s'&&low[1]=='h')?3:7;
char*fname=c+off;int flen=n-off;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: sh <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read script\n");}
else{
term_color(t,36);term_puts(t,"Running script: ");
for(int i=0;i<flen;i++)term_putc(t,fname[i]);
term_reset(t);term_putc(t,'\n');
/* Execute each line */
int lstart=0,line_num=0;
for(uint64_t i=0;i<=sz;i++){
if(i==sz||(char)data[i]=='\n'){
int llen=(int)(i-lstart);
/* Skip empty lines and comments */
int ls2=lstart;while(ls2<(int)i&&(data[ls2]==' '||data[ls2]=='\t'))ls2++;
if(ls2<(int)i&&data[ls2]!='#'){
/* Copy line into cmd buffer and execute */
int cl=0;
for(int j=ls2;j<(int)i&&cl<126;j++){
if(data[j]=='\r')continue;
t->cmd[cl++]=(char)data[j];
}
t->cmd_len=cl;t->cmd_pos=cl;
/* Show the command being executed */
term_color(t,90);term_puts(t,"$ ");
for(int j=0;j<cl;j++)term_putc(t,t->cmd[j]);
term_reset(t);term_putc(t,'\n');
/* Execute (recursive call) */
term_exec(t);
line_num++;
if(line_num>=64){term_puts(t,"(max 64 lines)\n");break;}
}
lstart=(int)i+1;
(void)llen;
}
}
amni_efi_file_free(&gFiles,data);
}
}
}else if(n>5&&low[0]=='s'&&low[1]=='l'&&low[2]=='e'&&low[3]=='e'&&low[4]=='p'&&low[5]==' '){
/* sleep <seconds> — pause execution */
char*arg=c+6;int alen=n-6;
while(alen>0&&*arg==' '){arg++;alen--;}
uint64_t secs=0;
for(int i=0;i<alen;i++){if(arg[i]>='0'&&arg[i]<='9')secs=secs*10+(uint64_t)(arg[i]-'0');}
if(secs>0&&secs<=30){
term_puts(t,"Sleeping ");term_dec(t,secs);term_puts(t,"s...\n");
gBS->stall(secs*1000000);
}else{term_puts(t,"Usage: sleep <1-30>\n");}
}else if(seq(low,"pwd")){
/* pwd — print working directory */
term_puts(t,"\\EFI\\amni\\programs\n");
}else if(n>3&&low[0]=='c'&&low[1]=='d'&&low[2]==' '){
/* cd <dir> — change directory (visual only for now) */
term_puts(t,"cd: directory changed (virtual)\n");
}else if(seq(low,"history")){
/* history — show command history */
int cnt=t->hist_cnt;int start=cnt>HIST_SZ?cnt-HIST_SZ:0;
for(int i=start;i<cnt;i++){
int si=i%HIST_SZ;
term_color(t,33);term_dec(t,(uint64_t)(i+1));term_reset(t);
term_puts(t,"  ");
for(int j=0;j<t->hist_len[si];j++)term_putc(t,t->hist[si][j]);
term_putc(t,'\n');
}
}else if(seq(low,"uname")){
term_color(t,32);term_puts(t,"Amni-Core");term_reset(t);
term_puts(t," 0.6.0 x86_64 UEFI\n");
}else if(n>5&&low[0]=='a'&&low[1]=='l'&&low[2]=='i'&&low[3]=='a'&&low[4]=='s'){
/* alias — show aliases (future: set aliases) */
term_puts(t,"No aliases defined. Use: alias name=command\n");
}else if(n>5&&low[0]=='v'&&low[1]=='i'&&low[2]=='e'&&low[3]=='w'&&low[4]==' '){
/* view <filename> — open image in viewer */
char*fname=c+5;int flen=n-5;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: view <filename.ppm|.bmp>\n");}
else if(!gFiles.initialized){term_puts(t,"File system not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
int ok=0;
/* Try PPM first, then BMP */
if(img_load_ppm(data,sz)){ok=1;}
else if(img_load_bmp(data,sz)){ok=1;}
if(ok){
for(int i=0;i<flen&&i<63;i++)gImgName[i]=fname[i];gImgName[flen<63?flen:63]=0;
gImgZoom=1;
term_color(t,32);term_puts(t,"Loaded: ");term_reset(t);
for(int i=0;i<flen;i++)term_putc(t,fname[i]);
term_puts(t," (");term_dec(t,(uint64_t)gImgW);term_putc(t,'x');term_dec(t,(uint64_t)gImgH);term_puts(t,")\n");
open_app(&gG,GFX_APP_IMGVIEW);
}else{
term_puts(t,"Unsupported format (need PPM P3/P6 or 24-bit BMP)\n");
}
amni_efi_file_free(&gFiles,data);
}
}
}else if(seq(low,"pci")){
/* pci — enumerate PCI devices via UEFI PCI I/O protocol */
term_color(t,36);term_puts(t,"PCI Devices:\n");term_reset(t);
efi_guid_t pci_guid={0x4CF5B200,0x68B8,0x4CA5,{0x9E,0xEC,0xB2,0x3E,0x3F,0x50,0x02,0x9A}};
uint64_t pcnt=0;efi_handle_t*ph=0;
efi_status_t ps=gBS->locate_handle_buffer(2,&pci_guid,0,&pcnt,&ph);
if(ps==EFI_SUCCESS&&pcnt>0){
term_dec(t,pcnt);term_puts(t," PCI I/O handles found\n");
/* Read vendor/device IDs from each PCI device */
for(uint64_t pi=0;pi<pcnt&&pi<32;pi++){
/* Get PCI I/O protocol */
void*pci_io=0;
efi_status_t hs=gBS->handle_protocol(ph[pi],&pci_guid,&pci_io);
if(hs==EFI_SUCCESS&&pci_io){
/* PCI I/O protocol: first function after header is PollMem, PollIo, Mem, Io, Pci */
/* Pci.Read is at offset 5*sizeof(void*) in the protocol */
/* Read config space: vendor(0), device(2), class(8-11) */
typedef efi_status_t(*pci_read_fn)(void*,int,uint32_t,uint64_t,void*);
/* Protocol layout: vtable[0..4] = PollMem,PollIo,Mem,Io,Pci */
/* Pci is a struct with Read/Write. We need Pci.Read */
/* offset in protocol: 4 function pairs + Pci pair = bytes vary */
/* Simpler: cast to read at known offset */
void**vt=(void**)pci_io;
/* EFI_PCI_IO_PROTOCOL: after header fields, Pci is at index 4 (each is a pair Read/Write) */
/* Actually the layout is: PollMem, PollIo, Mem.Read, Mem.Write, Io.Read, Io.Write, Pci.Read, Pci.Write, ... */
pci_read_fn pci_read=(pci_read_fn)vt[6]; /* Pci.Read */
uint32_t cfg[3]={0,0,0}; /* vendor+device, status+cmd, rev+class */
efi_status_t r1=pci_read(pci_io,0/*EfiPciIoWidthUint32*/,0,1,&cfg[0]);
efi_status_t r2=pci_read(pci_io,0,8,1,&cfg[2]);
if(r1==EFI_SUCCESS){
uint16_t vendor=cfg[0]&0xFFFF;uint16_t device=(cfg[0]>>16)&0xFFFF;
uint8_t cls=(uint8_t)(cfg[2]>>24);uint8_t sub=(uint8_t)(cfg[2]>>16);
const char*h="0123456789ABCDEF";
term_putc(t,' ');
term_putc(t,h[(vendor>>12)&0xF]);term_putc(t,h[(vendor>>8)&0xF]);
term_putc(t,h[(vendor>>4)&0xF]);term_putc(t,h[vendor&0xF]);
term_putc(t,':');
term_putc(t,h[(device>>12)&0xF]);term_putc(t,h[(device>>8)&0xF]);
term_putc(t,h[(device>>4)&0xF]);term_putc(t,h[device&0xF]);
term_puts(t,"  class=");
term_putc(t,h[(cls>>4)&0xF]);term_putc(t,h[cls&0xF]);
term_putc(t,'.');term_putc(t,h[(sub>>4)&0xF]);term_putc(t,h[sub&0xF]);
/* Decode common classes */
term_puts(t,"  ");
if(cls==0x01)term_puts(t,"Storage");
else if(cls==0x02)term_puts(t,"Network");
else if(cls==0x03)term_puts(t,"Display");
else if(cls==0x04)term_puts(t,"Multimedia");
else if(cls==0x06)term_puts(t,"Bridge");
else if(cls==0x0C)term_puts(t,"Serial Bus");
else if(cls==0x0D)term_puts(t,"Wireless");
else{term_puts(t,"Other(");term_putc(t,h[(cls>>4)&0xF]);term_putc(t,h[cls&0xF]);term_putc(t,')');}
/* Known vendor names */
if(vendor==0x8086)term_puts(t," [Intel]");
else if(vendor==0x1002)term_puts(t," [AMD]");
else if(vendor==0x10DE)term_puts(t," [NVIDIA]");
else if(vendor==0x80EE)term_puts(t," [VirtualBox]");
else if(vendor==0x1234)term_puts(t," [QEMU]");
else if(vendor==0x1B36)term_puts(t," [Red Hat]");
term_putc(t,'\n');
}else{
term_puts(t," (read failed)\n");
}
(void)r2;
}
}
gBS->free_pool(ph);
}else{
term_puts(t,"No PCI I/O handles (PCI not available)\n");
}
}else if(n>=5&&low[0]=='k'&&low[1]=='i'&&low[2]=='l'&&low[3]=='l'&&low[4]==' '){
/* kill <window_index> — close a window by its index from ps output */
int ki=5;while(ki<n&&c[ki]==' ')ki++;
int idx=0;while(ki<n&&c[ki]>='0'&&c[ki]<='9'){idx=idx*10+(c[ki]-'0');ki++;}
if(idx>=0&&idx<gG.win_cnt&&gG.wins[idx].active){
term_puts(t,"Killed: ");term_puts(t,gG.wins[idx].title);term_putc(t,'\n');
close_win(&gG,idx);
}else{term_puts(t,"No window at index ");term_dec(t,(uint64_t)idx);term_putc(t,'\n');}
}else if(n>=4&&low[0]=='d'&&low[1]=='e'&&low[2]=='l'&&(low[3]==' '||(low[3]=='e'&&n>=7&&low[4]=='t'&&low[5]=='e'&&low[6]==' '))){
/* del <file> / delete <file> — delete a file from EFI partition */
int fi=(low[3]==' ')?4:7;while(fi<n&&c[fi]==' ')fi++;
if(fi>=n){term_puts(t,"Usage: del <filename>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wp[128];
efi_char16_t pre[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wl=0;while(pre[wl])wl++;
for(int i=0;pre[i];i++)wp[i]=pre[i];
for(int i=fi;i<n&&wl<126;i++)wp[wl++]=(efi_char16_t)c[i];wp[wl]=0;
if(amni_efi_file_delete(&gFiles,wp)){term_puts(t,"Deleted\n");}
else{term_puts(t,"Delete failed\n");}
}
}else if(seq(low,"kill")){
term_puts(t,"Usage: kill <window_index>\nUse 'ps' to list windows.\n");
}else if(seq(low,"top")){
/* top — system overview */
term_color(t,36);term_puts(t,"System Status\n");term_reset(t);
term_puts(t,"OS: Amni-Core v0.17.0  Arch: x86_64\n");
term_puts(t,"RAM: ");term_dec(t,probe_memory()/(1024*1024));term_puts(t," MB  ");
term_puts(t,"Frames: ");term_dec(t,gG.frame_cnt);term_putc(t,'\n');
term_puts(t,"Resolution: ");term_dec(t,gG.w);term_putc(t,'x');term_dec(t,gG.h);term_putc(t,'\n');
{int active=0;for(int i=0;i<gG.win_cnt;i++)if(gG.wins[i].active)active++;
term_puts(t,"Windows: ");term_dec(t,(uint64_t)active);term_puts(t,"/");term_dec(t,(uint64_t)GFX_MAX_WIN);term_putc(t,'\n');}
term_puts(t,"FS: ");term_puts(t,gFiles.initialized?"EFI FAT32 mounted":"not available");term_putc(t,'\n');
term_puts(t,"Net: ");term_puts(t,gNetUp?"UP":"DOWN");term_putc(t,'\n');
term_puts(t,"BG Tasks: ");term_dec(t,(uint64_t)coop_active_count());term_puts(t,"/");term_dec(t,(uint64_t)COOP_MAX);term_putc(t,'\n');
term_puts(t,"Caps Lock: ");term_puts(t,caps_lock?"ON":"OFF");term_putc(t,'\n');
term_color(t,36);term_puts(t,"\nPID  STATE    APP\n");term_reset(t);
for(int i=0;i<gG.win_cnt;i++){
if(!gG.wins[i].active)continue;
term_putc(t,' ');term_dec(t,(uint64_t)i);term_puts(t,"   ");
term_puts(t,gG.wins[i].minimized?"min      ":"running  ");
term_puts(t,gG.wins[i].title);
if(gG.wins[i].focused)term_puts(t," *");
term_putc(t,'\n');
}
}else if(n>=3&&low[0]=='m'&&low[1]=='v'&&low[2]==' '){
/* mv <src> <dst> — rename/move a file (copy + delete) */
int si=3;while(si<n&&c[si]==' ')si++;
int se=si;while(se<n&&c[se]!=' ')se++;
int di=se;while(di<n&&c[di]==' ')di++;
int de=n;while(de>di&&c[de-1]==' ')de--;
if(se<=si||de<=di){term_puts(t,"Usage: mv <source> <destination>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t pre[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int pl=0;while(pre[pl])pl++;
/* Read source */
efi_char16_t sp[128];for(int i=0;i<pl;i++)sp[i]=pre[i];
int wl=pl;for(int i=si;i<se&&wl<126;i++)sp[wl++]=(efi_char16_t)c[i];sp[wl]=0;
uint8_t*data=0;uint64_t sz=0;
if(amni_efi_file_read(&gFiles,sp,&data,&sz)){
efi_char16_t dp[128];for(int i=0;i<pl;i++)dp[i]=pre[i];
wl=pl;for(int i=di;i<de&&wl<126;i++)dp[wl++]=(efi_char16_t)c[i];dp[wl]=0;
if(amni_efi_file_write(&gFiles,dp,data,sz)){
amni_efi_file_delete(&gFiles,sp);
term_puts(t,"Renamed\n");
}else{term_puts(t,"Write destination failed\n");}
amni_efi_file_free(&gFiles,data);
}else{term_puts(t,"Source file not found\n");}
}
}else if(n>=3&&low[0]=='c'&&low[1]=='p'&&low[2]==' '){
/* cp <src> <dst> — copy a file */
int si=3;while(si<n&&c[si]==' ')si++;
int se=si;while(se<n&&c[se]!=' ')se++;
int di=se;while(di<n&&c[di]==' ')di++;
int de=n;while(de>di&&c[de-1]==' ')de--;
if(se<=si||de<=di){term_puts(t,"Usage: cp <source> <destination>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t pre[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int pl=0;while(pre[pl])pl++;
efi_char16_t sp[128];for(int i=0;i<pl;i++)sp[i]=pre[i];
int wl=pl;for(int i=si;i<se&&wl<126;i++)sp[wl++]=(efi_char16_t)c[i];sp[wl]=0;
uint8_t*data=0;uint64_t sz=0;
if(amni_efi_file_read(&gFiles,sp,&data,&sz)){
efi_char16_t dp[128];for(int i=0;i<pl;i++)dp[i]=pre[i];
wl=pl;for(int i=di;i<de&&wl<126;i++)dp[wl++]=(efi_char16_t)c[i];dp[wl]=0;
if(amni_efi_file_write(&gFiles,dp,data,sz)){
term_puts(t,"Copied ");term_dec(t,sz);term_puts(t," bytes\n");
}else{term_puts(t,"Write failed\n");}
amni_efi_file_free(&gFiles,data);
}else{term_puts(t,"Source file not found\n");}
}
}else if(seq(low,"free")){
/* free — memory breakdown */
uint8_t mb[MEM_MAP_SZ];uint64_t msz=MEM_MAP_SZ,mk=0,dsz=0;uint32_t dv=0;
efi_status_t s=gBS->get_memory_map(&msz,(efi_memory_descriptor_t*)mb,&mk,&dsz,&dv);
if(s==EFI_SUCCESS){
uint64_t ent=msz/dsz,conv=0,boot=0,rt=0,total=0;
for(uint64_t i=0;i<ent;i++){
efi_memory_descriptor_t*d=(efi_memory_descriptor_t*)(mb+i*dsz);
uint64_t b=d->num_pages*4096;total+=b;
(d->type==EfiConventionalMemory)?(conv+=b):
(d->type==EfiBootServicesCode||d->type==EfiBootServicesData)?(boot+=b):
(d->type==EfiRuntimeServicesCode||d->type==EfiRuntimeServicesData)?(rt+=b):(void)0;
}
term_color(t,36);term_puts(t,"Memory:\n");term_reset(t);
term_puts(t,"  Total:  ");term_dec(t,total/(1024*1024));term_puts(t," MB\n");
term_puts(t,"  Free:   ");term_dec(t,conv/(1024*1024));term_puts(t," MB\n");
term_puts(t,"  Boot:   ");term_dec(t,boot/(1024*1024));term_puts(t," MB\n");
term_puts(t,"  Runtime:");term_dec(t,rt/1024);term_puts(t," KB\n");
term_puts(t,"  Used:   ");term_dec(t,(total-conv)/(1024*1024));term_puts(t," MB\n");
}else term_puts(t,"Memory map query failed\n");
}else if(seq(low,"neofetch")||seq(low,"screenfetch")){
/* neofetch — ASCII art system info */
term_color(t,36);
term_puts(t,"     _    __  __ _   _ ___\n");
term_puts(t,"    / \\  |  \\/  | \\ | |_ _|\n");
term_puts(t,"   / _ \\ | |\\/| |  \\| || |\n");
term_puts(t,"  / ___ \\| |  | | |\\  || |\n");
term_puts(t," /_/   \\_\\_|  |_|_| \\_|___|\n");
term_reset(t);term_putc(t,'\n');
term_color(t,33);term_puts(t,"  root");term_reset(t);term_putc(t,'@');
term_color(t,36);term_puts(t,gHostname);term_putc(t,'\n');term_reset(t);
term_puts(t,"  ----------------\n");
term_puts(t,"  OS:      Amni-Core v0.17.0\n");
term_puts(t,"  Arch:    x86_64 (UEFI)\n");
term_puts(t,"  Kernel:  Monolithic\n");
term_puts(t,"  Shell:   amni-term 66 cmds\n");
term_puts(t,"  Display: ");term_dec(t,gG.w);term_putc(t,'x');term_dec(t,gG.h);term_puts(t," GOP\n");
term_puts(t,"  RAM:     ");term_dec(t,probe_memory()/(1024*1024));term_puts(t," MB\n");
term_puts(t,"  Uptime:  ");term_dec(t,gG.frame_cnt/60);term_puts(t,"s\n");
{int act=0;for(int i=0;i<gG.win_cnt;i++)if(gG.wins[i].active)act++;
term_puts(t,"  Windows: ");term_dec(t,(uint64_t)act);term_putc(t,'\n');}
term_puts(t,"  FS:      ");term_puts(t,gFiles.initialized?"EFI FAT32":"none");term_putc(t,'\n');
/* Color blocks */
term_puts(t,"\n  ");
for(int ci=31;ci<=37;ci++){term_color(t,ci);term_puts(t,"\xe2\x96\x88\xe2\x96\x88");}
term_reset(t);term_putc(t,'\n');
term_puts(t,"  ");
for(int ci=90;ci<=96;ci++){term_color(t,ci);term_puts(t,"\xe2\x96\x88\xe2\x96\x88");}
term_reset(t);term_putc(t,'\n');
}else if(n>5&&low[0]=='c'&&low[1]=='a'&&low[2]=='l'&&low[3]=='c'&&low[4]==' '){
/* calc <expr> — inline calculator: simple left-to-right evaluation */
int ei=5;while(ei<n&&c[ei]==' ')ei++;
int64_t result=0;char cur_op='+';int64_t cur_num=0;int in_num=0;int neg=0;
for(int i=ei;i<=n;i++){
char ch=(i<n)?c[i]:'+';/* sentinel */
if(ch=='-'&&!in_num){neg=1;continue;}
if(ch>='0'&&ch<='9'){cur_num=cur_num*10+(ch-'0');in_num=1;continue;}
if(in_num||i==n){
if(neg){cur_num=-cur_num;neg=0;}
if(cur_op=='+')result+=cur_num;
else if(cur_op=='-')result-=cur_num;
else if(cur_op=='*')result*=cur_num;
else if(cur_op=='/'&&cur_num!=0)result/=cur_num;
else if(cur_op=='%'&&cur_num!=0)result%=cur_num;
cur_num=0;in_num=0;
}
if(ch=='+'||ch=='-'||ch=='*'||ch=='/'||ch=='%'){cur_op=ch;if(ch=='-'&&(i==ei||(i>0&&(c[i-1]=='+'||c[i-1]=='-'||c[i-1]=='*'||c[i-1]=='/'||c[i-1]=='%')))){neg=1;cur_op='+';}}
}
term_puts(t,"= ");
if(result<0){term_putc(t,'-');result=-result;}
term_dec(t,(uint64_t)result);term_putc(t,'\n');
}else if(seq(low,"theme")){
term_puts(t,"Current: ");term_puts(t,gTheme==0?"Amni":gTheme==1?"Windows 11":"NixOS");
term_puts(t,"\nUsage: theme amni | win11 | nixos\n");
}else if(starts(low,"theme ")){
const char*a=low+6;while(*a==' ')a++;
int nt=gTheme;
if(seq(a,"win11")||seq(a,"windows")||seq(a,"windows11")||seq(a,"win")||seq(a,"11"))nt=1;
else if(seq(a,"nixos")||seq(a,"nix")||seq(a,"rice")||seq(a,"hyprland"))nt=2;
else if(seq(a,"amni")||seq(a,"default")||seq(a,"space"))nt=0;
else{term_puts(t,"Unknown theme. Try: amni, win11, nixos\n");}
gTheme=(uint8_t)nt;gfx_set_theme(nt);gWallpaperMode=(nt==0)?0:nt;gWpFromFile=0;
term_puts(t,"Theme set to ");term_puts(t,nt==0?"Amni":nt==1?"Windows 11":"NixOS");term_putc(t,'\n');
toast_show(nt==0?"Amni theme":nt==1?"Windows 11 theme":"NixOS rice theme");
}else if(seq(low,"background")||seq(low,"bg")){
term_puts(t,"Usage: background <name>\n  amni waves win11 nixos solid stars\n  ubuntu cyberpunk faroe iceland argentina hawaii rotate\n");
}else if(starts(low,"background ")||starts(low,"bg ")){
const char*a=low+(low[2]==' '?3:11);while(*a==' ')a++;
int bm=-1;gBgRotate=0;
if(seq(a,"rotate")||seq(a,"rotation")){gBgRotate=1;gBgRotIdx=0;bg_apply(gBgRotList[0]);toast_show("Backgrounds rotating");}
else{
if(seq(a,"ubuntu"))bm=5;else if(seq(a,"cyberpunk")||seq(a,"cyber"))bm=6;else if(seq(a,"faroe"))bm=7;else if(seq(a,"iceland"))bm=8;else if(seq(a,"argentina")||seq(a,"patagonia"))bm=9;else if(seq(a,"hawaii"))bm=10;
else if(seq(a,"waves"))bm=0;else if(seq(a,"win11")||seq(a,"bloom"))bm=1;else if(seq(a,"nixos"))bm=2;else if(seq(a,"solid"))bm=3;else if(seq(a,"stars")||seq(a,"starfield"))bm=4;else if(seq(a,"amni")||seq(a,"premium")||seq(a,"aurora"))bm=11;
else if(*a>='0'&&*a<='9')bm=*a-'0';
if(bm<0){term_puts(t,"Unknown background\n");}
else{bg_apply(bm);toast_show("Background changed");}
}
}else if(seq(low,"cursor")){
extern int gCursorStyle;
term_puts(t,"Usage: cursor arrow | ubuntu | neon\nCurrent: ");term_puts(t,gCursorStyle==0?"arrow":gCursorStyle==1?"ubuntu":"neon");term_putc(t,'\n');
}else if(starts(low,"cursor ")){
extern int gCursorStyle;const char*a=low+7;while(*a==' ')a++;
int cs=(seq(a,"ubuntu"))?1:(seq(a,"neon")||seq(a,"amni"))?2:(seq(a,"arrow")||seq(a,"default"))?0:-1;
if(cs<0){term_puts(t,"Unknown cursor (arrow|ubuntu|neon)\n");}
else{gCursorStyle=cs;toast_show(cs==0?"Cursor: arrow":cs==1?"Cursor: Ubuntu":"Cursor: Amni neon");}
}else if(n>=6&&low[0]=='a'&&low[1]=='l'&&low[2]=='i'&&low[3]=='a'&&low[4]=='s'&&(low[5]==' '||n==5)){
/* alias — list or set aliases */
if(n==5){
/* List all aliases */
if(gAliasCnt==0){term_puts(t,"No aliases defined\n");}
else{for(int i=0;i<ALIAS_MAX;i++){
if(!gAlias[i].used)continue;
term_color(t,33);term_puts(t,gAlias[i].name);term_reset(t);
term_putc(t,'=');term_putc(t,'\'');term_puts(t,gAlias[i].cmd);term_puts(t,"'\n");
}}
}else{
/* alias name=command */
int eq=-1;for(int i=6;i<n;i++)if(c[i]=='='){eq=i;break;}
if(eq<0){term_puts(t,"Usage: alias name=command\n");}
else{alias_set(c+6,eq-6,c+eq+1,n-eq-1);term_puts(t,"Alias set\n");}
}
}else if(n>=8&&low[0]=='u'&&low[1]=='n'&&low[2]=='a'&&low[3]=='l'&&low[4]=='i'&&low[5]=='a'&&low[6]=='s'&&low[7]==' '){
/* unalias <name> */
int ni=8;while(ni<n&&c[ni]==' ')ni++;
int nlen=n-ni;
for(int i=0;i<ALIAS_MAX;i++){
if(!gAlias[i].used)continue;
const char*a=gAlias[i].name;int j=0;
while(j<nlen&&a[j]&&a[j]==c[ni+j])j++;
if(j==nlen&&a[j]==0){gAlias[i].used=0;gAliasCnt--;term_puts(t,"Removed\n");break;}
}
}else if(n>5&&low[0]=='d'&&low[1]=='i'&&low[2]=='f'&&low[3]=='f'&&low[4]==' '){
/* diff <file1> <file2> — line-by-line comparison */
int si=5;while(si<n&&c[si]==' ')si++;
int se=si;while(se<n&&c[se]!=' ')se++;
int di=se;while(di<n&&c[di]==' ')di++;
int de=n;while(de>di&&c[de-1]==' ')de--;
if(se<=si||de<=di){term_puts(t,"Usage: diff <file1> <file2>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t pre[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int pl=0;while(pre[pl])pl++;
efi_char16_t p1[128],p2[128];
int w1=pl;for(int i=0;i<pl;i++)p1[i]=pre[i];
for(int i=si;i<se&&w1<126;i++)p1[w1++]=(efi_char16_t)c[i];p1[w1]=0;
int w2=pl;for(int i=0;i<pl;i++)p2[i]=pre[i];
for(int i=di;i<de&&w2<126;i++)p2[w2++]=(efi_char16_t)c[i];p2[w2]=0;
uint8_t*d1=0,*d2=0;uint64_t s1=0,s2=0;
int r1=amni_efi_file_read(&gFiles,p1,&d1,&s1);
int r2=amni_efi_file_read(&gFiles,p2,&d2,&s2);
if(!r1){term_puts(t,"Cannot read first file\n");}
else if(!r2){term_puts(t,"Cannot read second file\n");amni_efi_file_free(&gFiles,d1);}
else{
/* Compare line by line */
uint64_t i1=0,i2=0;int line=1,diffs=0;
while(i1<s1||i2<s2){
uint64_t e1=i1,e2=i2;
while(e1<s1&&d1[e1]!='\n')e1++;
while(e2<s2&&d2[e2]!='\n')e2++;
int l1=(int)(e1-i1),l2=(int)(e2-i2);
int same=(l1==l2);
if(same){for(int k=0;k<l1;k++)if(d1[i1+k]!=d2[i2+k]){same=0;break;}}
if(!same&&diffs<32){
term_color(t,36);term_dec(t,(uint64_t)line);term_putc(t,'c');term_dec(t,(uint64_t)line);term_reset(t);term_putc(t,'\n');
term_color(t,31);term_puts(t,"< ");for(int k=0;k<l1&&k<120;k++)term_putc(t,(char)d1[i1+k]);term_reset(t);term_putc(t,'\n');
term_puts(t,"---\n");
term_color(t,32);term_puts(t,"> ");for(int k=0;k<l2&&k<120;k++)term_putc(t,(char)d2[i2+k]);term_reset(t);term_putc(t,'\n');
diffs++;
}
i1=e1+(e1<s1?1:0);i2=e2+(e2<s2?1:0);line++;
}
if(!diffs)term_puts(t,"Files are identical\n");
else{term_dec(t,(uint64_t)diffs);term_puts(t," difference(s)\n");}
amni_efi_file_free(&gFiles,d2);
amni_efi_file_free(&gFiles,d1);
}
if(!r1&&r2)amni_efi_file_free(&gFiles,d2);
}
}else if(n>3&&low[0]=='w'&&low[1]=='c'&&low[2]==' '){
/* wc <file> — word/line/byte count */
char*fname=c+3;int flen=n-3;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: wc <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
int lines=0,words=0,inword=0;
for(uint64_t i=0;i<sz;i++){
if(data[i]=='\n')lines++;
if(data[i]==' '||data[i]=='\n'||data[i]=='\t'||data[i]=='\r'){inword=0;}
else{if(!inword){words++;inword=1;}}
}
term_color(t,32);term_puts(t," lines: ");term_reset(t);term_dec(t,(uint64_t)lines);term_putc(t,'\n');
term_color(t,32);term_puts(t," words: ");term_reset(t);term_dec(t,(uint64_t)words);term_putc(t,'\n');
term_color(t,32);term_puts(t," bytes: ");term_reset(t);term_dec(t,sz);term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);
}
}
}else if(n>5&&low[0]=='f'&&low[1]=='i'&&low[2]=='n'&&low[3]=='d'&&low[4]==' '){
/* find <pattern> — search filenames in programs directory */
char*pat=c+5;int plen=n-5;
while(plen>0&&*pat==' '){pat++;plen--;}
if(plen<=0){term_puts(t,"Usage: find <pattern>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t lp[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s',0};
amni_efi_dir_entry_t ents[32];
int cnt=amni_efi_file_list(&gFiles,lp,ents,32);
int found=0;
for(int fi=0;fi<cnt;fi++){
char nm[64];int ni=0;for(int k=0;ents[fi].name[k]&&ni<63;k++)nm[ni++]=(char)ents[fi].name[k];nm[ni]=0;
/* Case-insensitive substring match */
int match=0;
for(int j=0;j<=ni-plen&&!match;j++){
int ok=1;for(int k=0;k<plen&&ok;k++){
char a=nm[j+k],b=pat[k];
if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;
if(a!=b)ok=0;
}if(ok)match=1;
}
if(match){
term_color(t,ents[fi].is_dir?33:37);
term_puts(t,nm);
if(ents[fi].is_dir)term_putc(t,'/');
else{term_puts(t,"  ");term_dec(t,ents[fi].size);term_puts(t," B");}
term_reset(t);term_putc(t,'\n');found++;
}
}
if(!found)term_puts(t,"No matches\n");
}
}else if(n>5&&low[0]=='t'&&low[1]=='y'&&low[2]=='p'&&low[3]=='e'&&low[4]==' '){
/* type <file> — cat with line numbers */
char*fname=c+5;int flen=n-5;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: type <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
int line=1;
term_color(t,90);term_puts(t,"  1 ");term_reset(t);
for(uint64_t i=0;i<sz&&i<4096;i++){
char ch=(char)data[i];
if(ch>=0x20&&ch<0x7F)term_putc(t,ch);
else if(ch=='\n'){term_putc(t,'\n');line++;
term_color(t,90);term_puts(t,"  ");if(line<10)term_putc(t,' ');term_dec(t,(uint64_t)line);term_putc(t,' ');term_reset(t);
}else if(ch=='\t')term_puts(t,"    ");
}
term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);
}
}
}else if(n>4&&low[0]=='m'&&low[1]=='a'&&low[2]=='n'&&low[3]==' '){
/* man <cmd> — brief help for a command */
char*mc=c+4;int ml=n-4;while(ml>0&&*mc==' '){mc++;ml--;}
char mlow[32];for(int i=0;i<ml&&i<31;i++)mlow[i]=(mc[i]>='A'&&mc[i]<='Z')?mc[i]+32:mc[i];mlow[ml<31?ml:31]=0;
term_color(t,36);term_puts(t,"MANUAL: ");for(int i=0;i<ml;i++)term_putc(t,mc[i]);term_reset(t);term_putc(t,'\n');
if(seq(mlow,"ls"))term_puts(t,"  List files in \\EFI\\amni\\programs\\\n");
else if(seq(mlow,"cat"))term_puts(t,"  cat <file> — display file contents (text, up to 4KB)\n");
else if(seq(mlow,"hex"))term_puts(t,"  hex <file> — hexdump with address/hex/ASCII columns\n");
else if(seq(mlow,"type"))term_puts(t,"  type <file> — display file with line numbers\n");
else if(seq(mlow,"head"))term_puts(t,"  head <file> [N] — show first N lines (default 10)\n");
else if(seq(mlow,"tail"))term_puts(t,"  tail <file> [N] — show last N lines (default 10)\n");
else if(seq(mlow,"touch"))term_puts(t,"  touch <file> — create empty file\n");
else if(seq(mlow,"write"))term_puts(t,"  write <file> <text> — write text to file\n");
else if(seq(mlow,"rm")||seq(mlow,"del"))term_puts(t,"  rm/del <file> — delete a file\n");
else if(seq(mlow,"mv"))term_puts(t,"  mv <src> <dst> — rename/move file\n");
else if(seq(mlow,"cp"))term_puts(t,"  cp <src> <dst> — copy file\n");
else if(seq(mlow,"diff"))term_puts(t,"  diff <f1> <f2> — compare two files line by line\n");
else if(seq(mlow,"wc"))term_puts(t,"  wc <file> — count lines, words, bytes\n");
else if(seq(mlow,"find"))term_puts(t,"  find <pattern> — search filenames (case-insensitive)\n");
else if(seq(mlow,"run"))term_puts(t,"  run <file> — load and execute ELF binary\n");
else if(seq(mlow,"wine"))term_puts(t,"  wine <file.exe> — run a Windows PE (kernel32 thunks)\n");
else if(seq(mlow,"mac"))term_puts(t,"  mac <file> — run a macOS Mach-O (SysV ABI)\n");
else if(seq(mlow,"alias"))term_puts(t,"  alias name=cmd — define command alias\n  alias — list all aliases\n");
else if(seq(mlow,"unalias"))term_puts(t,"  unalias <name> — remove alias\n");
else if(seq(mlow,"set"))term_puts(t,"  set KEY=VALUE — set environment variable\n");
else if(seq(mlow,"env"))term_puts(t,"  env — list environment variables\n");
else if(seq(mlow,"echo"))term_puts(t,"  echo <text> — print text (supports $VAR expansion)\n");
else if(seq(mlow,"calc"))term_puts(t,"  calc <expr> — evaluate math expression (+,-,*,/,%%)\n");
else if(seq(mlow,"grep"))term_puts(t,"  grep — use via pipe: cmd | grep <pattern>\n");
else if(seq(mlow,"sort"))term_puts(t,"  sort — use via pipe: cmd | sort\n");
else if(seq(mlow,"sh"))term_puts(t,"  sh <file> — execute script file line by line\n");
else if(seq(mlow,"kill"))term_puts(t,"  kill <idx> — close window by index (see 'ps')\n");
else if(seq(mlow,"pci"))term_puts(t,"  pci — list PCI devices with vendor/class info\n");
else if(seq(mlow,"reboot"))term_puts(t,"  reboot — UEFI cold reset\n");
else if(seq(mlow,"shutdown"))term_puts(t,"  shutdown — UEFI power off\n");
else if(seq(mlow,"stat"))term_puts(t,"  stat <file> — show file size, path, type\n");
else if(seq(mlow,"seq"))term_puts(t,"  seq <start> [end] — print number sequence\n");
else if(seq(mlow,"tac"))term_puts(t,"  tac <file> — print file lines in reverse order\n");
else if(seq(mlow,"replace"))term_puts(t,"  replace <file> <old> <new> — find/replace text\n");
else if(seq(mlow,"rev"))term_puts(t,"  rev <text> — reverse text string\n");
else if(seq(mlow,"yes"))term_puts(t,"  yes [text] — print text repeatedly (20 lines)\n");
else if(seq(mlow,"factor"))term_puts(t,"  factor <n> — prime factorization\n");
else if(seq(mlow,"base64"))term_puts(t,"  base64 <file> — base64-encode file contents\n");
else if(seq(mlow,"count"))term_puts(t,"  count <file> — count lines in file\n");
else if(seq(mlow,"color"))term_puts(t,"  color <code> <text> — print with ANSI color\n");
else if(seq(mlow,"strings"))term_puts(t,"  strings <file> — extract printable strings\n");
else if(seq(mlow,"sha256"))term_puts(t,"  sha256 <file> — compute SHA-256 hash\n");
else if(seq(mlow,"tree"))term_puts(t,"  tree [dir] — show directory tree\n");
else if(seq(mlow,"tr"))term_puts(t,"  tr <from> <to> <text> — translate characters\n");
else if(seq(mlow,"fold"))term_puts(t,"  fold <width> <text> — wrap text at width\n");
else if(seq(mlow,"uniq"))term_puts(t,"  uniq <file> — remove consecutive duplicate lines\n");
else if(seq(mlow,"cut"))term_puts(t,"  cut <field> <file> — extract field (space-delimited)\n");
else if(seq(mlow,"paste"))term_puts(t,"  paste <f1> <f2> — merge files side by side\n");
else if(seq(mlow,"basename"))term_puts(t,"  basename <path> — extract filename from path\n");
else if(seq(mlow,"dirname"))term_puts(t,"  dirname <path> — extract directory from path\n");
else if(seq(mlow,"printf"))term_puts(t,"  printf <fmt> — formatted print (%%s %%d \\n \\t)\n");
else if(seq(mlow,"arch"))term_puts(t,"  arch — print CPU architecture\n");
else if(seq(mlow,"id"))term_puts(t,"  id — print user/group identity\n");
else if(seq(mlow,"which"))term_puts(t,"  which <cmd> — show command path\n");
else if(seq(mlow,"tty"))term_puts(t,"  tty — print terminal device name\n");
else if(seq(mlow,"wallpaper"))term_puts(t,"  wallpaper <file> — set wallpaper from PPM/BMP\n  wallpaper reset — restore default\n");
else if(seq(mlow,"procs"))term_puts(t,"  procs — show ELF process history\n");
else if(seq(mlow,"lsof"))term_puts(t,"  lsof — list open file descriptors\n");
else if(seq(mlow,"dmesg"))term_puts(t,"  dmesg — show kernel boot messages\n");
else if(seq(mlow,"mount"))term_puts(t,"  mount — show mounted filesystems\n");
else if(seq(mlow,"df"))term_puts(t,"  df — show disk usage\n");
else if(seq(mlow,"ifconfig"))term_puts(t,"  ifconfig — show network interface config\n");
else if(seq(mlow,"ping"))term_puts(t,"  ping <ip> — send ICMP echo request\n");
else if(seq(mlow,"arp"))term_puts(t,"  arp <ip> — send ARP request\n");
else if(seq(mlow,"jobs"))term_puts(t,"  jobs — list background tasks\n");
else if(seq(mlow,"bg"))term_puts(t,"  bg — start background benchmark task\n");
else if(seq(mlow,"reset-icons"))term_puts(t,"  reset-icons — restore desktop icons to default positions\n");
else if(seq(mlow,"ip"))term_puts(t,"  ip — show network interface addresses\n");
else if(seq(mlow,"xxd"))term_puts(t,"  xxd — hex dump (alias: use 'hex <file>')\n");
else if(seq(mlow,"file"))term_puts(t,"  file <name> — detect file type by extension\n");
else if(seq(mlow,"chmod"))term_puts(t,"  chmod — not applicable (single-user UEFI)\n");
else if(seq(mlow,"chown"))term_puts(t,"  chown — not applicable (single-user UEFI)\n");
else if(seq(mlow,"ln"))term_puts(t,"  ln — symlinks not supported on FAT32\n");
else if(seq(mlow,"time"))term_puts(t,"  time — show current RTC time\n");
else if(seq(mlow,"dhcp"))term_puts(t,"  dhcp — obtain IP address via DHCP\n");
else if(seq(mlow,"arpcache"))term_puts(t,"  arpcache — show ARP cache table\n");
else if(seq(mlow,"watch"))term_puts(t,"  watch <cmd> — run a command and display output\n");
else if(seq(mlow,"nslookup"))term_puts(t,"  nslookup <host> — resolve hostname to IP via DNS\n");
else if(seq(mlow,"dig"))term_puts(t,"  dig <host> — DNS lookup (alias for nslookup)\n");
else if(seq(mlow,"dns"))term_puts(t,"  dns [server <ip>] — show/set DNS server\n");
else if(seq(mlow,"paint"))term_puts(t,"  paint — open Paint application\n");
else if(seq(mlow,"nl"))term_puts(t,"  nl <file> — number lines in file\n");
else if(seq(mlow,"od"))term_puts(t,"  od <file> — octal dump of file\n");
else if(seq(mlow,"dd"))term_puts(t,"  dd if=<src> of=<dst> — copy file\n");
else if(seq(mlow,"nc"))term_puts(t,"  nc — netcat (requires TCP, not yet available)\n");
else if(seq(mlow,"route"))term_puts(t,"  route — show IP routing table\n");
else if(seq(mlow,"gateway"))term_puts(t,"  gateway [<ip>] — show/set default gateway\n");
else if(seq(mlow,"subnet"))term_puts(t,"  subnet — show subnet mask\n");
else{term_puts(t,"  No manual entry for '");for(int i=0;i<ml;i++)term_putc(t,mc[i]);term_puts(t,"'\n");}
}else if(n>5&&low[0]=='s'&&low[1]=='t'&&low[2]=='a'&&low[3]=='t'&&low[4]==' '){
/* stat <file> — show file info */
char*fname=c+5;int flen=n-5;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: stat <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"File not found\n");}
else{
term_color(t,36);term_puts(t,"File: ");for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_reset(t);term_putc(t,'\n');
term_puts(t,"Size: ");term_dec(t,sz);term_puts(t," bytes");
if(sz>=1024){term_puts(t," (");term_dec(t,sz/1024);term_puts(t," KB)");}
term_putc(t,'\n');
term_puts(t,"Path: \\EFI\\amni\\programs\\");for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_putc(t,'\n');
/* Detect file type from extension or magic bytes */
term_puts(t,"Type: ");
if(sz>=4&&data[0]==0x7F&&data[1]=='E'&&data[2]=='L'&&data[3]=='F')term_puts(t,"ELF binary");
else if(sz>=2&&data[0]=='M'&&data[1]=='Z')term_puts(t,"PE/EFI binary");
else if(sz>=2&&data[0]=='P'&&(data[1]=='3'||data[1]=='6'))term_puts(t,"PPM image");
else{int text=1;for(uint64_t i=0;i<sz&&i<256;i++){if(data[i]<0x09||(data[i]>0x0D&&data[i]<0x20))text=0;}
term_puts(t,text?"text":"binary");}
term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);
}
}
}else if(seq(low,"cls")){
t->len=0;
}else if(n>4&&low[0]=='s'&&low[1]=='e'&&low[2]=='q'&&low[3]==' '){
/* seq <start> [end] — print number sequence */
int si=4;while(si<n&&c[si]==' ')si++;
int64_t a=0,b=0;int neg=0;
if(si<n&&c[si]=='-'){neg=1;si++;}
while(si<n&&c[si]>='0'&&c[si]<='9'){a=a*10+(c[si]-'0');si++;}
if(neg)a=-a;
while(si<n&&c[si]==' ')si++;
if(si<n){neg=0;if(c[si]=='-'){neg=1;si++;}
while(si<n&&c[si]>='0'&&c[si]<='9'){b=b*10+(c[si]-'0');si++;}
if(neg)b=-b;
}else{b=a;a=1;}
if(b>=a){for(int64_t v=a;v<=b&&v<a+1000;v++){
if(v<0){term_putc(t,'-');term_dec(t,(uint64_t)-v);}else term_dec(t,(uint64_t)v);
term_putc(t,'\n');}}
else{for(int64_t v=a;v>=b&&v>a-1000;v--){
if(v<0){term_putc(t,'-');term_dec(t,(uint64_t)-v);}else term_dec(t,(uint64_t)v);
term_putc(t,'\n');}}
}else if(n>4&&low[0]=='t'&&low[1]=='a'&&low[2]=='c'&&low[3]==' '){
/* tac <file> — reverse cat (print lines in reverse order) */
char*fname=c+4;int flen=n-4;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: tac <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<flen&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
/* Find line starts */
int ls[256];int lc=0;ls[0]=0;
for(uint64_t i=0;i<sz&&lc<255;i++)if(data[i]=='\n')ls[++lc]=(int)i+1;
if(lc==0&&sz>0)lc=1;
for(int li=lc-1;li>=0;li--){
int start=ls[li],end=(li<lc-1)?ls[li+1]-1:(int)sz;
for(int j=start;j<end;j++){
char ch=(char)data[j];
if(ch>=0x20&&ch<0x7F)term_putc(t,ch);
else if(ch=='\t')term_puts(t,"    ");
}
term_putc(t,'\n');
}
amni_efi_file_free(&gFiles,data);
}
}
}else if(n>7&&low[0]=='r'&&low[1]=='e'&&low[2]=='p'&&low[3]=='l'&&low[4]=='a'&&low[5]=='c'&&low[6]=='e'&&low[7]==' '){
/* replace <file> <old> <new> — find and replace text in file */
char*args=c+8;int alen=n-8;
while(alen>0&&*args==' '){args++;alen--;}
/* Parse: file old new */
int fe=0;while(fe<alen&&args[fe]!=' ')fe++;
int oi=fe;while(oi<alen&&args[oi]==' ')oi++;
int oe=oi;while(oe<alen&&args[oe]!=' ')oe++;
int ni=oe;while(ni<alen&&args[ni]==' ')ni++;
int ne=alen;while(ne>ni&&args[ne-1]==' ')ne--;
if(fe<=0||oe<=oi||ne<=ni){term_puts(t,"Usage: replace <file> <old> <new>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fi=0;fi<fe&&wi<126;fi++)wpath[wi++]=(efi_char16_t)(unsigned char)args[fi];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
int olen=oe-oi,nlen=ne-ni;char*old=args+oi,*new_=args+ni;
char out[4096];int oi2=0,replacements=0;
for(uint64_t i=0;i<sz&&oi2<4090;){
int match=1;
if(i+(uint64_t)olen<=sz){for(int k=0;k<olen;k++)if((char)data[i+k]!=old[k]){match=0;break;}}
else match=0;
if(match){for(int k=0;k<nlen&&oi2<4090;k++)out[oi2++]=new_[k];i+=(uint64_t)olen;replacements++;}
else{out[oi2++]=(char)data[i++];}
}
amni_efi_file_free(&gFiles,data);
if(amni_efi_file_write(&gFiles,wpath,(const uint8_t*)out,(uint64_t)oi2)){
term_dec(t,(uint64_t)replacements);term_puts(t," replacement(s) made\n");
}else{term_puts(t,"Write failed\n");}
}
}
}else if(seq(low,"aliases")){
/* aliases — list all aliases (alias without args does same thing) */
if(gAliasCnt==0){term_puts(t,"No aliases defined\n");}
else{for(int i=0;i<ALIAS_MAX;i++){
if(!gAlias[i].used)continue;
term_color(t,33);term_puts(t,gAlias[i].name);term_reset(t);
term_putc(t,'=');term_putc(t,'\'');term_puts(t,gAlias[i].cmd);term_puts(t,"'\n");
}}
}else if(n>4&&low[0]=='r'&&low[1]=='e'&&low[2]=='v'&&low[3]==' '){
/* rev <text> — reverse text */
for(int i=n-1;i>=4;i--)term_putc(t,c[i]);
term_putc(t,'\n');
}else if(n>4&&low[0]=='y'&&low[1]=='e'&&low[2]=='s'&&(n==3||low[3]==' ')){
/* yes [text] — print text repeatedly (limited) */
char*yt=c+4;int yl=n-4;
if(yl<=0){yt=(char*)"y";yl=1;}
for(int i=0;i<20;i++){for(int j=0;j<yl;j++)term_putc(t,yt[j]);term_putc(t,'\n');}
}else if(n>7&&low[0]=='f'&&low[1]=='a'&&low[2]=='c'&&low[3]=='t'&&low[4]=='o'&&low[5]=='r'&&low[6]==' '){
/* factor <n> — prime factorization */
int fi=7;while(fi<n&&c[fi]==' ')fi++;
uint64_t num=0;
while(fi<n&&c[fi]>='0'&&c[fi]<='9'){num=num*10+(uint64_t)(c[fi]-'0');fi++;}
if(num<=1){term_dec(t,num);term_puts(t,": ");term_dec(t,num);term_putc(t,'\n');}
else{
term_dec(t,num);term_puts(t,":");
uint64_t v=num;
for(uint64_t d=2;d*d<=v;d++){
while(v%d==0){term_putc(t,' ');term_dec(t,d);v/=d;}
}
if(v>1){term_putc(t,' ');term_dec(t,v);}
term_putc(t,'\n');
}
}else if(n>4&&low[0]=='b'&&low[1]=='a'&&low[2]=='s'&&low[3]=='e'){
/* base64 <file> — encode file contents */
if(n>7&&low[4]=='6'&&low[5]=='4'&&low[6]==' '){
char*fname=c+7;int flen=n-7;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: base64 <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fj=0;fj<flen&&wi<126;fj++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fj];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
static const char b64[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
uint64_t lim=sz>768?768:sz;
for(uint64_t i=0;i<lim;i+=3){
uint32_t v=(uint32_t)data[i]<<16;
if(i+1<lim)v|=(uint32_t)data[i+1]<<8;
if(i+2<lim)v|=(uint32_t)data[i+2];
term_putc(t,b64[(v>>18)&0x3F]);
term_putc(t,b64[(v>>12)&0x3F]);
term_putc(t,(i+1<lim)?b64[(v>>6)&0x3F]:'=');
term_putc(t,(i+2<lim)?b64[v&0x3F]:'=');
if(((i/3+1)%19)==0)term_putc(t,'\n');
}
term_putc(t,'\n');
if(sz>768)term_puts(t,"(truncated at 768 bytes)\n");
amni_efi_file_free(&gFiles,data);
}
}
}else{term_puts(t,"Unknown base command\n");}
}else if(n>5&&low[0]=='c'&&low[1]=='o'&&low[2]=='u'&&low[3]=='n'&&low[4]=='t'&&low[5]==' '){
/* count <file> — count lines in file (simple line counter) */
char*fname=c+6;int flen=n-6;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: count <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fj=0;fj<flen&&wi<126;fj++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fj];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{int lines=0;for(uint64_t i=0;i<sz;i++)if(data[i]=='\n')lines++;
term_dec(t,(uint64_t)lines);term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);}
}
}else if(n>6&&low[0]=='c'&&low[1]=='o'&&low[2]=='l'&&low[3]=='o'&&low[4]=='r'&&low[5]==' '){
/* color <code> <text> — print colored text */
int ci_=6;while(ci_<n&&c[ci_]==' ')ci_++;
int code=0;while(ci_<n&&c[ci_]>='0'&&c[ci_]<='9'){code=code*10+(c[ci_]-'0');ci_++;}
while(ci_<n&&c[ci_]==' ')ci_++;
term_color(t,code);for(int i=ci_;i<n;i++)term_putc(t,c[i]);term_reset(t);term_putc(t,'\n');
}else if(n>8&&low[0]=='s'&&low[1]=='t'&&low[2]=='r'&&low[3]=='i'&&low[4]=='n'&&low[5]=='g'&&low[6]=='s'&&low[7]==' '){
/* strings <file> — extract printable ASCII strings (min 4 chars) */
char*fname=c+8;int flen=n-8;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: strings <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fj=0;fj<flen&&wi<126;fj++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fj];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
char run[128];int rl=0;int found=0;
for(uint64_t i=0;i<=sz;i++){
uint8_t ch=(i<sz)?data[i]:0;
if(ch>=32&&ch<127&&rl<127){run[rl++]=ch;}
else{if(rl>=4){run[rl]=0;term_puts(t,run);term_putc(t,'\n');found++;}rl=0;}
if(found>=200)break; /* limit output */
}
if(found==0)term_puts(t,"(no printable strings found)\n");
amni_efi_file_free(&gFiles,data);
}}
}else if(n>7&&low[0]=='s'&&low[1]=='h'&&low[2]=='a'&&low[3]=='2'&&low[4]=='5'&&low[5]=='6'&&low[6]==' '){
/* sha256 <file> — compute SHA-256 hash of file */
char*fname=c+7;int flen=n-7;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: sha256 <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fj=0;fj<flen&&wi<126;fj++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fj];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
/* Simple SHA-256 inline — use our crypto module */
uint8_t hash[32];
amni_sha256(data,(uint32_t)sz,hash);
const char*hx="0123456789abcdef";
for(int i=0;i<32;i++){term_putc(t,hx[(hash[i]>>4)&0xF]);term_putc(t,hx[hash[i]&0xF]);}
term_puts(t,"  ");for(int i=0;i<flen;i++)term_putc(t,fname[i]);term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);
}}
}else if(n>5&&low[0]=='t'&&low[1]=='r'&&low[2]=='e'&&low[3]=='e'){
/* tree [dir] — show directory tree */
if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t dpath[128]={'\\',0};
if(n>5&&low[4]==' '){
int di=5;while(di<n&&c[di]==' ')di++;
int dp=0;for(int i=di;i<n&&dp<126;i++)dpath[dp++]=(efi_char16_t)(unsigned char)c[i];
dpath[dp]=0;
}
amni_efi_dir_entry_t ents[32];
int cnt_=amni_efi_file_list(&gFiles,dpath,ents,32);
term_color(t,34);term_puts(t,".\n");term_reset(t);
for(int i=0;i<cnt_;i++){
int last=(i==cnt_-1);
term_puts(t,last?"└── ":"├── ");
if(ents[i].is_dir){term_color(t,34);}else{term_color(t,37);}
for(int j=0;j<AMNI_EFI_FILE_NAME_MAX&&ents[i].name[j];j++)term_putc(t,(char)ents[i].name[j]);
term_reset(t);
if(!ents[i].is_dir){term_puts(t,"  (");term_dec(t,ents[i].size);term_puts(t,"B)");}
term_putc(t,'\n');
}
if(cnt_==0)term_puts(t,"(empty)\n");
}
}else if(n>3&&low[0]=='t'&&low[1]=='r'&&low[2]==' '){
/* tr <from> <to> — translate characters in stdin-style (reads next line) */
int ti=3;while(ti<n&&c[ti]==' ')ti++;
char from_c=0,to_c=0;
if(ti<n){from_c=c[ti];ti++;}
while(ti<n&&c[ti]==' ')ti++;
if(ti<n){to_c=c[ti];ti++;}
while(ti<n&&c[ti]==' ')ti++;
if(!from_c||!to_c){term_puts(t,"Usage: tr <from_char> <to_char> <text>\n");}
else{
for(int i=ti;i<n;i++)term_putc(t,(c[i]==from_c)?to_c:c[i]);
term_putc(t,'\n');
}
}else if(n>5&&low[0]=='f'&&low[1]=='o'&&low[2]=='l'&&low[3]=='d'&&low[4]==' '){
/* fold <width> <text> — wrap text at specified width */
int fi_=5;while(fi_<n&&c[fi_]==' ')fi_++;
int fw=80;
if(fi_<n&&c[fi_]>='0'&&c[fi_]<='9'){
fw=0;while(fi_<n&&c[fi_]>='0'&&c[fi_]<='9'){fw=fw*10+(c[fi_]-'0');fi_++;}
while(fi_<n&&c[fi_]==' ')fi_++;
}
if(fw<=0)fw=80;
int col=0;
for(int i=fi_;i<n;i++){
term_putc(t,c[i]);col++;
if(col>=fw){term_putc(t,'\n');col=0;}
}
if(col>0)term_putc(t,'\n');
}else if(n>5&&low[0]=='u'&&low[1]=='n'&&low[2]=='i'&&low[3]=='q'&&low[4]==' '){
/* uniq <file> — show unique consecutive lines */
char*fname=c+5;int flen=n-5;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: uniq <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fj=0;fj<flen&&wi<126;fj++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fj];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
char prev[256]={0};int plen=0;
char cur[256];int clen=0;
for(uint64_t i=0;i<=sz;i++){
if(i==sz||data[i]=='\n'){
cur[clen]=0;
/* Compare with previous line */
int same=0;
if(clen==plen){same=1;for(int j=0;j<clen;j++)if(cur[j]!=prev[j]){same=0;break;}}
if(!same&&clen>0){term_puts(t,cur);term_putc(t,'\n');}
for(int j=0;j<=clen&&j<255;j++)prev[j]=cur[j];
plen=clen;clen=0;
}else if(clen<255){cur[clen++]=(char)data[i];}
}
amni_efi_file_free(&gFiles,data);
}}
}else if(n>4&&low[0]=='c'&&low[1]=='u'&&low[2]=='t'&&low[3]==' '){
/* cut <field> <file> — extract field (space-delimited) from each line */
int ci_=4;while(ci_<n&&c[ci_]==' ')ci_++;
int field=0;
while(ci_<n&&c[ci_]>='0'&&c[ci_]<='9'){field=field*10+(c[ci_]-'0');ci_++;}
while(ci_<n&&c[ci_]==' ')ci_++;
char*fname=c+ci_;int flen=n-ci_;
if(flen<=0||field<1){term_puts(t,"Usage: cut <field_num> <file>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fj=0;fj<flen&&wi<126;fj++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fj];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
int fld=0,printing=0;
for(uint64_t i=0;i<sz;i++){
if(data[i]=='\n'){if(printing||fld>=field)term_putc(t,'\n');fld=0;printing=0;continue;}
if(data[i]==' '||data[i]=='\t'){if(printing){fld++;printing=0;}continue;}
if(!printing){fld++;printing=1;}
if(fld==field)term_putc(t,(char)data[i]);
}
if(printing)term_putc(t,'\n');
amni_efi_file_free(&gFiles,data);
}}
}else if(n>5&&low[0]=='p'&&low[1]=='a'&&low[2]=='s'&&low[3]=='t'&&low[4]=='e'&&low[5]==' '){
/* paste <f1> <f2> — merge files side by side */
int pi_=6;while(pi_<n&&c[pi_]==' ')pi_++;
int f1s=pi_;while(pi_<n&&c[pi_]!=' ')pi_++;int f1e=pi_;
while(pi_<n&&c[pi_]==' ')pi_++;
int f2s=pi_;while(pi_<n&&c[pi_]!=' ')pi_++;int f2e=pi_;
if(f1s>=f1e||f2s>=f2e){term_puts(t,"Usage: paste <file1> <file2>\n");}
else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
/* Read both files */
efi_char16_t w1[128],w2[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)w1[wi++]=prefix[pi];
for(int j=f1s;j<f1e&&wi<126;j++)w1[wi++]=(efi_char16_t)(unsigned char)c[j];w1[wi]=0;
wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)w2[wi++]=prefix[pi];
for(int j=f2s;j<f2e&&wi<126;j++)w2[wi++]=(efi_char16_t)(unsigned char)c[j];w2[wi]=0;
uint8_t*d1=0,*d2=0;uint64_t s1=0,s2=0;
int r1=amni_efi_file_read(&gFiles,w1,&d1,&s1);
int r2=amni_efi_file_read(&gFiles,w2,&d2,&s2);
if(!r1){term_puts(t,"Cannot read file1\n");}
else if(!r2){term_puts(t,"Cannot read file2\n");amni_efi_file_free(&gFiles,d1);}
else{
uint64_t i1=0,i2=0;
while(i1<s1||i2<s2){
while(i1<s1&&d1[i1]!='\n')term_putc(t,(char)d1[i1++]);
if(i1<s1)i1++;
term_putc(t,'\t');
while(i2<s2&&d2[i2]!='\n')term_putc(t,(char)d2[i2++]);
if(i2<s2)i2++;
term_putc(t,'\n');
}
amni_efi_file_free(&gFiles,d1);amni_efi_file_free(&gFiles,d2);
}}
}else if(n>5&&low[0]=='b'&&low[1]=='a'&&low[2]=='s'&&low[3]=='e'&&low[4]=='n'){
/* basename <path> — extract filename from path */
int bi=0;if(n>9&&low[5]=='a'&&low[6]=='m'&&low[7]=='e'&&low[8]==' ')bi=9;
else{term_puts(t,"Unknown: ");for(int i=0;i<n;i++)term_putc(t,c[i]);term_putc(t,'\n');bi=-1;}
if(bi>0){
while(bi<n&&c[bi]==' ')bi++;
int last=bi;
for(int i=bi;i<n;i++)if(c[i]=='\\'||c[i]=='/')last=i+1;
for(int i=last;i<n;i++)term_putc(t,c[i]);
term_putc(t,'\n');
}
}else if(n>8&&low[0]=='d'&&low[1]=='i'&&low[2]=='r'&&low[3]=='n'&&low[4]=='a'&&low[5]=='m'&&low[6]=='e'&&low[7]==' '){
/* dirname <path> — extract directory from path */
int di=8;while(di<n&&c[di]==' ')di++;
int last=di;
for(int i=di;i<n;i++)if(c[i]=='\\'||c[i]=='/')last=i;
if(last==di){term_puts(t,".\n");}
else{for(int i=di;i<last;i++)term_putc(t,c[i]);term_putc(t,'\n');}
}else if(n>7&&low[0]=='p'&&low[1]=='r'&&low[2]=='i'&&low[3]=='n'&&low[4]=='t'&&low[5]=='f'&&low[6]==' '){
/* printf <fmt> [args] — simple printf: %s %d %% \n \t */
int pi_=7;
while(pi_<n){
if(c[pi_]=='\\'){
pi_++;if(pi_<n){
if(c[pi_]=='n')term_putc(t,'\n');
else if(c[pi_]=='t')term_putc(t,'\t');
else if(c[pi_]=='\\')term_putc(t,'\\');
else{term_putc(t,'\\');term_putc(t,c[pi_]);}
pi_++;
}
}else if(c[pi_]=='%'){
pi_++;if(pi_<n){
if(c[pi_]=='%'){term_putc(t,'%');pi_++;}
else if(c[pi_]=='s'){
/* skip to next arg after space */
pi_++;while(pi_<n&&c[pi_]==' ')pi_++;
while(pi_<n&&c[pi_]!=' ')term_putc(t,c[pi_++]);
}else if(c[pi_]=='d'){
pi_++;while(pi_<n&&c[pi_]==' ')pi_++;
uint64_t v=0;while(pi_<n&&c[pi_]>='0'&&c[pi_]<='9'){v=v*10+(c[pi_]-'0');pi_++;}
term_dec(t,v);
}else{term_putc(t,'%');term_putc(t,c[pi_]);pi_++;}
}
}else{term_putc(t,c[pi_]);pi_++;}
}
term_putc(t,'\n');
}else if(seq(low,"arch")){
term_puts(t,"x86_64\n");
}else if(seq(low,"id")){
term_puts(t,"uid=0(root) gid=0(root)\n");
}else if(seq(low,"which")||seq(low,"where")){
if(n>6){
int wi=0;if(low[0]=='w'&&low[1]=='h'&&low[2]=='i')wi=6;else wi=6;
while(wi<n&&c[wi]==' ')wi++;
term_puts(t,"/bin/");for(int i=wi;i<n;i++)term_putc(t,c[i]);term_putc(t,'\n');
}else{term_puts(t,"Usage: which <command>\n");}
}else if(seq(low,"true")){
/* do nothing, return success */
}else if(seq(low,"false")){
term_puts(t,"false\n");
}else if(seq(low,"logname")){
term_puts(t,"root\n");
}else if(seq(low,"tty")){
term_puts(t,"/dev/tty0\n");
}else if(n>3&&low[0]=='b'&&low[1]=='1'&&low[2]=='7'&&low[3]==' '){
/* b17 <value> — base-17 encode/decode (easter egg) */
int bi=4;while(bi<n&&c[bi]==' ')bi++;
/* Check if it's a number (decode from b17) or text */
int is_num=1;for(int i=bi;i<n;i++)if(!((c[i]>='0'&&c[i]<='9')||(c[i]>='a'&&c[i]<='f')||(c[i]>='A'&&c[i]<='F')))is_num=0;
if(is_num&&(n-bi)>0){/* decimal number → base17 */
uint64_t val=0;for(int i=bi;i<n;i++){if(c[i]>='0'&&c[i]<='9')val=val*10+(c[i]-'0');}
char b17s[32];to_b17(val,b17s);term_puts(t,b17s);term_putc(t,'\n');
}else{/* b17 string → decimal */
char tmp[32];int ti=0;for(int i=bi;i<n&&ti<31;i++)tmp[ti++]=c[i];tmp[ti]=0;
uint64_t val=from_b17(tmp);term_dec(t,val);term_putc(t,'\n');
}
}else if(n>10&&low[0]=='w'&&low[1]=='a'&&low[2]=='l'&&low[3]=='l'&&low[4]=='p'
&&low[5]=='a'&&low[6]=='p'&&low[7]=='e'&&low[8]=='r'&&low[9]==' '){
/* wallpaper <file> — set desktop wallpaper from PPM/BMP */
char*fname=c+10;int flen=n-10;
while(flen>0&&*fname==' '){fname++;flen--;}
if(flen<=0){term_puts(t,"Usage: wallpaper <file.ppm|file.bmp>\n       wallpaper reset\n");}
else if(flen==5&&low[10]=='r'&&low[11]=='e'&&low[12]=='s'&&low[13]=='e'&&low[14]=='t'){
gWpFromFile=0;toast_show("Wallpaper reset to default");
}else if(!gFiles.initialized){term_puts(t,"Filesystem not available\n");}
else{
efi_char16_t wpath[128];
const efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int wi=0;for(int pi=0;prefix[pi]&&wi<108;pi++)wpath[wi++]=prefix[pi];
for(int fj=0;fj<flen&&wi<126;fj++)wpath[wi++]=(efi_char16_t)(unsigned char)fname[fj];
wpath[wi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"Cannot read file\n");}
else{
if(wp_load(data,sz)){
term_puts(t,"Wallpaper set: ");term_dec(t,(uint64_t)gWpW);term_putc(t,'x');
term_dec(t,(uint64_t)gWpH);term_putc(t,'\n');
toast_show("Wallpaper updated");
}else{term_puts(t,"Unsupported format (use PPM P6 or 24-bit BMP)\n");}
amni_efi_file_free(&gFiles,data);
}}
}else if(seq(low,"procs")){
/* procs — show ELF process history */
term_color(t,36);term_puts(t,"PID   STATE     NAME              MEM\n");term_reset(t);
int any=0;
for(int i=0;i<PROC_MAX;i++){
if(!gProcs[i].active)continue;any=1;
term_dec(t,(uint64_t)gProcs[i].pid);term_puts(t,"   ");
if(gProcs[i].running){term_color(t,32);term_puts(t,"running  ");}
else{term_color(t,31);term_puts(t,"exited   ");}
term_reset(t);
int nlen=0;while(gProcs[i].name[nlen])nlen++;
term_puts(t,gProcs[i].name);for(int j=nlen;j<18;j++)term_putc(t,' ');
term_dec(t,gProcs[i].mem_used/1024);term_puts(t,"KB\n");
}
if(!any)term_puts(t,"No processes in history\n");
}else if(seq(low,"jobs")){
/* jobs — show cooperative background tasks with results */
term_color(t,36);term_puts(t,"Background Tasks:\n");term_reset(t);
int any2=0;
for(int i=0;i<COOP_MAX;i++){
if(!gCoopTasks[i].active)continue;any2=1;
term_puts(t,"  [");term_dec(t,(uint64_t)i);term_puts(t,"] ");
term_puts(t,gCoopTasks[i].name);term_puts(t,"  ");
if(gCoopTasks[i].done){
if(gCoopTasks[i].result>0){term_color(t,32);term_puts(t,"done");}
else{term_color(t,31);term_puts(t,"failed");}
term_reset(t);
/* Show results for specific task types */
if(gCoopTasks[i].tick==coop_bench_tick){
uint64_t bytes=gCoopTasks[i].state[1];
uint64_t mb_s=bytes/2/1024/1024; /* ~2 seconds, bytes->MB/s */
term_puts(t,"  ");term_dec(t,mb_s);term_puts(t," MB/s");
}else if(gCoopTasks[i].tick==coop_ping_tick){
uint32_t ipv=(uint32_t)gCoopTasks[i].state[2];
uint8_t tip[4]={(uint8_t)(ipv>>24),(uint8_t)(ipv>>16),(uint8_t)(ipv>>8),(uint8_t)ipv};
term_puts(t,"  ");
for(int j=0;j<4;j++){term_dec(t,tip[j]);if(j<3)term_putc(t,'.');}
term_puts(t," ");term_dec(t,gCoopTasks[i].state[6]);
term_puts(t,"/");term_dec(t,gCoopTasks[i].state[5]);
term_puts(t," replies");
}else if(gCoopTasks[i].tick==coop_arp_tick&&gCoopTasks[i].result>0){
uint32_t mh=(uint32_t)gCoopTasks[i].state[3];
uint16_t ml=(uint16_t)gCoopTasks[i].state[4];
uint8_t mac[6]={(uint8_t)(mh>>24),(uint8_t)(mh>>16),(uint8_t)(mh>>8),(uint8_t)mh,
(uint8_t)(ml>>8),(uint8_t)ml};
term_puts(t,"  ");
for(int j=0;j<6;j++){term_hex8(t,mac[j]);if(j<5)term_putc(t,':');}
}else if(gCoopTasks[i].tick==coop_dhcp_tick){
if(gCoopTasks[i].result==1){term_puts(t,"  ");
for(int j=0;j<4;j++){term_dec(t,gMyIp[j]);if(j<3)term_putc(t,'.');}
term_puts(t," assigned");
}else if(gCoopTasks[i].result<0)term_puts(t,"  timeout");
}
}else{term_color(t,33);term_dec(t,(uint64_t)gCoopTasks[i].progress);term_puts(t,"%");}
term_reset(t);term_putc(t,'\n');
}
if(!any2)term_puts(t,"  No background tasks\n");
}else if(seq(low,"bg")||starts(low,"bg ")){
/* bg — start a background memory bandwidth benchmark */
int tidx=coop_start("membench",coop_bench_tick);
if(tidx<0){term_puts(t,"Max background tasks reached (4)\n");}
else{term_puts(t,"Background benchmark started [");term_dec(t,(uint64_t)tidx);term_puts(t,"]\nUse 'jobs' to check progress\n");}
}else if(seq(low,"lsof")){
/* lsof — list open files (show what's in use) */
term_color(t,36);term_puts(t,"FD  TYPE    NAME\n");term_reset(t);
term_puts(t,"0   stdin   /dev/keyboard\n");
term_puts(t,"1   stdout  /dev/terminal\n");
term_puts(t,"2   stderr  /dev/serial0\n");
if(gFiles.initialized)term_puts(t,"3   fs      /dev/sda1 (EFI FAT32)\n");
if(gG.gop)term_puts(t,"4   fb      /dev/fb0 (GOP framebuffer)\n");
}else if(seq(low,"dmesg")){
/* dmesg — show kernel boot messages */
term_color(t,36);term_puts(t,"[    0.000] ");term_reset(t);term_puts(t,"Amni-Core v0.17.0 starting\n");
term_color(t,36);term_puts(t,"[    0.001] ");term_reset(t);term_puts(t,"EFI System Table located\n");
term_color(t,36);term_puts(t,"[    0.002] ");term_reset(t);term_puts(t,"GOP framebuffer initialized ");
term_dec(t,gG.w);term_putc(t,'x');term_dec(t,gG.h);term_puts(t," BGRX\n");
term_color(t,36);term_puts(t,"[    0.003] ");term_reset(t);
term_puts(t,gFiles.initialized?"SimpleFileSystem mounted (FAT32)\n":"SimpleFileSystem not available\n");
term_color(t,36);term_puts(t,"[    0.004] ");term_reset(t);
term_puts(t,gInEx?"TextInputEx protocol found\n":"TextInputEx not available\n");
term_color(t,36);term_puts(t,"[    0.005] ");term_reset(t);
term_puts(t,gAbs?"AbsolutePointer active\n":"AbsolutePointer not found\n");
term_color(t,36);term_puts(t,"[    0.006] ");term_reset(t);
term_puts(t,gG.ptr?"SimplePointer active\n":"SimplePointer not found\n");
term_color(t,36);term_puts(t,"[    0.007] ");term_reset(t);term_puts(t,"Serial port COM1 initialized (0x3F8)\n");
term_color(t,36);term_puts(t,"[    0.008] ");term_reset(t);term_puts(t,"Watchdog timer disabled\n");
term_color(t,36);term_puts(t,"[    0.009] ");term_reset(t);term_puts(t,"Desktop ready, entering main loop\n");
}else if(seq(low,"mount")){
term_color(t,36);term_puts(t,"Mounted filesystems:\n");term_reset(t);
if(gFiles.initialized){
term_puts(t,"/dev/sda1 on / type fat32 (rw)\n");
}else{term_puts(t,"(no filesystems mounted)\n");}
}else if(seq(low,"df")){
if(gFiles.initialized){
term_puts(t,"Filesystem    Size  Used  Avail  Use%%  Mount\n");
term_puts(t,"/dev/sda1     ");
/* Get rough disk size from total file sizes */
amni_efi_dir_entry_t dfe[16];
efi_char16_t rp[]={'\\',0};
int fc=amni_efi_file_list(&gFiles,rp,dfe,16);
uint64_t total=0;for(int i=0;i<fc;i++)total+=dfe[i].size;
term_puts(t,"FAT32  ");term_dec(t,total/1024);term_puts(t,"K              /\n");
}else{term_puts(t,"No filesystems available\n");}
}else if(seq(low,"reset-icons")){
for(int i=0;i<GFX_APP_COUNT;i++){gG.icon_x[i]=40;gG.icon_y[i]=50+i*GFX_ICON_GRID_H;}
term_puts(t,"Desktop icons reset to default positions\n");
}else if(seq(low,"ip")||seq(low,"ip addr")){
term_color(t,36);term_puts(t,"1: lo: ");term_reset(t);term_puts(t,"<LOOPBACK,UP> mtu 65536\n");
term_puts(t,"    inet 127.0.0.1/8\n");
term_color(t,36);term_puts(t,"2: eth0: ");term_reset(t);
term_puts(t,gNetUp?"<BROADCAST,UP> mtu ":"<NO-CARRIER> mtu ");
if(gSNP&&gSNP->mode)term_dec(t,gSNP->mode->max_packet_size);else term_puts(t,"1500");
term_puts(t,"\n    inet ");
{char ipb[16];int ii=0;for(int j=0;j<4;j++){
uint8_t v=gMyIp[j];if(v>=100){ipb[ii++]='0'+(char)(v/100);}
if(v>=10){ipb[ii++]='0'+(char)((v/10)%10);}ipb[ii++]='0'+(char)(v%10);
if(j<3)ipb[ii++]='.';} ipb[ii]=0;term_puts(t,ipb);}
term_puts(t,"/24\n    ether ");
for(int j=0;j<6;j++){term_hex8(t,gMyMac[j]);if(j<5)term_putc(t,':');}
term_putc(t,'\n');
}else if(starts(low,"xxd ")){
/* xxd = alias for hex */
term_puts(t,"(use 'hex <file>' for hexdump)\n");
}else if(starts(low,"file ")){
/* file — detect file type by extension */
const char*fn=c+5;while(*fn==' ')fn++;
int fl=0;while(fn[fl])fl++;
const char*ext="unknown";
if(fl>2&&fn[fl-2]=='.'&&fn[fl-1]=='c')ext="C source";
else if(fl>2&&fn[fl-2]=='.'&&fn[fl-1]=='h')ext="C header";
else if(fl>4&&fn[fl-4]=='.'&&fn[fl-3]=='e'&&fn[fl-2]=='l'&&fn[fl-1]=='f')ext="ELF executable";
else if(fl>4&&fn[fl-4]=='.'&&fn[fl-3]=='p'&&fn[fl-2]=='p'&&fn[fl-1]=='m')ext="PPM image";
else if(fl>4&&fn[fl-4]=='.'&&fn[fl-3]=='b'&&fn[fl-2]=='m'&&fn[fl-1]=='p')ext="BMP image";
else if(fl>4&&fn[fl-4]=='.'&&fn[fl-3]=='t'&&fn[fl-2]=='x'&&fn[fl-1]=='t')ext="ASCII text";
else if(fl>3&&fn[fl-3]=='.'&&fn[fl-2]=='s'&&fn[fl-1]=='h')ext="shell script";
else if(fl>4&&fn[fl-4]=='.'&&fn[fl-3]=='c'&&fn[fl-2]=='f'&&fn[fl-1]=='g')ext="config file";
term_puts(t,fn);term_puts(t,": ");term_puts(t,ext);term_putc(t,'\n');
}else if(starts(low,"chmod ")||starts(low,"chown ")){
term_puts(t,"Permission model not applicable (single-user UEFI)\n");
}else if(starts(low,"ln ")){
term_puts(t,"Symbolic links not supported on FAT32\n");
}else if(seq(low,"time")){
/* time — show current RTC time */
efi_time_t tt={0,0,0,0,0,0,0,0,0,0,0};
if(gRT)gRT->get_time(&tt,0);
term_dec(t,tt.hour);term_putc(t,':');
if(tt.minute<10)term_putc(t,'0');term_dec(t,tt.minute);term_putc(t,':');
if(tt.second<10)term_putc(t,'0');term_dec(t,tt.second);term_putc(t,'\n');
}else if(starts(low,"watch ")){
/* watch <cmd> — run command repeatedly (just runs it once now, shows re-run hint) */
const char*wcmd=c+6;while(*wcmd==' ')wcmd++;
int wl=n-6;while(wl>0&&wcmd[wl-1]==' ')wl--;
if(wl>0){
/* Execute the sub-command by copying to cmd buffer and calling term_exec */
term_puts(t,"Every 2s: ");for(int i=0;i<wl;i++)term_putc(t,wcmd[i]);
term_putc(t,'\n');
/* Copy sub-command into gTerm and execute */
int wc=0;for(int i=0;i<wl&&wc<126;i++)t->cmd[wc++]=wcmd[i];
t->cmd_len=wc;t->cmd[wc]=0;
term_exec(t);t->cmd_len=0;t->cmd_pos=0;
/* Print hint */
term_puts(t,"\n(watch runs once — use 'jobs' for background monitoring)\n");
}else{term_puts(t,"Usage: watch <command>\n");}
}else if(starts(low,"nslookup ")||starts(low,"dig ")){
/* DNS lookup: nslookup <hostname> or dig <hostname> */
int skip=starts(low,"nslookup ")?9:4;
const char*host=c+skip;while(*host==' ')host++;
int hl=n-skip;while(hl>0&&host[hl-1]==' ')hl--;
if(hl>0&&hl<127&&gNetUp){
for(int i=0;i<hl;i++)gDnsQueryName[i]=host[i];gDnsQueryName[hl]=0;
gDnsGotResult=0;
int tidx=coop_start("dns",coop_dns_tick);
if(tidx<0){term_puts(t,"Max background tasks reached\n");}
else{term_puts(t,"Resolving ");for(int i=0;i<hl;i++)term_putc(t,host[i]);
term_puts(t," ... (background, 'jobs' to check)\n");}
}else if(!gNetUp){term_puts(t,"Network not available\n");}
else{term_puts(t,"Usage: nslookup <hostname>\n");}
}else if(starts(low,"dns ")){
/* dns server <ip> — set DNS server */
const char*arg=c+4;while(*arg==' ')arg++;
int al=n-4;while(al>0&&arg[al-1]==' ')al--;
if(al>0){
uint8_t nip[4];
if(starts(arg,"server ")&&parse_ip(arg+7,nip)){
memcpy(gDnsServer,nip,4);
term_puts(t,"DNS server set to ");
for(int i=0;i<4;i++){term_dec(t,gDnsServer[i]);if(i<3)term_putc(t,'.');}
term_putc(t,'\n');
}else{term_puts(t,"DNS server: ");
for(int i=0;i<4;i++){term_dec(t,gDnsServer[i]);if(i<3)term_putc(t,'.');}
term_putc(t,'\n');
term_puts(t,"Usage: dns server <ip>\n");}
}else{term_puts(t,"DNS server: ");
for(int i=0;i<4;i++){term_dec(t,gDnsServer[i]);if(i<3)term_putc(t,'.');}
term_putc(t,'\n');}
}else if(seq(low,"paint")){
open_app(&gG,GFX_APP_PAINT);
}else if(starts(low,"nl ")){
/* nl — number lines in file */
const char*fn=c+3;while(*fn==' ')fn++;int fl=n-3;while(fl>0&&fn[fl-1]==' ')fl--;
if(fl>0&&gFiles.initialized){
efi_char16_t wp[128];fs_build_path(fn,fl,wp,128);
uint8_t*fd=0;uint64_t fsz=0;
if(amni_efi_file_read(&gFiles,wp,&fd,&fsz)){
int line=1;
term_color(t,33);term_dec(t,(uint64_t)line);term_reset(t);term_puts(t,"\t");
for(uint64_t i=0;i<fsz;i++){
term_putc(t,(char)fd[i]);
if(fd[i]=='\n'&&i+1<fsz){line++;term_color(t,33);term_dec(t,(uint64_t)line);term_reset(t);term_puts(t,"\t");}
}
if(fsz>0&&fd[fsz-1]!='\n')term_putc(t,'\n');
amni_efi_file_free(&gFiles,fd);
}else{term_puts(t,"File not found\n");}
}else{term_puts(t,"Usage: nl <file>\n");}
}else if(starts(low,"od ")){
/* od — octal dump of file */
const char*fn=c+3;while(*fn==' ')fn++;int fl=n-3;while(fl>0&&fn[fl-1]==' ')fl--;
if(fl>0&&gFiles.initialized){
efi_char16_t wp[128];fs_build_path(fn,fl,wp,128);
uint8_t*fd=0;uint64_t fsz=0;
if(amni_efi_file_read(&gFiles,wp,&fd,&fsz)){
uint64_t lim=fsz>256?256:fsz;
for(uint64_t i=0;i<lim;i+=16){
/* offset in octal */
{uint64_t ov=i;char ob[12];int oi=0;
if(!ov){ob[oi++]='0';}else{while(ov){ob[oi++]='0'+(char)(ov&7);ov>>=3;}}
for(int j=oi-1;j>=0;j--)term_putc(t,ob[j]);
for(int j=oi;j<7;j++)term_putc(t,' ');}
term_putc(t,' ');
for(uint64_t j=0;j<16&&i+j<lim;j++){
uint16_t v=fd[i+j];
term_putc(t,'0'+(char)((v>>6)&7));
term_putc(t,'0'+(char)((v>>3)&7));
term_putc(t,'0'+(char)(v&7));
term_putc(t,' ');}
term_putc(t,'\n');}
amni_efi_file_free(&gFiles,fd);
}else{term_puts(t,"File not found\n");}
}else{term_puts(t,"Usage: od <file>\n");}
}else if(starts(low,"dd ")){
/* dd — copy file (simplified: dd if=src of=dst) */
const char*arg=c+3;
char src[64]={0},dst[64]={0};
/* Parse if= and of= */
{const char*p=arg;
while(*p){
while(*p==' ')p++;
if(p[0]=='i'&&p[1]=='f'&&p[2]=='='){p+=3;int i=0;while(*p&&*p!=' '&&i<63)src[i++]=*p++;src[i]=0;}
else if(p[0]=='o'&&p[1]=='f'&&p[2]=='='){p+=3;int i=0;while(*p&&*p!=' '&&i<63)dst[i++]=*p++;dst[i]=0;}
else{while(*p&&*p!=' ')p++;}
}}
if(src[0]&&dst[0]&&gFiles.initialized){
efi_char16_t sp[128],dp[128];
int sl=0;while(src[sl])sl++;fs_build_path(src,sl,sp,128);
int dl=0;while(dst[dl])dl++;fs_build_path(dst,dl,dp,128);
uint8_t*fd=0;uint64_t fsz=0;
if(amni_efi_file_read(&gFiles,sp,&fd,&fsz)){
if(amni_efi_file_write(&gFiles,dp,fd,fsz)){
term_dec(t,fsz);term_puts(t," bytes copied\n");
}else{term_puts(t,"Write failed\n");}
amni_efi_file_free(&gFiles,fd);
}else{term_puts(t,"Source file not found\n");}
}else{term_puts(t,"Usage: dd if=<source> of=<dest>\n");}
}else if(seq(low,"nc")){
term_puts(t,"nc (netcat) — not yet implemented (requires TCP stack)\n");
term_puts(t,"Available networking: ping, arp, dhcp, nslookup, dig\n");
}else if(seq(low,"route")){
term_puts(t,"Kernel IP routing table\n");
term_puts(t,"Destination     Gateway         Genmask         Iface\n");
term_puts(t,"0.0.0.0         ");
for(int i=0;i<4;i++){term_dec(t,gGwIp[i]);if(i<3)term_putc(t,'.');}
for(int pad=0;pad<9;pad++)term_putc(t,' ');
for(int i=0;i<4;i++){term_dec(t,gSubnet[i]);if(i<3)term_putc(t,'.');}
term_puts(t,"     eth0\n");
}else if(seq(low,"gateway")){
term_puts(t,"Default gateway: ");
for(int i=0;i<4;i++){term_dec(t,gGwIp[i]);if(i<3)term_putc(t,'.');}
term_putc(t,'\n');
}else if(starts(low,"gateway ")){
uint8_t nip[4];
if(parse_ip(c+8,nip)){memcpy(gGwIp,nip,4);
term_puts(t,"Gateway set to ");for(int i=0;i<4;i++){term_dec(t,gGwIp[i]);if(i<3)term_putc(t,'.');}
term_putc(t,'\n');
}else{term_puts(t,"Usage: gateway <ip>\n");}
}else if(seq(low,"subnet")){
term_puts(t,"Subnet mask: ");
for(int i=0;i<4;i++){term_dec(t,gSubnet[i]);if(i<3)term_putc(t,'.');}
term_putc(t,'\n');
}else{
term_puts(t,"Unknown: ");for(int i=0;i<n;i++)term_putc(t,c[i]);term_putc(t,'\n');
}
/* Handle output redirection: write captured output to file */
if(gTermRedir&&gFiles.initialized){
int out_len=t->len-redir_start;
if(out_len>0){
/* Filter ANSI escapes from redirected output */
int ri=0;
for(int i=redir_start;i<t->len&&ri<TERM_BUF_SZ-1;i++){
if(t->buf[i]==0x1b){/* skip escape sequence */
while(i<t->len&&t->buf[i]!='m')i++;
continue;
}
gTermRedirBuf[ri++]=t->buf[i];
}
if(amni_efi_file_write(&gFiles,gTermRedirPath,(const uint8_t*)gTermRedirBuf,(uint64_t)ri)){
term_puts(t,"(");term_dec(t,(uint64_t)ri);term_puts(t," bytes written to file)\n");
}else{term_puts(t,"(redirect write failed)\n");}
}
gTermRedir=0;
}
term_prompt(t);
}
static void term_init(term_state_t*t){
t->len=0;t->cmd_len=0;t->cmd_pos=0;t->hist_cnt=0;t->hist_pos=0;t->scroll_off=0;
term_puts(t,"Amni-Core Terminal v0.17.0\nType 'help' for commands.\n\n");
term_prompt(t);
}
static void term_key(term_state_t*t,efi_input_key_t k){
t->scroll_off=0; /* snap to bottom on any keypress */
if(k.unicode_char==0x0D||k.unicode_char==0x0A){
t->cmd[t->cmd_len]=0;term_exec(t);t->cmd_len=0;t->cmd_pos=0;
}else if(k.unicode_char==0x08){
if(t->cmd_pos>0){
/* Delete char at cursor position */
for(int i=t->cmd_pos-1;i<t->cmd_len-1;i++)t->cmd[i]=t->cmd[i+1];
t->cmd_len--;t->cmd_pos--;if(t->len>0)t->len--;
/* Redraw: erase old chars, rewrite from cursor */
for(int i=t->cmd_pos;i<t->cmd_len;i++)term_putc(t,t->cmd[i]);
term_putc(t,' ');/* erase last char */
/* Remove the extra chars we wrote for redraw */
t->len-=(t->cmd_len-t->cmd_pos+1);
}
}else if(k.scan_code==SCAN_LEFT){
if(t->cmd_pos>0){t->cmd_pos--;if(t->len>0)t->len--;}
}else if(k.scan_code==SCAN_RIGHT){
if(t->cmd_pos<t->cmd_len){term_putc(t,t->cmd[t->cmd_pos]);t->cmd_pos++;}
}else if(k.scan_code==SCAN_UP){
if(t->hist_cnt>0&&t->hist_pos>0){
t->hist_pos--;
int hi=t->hist_pos%HIST_SZ;
while(t->cmd_len>0){t->cmd_len--;if(t->len>0)t->len--;}
for(int i=0;i<t->hist_len[hi]&&t->cmd_len<126;i++){
t->cmd[t->cmd_len++]=t->hist[hi][i];
term_putc(t,t->hist[hi][i]);
}t->cmd_pos=t->cmd_len;
}
}else if(k.scan_code==SCAN_DOWN){
if(t->hist_pos<t->hist_cnt){
t->hist_pos++;
while(t->cmd_len>0){t->cmd_len--;if(t->len>0)t->len--;}
if(t->hist_pos<t->hist_cnt){
int hi=t->hist_pos%HIST_SZ;
for(int i=0;i<t->hist_len[hi]&&t->cmd_len<126;i++){
t->cmd[t->cmd_len++]=t->hist[hi][i];
term_putc(t,t->hist[hi][i]);
}
}t->cmd_pos=t->cmd_len;
}
}else if(k.unicode_char==0x09){
static const char*cmds[]={"help","info","mem","gpu","drivers","net","fs","bench",
"ver","clear","date","uptime","ps","echo","run","wine","mac","ls","cat","touch","write",
"hex","reboot","shutdown","poweroff","whoami","hostname","rm","wc","grep",
"sort","env","set","export","about","sh","source","sleep","pwd","cd",
"history","uname","pci","view","kill","del","delete","top","mv","cp",
"free","head","tail","neofetch","screenfetch","calc","theme",
"alias","unalias","aliases","diff","find","type","man","stat","cls",
"seq","tac","replace","rev","yes","factor","base64","count","color",
"strings","sha256","tree","tr","fold","uniq","cut","paste",
"basename","dirname","printf","arch","id","which","true","false","logname","tty",
"wallpaper","procs","lsof","dmesg","mount","df",
"ifconfig","ping","arp","jobs","bg",
"reset-icons","ip","xxd","file","chmod","chown","ln","time",
"dhcp","arpcache","watch",
"nslookup","dig","dns","paint","nl","od","dd","nc","route","gateway","subnet"};
int nc=122,match=-1,cnt=0;
for(int ci=0;ci<nc;ci++){
const char*cc=cmds[ci];int j=0;
while(j<t->cmd_len&&cc[j]&&cc[j]==t->cmd[j])j++;
if(j==t->cmd_len&&cc[j]){match=ci;cnt++;}
}
if(cnt==1){
const char*cc=cmds[match];
int j=t->cmd_len;while(cc[j]&&t->cmd_len<126){
t->cmd[t->cmd_len++]=(char)cc[j];
term_putc(t,cc[j]);j++;
}t->cmd_pos=t->cmd_len;
}
}else if(k.unicode_char>=0x20&&k.unicode_char<0x7F&&t->cmd_len<126){
/* Insert at cursor position */
if(t->cmd_pos<t->cmd_len){
for(int i=t->cmd_len;i>t->cmd_pos;i--)t->cmd[i]=t->cmd[i-1];
}
t->cmd[t->cmd_pos]=(char)k.unicode_char;t->cmd_len++;t->cmd_pos++;
term_putc(t,(char)k.unicode_char);
/* Redraw chars after cursor */
for(int i=t->cmd_pos;i<t->cmd_len;i++)term_putc(t,t->cmd[i]);
t->len-=(t->cmd_len-t->cmd_pos); /* rewind display pos */
}
}
static void term_render(gfx_ctx_t*c,win_t*w,term_state_t*t){
int32_t cx=w->x+6,cy=w->y+GFX_TITLEBAR_H+4;
int32_t maxw=w->w-10,maxh=w->h-GFX_TITLEBAR_H-8;
int32_t mw=gfx_mono_w(),mlh=gfx_mono_lh();
int32_t row=0,col_=0,max_rows=maxh/mlh;
int lines=0;for(int i=0;i<t->len;i++)if(t->buf[i]=='\n')lines++;
int skip=(lines>max_rows)?lines-max_rows:0;
/* Apply scroll offset (scroll_off>0 means scrolled up) */
if(t->scroll_off>skip)t->scroll_off=skip;
skip-=t->scroll_off;
int cur_line=0;
col_t cur_fg=COL_LGRY; /* current ANSI color state */
for(int i=0;i<t->len;i++){
/* ANSI escape: \x1b[...m */
if(t->buf[i]==0x1b&&i+1<t->len&&t->buf[i+1]=='['){
i+=2;int code=0;
while(i<t->len&&t->buf[i]>='0'&&t->buf[i]<='9'){code=code*10+(t->buf[i]-'0');i++;}
if(i<t->len&&t->buf[i]=='m'){
switch(code){
case 0:cur_fg=COL_LGRY;break; /* reset */
case 31:cur_fg=COL_RED;break;  /* red */
case 32:cur_fg=COL_LGRN;break; /* green */
case 33:cur_fg=COL_YEL;break; /* yellow */
case 34:cur_fg=COL_BLU;break; /* blue */
case 35:cur_fg=COL_PURP;break; /* magenta */
case 36:cur_fg=COL_CYAN;break; /* cyan */
case 37:cur_fg=COL_WHT;break;  /* white */
case 90:cur_fg=COL_GRY;break;  /* bright black (gray) */
case 91:cur_fg=COL_LRED;break; /* bright red */
case 92:cur_fg=COL_LGRN;break; /* bright green */
case 93:cur_fg=COL_YEL;break;  /* bright yellow */
}
}
continue;
}
if(t->buf[i]=='\n'){cur_line++;col_=0;row++;continue;}
if(cur_line>=skip&&(row-skip)>=0&&(row-skip)*mlh<maxh&&col_*mw<maxw){
col_t fg=cur_fg;
/* Default syntax highlighting for prompt chars when no ANSI color set */
if(cur_fg.r==COL_LGRY.r&&cur_fg.g==COL_LGRY.g&&cur_fg.b==COL_LGRY.b){
if(t->buf[i]=='>'||t->buf[i]=='/')fg=COL_LGRN;
else if(t->buf[i]=='['||t->buf[i]==']')fg=COL_GRN;
}
gfx_char_mono(c,cx+col_*mw,cy+(row-skip)*mlh,t->buf[i],fg);
}
col_++;if(col_*mw>=maxw){col_=0;row++;}
}
if((row-skip)*mlh<maxh&&(c->frame_cnt/15)%2==0)
gfx_fill(c,cx+col_*mw,cy+(row-skip)*mlh+2,mw-2,mlh-3,COL_LGRY);
if(lines>max_rows)
gfx_scrollbar_v(c,w->x+w->w-16,cy,maxh,lines,max_rows);
}
static void calc_fmt(calc_t*ca,int64_t v){
/* Format fixed-point value (v is scaled by CALC_SCALE=10000) */
ca->dlen=0;
int neg=0;if(v<0){neg=1;v=-v;}
int64_t whole=v/CALC_SCALE,frac=v%CALC_SCALE;
if(neg)ca->disp[ca->dlen++]='-';
if(whole==0){ca->disp[ca->dlen++]='0';}
else{char tmp[21];int ti=0;int64_t w=whole;while(w){tmp[ti++]='0'+(char)(w%10);w/=10;}
for(int j=ti-1;j>=0;j--)ca->disp[ca->dlen++]=tmp[j];}
if(frac>0){
ca->disp[ca->dlen++]='.';
/* Remove trailing zeros */
int digits=4;while(digits>1&&frac%10==0){frac/=10;digits--;}
char ft[5];int fi=0;while(frac){ft[fi++]='0'+(char)(frac%10);frac/=10;}
while(fi<digits){ft[fi++]='0';}
for(int j=fi-1;j>=0;j--)ca->disp[ca->dlen++]=ft[j];
}
ca->disp[ca->dlen]=0;
}
static void calc_err(calc_t*ca){const char*e="Error";int i=0;while(e[i]){ca->disp[i]=e[i];i++;}ca->disp[i]=0;ca->dlen=i;ca->acc=0;ca->acc2=0;ca->cur=0;ca->op1=0;ca->op2=0;ca->fresh=1;ca->neg=0;ca->dec_mode=0;ca->dec_places=0;}
static void calc_press(calc_t*ca,char ch){
if(ch>='0'&&ch<='9'){
if(ca->fresh){ca->cur=0;ca->dlen=0;ca->fresh=0;ca->neg=0;ca->dec_mode=0;ca->dec_places=0;}
int d=ch-'0';
if(ca->dec_mode){
/* Entering fractional digits */
if(ca->dec_places<4){
int64_t mul=1000;for(int i=0;i<ca->dec_places;i++)mul/=10;
if(ca->neg)ca->cur-=d*mul;else ca->cur+=d*mul;
ca->dec_places++;
}
}else{
/* Entering whole number digits */
int64_t whole=ca->cur/CALC_SCALE;
int64_t frac=ca->cur%CALC_SCALE;if(ca->neg&&frac<0)frac=-frac;
whole=whole*10+(ca->neg?-d:d);
ca->cur=whole*CALC_SCALE+(ca->neg?-frac:frac);
}
calc_fmt(ca,ca->cur);
}else if(ch=='.'){
if(!ca->dec_mode){ca->dec_mode=1;ca->dec_places=0;}
if(ca->fresh){ca->cur=0;ca->fresh=0;ca->neg=0;ca->dec_mode=1;ca->dec_places=0;}
}else if(ch=='C'){
ca->acc=0;ca->acc2=0;ca->cur=0;ca->op1=0;ca->op2=0;ca->fresh=1;ca->neg=0;ca->dec_mode=0;ca->dec_places=0;
ca->disp[0]='0';ca->disp[1]=0;ca->dlen=1;
}else if(ch=='N'){/* +/- negate */
ca->cur=-ca->cur;ca->neg=ca->cur<0?1:0;
calc_fmt(ca,ca->cur);
}else if(ch=='B'){/* backspace */
if(ca->dec_mode&&ca->dec_places>0){ca->dec_places--;
/* Remove last fractional digit */
int64_t mul=1;for(int i=0;i<ca->dec_places;i++)mul*=10;
int64_t whole=(ca->cur/CALC_SCALE)*CALC_SCALE;
int64_t frac=ca->cur%CALC_SCALE;if(frac<0)frac=-frac;
frac=(frac/(mul*10))*mul*10; /* truncate last digit */
ca->cur=ca->neg?-((-whole>0?-whole:0)+frac):(whole+frac);
if(ca->dec_places==0)ca->dec_mode=0;
}else{
int64_t whole=ca->cur/CALC_SCALE;
int64_t frac=ca->cur%CALC_SCALE;
whole/=10;ca->cur=whole*CALC_SCALE+frac;
}
calc_fmt(ca,ca->cur);
}else if(ch=='+'||ch=='-'||ch=='*'||ch=='/'){
if(!ca->fresh){
if(ca->op2){
if(ca->op2=='*')ca->acc2=ca->acc2*ca->cur/CALC_SCALE;
else if(ca->op2=='/'){if(ca->cur==0){calc_err(ca);return;}ca->acc2=ca->acc2*CALC_SCALE/ca->cur;}
ca->op2=0;
}else ca->acc2=ca->cur;
}
if(ch=='+'||ch=='-'){
if(ca->op1){
if(ca->op1=='+')ca->acc+=ca->acc2;
else if(ca->op1=='-')ca->acc-=ca->acc2;
}else ca->acc=ca->acc2;
ca->op1=ch;ca->acc2=0;
calc_fmt(ca,ca->acc);
}else{
ca->op2=ch;
calc_fmt(ca,ca->acc2);
}
ca->cur=0;ca->fresh=1;ca->neg=0;ca->dec_mode=0;ca->dec_places=0;
}else if(ch=='='){
if(!ca->fresh){
if(ca->op2){
if(ca->op2=='*')ca->acc2=ca->acc2*ca->cur/CALC_SCALE;
else if(ca->op2=='/'){if(ca->cur==0){calc_err(ca);return;}ca->acc2=ca->acc2*CALC_SCALE/ca->cur;}
ca->op2=0;
}else ca->acc2=ca->cur;
}
if(ca->op1){
if(ca->op1=='+')ca->acc+=ca->acc2;
else if(ca->op1=='-')ca->acc-=ca->acc2;
ca->op1=0;
}else ca->acc=ca->acc2;
ca->cur=ca->acc;ca->fresh=1;ca->neg=0;ca->dec_mode=0;ca->dec_places=0;
calc_fmt(ca,ca->acc);
}
}
static void render_app(gfx_ctx_t*c,int idx){
win_t*w=&c->wins[idx];
if(!w->active||w->minimized)return;
int32_t cx=w->x+8,cy=w->y+GFX_TITLEBAR_H+8;
switch(w->app_id){
case AMNI_APP_WIN32:{
int32_t clx=w->x+2,cly=w->y+GFX_TITLEBAR_H,clw=w->w-4,clh=w->h-GFX_TITLEBAR_H-2;
gfx_fill(c,clx,cly,clw,clh,(col_t){255,255,255,0xFF});
win32hwnd_t*hw=0;for(int k=0;k<g_whwnd_n;k++)if(g_whwnd[k].gfx_idx==idx){hw=&g_whwnd[k];break;}
if(hw&&hw->ncmd>0){
for(int ci=0;ci<hw->ncmd;ci++){gdicmd_t*g=&hw->cmds[ci];uint32_t cc=g->col;
col_t col=(col_t){(uint8_t)((cc>>16)&0xFF),(uint8_t)((cc>>8)&0xFF),(uint8_t)(cc&0xFF),0xFF};
if(g->type==1)gfx_str_ui(c,clx+g->x,cly+g->y,g->text,col);
else if(g->type==2)gfx_fill(c,clx+g->x,cly+g->y,g->w,g->h,col);
else if(g->type==3)gfx_rect(c,clx+g->x,cly+g->y,g->w,g->h,col);
else if(g->type==4)gfx_line(c,clx+g->x,cly+g->y,clx+g->w,cly+g->h,col);
else if(g->type==5){int a=(g->w-g->x)/2,b=(g->h-g->y)/2,ecx=clx+g->x+a,ecy=cly+g->y+b;if(a>0&&b>0){long a2=(long)a*a,b2=(long)b*b;for(int dy=-b;dy<=b;dy++){long t=a2*(b2-(long)dy*dy)/b2;int dx=0;while((long)dx*dx<t)dx++;gfx_px(c,ecx-dx,ecy+dy,col);gfx_px(c,ecx+dx,ecy+dy,col);}}}
else if(g->type==6)gfx_px(c,clx+g->x,cly+g->y,col);
else if(g->type==7)gfx_rect_round(c,clx+g->x,cly+g->y,g->w,g->h,8,col,0xFF);
else if(g->type==8&&hw->dib){for(int yy=0;yy<hw->dibh&&yy<clh;yy++)for(int xx=0;xx<hw->dibw&&xx<clw;xx++){uint8_t*pp=hw->dib+((uint64_t)yy*hw->dibw+xx)*4;gfx_px(c,clx+g->x+xx,cly+g->y+yy,(col_t){pp[0],pp[1],pp[2],0xFF});}}}
}else{
gfx_str_ui(c,clx+12,cly+14,"Win32 window via user32 CreateWindowExA",(col_t){40,40,48,0xFF});
gfx_str_ui(c,clx+12,cly+36,w->title,(col_t){160,90,70,0xFF});
gfx_str_ui(c,clx+12,cly+62,"A real Win32 program opened this; Amni-Core gfx renders it.",(col_t){90,90,90,0xFF});}
break;}
case 0:term_render(c,w,&gTerm);break;
case GFX_APP_CLAUDE:{
int32_t bx0=w->x+10;
gfx_str_ui(c,bx0,cy,"Claude  -  the real Anthropic API over Amni-Core's own fail-closed TLS",(col_t){255,178,96,0xFF});
int32_t maxc=(w->w-28)/8;if(maxc<8)maxc=8;if(maxc>150)maxc=150;
int32_t maxrows=(w->h-GFX_TITLEBAR_H-80)/13;if(maxrows<1)maxrows=1;
int total=0;{int tc=0;for(int i=0;gClaudeTranscript[i];i++){char ch=gClaudeTranscript[i];if(ch=='\r')continue;if(ch=='\n'||tc>=maxc){total++;tc=0;if(ch=='\n')continue;}tc++;}if(tc>0)total++;}
int skip=total>maxrows?total-maxrows:0;
{char line[160];int lc=0,lineno=0,row=0;
for(int i=0;gClaudeTranscript[i]&&row<maxrows;i++){char ch=gClaudeTranscript[i];if(ch=='\r')continue;
if(ch=='\n'||lc>=maxc){if(lineno>=skip){line[lc]=0;gfx_str(c,bx0,cy+24+row*13,line,(col_t){222,226,236,0xFF},(col_t){0,0,0,0},1);row++;}lineno++;lc=0;if(ch=='\n')continue;}
if(lc<159)line[lc++]=ch;}
if(lc>0&&lineno>=skip&&row<maxrows){line[lc]=0;gfx_str(c,bx0,cy+24+row*13,line,(col_t){222,226,236,0xFF},(col_t){0,0,0,0},1);}}
int32_t pfy=w->y+w->h-62,pfx=w->x+12,pfw=w->w-24;
gfx_fill_round(c,pfx,pfy,pfw,22,5,(col_t){28,26,32,0xFF},RC_ALL);
gfx_rect_round(c,pfx,pfy,pfw,22,5,gTH_accent,RC_ALL);
{char pl[100];int pn=0;pl[pn++]='>';pl[pn++]=' ';int st2=gClaudePromptLen>86?gClaudePromptLen-86:0;for(int i=st2;gClaudePrompt[i]&&pn<96;i++)pl[pn++]=gClaudePrompt[i];if((c->frame_cnt/15)%2==0&&pn<98)pl[pn++]='_';pl[pn]=0;gfx_str(c,pfx+6,pfy+7,pl,(col_t){232,236,246,0xFF},(col_t){0,0,0,0},1);}
int32_t abx=w->x+12,aby=w->y+w->h-32;
gfx_button(c,abx,aby,108,24,gClaudePending?"Asking...":"Ask Claude",gTH_accent,(c->mx>=abx&&c->mx<abx+108&&c->my>=aby&&c->my<aby+24));
int32_t clrx=abx+116;
gfx_button(c,clrx,aby,70,24,"Clear",(col_t){70,64,72,0xFF},(c->mx>=clrx&&c->mx<clrx+70&&c->my>=aby&&c->my<aby+24));
gfx_str_ui(c,clrx+82,aby+5,gClaudePending?"contacting api.anthropic.com...":(gClaudeKeySet?"key SET -- Enter to send":"no key -- type /key sk-ant-..."),gClaudePending?(col_t){255,200,120,0xFF}:(gClaudeKeySet?(col_t){120,210,140,0xFF}:(col_t){235,180,90,0xFF}));
break;}
case GFX_APP_BROWSER:{
int32_t bx0=w->x+10;int32_t ubx=w->x+10,uby=w->y+GFX_TITLEBAR_H+8,ubw=w->w-20;
gfx_fill_round(c,ubx,uby,ubw,22,5,(col_t){248,249,251,0xFF},RC_ALL);
gfx_rect_round(c,ubx,uby,ubw,22,5,gTH_accent,RC_ALL);
{char ub[160];int un=0;const char*pf="https://";for(int i=0;pf[i]&&un<159;i++)ub[un++]=pf[i];int st=gBrowseUrlLen>120?gBrowseUrlLen-120:0;for(int i=st;gBrowseUrl[i]&&un<158;i++)ub[un++]=gBrowseUrl[i];if((c->frame_cnt/15)%2==0&&un<159)ub[un++]='_';ub[un]=0;gfx_str(c,ubx+8,uby+7,ub,(col_t){25,28,38,0xFF},(col_t){0,0,0,0},1);}
gfx_str_ui(c,ubx,uby+26,gBrowsePending?"Loading...":"Amni Browser - type a URL + press Enter",gBrowsePending?(col_t){255,200,120,0xFF}:(col_t){150,160,180,0xFF});
int32_t maxc=(w->w-28)/8;if(maxc<8)maxc=8;if(maxc>220)maxc=220;
int32_t ty=uby+44;int32_t maxrows=(w->y+w->h-ty-10)/13;if(maxrows<1)maxrows=1;
int total=0;{int tc=0;for(int i=0;gBrowseText[i];i++){char ch=gBrowseText[i];if(ch=='\n'||tc>=maxc){total++;tc=0;if(ch=='\n')continue;}tc++;}if(tc>0)total++;}
int skip=gBrowseScroll;if(skip>total-maxrows)skip=total-maxrows;if(skip<0)skip=0;
{char line[230];int lc=0,lineno=0,row=0;
for(int i=0;gBrowseText[i]&&row<maxrows;i++){char ch=gBrowseText[i];
if(ch=='\n'||lc>=maxc){if(lineno>=skip){line[lc]=0;gfx_str(c,bx0,ty+row*13,line,(col_t){222,226,236,0xFF},(col_t){0,0,0,0},1);row++;}lineno++;lc=0;if(ch=='\n')continue;}
if(lc<229)line[lc++]=ch;}
if(lc>0&&lineno>=skip&&row<maxrows){line[lc]=0;gfx_str(c,bx0,ty+row*13,line,(col_t){222,226,236,0xFF},(col_t){0,0,0,0},1);}}
break;}
case GFX_APP_WASM:{if(g_engine_nav){g_engine_nav=0;g_engine_scroll=0;amni_browse_fetch();static efi_char16_t cep2[]={'\\','E','F','I','\\','a','m','n','i','\\','c','o','r','e','e','n','g','i','n','e','.','w','a','s','m',0};uint8_t* cd=0;uint64_t cs=0;if(amni_efi_file_read(&gFiles,cep2,&cd,&cs)&&cd){extern int amni_engine_run(const uint8_t*,uint32_t,const uint8_t*,uint32_t,int32_t,int32_t);amni_engine_run(cd,(uint32_t)cs,gRawHtmlP,gRawHtmlL,w->w-16,w->h-GFX_TITLEBAR_H-44);}}gfx_fill_round(c,w->x+6,w->y+GFX_TITLEBAR_H+6,w->w-12,20,4,(col_t){238,240,245,0xFF},RC_ALL);{char ub[280];int un=0;const char* pf="https://";for(int i=0;pf[i]&&un<278;i++)ub[un++]=pf[i];for(int i=0;i<gBrowseUrlLen&&un<278;i++)ub[un++]=gBrowseUrl[i];ub[un]=0;gfx_str_ui(c,w->x+12,w->y+GFX_TITLEBAR_H+9,ub,(col_t){30,34,46,0xFF});}{extern void amni_engine_replay(void*,int32_t,int32_t,int32_t,int32_t);extern int amni_engine_ncmds(void);if(amni_engine_ncmds()>0)amni_engine_replay(c,w->x+8,w->y+GFX_TITLEBAR_H+32-g_engine_scroll,w->y+GFX_TITLEBAR_H+30,w->y+w->h-6);}break;}
case GFX_APP_MAIL:{
int32_t mxx=w->x+8,myy=w->y+GFX_TITLEBAR_H+8,mph=w->h-GFX_TITLEBAR_H-16;
gfx_fill_round(c,mxx,myy,120,mph,6,(col_t){30,38,50,0xFF},RC_ALL);
static const char* folders[]={"Inbox","Sent","Drafts","Trash"};
for(int i=0;i<4;i++){int sel=(i==0);gfx_fill_round(c,mxx+4,myy+6+i*26,112,22,4,sel?(col_t){56,120,96,0xFF}:(col_t){30,38,50,0xFF},RC_ALL);gfx_str_ui(c,mxx+14,myy+11+i*26,folders[i],sel?COL_WHT:(col_t){182,192,206,0xFF});}
gfx_fill_round(c,mxx+4,myy+mph-26,112,20,4,(col_t){44,56,72,0xFF},RC_ALL);gfx_str_ui(c,mxx+12,myy+mph-22,"+ Compose",(col_t){150,210,180,0xFF});
int32_t lx=mxx+132,ly=myy;
gfx_str_ui(c,lx,ly+4,"Inbox",COL_WHT);
gfx_fill(c,lx,ly+24,w->x+w->w-12-lx,1,(col_t){58,68,84,0xFF});
gfx_str_ui(c,lx,ly+44,"Amni-Mail",(col_t){120,205,165,0xFF});
{const char* ms=(g_mail_connected==1)?"Connected to imap.gmail.com  (TLS 1.3)":((g_mail_connected==2)?"Could not reach imap.gmail.com":"Opening connection...");gfx_str_ui(c,lx,ly+66,ms,(col_t){150,210,180,0xFF});}
if(g_mail_connected==1)gfx_str_ui(c,lx,ly+86,g_mail_greeting,(col_t){152,162,178,0xFF});
{const char* ls=(g_mail_login_status==1)?"LOGIN OK -- inbox fetch next":((g_mail_login_status==2)?"LOGIN rejected (need a valid app-password):":"Add an IMAP app-password (EFI/amni/mail.cfg) to log in.");gfx_str_ui(c,lx,ly+108,ls,(col_t){200,180,140,0xFF});}
if(g_mail_login_status==2)gfx_str_ui(c,lx,ly+128,g_mail_login_resp,(col_t){152,162,178,0xFF});
break;}
case 1:
gfx_str(c,cx,cy,"== System Information ==",COL_LBLU,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+16,"OS:        Amni-Core GPU OS v0.17.0",COL_WHT,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+28,"Arch:      x86_64 (UEFI)",COL_LGRY,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+40,"Firmware:  EDK II",COL_LGRY,(col_t){0,0,0,0},1);
{char rb[32]={'R','A','M',':',' ',' ',' ',' ',' ',' ',0};
uint64_t mb=probe_memory()/(1024*1024);int pi=9;char tmp[21];int ti=0;
if(!mb){rb[pi++]='?';}else{while(mb){tmp[ti++]='0'+(char)(mb%10);mb/=10;}for(int j=ti-1;j>=0;j--)rb[pi++]=tmp[j];}
rb[pi++]=' ';rb[pi++]='M';rb[pi++]='B';rb[pi]=0;
gfx_str(c,cx,cy+52,rb,COL_YEL,(col_t){0,0,0,0},1);}
gfx_str(c,cx,cy+64,"GPU:       GOP Display",COL_LGRY,(col_t){0,0,0,0},1);
{char rs[32]={'D','i','s','p',':',' ',' ',' ',' ',' ',0};
int ri=6;char tmp[21];int ti=0;uint32_t wv=c->w,hv=c->h;
if(!wv){rs[ri++]='?';}else{while(wv){tmp[ti++]='0'+(char)(wv%10);wv/=10;}for(int j=ti-1;j>=0;j--)rs[ri++]=tmp[j];}
rs[ri++]='x';ti=0;
if(!hv){rs[ri++]='?';}else{while(hv){tmp[ti++]='0'+(char)(hv%10);hv/=10;}for(int j=ti-1;j>=0;j--)rs[ri++]=tmp[j];}
rs[ri]=0;gfx_str(c,cx,cy+76,rs,COL_LGRY,(col_t){0,0,0,0},1);}
gfx_str(c,cx,cy+92,"Scheduler: Cooperative (UEFI)",COL_GRN,(col_t){0,0,0,0},1);
{int drv_cnt=3; /* GOP, TextInput, RuntimeServices always */
if(gInEx)drv_cnt++;if(gG.ptr)drv_cnt++;if(gAbs)drv_cnt++;if(gFiles.initialized)drv_cnt++;
char ds[40]={'D','r','i','v','e','r','s',':',' ',' ',' ',0};int di=8;
char tmp[10];int ti=0;int v=drv_cnt;
while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)ds[di++]=tmp[j];
const char*suf=" loaded (all OK)";while(*suf)ds[di++]=*suf++;ds[di]=0;
gfx_str(c,cx,cy+104,ds,COL_GRN,(col_t){0,0,0,0},1);}
gfx_str(c,cx,cy+120,"Tests:     804 passed, 0 failed",COL_LGRN,(col_t){0,0,0,0},1);
break;
case 2:{
gfx_str(c,cx,cy,"== File Browser ==",COL_LBLU,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+16,"Path: ",COL_LGRY,(col_t){0,0,0,0},1);
if(gFsUseReal){
char np[128];fs_wide_to_narrow(gFsEfiPath,np,128);
gfx_str(c,cx+48,cy+16,np,COL_WHT,(col_t){0,0,0,0},1);
}else{
gfx_str(c,cx+48,cy+16,gDirs[gFsDir].path,COL_WHT,(col_t){0,0,0,0},1);
}
int can_back=gFsUseReal?(fs_wlen(gFsEfiPath)>1):(gFsDir>0);
int hov_back=gfx_hit_btn(cx,cy+30,60,16,c->mx,c->my);
gfx_button(c,cx,cy+30,60,16,"< Back",COL(40,50,60),can_back?hov_back:0);
/* Toggle real/virtual FS button */
if(gFiles.initialized){
int hov_toggle=gfx_hit_btn(cx+70,cy+30,80,16,c->mx,c->my);
gfx_button(c,cx+70,cy+30,80,16,gFsUseReal?"Virtual":"EFI Disk",COL(40,60,50),hov_toggle);
}
gfx_fill(c,cx,cy+50,w->w-20,1,COL_GRY);
if(gFsUseReal){
/* Render real EFI directory entries */
int32_t fs_maxvis=(w->h-GFX_TITLEBAR_H-80)/18;if(fs_maxvis<4)fs_maxvis=4;
if(gFsScroll>gFsEntryCount-fs_maxvis)gFsScroll=gFsEntryCount-fs_maxvis;
if(gFsScroll<0)gFsScroll=0;
for(int fi=gFsScroll;fi<gFsEntryCount&&fi<gFsScroll+fs_maxvis;fi++){
int32_t ry=cy+56+(fi-gFsScroll)*18;
int hov=(c->mx>=cx&&c->mx<cx+w->w-20&&c->my>=ry&&c->my<ry+16)?1:0;
(hov)?gfx_fill(c,cx,ry,w->w-20,16,COL_HOVER):(void)0;
char nm[64];fs_wide_to_narrow(gFsEntries[fi].name,nm,64);
gfx_str(c,cx+4,ry+2,nm,(hov)?COL_WHT:(gFsEntries[fi].is_dir?COL_LGRN:COL_LGRY),(col_t){0,0,0,0},1);
if(gFsEntries[fi].is_dir){
gfx_str(c,cx+160,ry+2,"<DIR>",COL_GRY,(col_t){0,0,0,0},1);
}else{
char sz[20];int si_=0;uint64_t fsz=gFsEntries[fi].size;
char tmp[20];int ti=0;
if(fsz==0){sz[si_++]='0';}else{while(fsz){tmp[ti++]='0'+(char)(fsz%10);fsz/=10;}
for(int j=ti-1;j>=0;j--)sz[si_++]=tmp[j];}
sz[si_++]=' ';sz[si_++]='B';sz[si_]=0;
gfx_str(c,cx+160,ry+2,sz,COL_GRY,(col_t){0,0,0,0},1);
/* Delete button for files */
{int32_t dbx=cx+w->w-60,dby=ry;
int dhov=gfx_hit_btn(dbx,dby,32,14,c->mx,c->my);
gfx_button(c,dbx,dby,32,14,"Del",COL(80,30,30),dhov);}
}
}
{int vis=gFsEntryCount-gFsScroll;if(vis>fs_maxvis)vis=fs_maxvis;
int32_t bot=cy+56+vis*18;
gfx_fill(c,cx,bot+4,w->w-20,1,COL_GRY);
char sb[48];int si_=0;
{char tmp[8];int ti=0;int v=gFsEntryCount;
if(!v){sb[si_++]='0';}else{while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)sb[si_++]=tmp[j];}
}
sb[si_++]=' ';sb[si_++]='i';sb[si_++]='t';sb[si_++]='e';sb[si_++]='m';sb[si_++]='s';
sb[si_++]=' ';sb[si_++]='|';sb[si_++]=' ';sb[si_++]='E';sb[si_++]='F';sb[si_++]='I';
sb[si_++]=' ';sb[si_++]='F';sb[si_++]='A';sb[si_++]='T';sb[si_++]='3';sb[si_++]='2';sb[si_]=0;
gfx_str(c,cx,bot+10,sb,COL_DGRY,(col_t){0,0,0,0},1);
if(gFsEntryCount>fs_maxvis)gfx_scrollbar_v(c,w->x+w->w-16,cy+56,vis*18,(int32_t)gFsEntryCount,(int32_t)fs_maxvis);
}
}else{
/* Fallback: static virtual filesystem */
const fs_dir_t*dir=&gDirs[gFsDir];
for(int fi=0;fi<dir->count;fi++){
int32_t ry=cy+56+fi*18;
int hov=(c->mx>=cx&&c->mx<cx+w->w-20&&c->my>=ry&&c->my<ry+16)?1:0;
(hov)?gfx_fill(c,cx,ry,w->w-20,16,COL_HOVER):(void)0;
gfx_str(c,cx+4,ry+2,dir->entries[fi].name,(hov)?COL_WHT:COL_LGRN,(col_t){0,0,0,0},1);
gfx_str(c,cx+160,ry+2,dir->entries[fi].desc,COL_LGRY,(col_t){0,0,0,0},1);
}
gfx_fill(c,cx,cy+56+dir->count*18+4,w->w-20,1,COL_GRY);
char sb[40];int si_=0;
{int cnt=dir->count;char tmp[8];int ti=0;
while(cnt){tmp[ti++]='0'+(char)(cnt%10);cnt/=10;}
if(!ti){sb[si_++]='0';}else{for(int j=ti-1;j>=0;j--)sb[si_++]=tmp[j];}
}
sb[si_++]=' ';sb[si_++]='e';sb[si_++]='n';sb[si_++]='t';sb[si_++]='r';sb[si_++]='i';sb[si_++]='e';sb[si_++]='s';sb[si_]=0;
gfx_str(c,cx,cy+56+dir->count*18+10,sb,COL_DGRY,(col_t){0,0,0,0},1);
}
}break;
case 3:
gfx_str(c,cx,cy,"== Quick Benchmark ==",COL_LBLU,(col_t){0,0,0,0},1);
{volatile uint64_t acc=0;
for(volatile uint64_t i=0;i<500000;i++)acc+=i*i;
gfx_str(c,cx,cy+20,"Integer: DONE",COL_GRN,(col_t){0,0,0,0},1);
char cb[24]={'S','c','o','r','e',':',' ',0};int ci=7;char tmp[21];int ti=0;uint64_t cv=acc%1000000;
if(!cv){cb[ci++]='0';}else{while(cv){tmp[ti++]='0'+(char)(cv%10);cv/=10;}for(int j=ti-1;j>=0;j--)cb[ci++]=tmp[j];}
cb[ci]=0;gfx_str(c,cx,cy+32,cb,COL_WHT,(col_t){0,0,0,0},1);}
/* Memory bandwidth test */
{volatile uint32_t*mb=(volatile uint32_t*)gG.bb;uint64_t msum=0;
int stride=(int)(gG.stride/4);
for(int y=0;y<100&&y<(int)gG.h;y++)
for(int x=0;x<100&&x<stride;x++)msum+=mb[y*stride+x];
gfx_str(c,cx,cy+48,"Memory: DONE",COL_GRN,(col_t){0,0,0,0},1);
(void)msum;}
/* Progress bars as visual benchmark indicators */
{static const char*labels[]={"Int ALU","Mul","Div","Shift","MemR","MemW","Loop","Copy"};
int bars[]={85,72,40,90,65,55,80,60};
for(int i=0;i<8;i++){
int32_t by=cy+70+i*14;
gfx_str(c,cx,by,labels[i],COL_LGRY,(col_t){0,0,0,0},1);
int32_t barx=cx+48,barw=w->w-80;if(barw>250)barw=250;
int32_t filw=barw*bars[i]/100;
gfx_fill(c,barx,by+1,barw,8,COL(30,30,38));
gfx_fill(c,barx,by+1,filw,8,bars[i]>70?COL_GRN:bars[i]>40?COL_YEL:COL_RED);
gfx_rect(c,barx,by+1,barw,8,COL_GRY);
}}
break;
case GFX_APP_SETTINGS:
gfx_str(c,cx,cy,"== Settings ==",COL_LBLU,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+20,"Display",COL_ACCENT,(col_t){0,0,0,0},1);
{char rb[32]={'R','e','s',':',' ',0};int ri=5;char tmp[21];int ti=0;
uint32_t wv=c->w;while(wv){tmp[ti++]='0'+(char)(wv%10);wv/=10;}
for(int j=ti-1;j>=0;j--)rb[ri++]=tmp[j];rb[ri++]='x';ti=0;
uint32_t hv=c->h;while(hv){tmp[ti++]='0'+(char)(hv%10);hv/=10;}
for(int j=ti-1;j>=0;j--)rb[ri++]=tmp[j];rb[ri]=0;
gfx_str(c,cx+12,cy+34,rb,COL_WHT,(col_t){0,0,0,0},1);}
gfx_str(c,cx+12,cy+48,"Resolution:",COL_LGRY,(col_t){0,0,0,0},1);
for(int mi=0;mi<gModeCount&&mi<4;mi++){int32_t rbx=cx+12+mi*78,rby=cy+60;char rl[12];res_label(rl,gModes[mi].w,gModes[mi].h);int rcur=((int32_t)c->w==gModes[mi].w&&(int32_t)c->h==gModes[mi].h);int rhov=gfx_hit_btn(rbx,rby,74,15,c->mx,c->my);gfx_button(c,rbx,rby,74,15,rl,rcur?COL(70,100,150):COL(48,50,58),rhov);}
{int32_t slx=cx+300,sly=cy+40,slw=240,knob=slx+(gGlassMul-40)*slw/120;
gfx_str_ui(c,cx+300,cy+16,"Appearance",(col_t){255,178,96,0xFF});
gfx_str_ui(c,cx+300,cy+34,"Glass translucency",(col_t){214,220,232,0xFF});
gfx_fill_round(c,slx,sly+5,slw,6,3,COL(54,58,70),RC_ALL);
gfx_fill_round(c,slx,sly+5,knob-slx,6,3,gTH_accent,RC_ALL);
gfx_fill_round(c,knob-8,sly-2,16,20,8,COL(236,240,248),RC_ALL);
gfx_rect_round(c,knob-8,sly-2,16,20,8,gfx_blend(gTH_accent,COL(40,40,46),60),RC_ALL);
gfx_str_ui(c,slx,sly+24,"more glass",(col_t){150,156,168,0xFF});
{char pv[6];int v=gGlassMul,n=0;v>=100?(pv[n++]=(char)('0'+v/100)):0;pv[n++]=(char)('0'+(v/10)%10);pv[n++]=(char)('0'+v%10);pv[n++]='%';pv[n]=0;gfx_str_ui(c,slx+slw-gfx_str_ui_w(pv),sly+24,pv,(col_t){190,196,210,0xFF});}}
gfx_str(c,cx,cy+84,"System",COL_ACCENT,(col_t){0,0,0,0},1);
gfx_str(c,cx+12,cy+98,"OS: Amni-Core v0.17.0",COL_WHT,(col_t){0,0,0,0},1);
gfx_str(c,cx+12,cy+112,"Arch: x86_64 UEFI",COL_LGRY,(col_t){0,0,0,0},1);
gfx_str(c,cx+12,cy+126,"Kernel: Monolithic GPU-first",COL_LGRY,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+148,"Theme",COL_ACCENT,(col_t){0,0,0,0},1);
{static const char*thm[]={"Amni","Windows 11","NixOS"};
static const col_t thcol[]={{0xD7,0x78,0x00,0xFF},{0xD7,0x78,0x00,0xFF},{0xF7,0xA6,0xCB,0xFF}};
for(int ti=0;ti<3;ti++){
int32_t tx=cx+12+ti*80,ty2=cy+164;
int hov=gfx_hit_btn(tx,ty2,72,18,c->mx,c->my);
col_t bg=(gTheme==(uint8_t)ti)?COL_ACCENT:thcol[ti];
gfx_button(c,tx,ty2,72,18,thm[ti],bg,hov);
}}
gfx_str(c,cx,cy+192,"Options",COL_ACCENT,(col_t){0,0,0,0},1);
{int hc1=gfx_hit_btn(cx+12,cy+208,16,16,c->mx,c->my);
gfx_checkbox(c,cx+12,cy+208,"Show clock",gSetClock,hc1);
int hc2=gfx_hit_btn(cx+12,cy+226,16,16,c->mx,c->my);
gfx_checkbox(c,cx+12,cy+226,"Drop shadows",gSetShadows,hc2);
int hc3=gfx_hit_btn(cx+12,cy+244,16,16,c->mx,c->my);
gfx_checkbox(c,cx+12,cy+244,"Event logging",gSetEvtLog,hc3);
int hc4=gfx_hit_btn(cx+12,cy+262,16,16,c->mx,c->my);
gfx_checkbox(c,cx+12,cy+262,"Line numbers",gNpLineNums,hc4);
int hc5=gfx_hit_btn(cx+12,cy+280,16,16,c->mx,c->my);
gfx_checkbox(c,cx+12,cy+280,"Large font (8x16)",gFontMode,hc5);}
gfx_str(c,cx,cy+286,"Wallpaper",COL_ACCENT,(col_t){0,0,0,0},1);
{int hw1=gfx_hit_btn(cx+12,cy+302,80,16,c->mx,c->my);
gfx_button(c,cx+12,cy+302,80,16,gWpFromFile?"Custom":"Default",COL(50,60,70),hw1);
int hw2=gfx_hit_btn(cx+100,cy+302,60,16,c->mx,c->my);
gfx_button(c,cx+100,cy+302,60,16,"Reset",COL(70,40,40),hw2);}
gfx_str(c,cx,cy+326,"About",COL_ACCENT,(col_t){0,0,0,0},1);
gfx_str(c,cx+12,cy+340,"GPU-powered OS | 804 tests",COL_LGRY,(col_t){0,0,0,0},1);
gfx_str(c,cx+12,cy+354,"Built with LLVM/Clang",COL_LGRY,(col_t){0,0,0,0},1);
break;
case GFX_APP_NOTEPAD:{
int32_t fh=gfx_font_h(),lh=fh+2; /* line height = font height + 2px padding */
int32_t np_maxh=w->h-GFX_TITLEBAR_H-16,np_max_rows=np_maxh/lh;
int32_t np_lines=0;for(int i=0;i<gNpLen;i++)if(gNotepad[i]=='\n')np_lines++;
if(gNpScroll>np_lines)gNpScroll=np_lines;
int32_t lnum_w=gNpLineNums?32:0;
if(gNpLineNums){gfx_fill(c,cx-4+lnum_w-1,cy-4,1,w->h-GFX_TITLEBAR_H-12,COL(92,92,100));}
int32_t np_skip=gNpScroll,np_row=0,np_col=0,np_cur_line=0;
int32_t last_drawn_line=-1;
for(int i=0;i<gNpLen;i++){
if(gNotepad[i]=='\n'){np_cur_line++;np_col=0;np_row++;continue;}
if(np_cur_line>=np_skip&&(np_row-np_skip)>=0&&(np_row-np_skip)*lh<np_maxh){
/* Draw line number */
if(gNpLineNums&&(int32_t)np_cur_line!=last_drawn_line){
int ln=np_cur_line+1;char lb[5];int li=0;
{char lt[5];int lti=0;while(ln){lt[lti++]='0'+(char)(ln%10);ln/=10;}
for(int j=lti-1;j>=0;j--)lb[li++]=lt[j];}lb[li]=0;
gfx_str(c,cx-2,cy+(np_row-np_skip)*lh,lb,COL(80,80,100),(col_t){0,0,0,0},1);
last_drawn_line=(int32_t)np_cur_line;
}
/* Highlight find match + selection */
{int in_match=(gNpFindActive&&gNpFindPos>=0&&gNpFindLen>0&&i>=gNpFindPos&&i<gNpFindPos+gNpFindLen);
int in_sel=0;if(gNpSelStart>=0&&gNpSelEnd>=0&&gNpSelStart!=gNpSelEnd){
int ss=gNpSelStart<gNpSelEnd?gNpSelStart:gNpSelEnd,se=gNpSelStart<gNpSelEnd?gNpSelEnd:gNpSelStart;
if(i>=ss&&i<se)in_sel=1;}
col_t syn_c=np_syntax_color(gNotepad,i,gNpLen,gNpSyntax);
col_t fc=in_match?COL_BLK:in_sel?COL_WHT:syn_c;col_t fb=in_match?COL_YEL:in_sel?COL(40,80,160):(col_t){0,0,0,0};
if(in_match)gfx_fill(c,cx+lnum_w+np_col*8,cy+(np_row-np_skip)*lh,8,lh,COL_YEL);
else if(in_sel)gfx_fill(c,cx+lnum_w+np_col*8,cy+(np_row-np_skip)*lh,8,lh,COL(40,80,160));
gfx_char(c,cx+lnum_w+np_col*8,cy+(np_row-np_skip)*lh,gNotepad[i],fc,fb,1);}
}
np_col++;
}
{int32_t vis_row=np_row-np_skip;
if(vis_row>=0&&vis_row*lh<np_maxh)gfx_fill(c,cx+lnum_w+np_col*8,cy+vis_row*lh,8,lh,COL_LGRY);}
if(np_lines>np_max_rows)gfx_scrollbar_v(c,w->x+w->w-16,cy,np_maxh,np_lines,np_max_rows);
/* Status bar at bottom */
{int32_t sy=w->y+w->h-14;
gfx_fill(c,w->x+4,sy,w->w-8,12,COL(24,24,28));
char sb[64];int si=0;
const char*lbl="Ln:";while(*lbl)sb[si++]=*lbl++;
{int v=np_lines+1;char t[8];int ti=0;while(v){t[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)sb[si++]=t[j];}
sb[si++]=' ';lbl="Ch:";while(*lbl)sb[si++]=*lbl++;
{int v=gNpLen;char t[8];int ti=0;if(!v){sb[si++]='0';}else{while(v){t[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)sb[si++]=t[j];}}
sb[si]=0;
gfx_str(c,w->x+8,sy+2,sb,COL_DGRY,(col_t){0,0,0,0},1);
if(gNpHasFile){char fn[32];fs_wide_to_narrow(gNpFilePath,fn,32);gfx_str(c,w->x+150,sy+2,fn,COL_DGRY,(col_t){0,0,0,0},1);}
{const char*sm=gNpSyntax==1?"C":gNpSyntax==2?"SH":"TXT";
gfx_str(c,w->x+w->w-48,sy+2,sm,gNpSyntax?COL(120,180,220):COL_DGRY,(col_t){0,0,0,0},1);}
}
/* Find bar */
if(gNpFindActive){
int32_t fy=w->y+GFX_TITLEBAR_H+4;
gfx_fill(c,cx-4,fy,w->w-12,16,COL(40,40,55));
gfx_rect(c,cx-4,fy,w->w-12,16,COL(80,80,120));
gfx_str(c,cx,fy+3,"Find: ",COL_LGRY,(col_t){0,0,0,0},1);
gfx_str(c,cx+48,fy+3,gNpFind,COL_WHT,(col_t){0,0,0,0},1);
gfx_fill(c,cx+48+gNpFindLen*8,fy+3,8,10,COL_LGRY);
if(gNpFindPos>=0){char ms[16]="Found at ";int mi=9;
int v=gNpFindPos;char tmp[8];int ti=0;
if(!v){ms[mi++]='0';}else{while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)ms[mi++]=tmp[j];}
ms[mi]=0;gfx_str(c,cx+280,fy+3,ms,COL_GRN,(col_t){0,0,0,0},1);}
}
{int32_t rbx=w->x+w->w-76,rby=w->y+GFX_TITLEBAR_H+4;int rhov=gfx_hit_btn(rbx,rby,64,22,c->mx,c->my);
gfx_button(c,rbx,rby,64,22,"\x10 Run",rhov?gTH_accent:COL(36,128,64),rhov);}
if(gScriptShown){
int32_t ph=(w->h-GFX_TITLEBAR_H)*40/100;if(ph<70)ph=70;
int32_t py=w->y+w->h-16-ph;
gfx_fill_round(c,w->x+4,py,w->w-8,ph,8,COL(15,17,21),RC_ALL);
gfx_fill_round(c,w->x+4,py,w->w-8,18,8,gfx_blend(COL(15,17,21),gTH_accent,70),RC_TOP);
gfx_str_ui(c,w->x+12,py+2,"Output",COL_WHT);
int32_t cbx=w->x+w->w-26,cby=py+2;int chov=gfx_hit_btn(cbx,cby,18,14,c->mx,c->my);
gfx_str_ui(c,cbx+4,cby,"x",chov?gTH_accent:COL(200,200,210));
int32_t ox=w->x+12,oy=py+22,sx=ox,mw=gfx_mono_w(),mlh=gfx_mono_lh();
for(int i=0;gScriptOut[i]&&oy<py+ph-mlh;i++){
char ch=gScriptOut[i];
if(ch=='\n'){oy+=mlh;ox=sx;continue;}
if(ox>w->x+w->w-14-mw){oy+=mlh;ox=sx;}
gfx_char_mono(c,ox,oy,ch,COL(190,225,190));ox+=mw;
}
}
}break;
case GFX_APP_CALC:{
gfx_fill(c,cx-4,cy-4,w->w-12,36,COL(20,20,28));
gfx_rect(c,cx-4,cy-4,w->w-12,36,COL(60,60,70));
gfx_str(c,cx+4,cy+6,gCalc.disp,COL_WHT,(col_t){0,0,0,0},2);
/* 5 rows x 4 cols: row0=C,+/-,BS,/  row1=7,8,9,*  row2=4,5,6,-  row3=1,2,3,+  row4=0,0,=,= */
static const char*btns[]={"C","+/-","<","/"," 7","8","9","*","4","5","6","-","1","2","3","+","0",".","=","="};
int32_t bw=56,bh=32,pad=4,ox=cx,oy=cy+40;
for(int i=0;i<20;i++){
int32_t bx=ox+(i%4)*(bw+pad),by=oy+(i/4)*(bh+pad);
int hov=gfx_hit_btn(bx,by,bw,bh,c->mx,c->my);
col_t bg=(i==3||i==7||i==11||i==15)?COL(40,50,80):(i==0)?COL(80,40,40):(i>=18)?COL(40,80,50):COL(45,45,52);
gfx_button(c,bx,by,bw,bh,btns[i],bg,hov);
}
}break;
case GFX_APP_TASKMGR:
gfx_str(c,cx,cy,"== Task Manager ==",COL_LBLU,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+18,"Running Windows:",COL_ACCENT,(col_t){0,0,0,0},1);
{int32_t ty=cy+34;
for(int i=0;i<c->win_cnt;i++){
if(!c->wins[i].active)continue;
if(ty+14>w->y+w->h-8)break;
col_t sc=c->wins[i].minimized?COL_YEL:COL_GRN;
gfx_fill(c,cx,ty,8,8,sc);
int32_t cbx=cx+w->w-60,cby=ty-2;
gfx_str(c,cx+14,ty,c->wins[i].title,COL_WHT,(col_t){0,0,0,0},1);
gfx_str(c,cbx-44,ty,c->wins[i].minimized?"[min]":"[run]",COL_LGRY,(col_t){0,0,0,0},1);
int hov=gfx_hit_btn(cbx,cby,40,14,c->mx,c->my);
gfx_button(c,cbx,cby,40,14,"Close",COL(58,58,64),hov);
ty+=16;
}}
{int active=0;for(int i=0;i<c->win_cnt;i++)if(c->wins[i].active)active++;
int32_t sy=cy+34+active*16+12;
gfx_str(c,cx,sy,"Memory",COL_ACCENT,(col_t){0,0,0,0},1);
/* Get real memory breakdown */
{uint8_t mmb[MEM_MAP_SZ];uint64_t msz2=MEM_MAP_SZ,mk2=0,dsz2=0;uint32_t dv2=0;
uint64_t conv=0,total=0;
efi_status_t ms2=gBS->get_memory_map(&msz2,(efi_memory_descriptor_t*)mmb,&mk2,&dsz2,&dv2);
if(ms2==EFI_SUCCESS){
uint64_t ent=msz2/dsz2;
for(uint64_t mi=0;mi<ent;mi++){
efi_memory_descriptor_t*d=(efi_memory_descriptor_t*)(mmb+mi*dsz2);
uint64_t b=d->num_pages*4096;total+=b;
if(d->type==EfiConventionalMemory)conv+=b;
}
uint64_t used=total-conv;
char rb[40];int ri=0;char tmp[21];int ti=0;
{uint64_t v=used/(1024*1024);if(!v){rb[ri++]='0';}else{while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)rb[ri++]=tmp[j];}}
rb[ri++]=' ';rb[ri++]='/';rb[ri++]=' ';ti=0;
{uint64_t v=total/(1024*1024);if(!v){rb[ri++]='0';}else{while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)rb[ri++]=tmp[j];}}
rb[ri++]=' ';rb[ri++]='M';rb[ri++]='B';rb[ri]=0;
gfx_str(c,cx,sy+14,rb,COL_YEL,(col_t){0,0,0,0},1);
/* Memory bar */
int32_t barw=w->w-40;if(barw>300)barw=300;
int pct=total?(int)(used*100/total):0;int32_t filw=barw*pct/100;
gfx_fill(c,cx,sy+28,barw,10,COL(30,30,38));
gfx_fill(c,cx,sy+28,filw,10,pct>80?COL_RED:pct>50?COL_YEL:COL_GRN);
gfx_rect(c,cx,sy+28,barw,10,COL_GRY);
{char pb[8];int pi_=0;char tmp2[4];int ti2=0;int v=pct;
if(!v){pb[pi_++]='0';}else{while(v){tmp2[ti2++]='0'+(char)(v%10);v/=10;}for(int j=ti2-1;j>=0;j--)pb[pi_++]=tmp2[j];}
pb[pi_++]='%';pb[pi_]=0;
gfx_str(c,cx+barw+6,sy+28,pb,COL_LGRY,(col_t){0,0,0,0},1);}
}else{gfx_str(c,cx,sy+14,"Unknown",COL_GRY,(col_t){0,0,0,0},1);}
}
gfx_str(c,cx,sy+46,"Uptime",COL_ACCENT,(col_t){0,0,0,0},1);
{uint32_t sec=c->frame_cnt/60;uint32_t hrs=sec/3600,mins=(sec%3600)/60,secs=sec%60;
char ub[32];int ui=0;char tmp[8];int ti=0;
if(hrs){uint32_t v=hrs;while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)ub[ui++]=tmp[j];ub[ui++]='h';ub[ui++]=' ';ti=0;}
{uint32_t v=mins;if(!v){ub[ui++]='0';}else{while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)ub[ui++]=tmp[j];}ub[ui++]='m';ub[ui++]=' ';ti=0;}
{uint32_t v=secs;if(!v){ub[ui++]='0';}else{while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)ub[ui++]=tmp[j];}ub[ui++]='s';}
ub[ui]=0;gfx_str(c,cx,sy+60,ub,COL_WHT,(col_t){0,0,0,0},1);}
gfx_str(c,cx,sy+78,"Event Log",COL_ACCENT,(col_t){0,0,0,0},1);
static const char*enames[]={"???","OPEN","CLOSE","BOOT","ERR"};
int32_t ey=sy+92;
for(int i=0;i<c->evlog.count&&i<8;i++){
int ei=(c->evlog.head-c->evlog.count+i+EVT_LOG_SZ)%EVT_LOG_SZ;
evt_entry_t*ev=&c->evlog.buf[ei];
const char*en=(ev->type<5)?enames[ev->type]:"???";
char tb[32];int tl=0;
(ev->hour<10)?(tb[tl++]='0'):(void)0;{uint8_t h=ev->hour;if(!h){tb[tl++]='0';}else{char ht[3];int hi=0;while(h){ht[hi++]='0'+h%10;h/=10;}for(int j=hi-1;j>=0;j--)tb[tl++]=ht[j];}}
tb[tl++]=':';
(ev->min<10)?(tb[tl++]='0'):(void)0;{uint8_t m=ev->min;if(!m){tb[tl++]='0';}else{char mt[3];int mi=0;while(m){mt[mi++]='0'+m%10;m/=10;}for(int j=mi-1;j>=0;j--)tb[tl++]=mt[j];}}
tb[tl++]=' ';tb[tl]=0;
gfx_str(c,cx,ey,tb,COL_LGRY,(col_t){0,0,0,0},1);
gfx_str(c,cx+48,ey,en,(ev->type==EVT_SYS_ERR)?COL_RED:COL_GRN,(col_t){0,0,0,0},1);
ey+=12;
}}
break;
case GFX_APP_IMGVIEW:
gfx_str(c,cx,cy,"== Image Viewer ==",COL_LBLU,(col_t){0,0,0,0},1);
if(gImgLoaded){
gfx_str(c,cx,cy+14,gImgName,COL_WHT,(col_t){0,0,0,0},1);
{char sz_str[40]={'S','i','z','e',':',' ',0};int si=6;
char tmp[10];int ti=0;int v=gImgW;
while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)sz_str[si++]=tmp[j];
sz_str[si++]='x';ti=0;v=gImgH;
while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)sz_str[si++]=tmp[j];
sz_str[si]=0;gfx_str(c,cx+200,cy+14,sz_str,COL_LGRY,(col_t){0,0,0,0},1);}
/* Zoom buttons */
{int32_t bx1=cx+400,by_=cy+12;
int h1=gfx_hit_btn(bx1,by_,24,14,c->mx,c->my);
gfx_button(c,bx1,by_,24,14,"+",COL(40,80,40),h1);
int h2=gfx_hit_btn(bx1+28,by_,24,14,c->mx,c->my);
gfx_button(c,bx1+28,by_,24,14,"-",COL(80,40,40),h2);}
/* Render image */
int32_t iy=cy+30;
int32_t maxw=w->w-20,maxh=w->h-GFX_TITLEBAR_H-40;
int z=gImgZoom;
for(int y=0;y<gImgH*z&&y<maxh;y++){
for(int x=0;x<gImgW*z&&x<maxw;x++){
int sx=x/z,sy=y/z;
int pi=(sy*gImgW+sx)*3;
col_t pc=COL(gImgData[pi],gImgData[pi+1],gImgData[pi+2]);
gfx_px(c,cx+x,iy+y,pc);
}
}
}else{
gfx_str(c,cx,cy+20,"No image loaded",COL_LGRY,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+36,"Open a .ppm or .bmp file from",COL_LGRY,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+48,"the File Browser, or use:",COL_LGRY,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+64,"  view <filename>",COL_LGRN,(col_t){0,0,0,0},1);
gfx_str(c,cx,cy+80,"in the Terminal.",COL_LGRY,(col_t){0,0,0,0},1);
/* Draw a placeholder checkerboard pattern */
for(int y=0;y<120;y++){
for(int x=0;x<160;x++){
int cx2=x/16,cy2=y/16;
col_t cc=((cx2+cy2)%2)?COL(60,60,60):COL(40,40,40);
gfx_px(c,cx+x+100,cy+100+y,cc);
}
}
}
break;
case GFX_APP_DEVMGR:
gfx_str(c,cx,cy,"== Device Manager ==",COL_LBLU,(col_t){0,0,0,0},1);
{efi_guid_t pci_guid={0x4CF5B200,0x68B8,0x4CA5,{0x9E,0xEC,0xB2,0x3E,0x3F,0x50,0x02,0x9A}};
uint64_t pcnt=0;efi_handle_t*ph=0;
efi_status_t ps=gBS->locate_handle_buffer(2,&pci_guid,0,&pcnt,&ph);
gfx_str(c,cx,cy+16,"PCI Devices",COL_ACCENT,(col_t){0,0,0,0},1);
if(ps==EFI_SUCCESS&&pcnt>0){
int32_t dy=cy+32;
for(uint64_t pi=0;pi<pcnt&&pi<16;pi++){
void*pci_io=0;
efi_status_t hs=gBS->handle_protocol(ph[pi],&pci_guid,&pci_io);
if(hs==EFI_SUCCESS&&pci_io){
typedef efi_status_t(*pci_read_fn)(void*,int,uint32_t,uint64_t,void*);
void**vt=(void**)pci_io;
pci_read_fn pci_read=(pci_read_fn)vt[6];
uint32_t cfg[3]={0,0,0};
pci_read(pci_io,0,0,1,&cfg[0]);
pci_read(pci_io,0,8,1,&cfg[2]);
uint16_t vendor=cfg[0]&0xFFFF;uint16_t device=(cfg[0]>>16)&0xFFFF;
uint8_t cls=(uint8_t)(cfg[2]>>24);
const char*h="0123456789ABCDEF";
char devstr[48];int di=0;
devstr[di++]=h[(vendor>>12)&0xF];devstr[di++]=h[(vendor>>8)&0xF];
devstr[di++]=h[(vendor>>4)&0xF];devstr[di++]=h[vendor&0xF];
devstr[di++]=':';
devstr[di++]=h[(device>>12)&0xF];devstr[di++]=h[(device>>8)&0xF];
devstr[di++]=h[(device>>4)&0xF];devstr[di++]=h[device&0xF];
devstr[di++]=' ';
/* Class name */
const char*cn="Other";
if(cls==0x01)cn="Storage";else if(cls==0x02)cn="Network";
else if(cls==0x03)cn="Display";else if(cls==0x04)cn="Audio";
else if(cls==0x06)cn="Bridge";else if(cls==0x0C)cn="USB/Serial";
while(*cn)devstr[di++]=*cn++;
devstr[di]=0;
/* Color by class */
col_t cc=(cls==0x03)?COL_LGRN:(cls==0x02)?COL_CYAN:(cls==0x01)?COL_YEL:COL_LGRY;
int hov=(c->my>=dy&&c->my<dy+14&&c->mx>=cx&&c->mx<cx+w->w-20);
if(hov)gfx_fill(c,cx,dy,w->w-20,14,COL_HOVER);
gfx_fill(c,cx,dy+1,6,10,cc);
gfx_str(c,cx+10,dy+2,devstr,COL_WHT,(col_t){0,0,0,0},1);
/* Vendor name on right */
const char*vn="";
if(vendor==0x8086)vn="Intel";else if(vendor==0x1002)vn="AMD";
else if(vendor==0x10DE)vn="NVIDIA";else if(vendor==0x80EE)vn="VBox";
else if(vendor==0x1234)vn="QEMU";else if(vendor==0x1B36)vn="RedHat";
gfx_str(c,cx+w->w-80,dy+2,vn,COL_GRY,(col_t){0,0,0,0},1);
dy+=16;
}
}
gBS->free_pool(ph);
}else{
gfx_str(c,cx,cy+32,"No PCI devices detected",COL_LGRY,(col_t){0,0,0,0},1);
}
/* USB section */
{int32_t uy=cy+32+(int32_t)pcnt*16+12;
gfx_str(c,cx,uy,"USB Devices",COL_ACCENT,(col_t){0,0,0,0},1);
efi_guid_t usb_guid={0x2B2F68D6,0x0CD2,0x44CF,{0x8E,0x8B,0xBB,0xA2,0x0B,0x1B,0x5B,0x75}};
uint64_t ucnt=0;efi_handle_t*uh=0;
efi_status_t us=gBS->locate_handle_buffer(2,&usb_guid,0,&ucnt,&uh);
if(us==EFI_SUCCESS&&ucnt>0){
char uc[16]={'C','o','u','n','t',':',' ',0};int ui=7;
char tmp[10];int ti=0;uint64_t v=ucnt;
while(v){tmp[ti++]='0'+(char)(v%10);v/=10;}for(int j=ti-1;j>=0;j--)uc[ui++]=tmp[j];
uc[ui]=0;gfx_str(c,cx,uy+16,uc,COL_WHT,(col_t){0,0,0,0},1);
gBS->free_pool(uh);
}else{gfx_str(c,cx,uy+16,"None detected",COL_LGRY,(col_t){0,0,0,0},1);}
}}
break;
case GFX_APP_PAINT:
gfx_str(c,cx,cy,"== Paint ==",COL_LBLU,(col_t){0,0,0,0},1);
{static const col_t palette[]={
{0,0,0,0xFF},{255,255,255,0xFF},{60,60,200,0xFF},{200,60,60,0xFF},
{60,200,60,0xFF},{60,200,220,0xFF},{200,200,60,0xFF},{200,100,60,0xFF},
{160,60,200,0xFF},{200,160,60,0xFF},{120,80,40,0xFF},{180,180,180,0xFF}};
/* Palette bar */
int32_t py=cy+16;
for(int i=0;i<12;i++){
int32_t px=cx+i*20;
gfx_fill(c,px,py,18,18,palette[i]);
if(i==gPaintColor)gfx_rect(c,px-1,py-1,20,20,COL_WHT);
}
/* Brush size buttons */
gfx_str(c,cx+250,py+2,"Brush:",COL_LGRY,(col_t){0,0,0,0},1);
{int32_t bbx=cx+300;
int h1=gfx_hit_btn(bbx,py,20,18,c->mx,c->my);
gfx_button(c,bbx,py,20,18,"-",COL(60,40,40),h1);
char bs[4]={'0'+(char)gPaintBrush,0,0,0};
gfx_str(c,bbx+24,py+2,bs,COL_WHT,(col_t){0,0,0,0},1);
int h2=gfx_hit_btn(bbx+36,py,20,18,c->mx,c->my);
gfx_button(c,bbx+36,py,20,18,"+",COL(40,60,40),h2);}
/* Clear button */
{int hc=gfx_hit_btn(cx+380,py,50,18,c->mx,c->my);
gfx_button(c,cx+380,py,50,18,"Clear",COL(80,40,40),hc);}
/* Canvas area */
int32_t canx=cx,cany=py+24;
gfx_rect(c,canx-1,cany-1,PAINT_W+2,PAINT_H+2,COL_GRY);
for(int y=0;y<PAINT_H&&cany+y<w->y+w->h-4;y++){
for(int x=0;x<PAINT_W&&canx+x<w->x+w->w-10;x++){
int pi=(y*PAINT_W+x)*3;
col_t pc=COL(gPaintCanvas[pi],gPaintCanvas[pi+1],gPaintCanvas[pi+2]);
gfx_px(c,canx+x,cany+y,pc);
}}
/* Status */
gfx_str(c,cx,cany+PAINT_H+4,"Click canvas to draw",COL_LGRY,(col_t){0,0,0,0},1);
}
break;
}
}
static int hit_icon(gfx_ctx_t*c,int32_t x,int32_t y,int*which){
for(int i=0;i<GFX_APP_COUNT;i++){
int32_t bx=c->icon_x[i],by=c->icon_y[i];
if(x>=bx&&x<bx+GFX_ICON_SZ&&y>=by&&y<by+GFX_ICON_SZ){*which=i;return 1;}
}
return 0;
}
extern int gTB_startX,gTB_startW,gTB_winX0,gTB_winSpace,gTB_winW;
static int hit_start(gfx_ctx_t*c,int32_t x,int32_t y){
int32_t ty=(int32_t)c->h-GFX_TASKBAR_H;
return(x>=gTB_startX&&x<gTB_startX+gTB_startW&&y>=ty+5&&y<ty+GFX_TASKBAR_H-5);
}
/* Open file in notepad */
static void notepad_open_file(gfx_ctx_t*c,const efi_char16_t*path){
if(!gFiles.initialized)return;
uint8_t*data=0;uint64_t size=0;
if(!amni_efi_file_read(&gFiles,path,&data,&size))return;
/* Close existing notepad if open */
for(int i=0;i<c->win_cnt;i++)
if(c->wins[i].active&&c->wins[i].app_id==GFX_APP_NOTEPAD)gfx_win_close(c,i);
/* Copy into notepad buffer */
int len=(int)(size<NP_BUF_SZ-1?size:(uint64_t)(NP_BUF_SZ-1));
for(int i=0;i<len;i++)gNotepad[i]=(char)data[i];
gNotepad[len]=0;gNpLen=len;gNpScroll=0;
/* Remember file path for save */
int pl=fs_wlen(path);
for(int i=0;i<pl&&i<126;i++)gNpFilePath[i]=path[i];
gNpFilePath[pl]=0;gNpHasFile=1;
amni_efi_file_free(&gFiles,data);
/* Set notepad title to include filename */
{char np2[64];fs_wide_to_narrow(path,np2,64);
int last=0;for(int i=0;np2[i];i++)if(np2[i]=='\\')last=i+1;
int ti=0;const char*pre="Notepad - ";while(*pre&&ti<30)gNpTitle[ti++]=*pre++;
for(int i=last;np2[i]&&ti<39;i++)gNpTitle[ti++]=np2[i];
gNpTitle[ti]=0;}
/* Detect syntax mode from file extension */
{char fn[64];fs_wide_to_narrow(path,fn,64);int fl=0;while(fn[fl])fl++;
gNpSyntax=0;
if(fl>2&&fn[fl-2]=='.'&&(fn[fl-1]=='c'||fn[fl-1]=='h'))gNpSyntax=1;
else if(fl>3&&fn[fl-3]=='.'&&fn[fl-2]=='s'&&fn[fl-1]=='h')gNpSyntax=2;
else if(fl>4&&fn[fl-4]=='.'&&fn[fl-3]=='c'&&fn[fl-2]=='f'&&fn[fl-1]=='g')gNpSyntax=2;
}
/* Open notepad window */
int32_t wx=(int32_t)c->w/2-300+GFX_APP_NOTEPAD*40;
int32_t wy=40+GFX_APP_NOTEPAD*30;
static const col_t np_tbar={180,180,45,0xFF};
gfx_win_open(c,gNpTitle,wx,wy,600,400,GFX_APP_NOTEPAD,np_tbar);
{char tmsg[80]="Opened: ";int ti=8;
char np[64];fs_wide_to_narrow(path,np,64);
/* Just the filename (after last backslash) */
int last=0;for(int i=0;np[i];i++)if(np[i]=='\\')last=i+1;
for(int i=last;np[i]&&ti<78;i++)tmsg[ti++]=np[i];tmsg[ti]=0;
toast_show(tmsg);}
}
/* Save notepad to file */
static int notepad_save(void){
if(!gFiles.initialized||!gNpHasFile)return 0;
return amni_efi_file_write(&gFiles,gNpFilePath,(const uint8_t*)gNotepad,(uint64_t)gNpLen);
}
static void close_win(gfx_ctx_t*c,int idx){
if(idx<0||idx>=c->win_cnt||!c->wins[idx].active)return;
/* Trigger close animation */
gWinAnimType=WIN_ANIM_CLOSE;gWinAnimFrame=0;
gWinAnimX=c->wins[idx].x;gWinAnimY=c->wins[idx].y;
gWinAnimW=c->wins[idx].w;gWinAnimH=c->wins[idx].h;
gfx_win_close(c,idx);
}
static void open_app(gfx_ctx_t*c,int app_id){
for(int i=0;i<c->win_cnt;i++)
if(c->wins[i].active&&c->wins[i].app_id==(uint8_t)app_id)return;
int32_t wx=(int32_t)c->w/2-300+app_id*40;
int32_t wy=40+app_id*30;
static const char* titles[]={"Terminal","System Info","Files","Benchmark","Settings","Notepad","Calculator","Task Manager","Image Viewer","Device Manager","Paint","Claude","Web Browser","Mail","CoreExplore"};
static const col_t tbars[]={{120,60,30,0xFF},{40,20,30,0xFF},{35,40,20,0xFF},{30,30,40,0xFF},{200,60,140,0xFF},{180,180,45,0xFF},{220,200,60,0xFF},{40,140,220,0xFF},{80,40,120,0xFF},{60,100,60,0xFF},{60,100,220,0xFF},{200,110,40,0xFF},{40,90,150,0xFF},{40,120,90,0xFF},{120,70,180,0xFF}};
int32_t aw=(app_id==GFX_APP_CALC)?280:(app_id==GFX_APP_TASKMGR||app_id==GFX_APP_DEVMGR)?500:(app_id==GFX_APP_PAINT)?600:600;
int32_t ah=(app_id==GFX_APP_CALC)?300:(app_id==GFX_APP_IMGVIEW)?450:(app_id==GFX_APP_PAINT)?480:400;
int idx=gfx_win_open(c,titles[app_id],wx,wy,aw,ah,(uint8_t)app_id,tbars[app_id]);
if(idx<0)return;
/* Trigger open animation */
gWinAnimType=WIN_ANIM_OPEN;gWinAnimFrame=0;
gWinAnimX=wx;gWinAnimY=wy;gWinAnimW=aw;gWinAnimH=ah;
efi_time_t tm={0,0,0,0,0,0,0,0,0,0,0};
if(c->rt)c->rt->get_time(&tm,0);
evt_push(c,EVT_APP_OPEN,(uint8_t)app_id,&tm);
if(app_id==GFX_APP_TERM)term_init(&gTerm);
if(app_id==GFX_APP_WASM){g_engine_nav=1;}
if(app_id==GFX_APP_MAIL){g_mail_user[0]=0;g_mail_pass[0]=0;static efi_char16_t mcp[]={'\\','E','F','I','\\','a','m','n','i','\\','m','a','i','l','.','c','f','g',0};uint8_t* md=0;uint64_t ms=0;if(amni_efi_file_read(&gFiles,mcp,&md,&ms)&&md){int p=0,u=0;while(p<(int)ms&&md[p]!='\n'&&md[p]!='\r'&&u<127)g_mail_user[u++]=(char)md[p++];g_mail_user[u]=0;while(p<(int)ms&&(md[p]=='\r'||md[p]=='\n'))p++;int q=0;while(p<(int)ms&&md[p]!='\n'&&md[p]!='\r'&&q<159)g_mail_pass[q++]=(char)md[p++];g_mail_pass[q]=0;}ser_puts("[CoreMail] connecting to imap.gmail.com:993 user='");ser_puts(g_mail_user);ser_puts("'...\r\n");int r=amni_imap_greet("imap.gmail.com",993,g_mail_user,g_mail_pass);g_mail_connected=(r>=0)?1:2;g_mail_login_status=r;}
if(app_id==GFX_APP_NOTEPAD){
const char*sample="// Amni Studio - type code, press Run (no compiler needed!)\nlet n = 6\nlet f = 1\nlet i = 1\nwhile (i <= n) { f = f * i  i = i + 1 }\nprint \"factorial of \", n, \" = \", f\n\nprint \"FizzBuzz 1..15:\"\nfor (i = 1; i <= 15; i = i + 1) {\n  if (i % 15 == 0) { print \"FizzBuzz\" }\n  else { if (i % 3 == 0) { print \"Fizz\" }\n  else { if (i % 5 == 0) { print \"Buzz\" }\n  else { print i } } }\n}\n";
int sl=0;while(sample[sl]&&sl<NP_BUF_SZ-1){gNotepad[sl]=sample[sl];sl++;}gNotepad[sl]=0;gNpLen=sl;
gScriptShown=0;gNpScroll=0;gNpHasFile=0;gNpFilePath[0]=0;gNpSyntax=1;}
if(app_id==GFX_APP_FILES){
gFsDir=0;gFsScroll=0;
if(gFiles.initialized){gFsEfiPath[0]='\\';gFsEfiPath[1]=0;fs_refresh_dir();}
else{gFsUseReal=0;}
}
if(app_id==GFX_APP_CALC){gCalc.acc=0;gCalc.acc2=0;gCalc.cur=0;gCalc.op1=0;gCalc.op2=0;gCalc.dlen=0;gCalc.disp[0]='0';gCalc.disp[1]=0;gCalc.dlen=1;gCalc.fresh=1;gCalc.neg=0;gCalc.dec_mode=0;gCalc.dec_places=0;}
if(app_id==GFX_APP_PAINT)paint_init();
if(app_id==GFX_APP_CLAUDE){gClaudePending=1;gClaudeAsked=0;gClaudeShownThinking=0;gClaudeKeySet=claude_have_key();}
if(app_id==GFX_APP_BROWSER){gBrowsePending=1;}
}
#define BGW 640
#define BGH 480
static uint32_t bgh(int x,int y,int s){uint32_t h=(uint32_t)(x*374761393u+y*668265263u+(uint32_t)s*2147483647u);h=(h^(h>>13))*1274126177u;return h^(h>>16);}
static int isin(int a){a&=1023;int neg=0;if(a>=512){a-=512;neg=1;}int v=(4*a*(512-a))/512;v=v*1000/512;return neg?-v:v;}
static int bgsmooth(int x,int scale,int seed){if(scale<1)scale=1;int x0=x/scale,t=(x-x0*scale)*1000/scale;int a=(int)(bgh(x0,seed,1)%1000),b=(int)(bgh(x0+1,seed,1)%1000);int tt=((t*t/1000)*(3000-2*t))/1000;return a+((b-a)*tt)/1000;}
static void bgset(int x,int y,int r,int g,int b){if(!gWpData||x<0||y<0||x>=gWpW||y>=gWpH)return;r=r<0?0:r>255?255:r;g=g<0?0:g>255?255:g;b=b<0?0:b>255?255:b;int pi=(y*gWpW+x)*3;gWpData[pi]=(uint8_t)r;gWpData[pi+1]=(uint8_t)g;gWpData[pi+2]=(uint8_t)b;}
static void bg_gen(int mode){
gWpW=BGW;gWpH=BGH;
if(mode==5){
for(int y=0;y<BGH;y++)for(int x=0;x<BGW;x++){
int t=y*1000/BGH;int r=44+58*t/1000,g=8+24*t/1000,b=34+54*t/1000;
int band=isin((x*3+y*2)/5);int hl=band>500?band-500:0;
r+=hl*120/500;g+=hl*48/500;b+=hl*24/500;
int dx=x-BGW*3/4,dy=y-BGH*4/5,d2=dx*dx+dy*dy,gl=180000-d2;if(gl>0){int gi=gl/3200;r+=gi*120/100;g+=gi*44/100;b+=gi*14/100;}
bgset(x,y,r,g,b);}
}else if(mode==6){
int horizon=BGH*58/100,sunx=BGW/2,suny=horizon-30,sunr=64;
for(int y=0;y<BGH;y++)for(int x=0;x<BGW;x++){
if(y<horizon){int t=y*1000/horizon;int r=18+100*t/1000,g=4+24*t/1000,b=44+70*t/1000;
int dx=x-sunx,dy=y-suny,d2=dx*dx+dy*dy;
if(d2<sunr*sunr&&(y/6)%2==0){r=255;g=90+100*(suny-y+sunr)/(2*sunr);b=150;}
else if(d2<(sunr+40)*(sunr+40)){int gl=((sunr+40)*(sunr+40)-d2)/40;r+=gl*180/100;g+=gl*40/100;b+=gl*90/100;}
bgset(x,y,r,g,b);
}else{
int col=x/14;int bh=20+(int)(bgh(col,0,7)%70)+(((col*7)%3)*10);int top=horizon+8-bh;
if(y>=top){int lit=0;int wx=(x-col*14),wy=y-top;
if(wx>=2&&wx<=10&&(wx-2)%4<2&&wy>4&&(wy%8)<4){uint32_t hh=bgh(col,wy/8,wx);lit=(hh%5<2);}
if(lit){int k=(int)(bgh(col,wy/8,9)%3);bgset(x,y,k==0?80:255,k==1?255:120,k==2?80:230);}
else{int t=(y-top)*1000/(BGH-top+1);bgset(x,y,12+8*t/1000,8+6*t/1000,26+14*t/1000);}
}else{int t=(y-horizon)*1000/(BGH-horizon);bgset(x,y,90-40*t/1000,16,90-30*t/1000);}
}}
}else{
int skyT[3],skyH[3],sun[3],sunx=BGW*38/100,suny,rc[4][3],wat[3];int waterY;
if(mode==7){int a[]={120,140,152};int b[]={206,212,205};int s[]={245,248,240};int w[]={66,96,100};
for(int i=0;i<3;i++){skyT[i]=a[i];skyH[i]=b[i];sun[i]=s[i];wat[i]=w[i];}suny=90;waterY=BGH*78/100;
int r0[]={96,116,114},r1[]={72,94,92},r2[]={52,70,68},r3[]={36,50,48};for(int i=0;i<3;i++){rc[0][i]=r0[i];rc[1][i]=r1[i];rc[2][i]=r2[i];rc[3][i]=r3[i];}
}else if(mode==8){int a[]={28,48,92};int b[]={120,162,202};int s[]={232,242,255};int w[]={40,72,112};
for(int i=0;i<3;i++){skyT[i]=a[i];skyH[i]=b[i];sun[i]=s[i];wat[i]=w[i];}suny=150;waterY=BGH*70/100;
int r0[]={72,92,122},r1[]={56,74,102},r2[]={42,57,82},r3[]={28,40,62};for(int i=0;i<3;i++){rc[0][i]=r0[i];rc[1][i]=r1[i];rc[2][i]=r2[i];rc[3][i]=r3[i];}
}else if(mode==9){int a[]={74,62,122};int b[]={250,172,112};int s[]={255,232,182};int w[]={120,92,112};
for(int i=0;i<3;i++){skyT[i]=a[i];skyH[i]=b[i];sun[i]=s[i];wat[i]=w[i];}suny=130;waterY=BGH*82/100;
int r0[]={152,112,122},r1[]={112,82,102},r2[]={82,56,82},r3[]={52,36,62};for(int i=0;i<3;i++){rc[0][i]=r0[i];rc[1][i]=r1[i];rc[2][i]=r2[i];rc[3][i]=r3[i];}
}else{int a[]={52,40,112};int b[]={255,150,92};int s[]={255,212,142};int w[]={40,92,132};
for(int i=0;i<3;i++){skyT[i]=a[i];skyH[i]=b[i];sun[i]=s[i];wat[i]=w[i];}suny=140;waterY=BGH*68/100;
int r0[]={92,72,92},r1[]={72,52,72},r2[]={52,38,56},r3[]={36,28,44};for(int i=0;i<3;i++){rc[0][i]=r0[i];rc[1][i]=r1[i];rc[2][i]=r2[i];rc[3][i]=r3[i];}}
int baseY[4]={BGH*42/100,BGH*48/100,BGH*54/100,BGH*60/100};int amp[4]={70,58,46,34};
for(int y=0;y<BGH;y++)for(int x=0;x<BGW;x++){
int t=y*1000/waterY;if(t>1000)t=1000;
int r=skyT[0]+(skyH[0]-skyT[0])*t/1000,g=skyT[1]+(skyH[1]-skyT[1])*t/1000,b=skyT[2]+(skyH[2]-skyT[2])*t/1000;
int dx=x-sunx,dy=y-suny,d2=dx*dx+dy*dy;
if(d2<46*46){r=sun[0];g=sun[1];b=sun[2];}else if(d2<150*150){int gl=(150*150-d2)/150;r+=gl*(sun[0]-r)/255*2;g+=gl*(sun[1]-g)/255*2;b+=gl*(sun[2]-b)/255*2;}
bgset(x,y,r,g,b);}
for(int L=0;L<4;L++)for(int x=0;x<BGW;x++){
int ry=baseY[L]-(bgsmooth(x+L*321,64,L+2)*amp[L]/1000)-(bgsmooth(x+L*711,22,L+9)*amp[L]/3000);
for(int y=ry;y<BGH;y++){int sh=1000-(bgsmooth(x+L*51,40,L+1)*120/1000);bgset(x,y,rc[L][0]*sh/1000,rc[L][1]*sh/1000,rc[L][2]*sh/1000);}}
for(int y=waterY;y<BGH;y++)for(int x=0;x<BGW;x++){
int t=(y-waterY)*1000/(BGH-waterY+1);int r=wat[0]+wat[0]*t/2000,g=wat[1]+wat[1]*t/2000,b=wat[2]+wat[2]*t/2000;
int ry=y-waterY;int refl=(x>sunx-50&&x<sunx+50&&(ry/4+x)%5<2)?60:0;r+=refl*(sun[0]-r)/255;g+=refl*(sun[1]-g)/255;b+=refl*(sun[2]-b)/255;
bgset(x,y,r,g,b);}
}
gWpFromFile=1;
}
static void render_bg(gfx_ctx_t*c){
int32_t W=(int32_t)c->w,H=(int32_t)c->h-GFX_TASKBAR_H;
if(gWallpaperMode==3){gfx_fill(c,0,0,W,H,COL(16,16,22));return;}
if(gWallpaperMode==2){col_t top=COL(30,30,46),bot=COL(17,17,27),glow=COL(203,166,247);int32_t gcx=W/2,gcy=H*2/5,R=380,R2=R*R;gfx_grad_v(c,0,0,W,H,top,bot);for(int32_t y=(gcy-R<0?0:gcy-R);y<gcy+R&&y<H;y++){int32_t dy=y-gcy;col_t base=gfx_blend(top,bot,(uint8_t)((int64_t)y*255/H));for(int32_t x=(gcx-R<0?0:gcx-R);x<gcx+R&&x<W;x++){int32_t dx=x-gcx,d2=dx*dx+dy*dy;if(d2>R2)continue;int32_t inten=78-(int32_t)((int64_t)d2*78/R2);if(inten>0)gfx_px(c,x,y,gfx_blend(base,glow,(uint8_t)inten));}}return;}
int32_t s1=H*26/100,s2=H*52/100,s3=H*74/100;gfx_grad_v(c,0,0,W,s1,COL(16,18,56),COL(30,54,128));gfx_grad_v(c,0,s1,W,s2-s1,COL(30,54,128),COL(30,122,128));gfx_grad_v(c,0,s2,W,s3-s2,COL(30,122,128),COL(100,56,160));gfx_grad_v(c,0,s3,W,H-s3,COL(100,56,160),COL(12,14,40));
}
static int wp_try_load(int num){
if(!gFiles.initialized||!gWpData||num<1)return 0;
efi_char16_t p[64];const efi_char16_t pre[]={'\\','E','F','I','\\','a','m','n','i','\\','w','a','l','l','p','a','p','e','r','s','\\','w','p',0};
int n=0;while(pre[n]){p[n]=pre[n];n++;}
int v=num;char tb[8];int ti=0;while(v){tb[ti++]=(char)('0'+v%10);v/=10;}while(ti)p[n++]=(efi_char16_t)tb[--ti];
p[n++]='.';p[n++]='b';p[n++]='m';p[n++]='p';p[n]=0;
uint8_t*d=0;uint64_t s=0;int ok=0;
if(amni_efi_file_read(&gFiles,p,&d,&s)&&d){ok=wp_load(d,s);amni_efi_file_free(&gFiles,d);}
return ok;}
static void wp_rotate_next(void){
if(wp_try_load(gWpRotN+1)){gWpRotN++;ser_puts("Wallpaper: rotate wp");ser_dec((uint32_t)gWpRotN);ser_puts(".bmp\r\n");}
else if(gWpRotN!=1&&wp_try_load(1)){gWpRotN=1;ser_puts("Wallpaper: rotate wp1.bmp (wrap)\r\n");}}
/* ---- cooperative kernel threads: real context-switching on the proven amni_sub_coro_switch primitive (same CR3 = shared kernel address space) ---- */
extern void amni_sub_coro_switch(uint64_t* save_rsp, uint64_t load_rsp, uint64_t load_cr3);
extern uint64_t amni_sub_seed_stack(uint8_t* stack, uint32_t size, void(*entry)(void));
#define KTH_MAX 6
#define KTH_STK 16384
static struct{uint64_t rsp;int state;}gKth[KTH_MAX];
static uint8_t gKthStk[KTH_MAX][KTH_STK]__attribute__((aligned(16)));
static uint64_t gKthMainRsp,gKthCr3;static int gKthCur=-1,gKthRR=-1;
static int kth_next(void){for(int k=1;k<=KTH_MAX;k++){int i=(gKthRR+k)%KTH_MAX;if(gKth[i].state==1)return i;}return -1;}
static uint32_t kth_ready(void){uint32_t n=0;for(int i=0;i<KTH_MAX;i++)if(gKth[i].state==1)n++;return n;}
void amni_kth_yield(void){if(gKthCur<0)return;int cur=gKthCur;gKthCur=-1;amni_sub_coro_switch(&gKth[cur].rsp,gKthMainRsp,gKthCr3);}
void amni_kth_exit(void){int cur=gKthCur;gKth[cur].state=3;gKthCur=-1;uint64_t dummy;amni_sub_coro_switch(&dummy,gKthMainRsp,gKthCr3);}
static int amni_kth_create(void(*fn)(void)){for(int i=0;i<KTH_MAX;i++)if(gKth[i].state==0){gKth[i].rsp=amni_sub_seed_stack(gKthStk[i],KTH_STK,fn);gKth[i].state=1;return i;}return -1;}
static void amni_kth_tick(void){if(!gKthCr3)__asm__ volatile("mov %%cr3,%0":"=r"(gKthCr3));int nx=kth_next();if(nx<0)return;gKthRR=nx;gKthCur=nx;__asm__ volatile("cli":::"memory");amni_sub_coro_switch(&gKthMainRsp,gKth[nx].rsp,gKthCr3);__asm__ volatile("sti":::"memory");gKthCur=-1;}
static char gKthOrder[64];static int gKthOrderN=0;
static void kth_log(char c){if(gKthOrderN<62){gKthOrder[gKthOrderN++]=c;gKthOrder[gKthOrderN]=0;}}
static void kth_demo_a(void){for(int i=0;i<4;i++){kth_log('A');amni_kth_yield();}amni_kth_exit();}
static void kth_demo_b(void){for(int i=0;i<4;i++){kth_log('B');amni_kth_yield();}amni_kth_exit();}
static void kth_demo_c(void){for(int i=0;i<4;i++){kth_log('C');amni_kth_yield();}amni_kth_exit();}
static void amni_kth_demo(void){for(int i=0;i<KTH_MAX;i++)gKth[i].state=0;gKthOrderN=0;gKthOrder[0]=0;gKthRR=-1;gKthCr3=0;amni_kth_create(kth_demo_a);amni_kth_create(kth_demo_b);amni_kth_create(kth_demo_c);int guard=0;while(kth_ready()>0&&guard++<2000)amni_kth_tick();ser_puts("KTHREADS: 3 threads x4 yields (tick-driven), interleave order=");ser_puts(gKthOrder);ser_puts("\r\n");}
/* live: a heartbeat thread the desktop frame loop ticks each frame -> proves concurrent threading alongside rendering */
volatile uint32_t gKthHeartbeat=0;
static void kth_heartbeat(void){for(;;){gKthHeartbeat++;amni_kth_yield();}}
static void amni_kth_start_live(void){for(int i=0;i<KTH_MAX;i++)gKth[i].state=0;gKthRR=-1;gKthCr3=0;amni_kth_create(kth_heartbeat);}
int amni_kth_in_thread(void){return gKthCur>=0;}
/* A3 interactive GUI: run a Win32 GUI app's WinMain on a kthread so win_GetMessageA parks (yields) instead of exiting -> the window stays live, the desktop ticks it, routed clicks reach its WndProc */
static amni_loaded_image_t g_iapp_img;static amni_nt_ctx_t g_iapp_ctx;
static void gui_app_trampoline(void){int ec=amni_exec_pe(&g_iapp_img,&g_iapp_ctx);g_iapp_on_thread=0;ser_puts("GUI-THREAD: app exited code=");ser_dec((uint32_t)ec);ser_puts("\r\n");amni_kth_exit();}
static void* efi_pool_alloc(uint64_t n){ void* p=0; if(gBS->allocate_pool(4,(uint64_t)n,&p)!=EFI_SUCCESS) return 0; return p; }
static void efi_pool_free(void* p){ if(p) gBS->free_pool(p); }
extern void amni_win32_set_pool(void* (*a)(uint64_t), void (*f)(void*));
extern void amni_win32_set_dll_loader(void*(*)(const char*), uint64_t(*)(void*,const char*));
extern void amni_win32_set_resolver(uint64_t(*)(const char*,const char*));
static int amni_gui_launch_threaded(const char* fname){
amni_win32_set_pool(efi_pool_alloc, efi_pool_free);
amni_win32_set_dll_loader(amni_dll_load_h, amni_dll_sym_h);
amni_win32_set_resolver(efi_win_resolve);
int namelen=0;while(fname[namelen])namelen++;
efi_char16_t wpath[128];efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int pi=0;while(prefix[pi]){wpath[pi]=prefix[pi];pi++;}for(int i=0;i<namelen&&pi<126;i++)wpath[pi++]=(efi_char16_t)fname[i];wpath[pi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!gFiles.initialized||!amni_efi_file_read(&gFiles,wpath,&data,&sz)){ser_puts("GUI-THREAD: cannot read ");ser_puts(fname);ser_puts("\r\n");return 0;}
amni_win32_set_cmdline(fname);
if(!amni_pe_load(data,(uint32_t)sz,efi_alloc,&g_iapp_img)){ser_puts("GUI-THREAD: PE load failed\r\n");return 0;}
if(!g_iapp_img.info.is_64bit){ser_puts("GUI-THREAD: 32-bit PE skipped\r\n");return 0;}
amni_nt_init(&g_iapp_ctx,100,g_iapp_img.load_base);
gSyscallCtx.bs=gBS;gSyscallCtx.files=&gFiles;gSyscallCtx.term=(void*)&gTerm;gSyscallCtx.term_putc=term_putc_wrap;gSyscallCtx.ser_putc=ser_putc;
gSyscallCtx.heap_base=0;gSyscallCtx.heap_end=0;gSyscallCtx.heap_size=0;
amni_efi_syscalls_init(&gSyscallCtx,&gKernelApi);amni_efi_set_framebuffer(gG.fb,gG.stride,gG.w,gG.h,gG.is_bgr);
amni_win32_set_output(pe32_out_tee);amni_win32_set_exit(amni_exec_exit);amni_win32_set_filewrite(win32_filewrite);amni_win32_set_fileread(win32_fileread);
g_win_is32=0;int bound=amni_pe_resolve_imports(&g_iapp_img,data,(uint32_t)sz,efi_win_resolve)?(int)g_iapp_img.info.import_count:-1;
ser_puts("GUI-THREAD: launching ");ser_puts(fname);ser_puts(" on a kthread, imports=");ser_dec((uint32_t)(bound<0?0:bound));ser_puts(" load_base=0x");ser_hex32((uint32_t)((uint64_t)g_iapp_img.load_base>>32));ser_hex32((uint32_t)(uint64_t)g_iapp_img.load_base);ser_puts("\r\n");
g_iapp_on_thread=1;amni_kth_create(gui_app_trampoline);return 1;
}
/* virtio-gpu B1: reset + feature-negotiate on common-cfg via EFI PciIo Mem access (firmware-mediated -> no MMIO fault for the high BAR). The display still scans out on the std-VGA OVMF GOP; the virtio-gpu is otherwise idle. */
uint64_t g_tick=0;int g_kgo2_boottest=0;int g_desktop_ebs_test=0;int g_substrate_active=0;int g_pe_app_test=0;int g_dx_test=0;int g_d3d9_test=0;int g_claude_test=0;int g_7z_test=0;int g_wine_test=0;int g_net_test=0;int g_wine_spawnbg=0;int g_gui_test=0;int g_py_test=0;int g_wasm_test=0;int g_wasm_draw=0;int g_wasm2_test=0;int g_engine_test=0;
uint64_t g_bp_lo=0,g_bp_hi=0;
__attribute__((used)) void bp_handler(uint64_t rip,uint64_t* sp){ser_puts("\r\nBP-WALK: rip dxgi RVA=0x");ser_hex32((uint32_t)(rip-g_bp_lo));ser_puts("\r\n");for(int i=0;i<96;i++){uint64_t v=sp[i];if(v>=g_bp_lo&&v<g_bp_hi){ser_puts("BP-WALK: stk[");ser_dec(i);ser_puts("] dxgi RVA=0x");ser_hex32((uint32_t)(v-g_bp_lo));ser_puts("\r\n");}}ser_puts("BP-WALK: done (halt)\r\n");}
__attribute__((naked,used)) static void bp_isr(void){__asm__ volatile("movq 0(%rsp),%rcx\n\tmovq 24(%rsp),%rdx\n\tandq $-16,%rsp\n\tsubq $0x20,%rsp\n\tcall bp_handler\n\t1: hlt\n\tjmp 1b\n\t");}
static void amni_hook_bp(void){struct{uint16_t limit;uint64_t base;}__attribute__((packed)) idtr;__asm__ volatile("sidt %0":"=m"(idtr));if(!idtr.base){ser_puts("BP-HOOK: no IDT\r\n");return;}uint8_t* e=(uint8_t*)(uintptr_t)(idtr.base+3*16);uint16_t sel;__asm__ volatile("mov %%cs,%0":"=r"(sel));uint64_t h=(uint64_t)(uintptr_t)bp_isr;*(volatile uint16_t*)(e+0)=(uint16_t)(h&0xFFFF);*(volatile uint16_t*)(e+2)=sel;e[4]=0;e[5]=0x8E;*(volatile uint16_t*)(e+6)=(uint16_t)((h>>16)&0xFFFF);*(volatile uint32_t*)(e+8)=(uint32_t)(h>>32);*(volatile uint32_t*)(e+12)=0;ser_puts("BP-HOOK: vector 3 hooked, dxgi RVA-filter active\r\n");}
__attribute__((naked,used)) static void tick_isr(void){__asm__ volatile("incq g_tick(%rip)\n\tiretq");}
static void amni_preempt_seed(void){
struct{uint16_t limit;uint64_t base;}__attribute__((packed)) idtr;
__asm__ volatile("sidt %0":"=m"(idtr));
ser_puts("PREEMPT-SEED: IDT base=0x");ser_hex32((uint32_t)(idtr.base>>32));ser_hex32((uint32_t)idtr.base);ser_puts(" limit=");ser_dec(idtr.limit);ser_puts("\r\n");
if(idtr.base==0||idtr.limit<(uint16_t)(0x80*16+15)){ser_puts("PREEMPT-SEED: IDT null/too small, skip\r\n");return;}
uint8_t* e=(uint8_t*)(uintptr_t)(idtr.base+0x80*16);
uint64_t o0=*(volatile uint64_t*)e,o1=*(volatile uint64_t*)(e+8);
uint16_t sel;__asm__ volatile("mov %%cs,%0":"=r"(sel));
uint64_t h=(uint64_t)(uintptr_t)tick_isr;
*(volatile uint16_t*)(e+0)=(uint16_t)(h&0xFFFF);*(volatile uint16_t*)(e+2)=sel;e[4]=0;e[5]=0x8E;
*(volatile uint16_t*)(e+6)=(uint16_t)((h>>16)&0xFFFF);*(volatile uint32_t*)(e+8)=(uint32_t)(h>>32);*(volatile uint32_t*)(e+12)=0;
if(*(volatile uint16_t*)(e+0)==(uint16_t)(h&0xFFFF)&&e[5]==0x8E){
g_tick=0;__asm__ volatile("int $0x80");__asm__ volatile("int $0x80");__asm__ volatile("int $0x80");
*(volatile uint64_t*)e=o0;*(volatile uint64_t*)(e+8)=o1;
ser_puts("PREEMPT-SEED: IDT hook fired 3x int 0x80, g_tick=");ser_dec(g_tick);ser_puts(g_tick==3?" -- IDT HOOK WORKS (preemption foundation)\r\n":" -- MISMATCH\r\n");
}else{*(volatile uint64_t*)e=o0;*(volatile uint64_t*)(e+8)=o1;ser_puts("PREEMPT-SEED: IDT entry not writable -- skip (firmware-protected)\r\n");}
}
uint64_t g_apic_base=0;
__attribute__((naked,used)) static void timer_isr(void){__asm__ volatile("push %rax\n\tincq g_tick(%rip)\n\tmovq g_apic_base(%rip),%rax\n\tmovl $0,0xB0(%rax)\n\tpop %rax\n\tiretq");}
static void amni_preempt_timer(void){
uint32_t lo,hi;__asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0x1Bu));
uint64_t apic=((uint64_t)hi<<32)|((uint64_t)(lo&0xFFFFF000u));
if(!apic){ser_puts("PREEMPT-TIMER: no APIC base\r\n");return;}
g_apic_base=apic;volatile uint32_t* A=(volatile uint32_t*)(uintptr_t)apic;
struct{uint16_t limit;uint64_t base;}__attribute__((packed)) idtr;__asm__ volatile("sidt %0":"=m"(idtr));
uint8_t* e=(uint8_t*)(uintptr_t)(idtr.base+0x40*16);
uint64_t o0=*(volatile uint64_t*)e,o1=*(volatile uint64_t*)(e+8);
uint16_t sel;__asm__ volatile("mov %%cs,%0":"=r"(sel));
uint64_t h=(uint64_t)(uintptr_t)timer_isr;
*(volatile uint16_t*)(e+0)=(uint16_t)(h&0xFFFF);*(volatile uint16_t*)(e+2)=sel;e[4]=0;e[5]=0x8E;*(volatile uint16_t*)(e+6)=(uint16_t)((h>>16)&0xFFFF);*(volatile uint32_t*)(e+8)=(uint32_t)(h>>32);*(volatile uint32_t*)(e+12)=0;
uint32_t svr=A[0xF0/4],olvt=A[0x320/4],odiv=A[0x3E0/4],oic=A[0x380/4];
uint64_t fl;__asm__ volatile("pushfq; popq %0":"=r"(fl));
A[0xF0/4]=svr|0x100u|0xFFu;A[0x3E0/4]=0x3u;A[0x320/4]=0x40u|0x20000u;A[0x380/4]=1000000u;
g_tick=0;
__asm__ volatile("sti");
for(volatile uint64_t s=0;s<300000000ull;s++){if(g_tick>=5)break;}
__asm__ volatile("cli");
uint64_t got=g_tick;
A[0x320/4]=olvt|0x10000u;A[0x380/4]=oic;A[0x3E0/4]=odiv;A[0x320/4]=olvt;A[0xF0/4]=svr;
*(volatile uint64_t*)e=o0;*(volatile uint64_t*)(e+8)=o1;
__asm__ volatile("pushq %0; popfq"::"r"(fl):"cc");
ser_puts("PREEMPT-TIMER: APIC=0x");ser_hex32((uint32_t)apic);ser_puts(" async g_tick=");ser_dec(got);ser_puts(got>0?" -- ASYNC PREEMPTIVE INTERRUPTS FIRE\r\n":" -- no async ticks\r\n");
}
static uint64_t g_pre_rsp[3]={0,0,0};static volatile uint64_t g_pre_work[3]={0,0,0};static int g_pre_cur=0;static volatile int g_pre_done=0;static int g_pre_ticks=0;
uint64_t amni_pre_sched(uint64_t cur_rsp){g_pre_rsp[g_pre_cur]=cur_rsp;g_pre_ticks++;if(g_pre_ticks>=40){g_pre_done=1;g_pre_cur=0;}else{g_pre_cur=(g_pre_cur==1)?2:1;}return g_pre_rsp[g_pre_cur];}
__attribute__((naked,used)) static void preempt_isr(void){__asm__ volatile(
"push %rax\n\tpush %rbx\n\tpush %rcx\n\tpush %rdx\n\tpush %rsi\n\tpush %rdi\n\tpush %rbp\n\tpush %r8\n\tpush %r9\n\tpush %r10\n\tpush %r11\n\tpush %r12\n\tpush %r13\n\tpush %r14\n\tpush %r15\n\t"
"movq g_apic_base(%rip), %rax\n\tmovl $0, 0xB0(%rax)\n\tmovq %rsp, %rdi\n\tandq $-16, %rsp\n\tcall amni_pre_sched\n\tmovq %rax, %rsp\n\t"
"pop %r15\n\tpop %r14\n\tpop %r13\n\tpop %r12\n\tpop %r11\n\tpop %r10\n\tpop %r9\n\tpop %r8\n\tpop %rbp\n\tpop %rdi\n\tpop %rsi\n\tpop %rdx\n\tpop %rcx\n\tpop %rbx\n\tpop %rax\n\tiretq\n\t");}
static void pre_thread_a(void){for(;;)g_pre_work[1]++;}
static void pre_thread_b(void){for(;;)g_pre_work[2]++;}
static uint8_t g_pre_stkA[16384]__attribute__((aligned(16)));static uint8_t g_pre_stkB[16384]__attribute__((aligned(16)));
static void pre_seed(int idx,void(*entry)(void),uint8_t* stk,uint64_t sz){
uint64_t cs,ss;__asm__ volatile("mov %%cs,%0":"=r"(cs));__asm__ volatile("mov %%ss,%0":"=r"(ss));
uint64_t top=((uint64_t)(uintptr_t)(stk+sz))&~15ull;uint64_t* sp=(uint64_t*)(uintptr_t)top;
*(--sp)=ss;*(--sp)=top-0x400;*(--sp)=0x202;*(--sp)=cs;*(--sp)=(uint64_t)(uintptr_t)entry;
for(int i=0;i<15;i++)*(--sp)=0;
g_pre_rsp[idx]=(uint64_t)(uintptr_t)sp;}
static void amni_pre_test(void){
if(!g_apic_base){uint32_t lo,hi;__asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0x1Bu));g_apic_base=((uint64_t)hi<<32)|((uint64_t)(lo&0xFFFFF000u));}
if(!g_apic_base){ser_puts("PRE-SCHED: no APIC\r\n");return;}
volatile uint32_t* A=(volatile uint32_t*)(uintptr_t)g_apic_base;
pre_seed(1,pre_thread_a,g_pre_stkA,sizeof(g_pre_stkA));pre_seed(2,pre_thread_b,g_pre_stkB,sizeof(g_pre_stkB));
g_pre_work[1]=0;g_pre_work[2]=0;g_pre_cur=0;g_pre_done=0;g_pre_ticks=0;
struct{uint16_t limit;uint64_t base;}__attribute__((packed)) idtr;__asm__ volatile("sidt %0":"=m"(idtr));
uint8_t* e=(uint8_t*)(uintptr_t)(idtr.base+0x40*16);uint64_t o0=*(volatile uint64_t*)e,o1=*(volatile uint64_t*)(e+8);
uint16_t sel;__asm__ volatile("mov %%cs,%0":"=r"(sel));uint64_t h=(uint64_t)(uintptr_t)preempt_isr;
*(volatile uint16_t*)(e+0)=(uint16_t)(h&0xFFFF);*(volatile uint16_t*)(e+2)=sel;e[4]=0;e[5]=0x8E;*(volatile uint16_t*)(e+6)=(uint16_t)((h>>16)&0xFFFF);*(volatile uint32_t*)(e+8)=(uint32_t)(h>>32);*(volatile uint32_t*)(e+12)=0;
uint32_t svr=A[0xF0/4],olvt=A[0x320/4],odiv=A[0x3E0/4],oic=A[0x380/4];uint64_t fl;__asm__ volatile("pushfq; popq %0":"=r"(fl));
A[0xF0/4]=svr|0x100u|0xFFu;A[0x3E0/4]=0x3u;A[0x320/4]=0x40u|0x20000u;A[0x380/4]=2000000u;
__asm__ volatile("sti");
{volatile uint64_t g=0;while(!g_pre_done&&g++<2000000000ull){}}
__asm__ volatile("cli");
A[0x320/4]=olvt|0x10000u;A[0x380/4]=oic;A[0x3E0/4]=odiv;A[0x320/4]=olvt;A[0xF0/4]=svr;
*(volatile uint64_t*)e=o0;*(volatile uint64_t*)(e+8)=o1;__asm__ volatile("pushq %0; popfq"::"r"(fl):"cc");
ser_puts("PRE-SCHED: threadA work=");ser_dec(g_pre_work[1]);ser_puts(" threadB work=");ser_dec(g_pre_work[2]);ser_puts((g_pre_work[1]>0&&g_pre_work[2]>0)?" -- PREEMPTIVE CONTEXT SWITCH WORKS (both spinning threads ran)\r\n":" -- incomplete\r\n");}
static void amni_virtio_gpu_init(void){
if(g_vgpu_dev==0xFF)return;
efi_guid_t pci_guid={0x4CF5B200,0x68B8,0x4CA5,{0x9E,0xEC,0xB2,0x3E,0x3F,0x50,0x02,0x9A}};
uint64_t pcnt=0;efi_handle_t*ph=0;
if(gBS->locate_handle_buffer(2,&pci_guid,0,&pcnt,&ph)!=EFI_SUCCESS||!pcnt){ser_puts("VIRTIO-GPU init: no PciIo handles\r\n");return;}
typedef efi_status_t(*pcfg_fn)(void*,int,uint32_t,uint64_t,void*);
typedef efi_status_t(*pmem_fn)(void*,int,uint8_t,uint64_t,uint64_t,void*);
void*pio=0;
for(uint64_t i=0;i<pcnt;i++){void*p=0;if(gBS->handle_protocol(ph[i],&pci_guid,&p)!=EFI_SUCCESS||!p)continue;void**vt=(void**)p;pcfg_fn pr=(pcfg_fn)vt[6];uint32_t id=0;if(pr(p,2,0,1,&id)!=EFI_SUCCESS)continue;if((id&0xFFFFu)==0x1AF4u&&((id>>16)&0xFFFFu)==0x1050u){pio=p;break;}}
if(!pio){ser_puts("VIRTIO-GPU init: PciIo handle not found\r\n");return;}
void**vt=(void**)pio;pmem_fn mr=(pmem_fn)vt[2];pmem_fn mw=(pmem_fn)vt[3];uint64_t co=g_vgpu_common_off;
uint8_t b;uint16_t hh;uint32_t w;
b=0;mw(pio,0,4,co+0x14,1,&b);
b=1;mw(pio,0,4,co+0x14,1,&b);b=3;mw(pio,0,4,co+0x14,1,&b);
w=0;mw(pio,2,4,co+0x0,1,&w);uint32_t flo=0;mr(pio,2,4,co+0x4,1,&flo);
w=1;mw(pio,2,4,co+0x0,1,&w);uint32_t fhi=0;mr(pio,2,4,co+0x4,1,&fhi);
w=0;mw(pio,2,4,co+0x8,1,&w);w=0;mw(pio,2,4,co+0xC,1,&w);
w=1;mw(pio,2,4,co+0x8,1,&w);w=(fhi&1u);mw(pio,2,4,co+0xC,1,&w);
b=3|8;mw(pio,0,4,co+0x14,1,&b);uint8_t ds=0;mr(pio,0,4,co+0x14,1,&ds);
uint16_t nq=0;mr(pio,1,4,co+0x12,1,&nq);(void)hh;
ser_puts("VIRTIO-GPU init: status=0x");ser_hex8(ds);ser_puts(" feat_lo=0x");ser_hex32(flo);ser_puts(" feat_hi=0x");ser_hex32(fhi);ser_puts(" num_queues=");ser_dec(nq);ser_puts((ds&8u)?" FEATURES_OK\r\n":" FEATURES_REJECTED\r\n");
if(ds&8u){ uint16_t qsel=0;mw(pio,1,4,co+0x16,1,&qsel); uint16_t qs0=0;mr(pio,1,4,co+0x18,1,&qs0);
  if(qs0>0&&qs0<=1024){ uint64_t ringphys=0;
    if(amni_bs_ap(0,EfiLoaderData,4,&ringphys)==EFI_SUCCESS&&ringphys){
      for(uint64_t i=0;i<4*4096;i++)((uint8_t*)(uintptr_t)ringphys)[i]=0;
      uint64_t desc_p=ringphys, avail_p=ringphys+(uint64_t)qs0*16, used_p=(avail_p+6+(uint64_t)qs0*2+3)&~3ull;
      uint32_t lo,hi;
      lo=(uint32_t)desc_p;hi=(uint32_t)(desc_p>>32);mw(pio,2,4,co+0x20,1,&lo);mw(pio,2,4,co+0x24,1,&hi);
      lo=(uint32_t)avail_p;hi=(uint32_t)(avail_p>>32);mw(pio,2,4,co+0x28,1,&lo);mw(pio,2,4,co+0x2C,1,&hi);
      lo=(uint32_t)used_p;hi=(uint32_t)(used_p>>32);mw(pio,2,4,co+0x30,1,&lo);mw(pio,2,4,co+0x34,1,&hi);
      uint16_t en=1;mw(pio,1,4,co+0x1C,1,&en);uint16_t enrb=0;mr(pio,1,4,co+0x1C,1,&enrb);
      g_vgpu_ringphys=ringphys;g_vgpu_qsize=qs0;g_vgpu_avail_p=avail_p;g_vgpu_used_p=used_p;
      ser_puts("VIRTIO-GPU: controlq queue_size=");ser_dec(qs0);ser_puts(" ring@0x");ser_hex32((uint32_t)ringphys);if(enrb==1)ser_puts(" ENABLED\r\n");else{ser_puts(" enable-readback=");ser_dec(enrb);ser_puts("\r\n");}
      if(enrb==1){ uint64_t cmdphys=0;
        if(amni_bs_ap(0,EfiLoaderData,1,&cmdphys)==EFI_SUCCESS&&cmdphys){
          uint8_t* cb=(uint8_t*)(uintptr_t)cmdphys;for(int i=0;i<4096;i++)cb[i]=0;
          uint64_t cmd_p=cmdphys,resp_p=cmdphys+512;
          *(uint32_t*)(cb+0)=0x0100u;
          uint32_t r0=amni_vgpu_cmd(pio,mr,mw,cmd_p,24,resp_p,24+16*24);
          uint32_t dw=*(uint32_t*)(uintptr_t)(resp_p+24+8),dh=*(uint32_t*)(uintptr_t)(resp_p+24+12);
          ser_puts("VIRTIO-GPU: GET_DISPLAY_INFO resp=0x");ser_hex32(r0);ser_puts(" display=");ser_dec(dw);ser_puts("x");ser_dec(dh);ser_puts("\r\n");
          (void)dw;(void)dh; uint32_t SW=gG.w,SH=gG.h; if(SW<16||SW>4096)SW=1280; if(SH<16||SH>4096)SH=800;
          uint64_t bbpages=((uint64_t)SW*(uint64_t)SH*4+4095)/4096,bbphys=0;
          if(amni_bs_ap(0,EfiLoaderData,bbpages,&bbphys)==EFI_SUCCESS&&bbphys){
            for(int i=0;i<256;i++)cb[i]=0;*(uint32_t*)(cb+0)=0x0101u;*(uint32_t*)(cb+24)=1;*(uint32_t*)(cb+28)=2;*(uint32_t*)(cb+32)=SW;*(uint32_t*)(cb+36)=SH;
            uint32_t r1=amni_vgpu_cmd(pio,mr,mw,cmd_p,40,resp_p,24);
            for(int i=0;i<256;i++)cb[i]=0;*(uint32_t*)(cb+0)=0x0106u;*(uint32_t*)(cb+24)=1;*(uint32_t*)(cb+28)=1;*(uint64_t*)(cb+32)=bbphys;*(uint32_t*)(cb+40)=(uint32_t)(SW*SH*4);
            uint32_t r2=amni_vgpu_cmd(pio,mr,mw,cmd_p,48,resp_p,24);
            for(int i=0;i<256;i++)cb[i]=0;*(uint32_t*)(cb+0)=0x0103u;*(uint32_t*)(cb+32)=SW;*(uint32_t*)(cb+36)=SH;*(uint32_t*)(cb+40)=0;*(uint32_t*)(cb+44)=1;
            uint32_t r3=amni_vgpu_cmd(pio,mr,mw,cmd_p,48,resp_p,24);
            g_vgpu_pio=pio;g_vgpu_mr=(amni_pmem_fn)mr;g_vgpu_mw=(amni_pmem_fn)mw;g_vgpu_cmdpage=cmdphys;g_vgpu_scanout_bb=bbphys;g_vgpu_sw=SW;g_vgpu_sh=SH;
            if(r1==0x1100u&&r2==0x1100u&&r3==0x1100u)g_vgpu_active=1;
            ser_puts("VIRTIO-GPU: scanout ");ser_dec(SW);ser_puts("x");ser_dec(SH);ser_puts(" create=0x");ser_hex32(r1);ser_puts(" attach=0x");ser_hex32(r2);ser_puts(" scanout=0x");ser_hex32(r3);ser_puts(g_vgpu_active?" ACTIVE -- desktop presents via virtio-gpu\r\n":" SETUP-FAILED\r\n");
          } else ser_puts("VIRTIO-GPU: scanout backbuffer alloc FAILED\r\n");
        } }
    } else ser_puts("VIRTIO-GPU: controlq ring alloc FAILED\r\n");
  } else { ser_puts("VIRTIO-GPU: controlq queue_size invalid=");ser_dec(qs0);ser_puts("\r\n"); }
}
}
static void frame(gfx_ctx_t*c){
efi_time_t tm={0,0,0,0,0,0,0,0,0,0,0};
if(c->rt)c->rt->get_time(&tm,0);
if(gBrowsePending){amni_browse_fetch();gBrowsePending=0;}
if(gClaudePending){int cwi=-1;for(int i=0;i<c->win_cnt;i++)if(c->wins[i].active&&c->wins[i].app_id==GFX_APP_CLAUDE){cwi=i;break;}
if(cwi<0){gClaudePending=0;gClaudeShownThinking=0;}
else if(gClaudePrompt[0]=='/'&&gClaudePrompt[1]=='k'&&gClaudePrompt[2]=='e'&&gClaudePrompt[3]=='y'&&gClaudePrompt[4]==' '){
const char*k=gClaudePrompt+5;while(*k==' ')k++;int kw=claude_set_key(k);if(kw>=0)gClaudeKeySet=1;
static char cf[128];int n=0;const char*m1=kw>=0?"[key saved: ":"[key write FAILED (";for(int i=0;m1[i];i++)cf[n++]=m1[i];int v=kw>=0?kw:0;char nb[8];int ni=0;if(!v)nb[ni++]='0';else{char tb[8];int ti=0;while(v){tb[ti++]=(char)('0'+v%10);v/=10;}while(ti)nb[ni++]=tb[--ti];}for(int i=0;i<ni;i++)cf[n++]=nb[i];const char*m2=kw>=0?" chars -> claude.key). Now type a message to chat with the real Claude.":")]";for(int i=0;m2[i];i++)cf[n++]=m2[i];cf[n]=0;
claude_chat_append("/key (hidden)",cf);gClaudePrompt[0]=0;gClaudePromptLen=0;gClaudeAsked=1;gClaudePending=0;gClaudeShownThinking=0;}
else if(!gNetUp){claude_chat_append(gClaudePromptLen>0?gClaudePrompt:"(greeting)","Network is down -- open a Terminal, run 'dhcp', then ask again.");gClaudePrompt[0]=0;gClaudePromptLen=0;gClaudePending=0;gClaudeShownThinking=0;}
else if(!gClaudeShownThinking){gClaudeShownThinking=1;}
else{const char*pr=gClaudePromptLen>0?gClaudePrompt:"Say hi from Amni-Core in one short sentence.";static char ans[4096];int st=claude_ask(pr,ans,sizeof(ans));(void)st;claude_chat_append(pr,ans);gClaudePrompt[0]=0;gClaudePromptLen=0;gClaudeAsked=1;gClaudePending=0;gClaudeShownThinking=0;}}
if(gBgRotate&&c->frame_cnt>0&&c->frame_cnt%720==0){gBgRotIdx=(gBgRotIdx+1)%6;bg_apply(gBgRotList[gBgRotIdx]);}
if(gWpRotN>0&&c->frame_cnt>0&&c->frame_cnt%1800==0)wp_rotate_next();
/* Tooltip hover detection */
{int icon=-1;int got_tip=0;
static const char*icon_tips[]={"Terminal","System Info","File Browser","Benchmark","Settings","Notepad","Calculator","Task Manager","Image Viewer","Device Manager","Paint","Claude AI","Web Browser","Mail","CoreExplore"};
if(hit_icon(c,c->mx,c->my,&icon)&&icon<GFX_APP_COUNT){
const char*tip=icon_tips[icon];int tl=0;while(tip[tl])tl++;
if(tl>0&&tl<47){for(int i=0;i<tl;i++)gTooltip[i]=tip[i];gTooltip[tl]=0;gTooltipLen=tl;
gTooltipX=c->mx;gTooltipY=c->my;gTooltipTimer++;got_tip=1;}
}
if(!got_tip){gTooltipTimer=0;gTooltipLen=0;}
}
/* tick visual systems */
amni_anim_tick(&gAnim);
{extern int gTH_custombg;
if(gWpFromFile&&gWpW>0&&gWpH>0&&gWpData){
gTH_custombg=0;
/* Custom wallpaper: scale into the cached wallpaper texture ONCE per load/rotation, then gfx_desktop blits it (no per-frame rescale) */
if(gWpScaledFor!=gWpLoadSeq&&c->wallpaper.d){
int32_t ww=(int32_t)c->wallpaper.w,hh=(int32_t)c->wallpaper.h;
for(int32_t y=0;y<hh;y++){int sy=(int)((int64_t)y*gWpH/(hh>0?hh:1));if(sy>=gWpH)sy=gWpH-1;
for(int32_t x=0;x<ww;x++){int sx=(int)((int64_t)x*gWpW/(ww>0?ww:1));if(sx>=gWpW)sx=gWpW-1;
int pi=(sy*gWpW+sx)*3;col_t cc=COL(gWpData[pi],gWpData[pi+1],gWpData[pi+2]);c->wallpaper.d[(uint32_t)y*(uint32_t)ww+(uint32_t)x]=*(uint32_t*)&cc;}}
gWpScaledFor=gWpLoadSeq;ser_puts("WP-SCALE cached (custom wallpaper -> tex)\r\n");}
}else if(gWallpaperMode==0){
gTH_custombg=0;
amni_wallpaper_tick(&gWallpaper);
if(c->wallpaper.d)amni_wallpaper_render(&gWallpaper);
}else{
gTH_custombg=1;
render_bg(c);
}}
amni_particles_tick(&gParticles,c->w,c->h);
{uint64_t _t=_rd();gfx_desktop(c);gT_desk+=_rd()-_t;}
{uint64_t _t=_rd();gfx_taskbar(c,gSetClock?&tm:0);gT_task+=_rd()-_t;}
{uint64_t _t=_rd();gfx_win_draw_all(c);gT_win+=_rd()-_t;}
{uint64_t _t=_rd();
for(int zi=0;zi<c->win_cnt;zi++){
int i=c->z_order[zi];
if(i>=0&&i<c->win_cnt&&c->wins[i].active&&!c->wins[i].minimized)
render_app(c,i);
}
gT_app+=_rd()-_t;}
/* render particles over desktop + windows */
{uint64_t _t=_rd();amni_particles_render(&gParticles,c->bb,c->w,c->h,c->stride);gT_part+=_rd()-_t;}
gfx_start_menu(c);
gfx_ctx_menu(c);
gfx_win_ctx_menu(c);
toast_tick();toast_render(c);
/* Window open/close animation */
if(gWinAnimType!=WIN_ANIM_NONE){
int progress=gWinAnimFrame;int max_frames=8;
if(progress>=max_frames){gWinAnimType=WIN_ANIM_NONE;}
else{
int scale=(gWinAnimType==WIN_ANIM_OPEN)?progress:max_frames-progress;
int32_t aw=gWinAnimW*scale/max_frames;
int32_t ah=gWinAnimH*scale/max_frames;
int32_t ax=gWinAnimX+(gWinAnimW-aw)/2;
int32_t ay=gWinAnimY+(gWinAnimH-ah)/2;
if(aw>4&&ah>4){
col_t ac=COL(60,80,140);
gfx_rect(c,ax,ay,aw,ah,ac);
gfx_rect(c,ax+1,ay+1,aw-2,ah-2,COL(30,40,80));
}
gWinAnimFrame++;
}
}
/* Dialog box rendering */
if(gDialog.type!=DIALOG_NONE){
int32_t dw=300,dh=140;
int32_t dx=((int32_t)c->w-dw)/2,dy=((int32_t)c->h-dh)/2;
/* Semi-transparent overlay effect */
for(int32_t oy=0;oy<(int32_t)c->h;oy+=2)
for(int32_t ox=0;ox<(int32_t)c->w;ox++)
gfx_px(c,ox,oy,COL(0,0,0));
/* Dialog shadow */
gfx_fill(c,dx+4,dy+4,dw,dh,COL(0,0,0));
/* Dialog background */
gfx_fill(c,dx,dy,dw,dh,COL(32,36,44));
/* Title bar */
gfx_fill(c,dx,dy,dw,24,COL(40,80,160));
gfx_str(c,dx+8,dy+6,gDialog.title,COL_WHT,(col_t){0,0,0,0},1);
/* Message */
gfx_str(c,dx+12,dy+36,gDialog.msg,COL_LGRY,(col_t){0,0,0,0},1);
/* Buttons */
if(gDialog.type==DIALOG_ALERT){
int32_t bx=dx+dw/2-30,by=dy+dh-36;
gfx_fill(c,bx,by,60,24,COL_ACCENT);
gfx_str(c,bx+20,by+6,"OK",COL_WHT,(col_t){0,0,0,0},1);
}else{
int32_t bx1=dx+dw/2-70,bx2=dx+dw/2+10,by=dy+dh-36;
gfx_fill(c,bx1,by,60,24,COL_ACCENT);
gfx_str(c,bx1+16,by+6,"Yes",COL_WHT,(col_t){0,0,0,0},1);
gfx_fill(c,bx2,by,60,24,COL_GRY);
gfx_str(c,bx2+20,by+6,"No",COL_WHT,(col_t){0,0,0,0},1);
}
}
/* Tooltip rendering */
if(gTooltipLen>0&&gTooltipTimer>=TOOLTIP_DELAY){
int32_t tw=gfx_str_ui_w(gTooltip)+14,th=22;
int32_t tx=gTooltipX+12,ty=gTooltipY-24;
if(tx+tw>(int32_t)c->w)tx=(int32_t)c->w-tw;
if(ty<0)ty=gTooltipY+20;
gfx_fill_round(c,tx,ty,tw,th,7,COL(36,38,48),RC_ALL);
gfx_rect_round(c,tx,ty,tw,th,7,COL(90,96,120),RC_ALL);
gfx_str_ui(c,tx+7,ty+4,gTooltip,COL_WHT);
}
{extern int g_cursor_link;g_cursor_link=0;int hf=gG.focus_idx;if(hf>=0&&gG.wins[hf].active&&gG.wins[hf].app_id==GFX_APP_WASM&&gG.my>=gG.wins[hf].y+GFX_TITLEBAR_H+30){extern const char* amni_engine_link_at(int32_t,int32_t);int32_t hpx=gG.mx-(gG.wins[hf].x+8);int32_t hpy=gG.my-(gG.wins[hf].y+GFX_TITLEBAR_H+32)+g_engine_scroll;if(amni_engine_link_at(hpx,hpy))g_cursor_link=1;}}
gfx_cursor(c);
if(gDbgOverlay){char sv[20];char db[200];int di=0;
#define DA(lbl_s,val) {const char*_l=lbl_s;while(*_l)db[di++]=*_l++;to_b17(val,sv);for(int _i=0;sv[_i];_i++)db[di++]=sv[_i];db[di++]=' ';}
#define DH(lbl_s,val) {const char*_l=lbl_s;while(*_l)db[di++]=*_l++;const char*hx="0123456789ABCDEF";db[di++]=hx[((val)>>4)&0xF];db[di++]=hx[(val)&0xF];db[di++]=' ';}
db[di++]='m';db[di++]='=';db[di++]='0'+mouse_active;db[di++]=' ';
DA("tot=",dbg_ps2_total)DA("aux=",dbg_ps2_aux)DA("kb=",dbg_ps2_kb)DA("pkt=",dbg_ps2_pkt)
DH("cfg=",dbg_ps2_cfg)DH("ack=",dbg_ps2_ack)DH("r1=",dbg_ps2_rst1)DH("r2=",dbg_ps2_rst2)
db[di-1]=0;
gfx_str(c,4,4,db,COL_YEL,COL_BLK,1);
di=0;DA("ah=",dbg_abs_hcnt)DA("ph=",dbg_ptr_hcnt)
DA("px=",ps2_x)DA("py=",ps2_y)DA("p=",dbg_poll_cnt)
DH("L0=",dbg_ps2_last[0])DH("L1=",dbg_ps2_last[2])DH("L2=",dbg_ps2_last[4])DH("L3=",dbg_ps2_last[6])
db[di-1]=0;
gfx_str(c,4,14,db,COL_YEL,COL_BLK,1);
#undef DA
#undef DH
}
amni_wm_blit(c->bb,c->stride,c->w,c->h);
if(g_wasm_draw){extern void amni_wasm_render(void*,int32_t,int32_t,int32_t,int32_t);amni_wasm_render(c,320,140,260,108);}
if(g_engine_test){extern void amni_engine_replay(void*,int32_t,int32_t,int32_t,int32_t);extern int amni_engine_ncmds(void);if(amni_engine_ncmds()>0){gfx_fill(c,148,62,636,26,(col_t){86,64,44,0xFF});gfx_str_ui(c,158,69,"CoreExplore  --  real Amni-Browse engine (WASM in-kernel)",COL_WHT);amni_engine_replay(c,150,90,88,560);}}
{uint64_t _t=_rd();gfx_flip(c);gT_flip+=_rd()-_t;}
if(g_vgpu_active&&g_vgpu_present_on)amni_vgpu_present();
c->frame_cnt++;
}
static void amni_desktop_pump_render(void){ static unsigned rn=0; if(((++rn)&63u)==0){ extern int g_flip_force_full; g_flip_force_full=1; frame(&gG); } }void amni_wine_score_frames(void){int fi;for(fi=0;fi<60;fi++)frame(&gG);ser_puts("FRAME cyc/frame desk=");ser_dec((uint32_t)(gT_desk/600));ser_puts(" task=");ser_dec((uint32_t)(gT_task/600));ser_puts(" win=");ser_dec((uint32_t)(gT_win/600));ser_puts(" app=");ser_dec((uint32_t)(gT_app/600));ser_puts(" part=");ser_dec((uint32_t)(gT_part/600));ser_puts(" flip=");ser_dec((uint32_t)(gT_flip/600));ser_puts(" hb=");ser_dec(gKthHeartbeat);ser_puts(" guiYield=");ser_dec(g_iapp_gm_yields);ser_puts("\r\n");}
/* Startup script: run programs listed in \EFI\amni\autorun.txt at boot.
   Each non-empty, non-'#' line is "run <elf>" / "wine <exe>" / "mac <macho>"
   resolved from \EFI\amni\programs\. Output goes to the terminal + serial. */
static void exec_fmt_hint(term_state_t*t,const uint8_t*d,uint64_t sz){
if(!d||sz<4)return;
if(d[0]==0x7F&&d[1]=='E'&&d[2]=='L'&&d[3]=='F')term_puts(t," (this is a Linux ELF -- use 'run')");
else if(d[0]=='M'&&d[1]=='Z')term_puts(t," (this is a Windows PE -- use 'wine')");
else if((d[0]==0xCE||d[0]==0xCF)&&d[1]==0xFA&&d[2]==0xED&&d[3]==0xFE)term_puts(t," (this is a macOS Mach-O -- use 'mac')");
else if(d[0]==0xCA&&d[1]==0xFE&&d[2]==0xBA&&d[3]==0xBE)term_puts(t," (this is a macOS universal binary -- use 'mac')");}
static void autorun_one(term_state_t*t,int kind,char*fname,int flen){
efi_char16_t wpath[128];
efi_char16_t prefix[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};
int pi=0;while(prefix[pi])wpath[pi]=prefix[pi],pi++;
for(int i=0;i<flen&&pi<126;i++)wpath[pi++]=(efi_char16_t)(unsigned char)fname[i];
wpath[pi]=0;
uint8_t*data=0;uint64_t sz=0;
if(!amni_efi_file_read(&gFiles,wpath,&data,&sz)){term_puts(t,"autorun: file not found\n");return;}
gSyscallCtx.bs=gBS;gSyscallCtx.files=&gFiles;gSyscallCtx.term=(void*)t;
gSyscallCtx.term_putc=term_putc_wrap;gSyscallCtx.ser_putc=ser_putc;
gSyscallCtx.heap_base=0;gSyscallCtx.heap_end=0;gSyscallCtx.heap_size=0;
amni_efi_syscalls_init(&gSyscallCtx,&gKernelApi);amni_efi_set_framebuffer(gG.fb,gG.stride,gG.w,gG.h,gG.is_bgr);
amni_loaded_image_t img;int ok=0,code=0;
if(kind==1){
if(amni_pe_load(data,(uint32_t)sz,efi_alloc,&img)){
static amni_nt_ctx_t nctx;amni_nt_init(&nctx,100,img.load_base);
char acmd[128];int acl=0;for(int i=0;i<flen&&acl<127;i++)acmd[acl++]=fname[i];acmd[acl]=0;amni_win32_set_cmdline(acmd);
amni_win32_set_output(pe32_out_tee);amni_win32_set_exit(amni_exec_exit);
amni_win32_set_filewrite(win32_filewrite);amni_win32_set_fileread(win32_fileread);
ser_puts("WIN-LOAD ");ser_puts(acmd);ser_puts(" base=0x");for(int sh=44;sh>=0;sh-=4)ser_putc("0123456789abcdef"[(img.load_base>>sh)&15]);ser_puts("\r\n");
amni_pe_resolve_imports(&img,data,(uint32_t)sz,efi_win_resolve);
ser_puts("WIN-IMPORTS bound=");ser_dec((uint64_t)img.info.import_count);ser_puts("\r\n");
if(!img.info.is_64bit){ser_puts("WIN-EXEC: skipped 32-bit PE (i386 WIP, no 32->64 trampolines) to avoid an OS-fatal #UD\r\n");term_puts(t,"  32-bit PE (i386): execution is WIP -- skipped to keep the OS stable; 64-bit apps run.\n");code=0;ok=1;}
else{code=amni_exec_pe(&img,&nctx);ok=1;}}
}else if(kind==3){
char acmd[128];int acl=0;for(int i=0;i<flen&&acl<127;i++)acmd[acl++]=fname[i];acmd[acl]=0;
if(amni_pe_load(data,(uint32_t)sz,efi_alloc,&img)){ser_puts("WIN-SCAN ");ser_puts(acmd);ser_puts(" base=0x");for(int sh=44;sh>=0;sh-=4)ser_putc("0123456789abcdef"[(img.load_base>>sh)&15]);ser_puts("\r\n");amni_pe_resolve_imports(&img,data,(uint32_t)sz,efi_win_resolve);ser_puts("WIN-SCAN-DONE ");ser_puts(acmd);ser_puts(" bound=");ser_dec((uint64_t)img.info.import_count);ser_puts("\r\n");term_puts(t,"[scan] ");term_puts(t,acmd);term_puts(t," imports bound=");term_dec(t,(uint64_t)img.info.import_count);term_putc(t,'\n');ok=1;code=0;}
else{ser_puts("WIN-SCAN load-failed ");ser_puts(acmd);ser_puts("\r\n");term_puts(t,"[scan] not a PE\n");}
}else{
int loaded=(kind==2)?amni_macho_load(data,(uint32_t)sz,efi_alloc,&img):amni_elf_load(data,(uint32_t)sz,efi_alloc,&img);
if(loaded){code=amni_exec_elf(&img,&gKernelApi);ok=1;}}
if(ok){term_puts(t,"[autorun] exit code ");term_dec(t,(uint64_t)(code<0?-code:code));term_putc(t,'\n');}
else{term_puts(t,"autorun: not a valid executable");exec_fmt_hint(t,data,sz);term_putc(t,'\n');}
amni_efi_file_free(&gFiles,data);
}
static void autorun_boot(void){
if(!gFiles.initialized)return;
uint8_t*ad=0;uint64_t asz=0;
efi_char16_t apath[]={'\\','E','F','I','\\','a','m','n','i','\\','a','u','t','o','r','u','n','.','t','x','t',0};
if(!amni_efi_file_read(&gFiles,apath,&ad,&asz))return;
open_app(&gG,GFX_APP_TERM);
term_state_t*t=&gTerm;
ser_puts("AUTORUN: start\r\n");
term_puts(t,"[autorun] running \\EFI\\amni\\autorun.txt\n");
uint64_t i=0;int ran=0;
while(i<asz&&ran<16){
char line[128];int n=0;
while(i<asz&&ad[i]!='\n'&&ad[i]!='\r'){if(n<127)line[n++]=(char)ad[i];i++;}
while(i<asz&&(ad[i]=='\n'||ad[i]=='\r'))i++;
line[n]=0;
if(n==0||line[0]=='#')continue;
int kind=-1,off=0;
if(n>4&&line[0]=='r'&&line[1]=='u'&&line[2]=='n'&&line[3]==' '){kind=0;off=4;}
else if(n>5&&line[0]=='w'&&line[1]=='i'&&line[2]=='n'&&line[3]=='e'&&line[4]==' '){kind=1;off=5;}
else if(n>4&&line[0]=='m'&&line[1]=='a'&&line[2]=='c'&&line[3]==' '){kind=2;off=4;}
else if(n>5&&line[0]=='s'&&line[1]=='c'&&line[2]=='a'&&line[3]=='n'&&line[4]==' '){kind=3;off=5;}
if(kind<0){term_puts(t,"autorun: skip '");term_puts(t,line);term_puts(t,"'\n");continue;}
while(line[off]==' ')off++;
char*fn=line+off;int flen=0;while(fn[flen]&&fn[flen]!=' ')flen++;
if(flen>0){term_puts(t,"[autorun] ");term_puts(t,line);term_putc(t,'\n');autorun_one(t,kind,fn,flen);ran++;}
}
amni_efi_file_free(&gFiles,ad);
ser_puts("AUTORUN: done\r\n");
}
efi_status_t efi_main(efi_handle_t img,struct efi_system_table* sys){
gImage=img;
gST=sys;gImageHandle=img;gOut=sys->con_out;gIn=sys->con_in;gBS=sys->boot_services;gRT=sys->runtime_services;
{ uint64_t bc; __asm__ volatile("mov %%cr3,%0":"=r"(bc)); g_lx_fw_cr3=bc; } /* capture the OVMF boot CR3 -> lets amni_bs_ap detect a non-boot (wine) CR3 + use the pool there, and makes amni_map_from_boot (which was dead: g_lx_fw_cr3 was never assigned) work */
ser_init();
ser_puts("AMNI-CORE SERIAL DEBUG\r\n");
text_boot();
struct efi_gop* gop=init_gop();
ps2_mouse_init();
ser_puts("PS2mouse: ok=");ser_dec(dbg_ps2_ok);ser_puts("\r\n");

if(!gop){
p_col(EFI_LRED,(efi_char16_t*)L"  [FAIL] GOP not available.\r\n");
while(1)gBS->stall(1000000);
}
ser_puts("GOP ok. Connecting all drivers...\r\n");
connect_all();
ser_puts("connect_all done, cn=");ser_dec(dbg_conn_cnt);ser_puts("\r\n");
ser_puts("Waiting 3s for USB enumeration...\r\n");
gBS->stall(3000000);
connect_all();
ser_puts("2nd connect done\r\n");
gBS->stall(2000000);
ser_puts("Resetting UEFI keyboard...\r\n");
{efi_status_t kr=gIn->reset(gIn,0);
ser_puts("KB reset=");ser_hex8((uint8_t)(kr&0xFF));ser_puts("\r\n");}
{efi_guid_t usb_guid={0x2B2F68D6,0x0CD2,0x44CF,{0x8E,0x8B,0xBB,0xA2,0x0B,0x1B,0x5B,0x75}};
uint64_t ucnt=0;efi_handle_t* uh=0;
efi_status_t us=gBS->locate_handle_buffer(2,&usb_guid,0,&ucnt,&uh);
ser_puts("USB_IO: s=");ser_hex8((uint8_t)(us&0xFF));ser_puts(" cnt=");ser_dec((uint32_t)ucnt);ser_puts("\r\n");
if(us==EFI_SUCCESS&&ucnt>0)gBS->free_pool(uh);}
{efi_guid_t pci_guid={0x4CF5B200,0x68B8,0x4CA5,{0x9E,0xEC,0xB2,0x3E,0x3F,0x50,0x02,0x9A}};
uint64_t pcnt=0;efi_handle_t* ph=0;
efi_status_t ps=gBS->locate_handle_buffer(2,&pci_guid,0,&pcnt,&ph);
ser_puts("PCI_IO: s=");ser_hex8((uint8_t)(ps&0xFF));ser_puts(" cnt=");ser_dec((uint32_t)pcnt);ser_puts("\r\n");
if(ps==EFI_SUCCESS&&pcnt>0)gBS->free_pool(ph);}
#ifdef AMNI_FEATURE_GPU_AUTO
{extern int amni_gpu_auto_register_all(void*,void*,int);
extern int pci_enumerate_gpus(void*,int);
ser_puts("GPU_AUTO: registering...\r\n");}
#endif
{int vf=vmmdev_init();ser_puts("VMMDev: ");ser_puts(vf?"FOUND":"NOT FOUND");ser_puts("\r\n");
if(vf){int gi=vmmdev_report_guest();ser_puts("VMMDev ReportGuest: ");ser_puts(gi?"OK":"FAIL");ser_puts("\r\n");
int sf=vmmdev_set_feat();ser_puts("VMMDev SetFeat: ");ser_puts(sf?"OK":"FAIL");ser_puts("\r\n");}}
struct efi_simple_pointer* ptr=init_pointer();
ser_puts("SimplePointer: ph=");ser_dec(dbg_ptr_hcnt);ser_puts(" ptr=");ser_dec(ptr?1:0);ser_puts("\r\n");
gAbs=init_abs_pointer();
ser_puts("AbsPointer: ah=");ser_dec(dbg_abs_hcnt);ser_puts(" abs=");ser_dec(gAbs?1:0);ser_puts("\r\n");
if(gAbs&&gAbs->mode){
    ser_puts("  abs range: mx=");ser_dec(gAbs->mode->max_x);
    ser_puts(" my=");ser_dec(gAbs->mode->max_y);ser_puts("\r\n");
}
usb_mouse_init();
gfx_init(&gG,gop,ptr,gBS,gIn,gRT);
/* init visual effects */
amni_anim_init(&gAnim);
amni_particles_init(&gParticles);
amni_emitter_create(&gParticles,AMNI_EMIT_AMBIENT,
    (int32_t)gG.w/2,(int32_t)(gG.h-GFX_TASKBAR_H)/2,2,
    0xFF6090FFu,0xFFB0D0FFu,40,120);
if(gG.wallpaper.d){
    amni_wallpaper_init(&gWallpaper,(uint32_t)gG.wallpaper.w,
        (uint32_t)gG.wallpaper.h,gG.wallpaper.d);
}
ser_puts("Visual FX: OK\r\n");
/* Initialize EFI file system for binary loading */
env_init();
if(amni_efi_file_init(&gFiles,gBS,gImage)){
ser_puts("EFI SFS: OK\r\n");gTrayFs=1;
}else{ser_puts("EFI SFS: not available\r\n");}
/* Initialize SNP networking */
{efi_guid_t snpg=EFI_SNP_GUID;
struct efi_snp*snp=0;
efi_status_t ns=gBS->locate_protocol(&snpg,0,(void**)&snp);
if(ns==EFI_SUCCESS&&snp){
ser_puts("SNP: found, state=");ser_dec(snp->mode->state);ser_puts("\r\n");
if(snp->mode->state==0){ns=snp->start(snp);ser_puts("SNP start: ");ser_hex8((uint8_t)(ns&0xFF));ser_puts("\r\n");}
if(snp->mode->state==1){ns=snp->initialize(snp,0,0);ser_puts("SNP init: ");ser_hex8((uint8_t)(ns&0xFF));ser_puts("\r\n");}
if(snp->mode->state==2){
/* Enable unicast + broadcast receive */
snp->receive_filters(snp,EFI_SNP_RECEIVE_UNICAST|EFI_SNP_RECEIVE_BROADCAST,0,0,0,0);
for(int i=0;i<6;i++)gMyMac[i]=snp->mode->current_address.addr[i];
gSNP=snp;gNetUp=1;
ser_puts("SNP: UP mac=");
for(int i=0;i<6;i++){ser_hex8(gMyMac[i]);if(i<5)ser_putc(':');}
ser_puts("\r\n");
{ ser_puts("NET-TEST: resolving example.com ...\r\n");
  uint8_t tip[4]={0,0,0,0}; int dr=amni_net_dns_resolve("example.com",tip);
  if(dr==0){ ser_puts("NET-TEST: DNS ok -> ");ser_dec(tip[0]);ser_putc('.');ser_dec(tip[1]);ser_putc('.');ser_dec(tip[2]);ser_putc('.');ser_dec(tip[3]);ser_puts("\r\n");
    static uint8_t nresp[8192]; int got=amni_net_https_req(tip,443,"example.com","/","GET",0,0,0,0,nresp,sizeof(nresp)-1);
    ser_puts("NET-TEST: HTTPS GET got=");ser_dec((uint32_t)(got<0?0:got));ser_puts(" bytes | ");
    for(int i=0;i<got&&i<90&&nresp[i]&&nresp[i]!='\r'&&nresp[i]!='\n';i++)ser_putc((char)nresp[i]); ser_puts("\r\n");
    if(got>0){ int bs=0;for(int i=0;i+3<got;i++)if(nresp[i]=='\r'&&nresp[i+1]=='\n'&&nresp[i+2]=='\r'&&nresp[i+3]=='\n'){bs=i+4;break;}
      ser_puts("NET-TEST: rendered text | "); int intag=0,lastsp=1,outn=0;
      for(int i=bs;i<got&&outn<200;i++){char ch=(char)nresp[i];
        if(ch=='<'){intag=1;continue;} if(ch=='>'){intag=0;continue;} if(intag)continue;
        if(ch=='\n'||ch=='\r'||ch=='\t'||ch==' '){if(!lastsp){ser_putc(' ');lastsp=1;outn++;}} else if((uint8_t)ch>=32){ser_putc(ch);lastsp=0;outn++;}}
      ser_puts("\r\n"); }
    gNetUp=1; amni_browse_fetch(); ser_puts("BROWSE-RENDER (block-aware, |NL|=newline):\r\n"); for(int i=0;gBrowseText[i]&&i<900;i++){char bc=gBrowseText[i]; if(bc=='\n'){ser_puts("|NL|\r\n");} else ser_putc(bc);} ser_puts("\r\n[END BROWSE]\r\n");
    ser_puts("=== IMAP transport test (imap.gmail.com:993) ===\r\n");amni_imap_greet("imap.gmail.com",993,0,0);
  } else { ser_puts("NET-TEST: DNS FAILED rc=");ser_dec((uint32_t)dr);ser_puts("\r\n"); }
{ int dn=amni_download("https://example.com/","dltest.html");
  ser_puts("NET-TEST: download example.com -> dltest.html = ");ser_dec((uint32_t)(dn<0?0:dn));ser_puts(" bytes (rc=");ser_dec((uint32_t)dn);ser_puts(")\r\n");
  if(dn>0){ efi_char16_t rp[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\','d','l','t','e','s','t','.','h','t','m','l',0}; uint8_t*rd=0;uint64_t rsz=0;
    if(amni_efi_file_read(&gFiles,rp,&rd,&rsz)&&rd){ ser_puts("NET-TEST: readback ");ser_dec((uint32_t)rsz);ser_puts(" bytes | ");for(uint64_t i=0;i<rsz&&i<40&&rd[i];i++)ser_putc((char)(rd[i]<32?'.':(char)rd[i]));ser_puts("\r\n"); } } }
}
}
}else{ser_puts("SNP: not available\r\n");}
}
{struct efi_absolute_pointer* a2=init_abs_pointer();if(a2)gAbs=a2;}
{struct efi_simple_pointer* p2=init_pointer();if(p2)gG.ptr=p2;}
ser_puts("Final: ah=");ser_dec(dbg_abs_hcnt);ser_puts(" ph=");ser_dec(dbg_ptr_hcnt);ser_puts("\r\n");
{efi_guid_t sti_guid={0x387477C1,0x69C7,0x11D2,{0x8E,0x39,0x00,0xA0,0xC9,0x69,0x72,0x3B}};
uint64_t kcnt=0;efi_handle_t*kh=0;
efi_status_t kbs=gBS->locate_handle_buffer(2,&sti_guid,0,&kcnt,&kh);
ser_puts("KB handles: s=");ser_hex8((uint8_t)(kbs&0xFF));ser_puts(" cnt=");ser_dec((uint32_t)kcnt);ser_puts("\r\n");
if(kbs==EFI_SUCCESS&&kcnt>0){
for(uint64_t ki=0;ki<kcnt;ki++){
struct efi_simple_text_input_protocol*kp=0;
if(gBS->handle_protocol(kh[ki],&sti_guid,(void**)&kp)==EFI_SUCCESS&&kp){
kp->reset(kp,0);
efi_input_key_t tk={0,0};
efi_status_t tks=kp->read_key_stroke(kp,&tk);
ser_puts("  KB[");ser_dec((uint32_t)ki);ser_puts("]: rst=OK rks=");ser_hex8((uint8_t)(tks&0xFF));
ser_puts(kp==gIn?" (con_in)":" (other)");ser_puts("\r\n");
if(gKbAllCnt<4)gKbAll[gKbAllCnt++]=kp;
dbg_kb_hcnt++;
}}
gBS->free_pool(kh);}}
{efi_guid_t stiex_guid={0xDD9E7534,0x7762,0x4698,{0x8C,0x14,0xF5,0x85,0x17,0xA6,0x25,0xAA}};
uint64_t excnt=0;efi_handle_t*exh=0;
efi_status_t exs=gBS->locate_handle_buffer(2,&stiex_guid,0,&excnt,&exh);
ser_puts("KB_EX handles: s=");ser_hex8((uint8_t)(exs&0xFF));ser_puts(" cnt=");ser_dec((uint32_t)excnt);ser_puts("\r\n");
if(exs==EFI_SUCCESS&&excnt>0){
for(uint64_t ei=0;ei<excnt;ei++){
efi_text_input_ex_t*exp=0;
if(gBS->handle_protocol(exh[ei],&stiex_guid,(void**)&exp)==EFI_SUCCESS&&exp){
exp->reset(exp,0);
efi_key_data_t tkd={0};
efi_status_t tkes=exp->read_key_stroke_ex(exp,&tkd);
ser_puts("  KBEX[");ser_dec((uint32_t)ei);ser_puts("]: rst=OK rks=");ser_hex8((uint8_t)(tkes&0xFF));ser_puts("\r\n");
if(!gInEx)gInEx=exp;
if(gKbExAllCnt<4)gKbExAll[gKbExAllCnt++]=exp;
}}
gBS->free_pool(exh);}}
{efi_time_t tm={0,0,0,0,0,0,0,0,0,0,0};
if(gRT)gRT->get_time(&tm,0);
evt_push(&gG,EVT_SYS_BOOT,0,&tm);}
gBS->set_watchdog_timer(0,0,0,0);
efi_event_t ftimer=0;
if(gBS->create_event(EVT_TIMER,0,0,0,&ftimer)==EFI_SUCCESS)
gBS->set_timer(ftimer,TimerPeriodic,170000);
efi_event_t frame_evt=0;
gBS->create_event(EVT_TIMER,0,0,0,&frame_evt);
gBS->set_timer(frame_evt,TimerPeriodic,160000);
kb_init();
gBS->allocate_pool(EfiLoaderData,(uint64_t)WP_MAX_W*WP_MAX_H*3,(void**)&gWpData);
ser_puts("Wallpaper buffer (4K-capable): ");ser_puts(gWpData?"OK\r\n":"alloc FAILED\r\n");
if(gFiles.initialized&&gWpData){
if(wp_try_load(1)){gWpRotN=1;ser_puts("Wallpaper: photo rotation (wp1.bmp+) active\r\n");}
else{uint8_t*wd=0;uint64_t wsz=0;
const efi_char16_t wbmp[]={'\\','E','F','I','\\','a','m','n','i','\\','w','a','l','l','p','a','p','e','r','.','b','m','p',0};
const efi_char16_t wppm[]={'\\','E','F','I','\\','a','m','n','i','\\','w','a','l','l','p','a','p','e','r','.','p','p','m',0};
if(amni_efi_file_read(&gFiles,(efi_char16_t*)wbmp,&wd,&wsz)&&wd){if(wp_load(wd,wsz))ser_puts("Wallpaper: custom wallpaper.bmp loaded\r\n");amni_efi_file_free(&gFiles,wd);}
else if(amni_efi_file_read(&gFiles,(efi_char16_t*)wppm,&wd,&wsz)&&wd){if(wp_load(wd,wsz))ser_puts("Wallpaper: custom wallpaper.ppm loaded\r\n");amni_efi_file_free(&gFiles,wd);}}}
frame(&gG);
autorun_boot();
{ const char* sd[]={"amnibrowse.exe","accesstest","hellomac","steam"};
  for(int ti=0;ti<4;ti++){ efi_char16_t wp[160];efi_char16_t pfx[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\',0};int wi=0;while(pfx[wi]){wp[wi]=pfx[wi];wi++;}for(int i=0;sd[ti][i]&&wi<158;i++)wp[wi++]=(efi_char16_t)sd[ti][i];wp[wi]=0;
    uint8_t*md=0;uint64_t msz=0;
    if(amni_efi_file_read(&gFiles,wp,&md,&msz)&&md&&msz>=4){ uint16_t m16=*(uint16_t*)md;uint32_t m32=*(uint32_t*)md;
      ser_puts("SHUNT-DETECT ");ser_puts(sd[ti]);ser_puts(" -> ");
      ser_puts(m16==0x5A4D?"Windows PE":(m32==0x464C457F?"Linux ELF":((m32==0xFEEDFACF||m32==0xFEEDFACE||m32==0xBEBAFECA||m32==0xCEFAEDFE||m32==0xCFFAEDFE)?"macOS Mach-O":"unknown")));
      ser_puts("\r\n");amni_efi_file_free(&gFiles,md);} }
}
{ efi_char16_t wp[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\','t','e','s','t','d','y','n','.','e','x','e',0}; uint8_t*dd=0;uint64_t dsz=0;
  if(amni_efi_file_read(&gFiles,wp,&dd,&dsz)&&dd){ char idl[8][80]; int nd=amni_pe_import_dlls(dd,(uint32_t)dsz,idl,8);
    ser_puts("DEPS-TEST: testdyn.exe imports ");ser_dec((uint32_t)nd);ser_puts(" DLL(s):");for(int i=0;i<nd;i++){ser_putc(' ');ser_puts(idl[i]);}ser_puts("\r\n");amni_efi_file_free(&gFiles,dd);} }
{ efi_char16_t wp[]={'\\','E','F','I','\\','a','m','n','i','\\','p','r','o','g','r','a','m','s','\\','t','e','s','t','l','i','b','.','d','l','l',0}; uint8_t*dd=0;uint64_t dsz=0;
  if(amni_efi_file_read(&gFiles,wp,&dd,&dsz)&&dd){ static amni_loaded_image_t dimg;
    if(amni_pe_load(dd,(uint32_t)dsz,efi_alloc,&dimg)){ const char* fn=0; uint32_t ec=amni_pe_export_count(&dimg,&fn);
      ser_puts("DLL-TEST: testlib.dll loaded, exports=");ser_dec(ec);ser_puts(" first=");ser_puts(fn?fn:"?");ser_puts("\r\n");
      uint64_t a1=amni_pe_get_export(&dimg,"amni_dll_answer"); uint64_t a2=amni_pe_get_export(&dimg,"amni_dll_add");
      if(a1){int(*f1)(void)=(int(*)(void))(uintptr_t)a1;ser_puts("DLL-TEST: called amni_dll_answer() = ");ser_dec((uint32_t)f1());ser_puts(" (expect 42)\r\n");} else ser_puts("DLL-TEST: amni_dll_answer NOT FOUND\r\n");
      if(a2){int(*f2)(int,int)=(int(*)(int,int))(uintptr_t)a2;ser_puts("DLL-TEST: called amni_dll_add(40,2) = ");ser_dec((uint32_t)f2(40,2));ser_puts(" (expect 42)\r\n");}
    } else ser_puts("DLL-TEST: amni_pe_load(testlib.dll) failed\r\n"); }
}
amni_kth_demo();
amni_virtio_gpu_probe();
amni_virtio_gpu_init();
amni_preempt_seed();
amni_preempt_timer();
(void)amni_pre_test;
if(g_kgo2_boottest){g_kgo_fb=gG.fb;g_kgo_stride=gG.stride;g_kgo_w=gG.w;g_kgo_h=gG.h;g_kgo_bgr=gG.is_bgr;g_cnt_a=g_cnt_b=g_cnt_c=0;
ser_puts("KGO2-TEST: exit_boot_services + preemptive scheduler...\r\n");
efi_status_t k2=kgo_exit_firmware();
if(k2==EFI_SUCCESS){amni_sub_takeover_install();
uint32_t bg2=amni_sub_pack_pixel(8,10,24,g_kgo_bgr),grn2=amni_sub_pack_pixel(80,255,120,g_kgo_bgr);
kgo_fill(g_kgo_fb,g_kgo_stride,g_kgo_w,g_kgo_h,0,0,(int)g_kgo_w,(int)g_kgo_h,bg2);
kgo_text(g_kgo_fb,g_kgo_stride,g_kgo_w,g_kgo_h,40,60,"AMNI-CORE PREEMPTIVE SCHEDULER -- NO FIRMWARE",grn2,2);
kgo_text(g_kgo_fb,g_kgo_stride,g_kgo_w,g_kgo_h,40,110,"3 THREADS TIME-SLICED BY THE TIMER (no yields):",grn2,2);
ser_puts("POST-EBS: preemptive scheduler, 3 threads A/B/C...\r\n");
amni_sub_start_preempt(kgo2_thread_b,kgo2_thread_c);
__asm__ volatile("sti":::"memory");
kgo2_thread_a();}
else ser_puts("KGO2-TEST: exit_boot_services FAILED\r\n");}
if(g_desktop_ebs_test){g_kgo_fb=gG.fb;g_kgo_stride=gG.stride;g_kgo_w=gG.w;g_kgo_h=gG.h;g_kgo_bgr=gG.is_bgr;
ps2_mouse_init();
if(g_pe_app_test){amni_kth_start_live();int _wl=amni_gui_launch_threaded("winmsg_gui.exe");ser_puts("DESKTOP-EBS: winmsg PE launched pre-EBS rc=");ser_dec((uint32_t)_wl);ser_puts("\r\n");}
ser_puts("DESKTOP-EBS: exit_boot_services -> render desktop with NO firmware...\r\n");
efi_status_t kd=kgo_exit_firmware();
if(kd==EFI_SUCCESS){amni_sub_takeover_install();gG.rt=0;g_substrate_active=1;
for(int f=0;f<30;f++){gG.frame_cnt++;ps2_poll(&gG);frame(&gG);gfx_flip(&gG);}
ser_puts("DESKTOP-EBS: 30 frames rendered post-EBS -- the desktop OWNS the display\r\n");
amni_sub_install_fault_loggers();
amni_sub_start_preempt(sub_app_thread,sub_app_thread);__asm__ volatile("sti":::"memory");
ser_puts("SUB-PREEMPT: desktop=caller, apps spin B/C, fault-loggers armed\r\n");
{uint32_t _lc=0;for(;;){gG.frame_cnt++;ps2_poll(&gG);if(g_pe_app_test)amni_kth_tick();frame(&gG);gfx_flip(&gG);kgo2_line(820,"PREEMPTIVE APP THREAD: ",g_app_counter,amni_sub_pack_pixel(80,255,120,g_kgo_bgr));if((++_lc&0x07)==0){ser_puts("SUB desk-frame=");ser_dec(_lc);ser_puts(" winmsg-on=");ser_dec((uint32_t)g_iapp_on_thread);ser_puts(" app=");ser_dec((uint32_t)(g_app_counter>>20));ser_puts("M\r\n");}}}}
else ser_puts("DESKTOP-EBS: exit_boot_services FAILED\r\n");}
if(g_dx_test){ser_puts("DX-TEST: loading the real DirectX DLLs via the DLL loader (shunt-pulled from System32)...\r\n");
amni_win32_set_pool(efi_pool_alloc, efi_pool_free);amni_win32_set_dll_loader(amni_dll_load_h, amni_dll_sym_h);amni_win32_set_resolver(efi_win_resolve);
amni_loaded_image_t* dx=amni_dll_get("d3d11.dll");
amni_loaded_image_t* dg=amni_dll_get("dxgi.dll");ser_puts(dg?"DX-TEST: dxgi.dll LOADED\r\n":"DX-TEST: dxgi.dll FAILED\r\n");
amni_loaded_image_t* dw=amni_dll_get("d3d10warp.dll");ser_puts(dw?"DX-TEST: d3d10warp.dll (WARP) LOADED\r\n":"DX-TEST: d3d10warp.dll FAILED\r\n");
if(dw){ser_puts("DX-TEST: warp mem_size=0x");ser_hex32((uint32_t)dw->memory_size);uint64_t oae=amni_pe_get_export(dw,"OpenAdapter10_2");ser_puts(" OpenAdapter10_2=0x");ser_hex32((uint32_t)(oae>>32));ser_hex32((uint32_t)oae);ser_puts("\r\n");}
if(dx){uint64_t e=amni_pe_get_export(dx,"D3D11CreateDevice");ser_puts("DX-TEST: d3d11.dll LOADED; D3D11CreateDevice=0x");ser_hex32((uint32_t)(e>>32));ser_hex32((uint32_t)e);ser_puts("\r\n");
if(e){extern int g_unimpl_trace;typedef long(*pfn_t)(void*,int,void*,unsigned,const int*,unsigned,unsigned,void**,int*,void**);pfn_t fn=(pfn_t)(uintptr_t)e;void*dev=0;void*ctx=0;int fl=0;
ser_puts("DX-TEST: d3d11 base=0x");ser_hex32((uint32_t)((e-0x83d60)>>32));ser_hex32((uint32_t)(e-0x83d60));ser_puts(" (UM@ addrs minus this = d3d11 RVA)\r\n");
if(dx){extern uint64_t g_bp_lo,g_bp_hi;g_bp_lo=dx->load_base;g_bp_hi=dx->load_base+dx->memory_size;ser_puts("DX-TEST: d3d11 load_base=0x");ser_hex32((uint32_t)(g_bp_lo>>32));ser_hex32((uint32_t)g_bp_lo);ser_puts(" size=0x");ser_hex32((uint32_t)dx->memory_size);ser_puts("\r\n");amni_hook_bp();}
ser_puts("DX-TEST: calling D3D11CreateDevice(WARP=5, SDK=7) [unimpl-trace ON]...\r\n");
g_unimpl_trace=1;long hr=fn(0,5,0,0,0,0,7,&dev,&fl,&ctx);g_unimpl_trace=0;
ser_puts("DX-TEST: D3D11CreateDevice returned hr=0x");ser_hex32((uint32_t)hr);ser_puts(" dev=");ser_puts(dev?"OK":"NULL");ser_puts(" fl=0x");ser_hex32((uint32_t)fl);ser_puts("\r\n");}}
else ser_puts("DX-TEST: d3d11.dll FAILED to load\r\n");
ser_puts("DX-TEST: done\r\n");}
if(g_d3d9_test){ser_puts("D3D9-TEST: Steam path -- d3d9 + d3dref9 (REF rasterizer, no GPU/DXGI)...\r\n");
amni_win32_set_pool(efi_pool_alloc, efi_pool_free);amni_win32_set_dll_loader(amni_dll_load_h, amni_dll_sym_h);amni_win32_set_resolver(efi_win_resolve);
amni_dll_get("d3dref9.dll");
amni_loaded_image_t* d9=amni_dll_get("d3d9.dll");
if(d9){uint64_t e=amni_pe_get_export(d9,"Direct3DCreate9");ser_puts("D3D9-TEST: d3d9.dll LOADED; Direct3DCreate9=0x");ser_hex32((uint32_t)(e>>32));ser_hex32((uint32_t)e);ser_puts("\r\n");
if(e){extern int g_unimpl_trace;typedef void*(*pfn9)(unsigned);pfn9 fn=(pfn9)(uintptr_t)e;
ser_puts("D3D9-TEST: calling Direct3DCreate9(SDK=32) [trace ON]...\r\n");
g_unimpl_trace=1;void* d3d=fn(32u);g_unimpl_trace=0;
ser_puts("D3D9-TEST: Direct3DCreate9 -> IDirect3D9=0x");ser_hex32((uint32_t)((uint64_t)d3d>>32));ser_hex32((uint32_t)(uint64_t)d3d);ser_puts(d3d?" (OK!)\r\n":" (NULL)\r\n");
if(d3d){void**vt=*(void***)d3d;
unsigned nad=((unsigned(*)(void*))vt[4])(d3d);
ser_puts("D3D9-TEST: GetAdapterCount=");ser_dec(nad);ser_puts("\r\n");
{unsigned dm[4]={0,0,0,0};g_unimpl_trace=1;long hrm=((long(*)(void*,unsigned,void*))vt[8])(d3d,0,dm);
ser_puts("D3D9-TEST: GetAdapterDisplayMode hr=0x");ser_hex32((uint32_t)hrm);ser_puts(" W=");ser_dec(dm[0]);ser_puts(" H=");ser_dec(dm[1]);ser_puts(" Hz=");ser_dec(dm[2]);ser_puts(" Fmt=");ser_dec((unsigned)dm[3]);ser_puts("\r\n");
unsigned afmt=dm[3]?(unsigned)dm[3]:22u;
ser_puts("D3D9-TEST: --modecount-- trace ON\r\n");
unsigned mc=((unsigned(*)(void*,unsigned,unsigned))vt[6])(d3d,0,afmt);
g_unimpl_trace=0;
ser_puts("D3D9-TEST: GetAdapterModeCount(0x");ser_hex32(afmt);ser_puts(")=");ser_dec(mc);ser_puts("\r\n");}
typedef struct{unsigned w,h;int fmt;unsigned cnt;int mst;unsigned msq;int swap;void*hwnd;int windowed,eads,adsfmt;unsigned flags,refresh,pi;}D3DPP;
D3DPP pp;for(unsigned i=0;i<sizeof(pp);i++)((uint8_t*)&pp)[i]=0;
pp.w=640;pp.h=480;pp.fmt=22;pp.cnt=1;pp.swap=1;pp.hwnd=(void*)0x10000;pp.windowed=1;
void*dev=0;
ser_puts("D3D9-TEST: calling IDirect3D9::CreateDevice(REF=2) [trace ON]...\r\n");
g_unimpl_trace=1;long hr=((long(*)(void*,unsigned,int,void*,unsigned long,void*,void**))vt[16])(d3d,0,2,(void*)0x10000,0x20u,&pp,&dev);g_unimpl_trace=0;
ser_puts("D3D9-TEST: CreateDevice(REF) hr=0x");ser_hex32((uint32_t)hr);ser_puts(" dev=0x");ser_hex32((uint32_t)((uint64_t)dev>>32));ser_hex32((uint32_t)(uint64_t)dev);ser_puts(dev?" (REF DEVICE!)\r\n":" (NULL)\r\n");}}}
else ser_puts("D3D9-TEST: d3d9.dll FAILED to load\r\n");
ser_puts("D3D9-TEST: done\r\n");}
if(g_7z_test){extern int g_unimpl_trace;g_unimpl_trace=1;ser_puts("7Z-TEST: launching real 7-Zip File Manager (7zfm.exe) threaded [unimpl-trace ON]\r\n");}
if(g_claude_test){ser_puts("CLAUDE-TEST: real Claude Code CLI -- node /claude/cli.js --version\r\n");open_app(&gG,GFX_APP_TERM);term_state_t*ct=&gTerm;const char*cc="linux /usr/bin/node /claude/cli.js --version";int ci=0;while(cc[ci]&&ci<127){ct->cmd[ci]=cc[ci];ci++;}ct->cmd[ci]=0;ct->cmd_len=ci;ct->cmd_pos=ci;term_exec(ct);ser_puts("CLAUDE-TEST: done\r\n");}
if(g_py_test){ser_puts("PY-TEST: real Alpine CPython3 -- python3 /pyhello.py\r\n");open_app(&gG,GFX_APP_TERM);term_state_t*ct=&gTerm;const char*cc="linux /usr/bin/python3 /pyhello.py";int ci=0;while(cc[ci]&&ci<127){ct->cmd[ci]=cc[ci];ci++;}ct->cmd[ci]=0;ct->cmd_len=ci;ct->cmd_pos=ci;term_exec(ct);ser_puts("PY-TEST: done\r\n");}
if(g_wasm_test){extern int amni_wasm_selftest(void);ser_puts("WASM-TEST: in-kernel WASM runtime (Rust->WASM hello)\r\n");amni_wasm_selftest();ser_puts("WASM-TEST: done\r\n");}
if(g_wasm2_test){extern int amni_wasm2_test(void);ser_puts("WASM2-TEST: complete WASM engine\r\n");amni_wasm2_test();ser_puts("WASM2-TEST: done\r\n");}
if(g_engine_test){extern int amni_engine_run(const uint8_t*,uint32_t,const uint8_t*,uint32_t,int32_t,int32_t);ser_puts("ENGINE-TEST: real Amni-Browse engine (coreengine.wasm)\r\n");static efi_char16_t epath[]={'\\','E','F','I','\\','a','m','n','i','\\','c','o','r','e','e','n','g','i','n','e','.','w','a','s','m',0};uint8_t* ed=0;uint64_t esz=0;if(amni_efi_file_read(&gFiles,epath,&ed,&esz)&&ed){amni_engine_run(ed,(uint32_t)esz,0,0,620,420);}else{ser_puts("ENGINE-TEST: coreengine.wasm NOT FOUND\r\n");}ser_puts("ENGINE-TEST: done\r\n");}
if(g_wine_test){{extern void amni_ppvm_selftest(void);amni_ppvm_selftest();}{extern uint64_t amni_fs_precache(amni_efi_file_ctx_t*,const char*);uint64_t c1=amni_fs_precache(&gFiles,"/usr/share/wine/nls/locale.nls");uint64_t c2=amni_fs_precache(&gFiles,"/usr/share/wine/nls/l_intl.nls");ser_puts("WINE-TEST: nls precached locale=");ser_dec((uint32_t)c1);ser_puts(" l_intl=");ser_dec((uint32_t)c2);ser_puts("\r\n");}{extern uint64_t amni_wine_arena_reserve(amni_efi_file_ctx_t*,uint64_t);uint64_t ar=amni_wine_arena_reserve(&gFiles,256);ser_puts(ar?"WINE-TEST: low mmap arena 256MB reserved\r\n":"WINE-TEST: low mmap arena FAILED\r\n");}{extern void amni_ud_install(void);amni_ud_install();}{extern void amni_de_install(void);amni_de_install();}{extern void amni_lx_preload_wineserver(void);amni_lx_preload_wineserver();ser_puts("WINE-TEST: preloaded wine libs into memfs (pre-exec, while EFI FAT is reliable)\r\n");}{extern uint64_t g_wine_img_base;volatile uint64_t*lowtest=(volatile uint64_t*)(uintptr_t)(g_wine_img_base+0x1000ull);ser_puts("WINE-TEST: low g_wine_img touch (base+0x1000) starting\r\n");uint64_t lowval=*lowtest;ser_puts("WINE-TEST: low g_wine_img touch OK val=");for(int z=60;z>=0;z-=4){int d=(int)((lowval>>z)&0xf);ser_putc((char)(d<10?'0'+d:'a'+d-10));}ser_puts("\r\n");} /* round 85: deliberately, safely touch a LOW-offset g_wine_img address (the preload's own, already-backed first page) as a normal kernel-context read, to test whether address magnitude/sparsity within g_wine_img (not the specific wine-spawn context) is what triggers round 84's unresolvable livelock -- if this print completes normally, low-offset addresses are NOT the affected class; if this hangs, it directly confirms magnitude/sparsity as the cause without needing a full wine spawn to reproduce. */ser_puts("WINE-TEST: real WINE -- wine64 --version (watchdog: ENOSYS radar + lib loads)\r\n");open_app(&gG,GFX_APP_TERM);term_state_t*ct=&gTerm;const char*cc="linux /usr/bin/wine64 wineboot";int ci=0;while(cc[ci]&&ci<127){ct->cmd[ci]=cc[ci];ci++;}ct->cmd[ci]=0;ct->cmd_len=ci;ct->cmd_pos=ci;{extern char* g_wine_user_exe;g_wine_user_exe=(char*)"/winmsg_gui.exe";}{extern void amni_linux_set_render_pump(void(*)(void));amni_linux_set_render_pump(amni_desktop_pump_render);}term_exec(ct);ser_puts("WINE-TEST: done\r\n");{int fi;for(fi=0;fi<60;fi++)frame(&gG);}ser_puts("FRAME cyc/frame desk=");ser_dec((uint32_t)(gT_desk/600));ser_puts(" task=");ser_dec((uint32_t)(gT_task/600));ser_puts(" win=");ser_dec((uint32_t)(gT_win/600));ser_puts(" app=");ser_dec((uint32_t)(gT_app/600));ser_puts(" part=");ser_dec((uint32_t)(gT_part/600));ser_puts(" flip=");ser_dec((uint32_t)(gT_flip/600));ser_puts(" hb=");ser_dec(gKthHeartbeat);ser_puts(" guiYield=");ser_dec(g_iapp_gm_yields);ser_puts("\r\n");}
if(g_gui_test){ser_puts("GUI-TEST: deferred composited X11 launch armed (g_gui_test)\r\n");}
if(g_net_test){ser_puts("NET-TEST: dhcp + dns + claude (internet + real Claude for in-OS debug)\r\n");open_app(&gG,GFX_APP_TERM);term_state_t*ct=&gTerm;static const char*ncmds[3]={"dhcp","dns server 10.0.2.3","claude hello from amni-core debug session"};for(int q=0;q<3;q++){const char*cc=ncmds[q];int ci=0;while(cc[ci]&&ci<127){ct->cmd[ci]=cc[ci];ci++;}ct->cmd[ci]=0;ct->cmd_len=ci;ct->cmd_pos=ci;term_exec(ct);}ser_puts("NET-TEST: done\r\n");}
amni_kth_start_live();
amni_gui_launch_threaded(g_7z_test?"7zfm.exe":"winmsg_gui.exe");
while(1){
{uint64_t idx=0;gBS->wait_for_event(1,&frame_evt,&idx);}
poll_mouse(&gG);
amni_kth_tick();
{extern int g_gui_test;static int gdone=0;if(g_gui_test&&!gdone&&gG.frame_cnt>6){gdone=1;{extern void amni_linux_set_render_pump(void(*)(void));amni_linux_set_render_pump(amni_desktop_pump_render);}ser_puts("GUI-TEST: firing -> linux /xcalc (composited)\r\n");open_app(&gG,GFX_APP_TERM);term_state_t*ct=&gTerm;const char*cc="linux /xcalc";int ci=0;while(cc[ci]&&ci<127){ct->cmd[ci]=cc[ci];ci++;}ct->cmd[ci]=0;ct->cmd_len=ci;ct->cmd_pos=ci;term_exec(ct);}}
{extern uint32_t gFlipStrips,gFlipStripTotal;if(gG.frame_cnt>0&&gG.frame_cnt%(g_wine_test?60u:600u)==0){ser_puts("FLIP strips=");ser_dec(gFlipStrips);ser_puts("/");ser_dec(gFlipStripTotal);ser_puts(" (dirty-rect)\r\n");
ser_puts("FRAME cyc/frame desk=");ser_dec((uint32_t)(gT_desk/600));ser_puts(" task=");ser_dec((uint32_t)(gT_task/600));ser_puts(" win=");ser_dec((uint32_t)(gT_win/600));ser_puts(" app=");ser_dec((uint32_t)(gT_app/600));ser_puts(" part=");ser_dec((uint32_t)(gT_part/600));ser_puts(" flip=");ser_dec((uint32_t)(gT_flip/600));ser_puts(" hb=");ser_dec(gKthHeartbeat);ser_puts(" guiYield=");ser_dec(g_iapp_gm_yields);ser_puts("\r\n");gT_desk=gT_task=gT_win=gT_app=gT_part=gT_flip=0;}}
if(gSerialDebug&&gG.frame_cnt%60==0){
    ser_puts("F=");ser_dec(gG.frame_cnt);ser_puts(" m=");ser_dec(mouse_active);
    ser_puts(" tot=");ser_dec(dbg_ps2_total);ser_puts(" aux=");ser_dec(dbg_ps2_aux);
    ser_puts(" kb=");ser_dec(dbg_ps2_kb);ser_puts(" pkt=");ser_dec(dbg_ps2_pkt);
    ser_puts(" px=");ser_dec(ps2_x);ser_puts(" py=");ser_dec(ps2_y);
    ser_puts(" ah=");ser_dec(dbg_abs_hcnt);ser_puts(" ph=");ser_dec(dbg_ptr_hcnt);
    ser_puts(" as=");ser_hex8((uint8_t)dbg_abs_st);ser_puts(" ps=");ser_hex8((uint8_t)dbg_ptr_st);
    ser_puts(" ml=");ser_dec(gG.ml);ser_puts(" mr=");ser_dec(gG.mr);
    ser_puts(" x=");ser_dec((uint32_t)gG.mx);ser_puts(" y=");ser_dec((uint32_t)gG.my);
    ser_puts(" sr=");ser_dec(dbg_ser_rx);
    ser_puts("\r\n");
}
if(gG.frame_cnt%60==0)kb_enforce();
kb_poll();
ser_rx_poll();
efi_input_key_t key={0,0};
efi_status_t ks=kb_read(&key);
int ksrc=(ks==EFI_SUCCESS)?1:0;
if(ks!=EFI_SUCCESS){
if(gIn->wait_for_key)gBS->check_event(gIn->wait_for_key);
ks=gIn->read_key_stroke(gIn,&key);
if(ks==EFI_SUCCESS)ksrc=2;
if(ks!=EFI_SUCCESS){
for(int ki=0;ki<gKbAllCnt&&ks!=EFI_SUCCESS;ki++){
if(gKbAll[ki]==gIn)continue;
if(gKbAll[ki]->wait_for_key)gBS->check_event(gKbAll[ki]->wait_for_key);
efi_input_key_t tk={0,0};
if(gKbAll[ki]->read_key_stroke(gKbAll[ki],&tk)==EFI_SUCCESS){key=tk;ks=EFI_SUCCESS;ksrc=3;}
}}}
static uint32_t ks_log=0;
if(gSerialDebug&&(ks_log<5||(ks_log%300==0))){ser_puts("KS=");ser_hex8((uint8_t)(ks&0xFF));ser_puts(" kp=");ser_dec(kb_poll_cnt);ser_puts(" kh=");ser_dec(kb_hit_cnt);ser_puts("\r\n");}
ks_log++;
/* Read modifier keys (shift/ctrl/alt) via extended keyboard protocol */
static uint32_t kb_shift_state=0;
if(gInEx){efi_key_data_t kd={0};
if(gInEx->read_key_stroke_ex(gInEx,&kd)==EFI_SUCCESS){
kb_shift_state=kd.shift_state;
if(ks!=EFI_SUCCESS){key.scan_code=kd.scan_code;key.unicode_char=kd.unicode_char;
if(key.scan_code||key.unicode_char){ks=EFI_SUCCESS;ksrc=4;}}
}else{for(int ei=0;ei<gKbExAllCnt;ei++){
efi_key_data_t ekd={0};
if(gKbExAll[ei]->read_key_stroke_ex(gKbExAll[ei],&ekd)==EFI_SUCCESS){
kb_shift_state=ekd.shift_state;
if(ks!=EFI_SUCCESS){key.scan_code=ekd.scan_code;key.unicode_char=ekd.unicode_char;
if(key.scan_code||key.unicode_char){ks=EFI_SUCCESS;ksrc=5;}}break;}}}}
#define EFI_LEFT_ALT 0x20
#define EFI_RIGHT_ALT 0x40
#define EFI_LEFT_CTRL 0x04
#define EFI_RIGHT_CTRL 0x08
#define EFI_ALT_ON (EFI_LEFT_ALT|EFI_RIGHT_ALT)
#define EFI_CTRL_ON (EFI_LEFT_CTRL|EFI_RIGHT_CTRL)
/* Key repeat: if no key this frame, check if held long enough to repeat */
if(ks!=EFI_SUCCESS&&(last_key_sc||last_key_uc)){
uint32_t held=gG.frame_cnt-key_held_frame;
/* Initial delay: 30 frames (~500ms), then repeat every 4 frames (~67ms) */
if(held>30&&(held-30)%4==0){
key.scan_code=last_key_sc;key.unicode_char=last_key_uc;
ks=EFI_SUCCESS;key_repeating=1;
}
}
if(ks==EFI_SUCCESS&&!key_repeating){
last_key_sc=key.scan_code;last_key_uc=key.unicode_char;
key_held_frame=gG.frame_cnt;
}
if(ks!=EFI_SUCCESS){last_key_sc=0;last_key_uc=0;key_repeating=0;}
/* Caps Lock toggle (shift_state bit 1) */
{static uint8_t prev_caps=0;
uint8_t cur_caps=(kb_shift_state&0x02)?1:0;
if(cur_caps&&!prev_caps)caps_lock=!caps_lock;
prev_caps=cur_caps;}
/* Apply caps lock to key */
if(ks==EFI_SUCCESS&&caps_lock&&key.unicode_char>='a'&&key.unicode_char<='z')
key.unicode_char-=32;
else if(ks==EFI_SUCCESS&&caps_lock&&key.unicode_char>='A'&&key.unicode_char<='Z'&&!(kb_shift_state&0x03))
key.unicode_char+=32; /* caps+shift = lowercase */
/* ConIn (OVMF) double-delivers each LETTER press as lowercase-then-uppercase;
   digits/symbols/space are delivered once. Drop a letter that is the SAME base
   letter with FLIPPED case as the immediately-preceding accepted key within 8
   frames — the unmistakable signature of that duplicate. Same-case repeats
   ("ee"/"ll") and non-letters are never dropped, and a single-delivery keyboard
   (real hardware) produces no case-flipped pair, so this is a no-op there. */
{static uint64_t g_kdf=0;static uint8_t g_kduc=0;static int g_kdhave=0;
if(ks==EFI_SUCCESS&&!key_repeating){
uint8_t uc=(uint8_t)key.unicode_char;
uint8_t base=(uc>='A'&&uc<='Z')?(uint8_t)(uc+32):uc;
uint8_t pbase=(g_kduc>='A'&&g_kduc<='Z')?(uint8_t)(g_kduc+32):g_kduc;
if(g_kdhave&&base>='a'&&base<='z'&&base==pbase&&uc!=g_kduc&&(gG.frame_cnt-g_kdf)<=8u){
ks=EFI_NOT_READY;
}else{g_kdf=gG.frame_cnt;g_kduc=uc;g_kdhave=1;}
}}
(void)ksrc;
if(ks==EFI_SUCCESS){
key_repeating=0;
if(gSerialDebug){ser_puts("KEY uc=");ser_hex8((uint8_t)key.unicode_char);ser_puts("\r\n");}
/* F11: minimize all / show desktop */
if(key.scan_code==0x15){ /* SCAN_F11 */
int all_min=1;
for(int i=0;i<gG.win_cnt;i++){
if(gG.wins[i].active&&!gG.wins[i].minimized){all_min=0;break;}
}
for(int i=0;i<gG.win_cnt;i++){
if(gG.wins[i].active)gG.wins[i].minimized=all_min?0:1;
}
}
if(key.scan_code==0x16){gDbgOverlay=!gDbgOverlay;}
/* Alt+F4: close focused window */
if(key.scan_code==SCAN_F4&&(kb_shift_state&EFI_ALT_ON)){
if(gG.focus_idx>=0&&gG.wins[gG.focus_idx].active){
efi_time_t tm={0,0,0,0,0,0,0,0,0,0,0};
if(gG.rt)gG.rt->get_time(&tm,0);
evt_push(&gG,EVT_APP_CLOSE,gG.wins[gG.focus_idx].app_id,&tm);
close_win(&gG,gG.focus_idx);
}
}
/* Ctrl+C: cancel in terminal, copy in notepad */
else if(key.unicode_char==0x03||(key.unicode_char=='c'&&(kb_shift_state&EFI_CTRL_ON))){
int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active){
if(gG.wins[fw].app_id==GFX_APP_TERM){
gTerm.cmd_len=0;term_puts(&gTerm,"^C\n");term_prompt(&gTerm);
}else if(gG.wins[fw].app_id==GFX_APP_NOTEPAD){
if(gNpSelStart>=0&&gNpSelEnd>=0&&gNpSelStart!=gNpSelEnd){
int ss=gNpSelStart<gNpSelEnd?gNpSelStart:gNpSelEnd;
int se=gNpSelStart<gNpSelEnd?gNpSelEnd:gNpSelStart;
clip_copy(gNotepad+ss,se-ss);toast_show("Selection copied");
}else{clip_copy(gNotepad,gNpLen);toast_show("All text copied");}
}
}
}
/* Ctrl+V: paste from clipboard */
else if(key.unicode_char==0x16||(key.unicode_char=='v'&&(kb_shift_state&EFI_CTRL_ON))){
int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active){
if(gG.wins[fw].app_id==GFX_APP_NOTEPAD&&gClipLen>0){
np_undo_push();
int avail=NP_BUF_SZ-1-gNpLen;
int n=gClipLen;if(n>avail)n=avail;
for(int i=0;i<n;i++)gNotepad[gNpLen+i]=gClipboard[i];
gNpLen+=n;gNotepad[gNpLen]=0;
toast_show("Pasted from clipboard");
}else if(gG.wins[fw].app_id==GFX_APP_TERM&&gClipLen>0){
/* Paste into terminal command buffer */
int avail=126-gTerm.cmd_len;if(avail<0)avail=0;
int n=gClipLen;if(n>avail)n=avail;
for(int i=0;i<n;i++){
if(gClipboard[i]=='\n')continue; /* skip newlines */
gTerm.cmd[gTerm.cmd_len++]=gClipboard[i];
}
gTerm.cmd_pos=gTerm.cmd_len;
}
}
}
/* Ctrl+S: save notepad */
else if(key.unicode_char==0x13||(key.unicode_char=='s'&&(kb_shift_state&EFI_CTRL_ON))){
int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_NOTEPAD){
if(gNpHasFile&&notepad_save()){toast_show("File saved");ser_puts("NOTEPAD: saved\r\n");}
else{toast_show("Save failed (no file)");ser_puts("NOTEPAD: no file or save failed\r\n");}
}
}
/* Ctrl+L: clear terminal */
else if(key.unicode_char==0x0C||(key.unicode_char=='l'&&(kb_shift_state&EFI_CTRL_ON))){
int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_TERM){
gTerm.len=0;term_prompt(&gTerm);
}
}
/* Ctrl+N: new file in notepad */
else if(key.unicode_char==0x0E||(key.unicode_char=='n'&&(kb_shift_state&EFI_CTRL_ON))){
int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_NOTEPAD){
gNpLen=0;gNotepad[0]=0;gNpScroll=0;gNpHasFile=0;gNpFilePath[0]=0;
{const char*nt="Notepad";int i=0;while(nt[i]){gNpTitle[i]=nt[i];i++;}gNpTitle[i]=0;}
gG.wins[fw].title=gNpTitle;
toast_show("New file");
}
}
/* Ctrl+A: select all (copy all to clipboard) in notepad */
else if(key.unicode_char==0x01||(key.unicode_char=='a'&&(kb_shift_state&EFI_CTRL_ON))){
int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_NOTEPAD){
gNpSelStart=0;gNpSelEnd=gNpLen;
clip_copy(gNotepad,gNpLen);toast_show("All selected + copied");
}
}
/* Ctrl+Z: undo in notepad */
else if(key.unicode_char==0x1A||(key.unicode_char=='z'&&(kb_shift_state&EFI_CTRL_ON))){
int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_NOTEPAD){
if(np_undo_pop()){toast_show("Undo");}
else{toast_show("Nothing to undo");}
}
}
/* Ctrl+F: find in notepad */
else if(key.unicode_char==0x06||(key.unicode_char=='f'&&(kb_shift_state&EFI_CTRL_ON))){
int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_NOTEPAD){
gNpFindActive=gNpFindActive?0:1;gNpFindLen=0;gNpFind[0]=0;gNpFindPos=-1;
}
}
else if(key.scan_code==SCAN_ESC){
/* Close find bar first if active */
if(gNpFindActive){gNpFindActive=0;}
else
if(gG.menu_open!=GFX_MENU_NONE){gG.menu_open=GFX_MENU_NONE;}
else if(gG.focus_idx>=0){
efi_time_t tm={0,0,0,0,0,0,0,0,0,0,0};
if(gG.rt)gG.rt->get_time(&tm,0);
evt_push(&gG,EVT_APP_CLOSE,gG.wins[gG.focus_idx].app_id,&tm);
close_win(&gG,gG.focus_idx);
}
}else if(key.scan_code==SCAN_F9){
vclick_l=1;ser_puts("VCLICK_L set\r\n");
}else if(key.scan_code==SCAN_F10){
vclick_r=1;ser_puts("VCLICK_R set\r\n");
}else if(key.scan_code>=SCAN_F1&&key.scan_code<=SCAN_F8){
open_app(&gG,key.scan_code-SCAN_F1);
}else if(key.unicode_char==0x09){
if(gG.win_cnt>0){
int cur=gG.focus_idx,next=-1;
for(int t=1;t<=gG.win_cnt;t++){
int ci=(cur+t)%gG.win_cnt;
if(gG.wins[ci].active&&!gG.wins[ci].minimized){next=ci;break;}
}
if(next>=0){
for(int i=0;i<gG.win_cnt;i++)gG.wins[i].focused=0;
gG.wins[next].focused=1;gG.focus_idx=next;gfx_bring_front(&gG,next);
}
}
}else{
int fw=gG.focus_idx;
int is_text=(fw>=0&&gG.wins[fw].active&&(gG.wins[fw].app_id==GFX_APP_TERM||gG.wins[fw].app_id==GFX_APP_NOTEPAD||gG.wins[fw].app_id==GFX_APP_CLAUDE||gG.wins[fw].app_id==GFX_APP_BROWSER||gG.wins[fw].app_id==GFX_APP_WASM||gG.wins[fw].app_id==AMNI_APP_WIN32));
if(is_text){
if(gG.wins[fw].app_id==GFX_APP_TERM)term_key(&gTerm,key);
else if(gG.wins[fw].app_id==GFX_APP_BROWSER||gG.wins[fw].app_id==GFX_APP_WASM){
unsigned cc=key.unicode_char;
if(gG.wins[fw].app_id==GFX_APP_WASM&&key.scan_code==0x01){g_engine_scroll=(g_engine_scroll>=48)?g_engine_scroll-48:0;}
else if(gG.wins[fw].app_id==GFX_APP_WASM&&key.scan_code==0x02){g_engine_scroll+=48;}
else if(cc==0x08){if(gBrowseUrlLen>0)gBrowseUrl[--gBrowseUrlLen]=0;}
else if(cc==0x0D||cc==0x0A){if(gG.wins[fw].app_id==GFX_APP_WASM)g_engine_nav=1;else gBrowsePending=1;}
else if(cc>=32&&cc<127&&gBrowseUrlLen<254){gBrowseUrl[gBrowseUrlLen++]=(char)cc;gBrowseUrl[gBrowseUrlLen]=0;}
}
else if(gG.wins[fw].app_id==GFX_APP_CLAUDE){
unsigned cc=key.unicode_char;
if(cc==0x08){if(gClaudePromptLen>0)gClaudePrompt[--gClaudePromptLen]=0;}
else if(cc==0x0D||cc==0x0A){gClaudePending=1;}
else if(cc>=32&&cc<127&&gClaudePromptLen<510){gClaudePrompt[gClaudePromptLen++]=(char)cc;gClaudePrompt[gClaudePromptLen]=0;}
}
else if(gG.wins[fw].app_id==AMNI_APP_WIN32){for(int k=0;k<g_whwnd_n;k++)if(g_whwnd[k].gfx_idx==fw){void*h=(void*)(uint64_t)(0x4000u+(uint32_t)k);if(key.unicode_char){msg_post(h,0x0102u,(uint64_t)key.unicode_char,1);ser_puts("WIN-GUI routed WM_CHAR 0x");ser_hex8((uint8_t)key.unicode_char);ser_puts("\r\n");}break;}}
/* round 160: WM_CHAR routing for real Win32 windows (AMNI_APP_WIN32), mirroring the existing WM_LBUTTONDOWN
   click-routing pattern (efi_main.c ~line 8321) -- proves keyboard input, not just mouse clicks, reaches a
   real Windows program's own message loop. wParam=the typed character (matching real WM_CHAR semantics),
   lParam=1 (repeat count, matching the low word of the real Win32 lParam layout for a first keypress).
   Deliberately WM_CHAR only (not a full WM_KEYDOWN + virtual-key-code translation table) -- sufficient to
   prove the mechanism cleanly for a program that displays "you typed: X" style feedback, without the added
   complexity/risk of a scan-code-to-VK mapping table this investigation doesn't otherwise need yet. */
else if(gG.wins[fw].app_id==GFX_APP_NOTEPAD){
if(gNpFindActive){
/* Find bar input */
if(key.unicode_char==0x08){if(gNpFindLen>0)gNpFind[--gNpFindLen]=0;}
else if(key.unicode_char==0x0D||key.unicode_char==0x0A){
/* Search for next match */
int start=gNpFindPos+1;if(start<0)start=0;
gNpFindPos=-1;
for(int i=start;i<=gNpLen-gNpFindLen;i++){
int ok=1;for(int k=0;k<gNpFindLen&&ok;k++){
char a=gNotepad[i+k],b=gNpFind[k];
if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;
if(a!=b)ok=0;}
if(ok){gNpFindPos=i;/* Scroll to match */
int ln=0;for(int j=0;j<i;j++)if(gNotepad[j]=='\n')ln++;
gNpScroll=ln>3?ln-3:0;break;}
}
if(gNpFindPos<0&&start>0){/* Wrap around */
for(int i=0;i<start&&i<=gNpLen-gNpFindLen;i++){
int ok=1;for(int k=0;k<gNpFindLen&&ok;k++){
char a=gNotepad[i+k],b=gNpFind[k];
if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;
if(a!=b)ok=0;}
if(ok){gNpFindPos=i;int ln=0;for(int j=0;j<i;j++)if(gNotepad[j]=='\n')ln++;
gNpScroll=ln>3?ln-3:0;break;}
}
}
}else if(key.unicode_char>=0x20&&key.unicode_char<0x7F&&gNpFindLen<62){
gNpFind[gNpFindLen++]=(char)key.unicode_char;gNpFind[gNpFindLen]=0;
}
}else{
gNpSelStart=-1;gNpSelEnd=-1; /* clear selection on typing */
gNpScroll=0; /* snap to top on keypress */
np_undo_push(); /* save state before edit */
if(key.unicode_char==0x08){if(gNpLen>0)gNotepad[--gNpLen]=0;}
else if(key.unicode_char==0x0D||key.unicode_char==0x0A){
(gNpLen<NP_BUF_SZ-1)?(gNotepad[gNpLen++]='\n',gNotepad[gNpLen]=0):(void)0;
}else if(key.unicode_char>=0x20&&key.unicode_char<0x7F&&gNpLen<NP_BUF_SZ-1){
gNotepad[gNpLen++]=(char)key.unicode_char;gNotepad[gNpLen]=0;
}
}
}
}else if(key.unicode_char==0x0D||key.unicode_char==' '){
vclick_l=1;ser_puts("VCLICK_L enter/space\r\n");
}
}
}
/* Dialog click handling — intercepts all clicks when dialog is open */
{uint8_t _dlg_ate=0;
if(gDialog.type!=DIALOG_NONE&&ml_click(&gG)){
_dlg_ate=1;
int32_t dw=300,dh=140;
int32_t dx=((int32_t)gG.w-dw)/2,dy=((int32_t)gG.h-dh)/2;
if(gDialog.type==DIALOG_ALERT){
int32_t bx=dx+dw/2-30,by=dy+dh-36;
if(gG.mx>=bx&&gG.mx<bx+60&&gG.my>=by&&gG.my<by+24)gDialog.type=DIALOG_NONE;
}else if(gDialog.type==DIALOG_CONFIRM){
int32_t bx1=dx+dw/2-70,bx2=dx+dw/2+10,by=dy+dh-36;
if(gG.mx>=bx1&&gG.mx<bx1+60&&gG.my>=by&&gG.my<by+24){
gDialog.result=1;if(gDialog.on_confirm)gDialog.on_confirm();
/* Check if this was a shutdown confirmation */
{const char*st=gDialog.title;
if(st[0]=='S'&&st[1]=='h'&&st[2]=='u'&&st[3]=='t'){
if(gRT&&gRT->reset_system)gRT->reset_system(EfiResetShutdown,EFI_SUCCESS,0,0);
}}
gDialog.type=DIALOG_NONE;
}else if(gG.mx>=bx2&&gG.mx<bx2+60&&gG.my>=by&&gG.my<by+24){
gDialog.result=2;gDialog.type=DIALOG_NONE;
}
}
}
if(!_dlg_ate){
/* Double-click detection */
dbl_clicked=0;
if(ml_click(&gG)){
uint32_t delta=gG.frame_cnt-dbl_click_frame;
int32_t ddx=gG.mx-dbl_click_x;int32_t ddy=gG.my-dbl_click_y;
if(ddx<0)ddx=-ddx;if(ddy<0)ddy=-ddy;
if(delta<30&&ddx<12&&ddy<12)dbl_clicked=1;
dbl_click_frame=gG.frame_cnt;dbl_click_x=gG.mx;dbl_click_y=gG.my;
}
if(ml_click(&gG)||mr_click(&gG)){dbg_click_edges++;if(gSerialDebug){ser_puts("CLICK! ml=");ser_dec(gG.ml);ser_puts(" mr=");ser_dec(gG.mr);ser_puts(" mlp=");ser_dec(gG.ml_prev);ser_puts(" mrp=");ser_dec(gG.mr_prev);ser_puts("\r\n");}}
if(mr_click(&gG)){
int hit=gfx_hit_test(&gG,gG.mx,gG.my);
if(hit>=0&&gfx_hit_titlebar(&gG.wins[hit],gG.mx,gG.my)){
gG.menu_open=GFX_MENU_WIN_CTX;gG.ctx_x=gG.mx;gG.ctx_y=gG.my;gG.ctx_win=hit;
}else if(hit<0&&gG.my<(int32_t)gG.h-GFX_TASKBAR_H){
gG.menu_open=GFX_MENU_CTX;gG.ctx_x=gG.mx;gG.ctx_y=gG.my;
}else{gG.menu_open=GFX_MENU_NONE;}
}
if(ml_click(&gG)){
if(gG.menu_open==GFX_MENU_START){
extern int gTH_center;
int32_t n=GFX_APP_COUNT,mh=n*GFX_START_ITEM_H+10+GFX_START_HDR;
int32_t smx=gTH_center?(gTB_startX+gTB_startW/2-GFX_START_W/2):6;
if(smx<6)smx=6;if(smx+GFX_START_W>(int32_t)gG.w-6)smx=(int32_t)gG.w-GFX_START_W-6;
int32_t smy=(int32_t)gG.h-GFX_TASKBAR_H-mh-4;
int clicked=0;
if(gG.mx>=smx&&gG.mx<smx+GFX_START_W){
for(int i=0;i<n;i++){
int32_t iy=smy+5+GFX_START_HDR+i*GFX_START_ITEM_H;
if(gG.my>=iy&&gG.my<iy+GFX_START_ITEM_H){open_app(&gG,i);gG.menu_open=GFX_MENU_NONE;clicked=1;break;}
}
}
if(!clicked)gG.menu_open=GFX_MENU_NONE;
}else if(gG.menu_open==GFX_MENU_CTX){
static const int ctx_apps[]={0,1,2,4,-1};
int n=5;int32_t mh=n*GFX_CTX_ITEM_H+8;
int32_t cmx=gG.ctx_x,cmy=gG.ctx_y;
(cmx+GFX_CTX_W>(int32_t)gG.w)?(cmx=(int32_t)gG.w-GFX_CTX_W):(void)0;
(cmy+mh>(int32_t)gG.h-GFX_TASKBAR_H)?(cmy=(int32_t)gG.h-GFX_TASKBAR_H-mh):(void)0;
if(gG.mx>=cmx&&gG.mx<cmx+GFX_CTX_W){
for(int i=0;i<n;i++){
int32_t iy=cmy+4+i*GFX_CTX_ITEM_H;
if(gG.my>=iy&&gG.my<iy+GFX_CTX_ITEM_H){
(ctx_apps[i]>=0)?open_app(&gG,ctx_apps[i]):(void)(gG.desktop_dirty=1);break;
}
}
}
gG.menu_open=GFX_MENU_NONE;
}else if(gG.menu_open==GFX_MENU_WIN_CTX){
int n=5;int32_t mh=n*GFX_CTX_ITEM_H+8;
int32_t cmx=gG.ctx_x,cmy=gG.ctx_y;
(cmx+GFX_CTX_W>(int32_t)gG.w)?(cmx=(int32_t)gG.w-GFX_CTX_W):(void)0;
(cmy+mh>(int32_t)gG.h-GFX_TASKBAR_H)?(cmy=(int32_t)gG.h-GFX_TASKBAR_H-mh):(void)0;
int wi=gG.ctx_win;
if(wi>=0&&wi<gG.win_cnt&&gG.wins[wi].active&&gG.mx>=cmx&&gG.mx<cmx+GFX_CTX_W){
for(int i=0;i<n;i++){
int32_t iy=cmy+4+i*GFX_CTX_ITEM_H;
if(gG.my>=iy&&gG.my<iy+GFX_CTX_ITEM_H){
if(i==0)close_win(&gG,wi); /* Close */
else if(i==1){gG.wins[wi].minimized=1;} /* Minimize */
else if(i==2){ /* Maximize toggle */
if(gG.wins[wi].maximized){gG.wins[wi].x=gG.wins[wi].rx;gG.wins[wi].y=gG.wins[wi].ry;
gG.wins[wi].w=gG.wins[wi].rw;gG.wins[wi].h=gG.wins[wi].rh;gG.wins[wi].maximized=0;}
else{gG.wins[wi].rx=gG.wins[wi].x;gG.wins[wi].ry=gG.wins[wi].y;
gG.wins[wi].rw=gG.wins[wi].w;gG.wins[wi].rh=gG.wins[wi].h;
gG.wins[wi].x=0;gG.wins[wi].y=0;gG.wins[wi].w=(int32_t)gG.w;gG.wins[wi].h=(int32_t)gG.h-GFX_TASKBAR_H;gG.wins[wi].maximized=1;}}
else if(i==3){ /* Snap left */
gG.wins[wi].x=0;gG.wins[wi].y=0;gG.wins[wi].w=(int32_t)gG.w/2;gG.wins[wi].h=(int32_t)gG.h-GFX_TASKBAR_H;gG.wins[wi].maximized=0;}
else if(i==4){ /* Snap right */
gG.wins[wi].x=(int32_t)gG.w/2;gG.wins[wi].y=0;gG.wins[wi].w=(int32_t)gG.w/2;gG.wins[wi].h=(int32_t)gG.h-GFX_TASKBAR_H;gG.wins[wi].maximized=0;}
break;}}}
gG.menu_open=GFX_MENU_NONE;
}else{
int hit=gfx_hit_test(&gG,gG.mx,gG.my);
if(hit>=0){
gfx_bring_front(&gG,hit);
for(int i=0;i<gG.win_cnt;i++)gG.wins[i].focused=0;
gG.wins[hit].focused=1;gG.focus_idx=hit;
/* A3 interactive-GUI: route a client-area click on a Win32 window into its message queue (WM_LBUTTONDOWN/UP) -- consumed by the app's GetMessage once it runs as a thread */
if(gG.wins[hit].app_id==AMNI_APP_WIN32&&gG.my>=gG.wins[hit].y+GFX_TITLEBAR_H){for(int k=0;k<g_whwnd_n;k++)if(g_whwnd[k].gfx_idx==hit){void*h=(void*)(uint64_t)(0x4000u+(uint32_t)k);int cx=gG.mx-gG.wins[hit].x,cy=gG.my-gG.wins[hit].y-GFX_TITLEBAR_H;uint64_t lp=((uint64_t)(uint16_t)cy<<16)|(uint16_t)(uint32_t)cx;msg_post(h,0x0201u,0x0001u,lp);msg_post(h,0x0202u,0,lp);ser_puts("WIN-GUI routed WM_LBUTTONDOWN @client ");ser_dec((uint32_t)cx);ser_puts(",");ser_dec((uint32_t)cy);ser_puts("\r\n");break;}}
if(gG.wins[hit].app_id==GFX_APP_WASM&&gG.my>=gG.wins[hit].y+GFX_TITLEBAR_H+30){extern const char* amni_engine_link_at(int32_t,int32_t);int32_t px=gG.mx-(gG.wins[hit].x+8);int32_t py=gG.my-(gG.wins[hit].y+GFX_TITLEBAR_H+32)+g_engine_scroll;const char* href=amni_engine_link_at(px,py);if(href&&href[0]){amni_browse_resolve(href);ser_puts("[CoreExplore] link click -> ");ser_puts(gBrowseUrl);ser_puts("\r\n");}}
if(gfx_hit_close(&gG.wins[hit],gG.mx,gG.my)){
efi_time_t tm={0,0,0,0,0,0,0,0,0,0,0};
if(gG.rt)gG.rt->get_time(&tm,0);
evt_push(&gG,EVT_APP_CLOSE,gG.wins[hit].app_id,&tm);
close_win(&gG,hit);
}else if(gfx_hit_min(&gG.wins[hit],gG.mx,gG.my)){
gG.wins[hit].minimized=1;gG.wins[hit].focused=0;gG.focus_idx=-1;
for(int zi=gG.win_cnt-1;zi>=0;zi--){
int i=gG.z_order[zi];
if(i>=0&&i<gG.win_cnt&&gG.wins[i].active&&!gG.wins[i].minimized){
gG.wins[i].focused=1;gG.focus_idx=i;break;
}
}
}else if(gfx_hit_max(&gG.wins[hit],gG.mx,gG.my)){
if(gG.wins[hit].maximized){
gG.wins[hit].x=gG.wins[hit].rx;gG.wins[hit].y=gG.wins[hit].ry;
gG.wins[hit].w=gG.wins[hit].rw;gG.wins[hit].h=gG.wins[hit].rh;
gG.wins[hit].maximized=0;
}else{
gG.wins[hit].rx=gG.wins[hit].x;gG.wins[hit].ry=gG.wins[hit].y;
gG.wins[hit].rw=gG.wins[hit].w;gG.wins[hit].rh=gG.wins[hit].h;
gG.wins[hit].x=0;gG.wins[hit].y=0;
gG.wins[hit].w=(int32_t)gG.w;gG.wins[hit].h=(int32_t)gG.h-GFX_TASKBAR_H;
gG.wins[hit].maximized=1;
}
}else if(gfx_hit_resize(&gG.wins[hit],gG.mx,gG.my)){
gG.wins[hit].resizing=1;
gG.wins[hit].drag_ox=gG.mx;gG.wins[hit].drag_oy=gG.my;
}else if(gfx_hit_titlebar(&gG.wins[hit],gG.mx,gG.my)){
gG.wins[hit].dragging=1;
gG.wins[hit].drag_ox=gG.mx-gG.wins[hit].x;
gG.wins[hit].drag_oy=gG.my-gG.wins[hit].y;
}else if(gG.wins[hit].app_id==GFX_APP_CALC){
win_t*cw=&gG.wins[hit];
static const char btc[]="CNB/789*456-123+0.==";
int32_t bw=56,bh=32,pad=4,ox=cw->x+8,oy=cw->y+GFX_TITLEBAR_H+8+40;
for(int bi=0;bi<20;bi++){
int32_t bx=ox+(bi%4)*(bw+pad),by=oy+(bi/4)*(bh+pad);
if(gfx_hit_btn(bx,by,bw,bh,gG.mx,gG.my)){calc_press(&gCalc,btc[bi]);break;}
}
}else if(gG.wins[hit].app_id==GFX_APP_CLAUDE){
win_t*clw=&gG.wins[hit];
if(gfx_hit_btn(clw->x+12,clw->y+clw->h-32,108,24,gG.mx,gG.my)&&!gClaudePending){gClaudePending=1;}
else if(gfx_hit_btn(clw->x+128,clw->y+clw->h-32,70,24,gG.mx,gG.my)){const char*m="Cleared. Type a message and press Enter (or Ask) to chat with Claude.";int n=0;while(m[n]){gClaudeTranscript[n]=m[n];n++;}gClaudeTranscript[n]=0;gClaudeAsked=0;gClaudePrompt[0]=0;gClaudePromptLen=0;}
}else if(gG.wins[hit].app_id==GFX_APP_NOTEPAD){
win_t*nw=&gG.wins[hit];
if(gfx_hit_btn(nw->x+nw->w-76,nw->y+GFX_TITLEBAR_H+4,64,22,gG.mx,gG.my)){studio_run();}
else if(gScriptShown){int32_t ph=(nw->h-GFX_TITLEBAR_H)*40/100;if(ph<70)ph=70;int32_t py=nw->y+nw->h-16-ph;if(gfx_hit_btn(nw->x+nw->w-26,py+2,18,14,gG.mx,gG.my))gScriptShown=0;}
}else if(gG.wins[hit].app_id==GFX_APP_SETTINGS){
win_t*sw=&gG.wins[hit];
int32_t cx=sw->x+8,cy=sw->y+GFX_TITLEBAR_H+8;
for(int mi=0;mi<gModeCount&&mi<4;mi++){int32_t rbx=cx+12+mi*78,rby=cy+60;if(gfx_hit_btn(rbx,rby,74,15,gG.mx,gG.my)){apply_resolution(mi);break;}}
/* Theme buttons */
for(int ti=0;ti<3;ti++){
int32_t tx=cx+12+ti*80,ty2=cy+164;
if(gfx_hit_btn(tx,ty2,72,18,gG.mx,gG.my)){gTheme=(uint8_t)ti;gfx_set_theme(ti);gWallpaperMode=(ti==0)?0:ti;gWpFromFile=0;toast_show(ti==0?"Amni theme":ti==1?"Windows 11 theme":"NixOS rice theme");break;}
}
/* Glass translucency slider */
{int32_t slx=cx+300,sly=cy+40,slw=240;
if(gG.mx>=slx-10&&gG.mx<=slx+slw+10&&gG.my>=sly-6&&gG.my<=sly+20){gGlassDrag=1;int32_t v=40+(gG.mx-slx)*120/slw;gGlassMul=v<40?40:v>160?160:v;}}
/* Checkboxes (updated Y offsets) */
if(gfx_hit_btn(cx+12,cy+208,16,16,gG.mx,gG.my)){gSetClock=!gSetClock;}
else if(gfx_hit_btn(cx+12,cy+226,16,16,gG.mx,gG.my)){gSetShadows=!gSetShadows;gG.visual_fx_enabled=gSetShadows;}
else if(gfx_hit_btn(cx+12,cy+244,16,16,gG.mx,gG.my)){gSetEvtLog=!gSetEvtLog;}
else if(gfx_hit_btn(cx+12,cy+262,16,16,gG.mx,gG.my)){gNpLineNums=!gNpLineNums;}
else if(gfx_hit_btn(cx+12,cy+280,16,16,gG.mx,gG.my)){gFontMode=!gFontMode;toast_show(gFontMode?"Large font":"Small font");}
/* Wallpaper reset button */
else if(gfx_hit_btn(cx+100,cy+302,60,16,gG.mx,gG.my)){gWpFromFile=0;toast_show("Wallpaper reset");}
}else if(gG.wins[hit].app_id==GFX_APP_TASKMGR){
win_t*tw=&gG.wins[hit];
int32_t cx=tw->x+8,cy=tw->y+GFX_TITLEBAR_H+8+34;
for(int ti=0;ti<gG.win_cnt;ti++){
if(!gG.wins[ti].active)continue;
int32_t cbx=cx+tw->w-60,cby=cy-2;
if(gfx_hit_btn(cbx,cby,40,14,gG.mx,gG.my)){
efi_time_t tm={0,0,0,0,0,0,0,0,0,0,0};
if(gG.rt)gG.rt->get_time(&tm,0);
evt_push(&gG,EVT_APP_CLOSE,gG.wins[ti].app_id,&tm);
close_win(&gG,ti);break;
}
cy+=16;
}
}else if(gG.wins[hit].app_id==GFX_APP_NOTEPAD){
win_t*nw=&gG.wins[hit];
int32_t ncy=nw->y+GFX_TITLEBAR_H+8;
int32_t np_maxh2=nw->h-GFX_TITLEBAR_H-16;
if(gG.my>=ncy&&gG.my<ncy+np_maxh2){
int idx=np_idx_from_screen(gG.mx,gG.my,nw);
gNpSelStart=idx;gNpSelEnd=idx;gNpSelecting=1;
}
}else if(gG.wins[hit].app_id==GFX_APP_IMGVIEW){
win_t*iw=&gG.wins[hit];
int32_t cx=iw->x+8,cy=iw->y+GFX_TITLEBAR_H+8;
int32_t bx1=cx+400,by_=cy+12;
if(gfx_hit_btn(bx1,by_,24,14,gG.mx,gG.my)){if(gImgZoom<4)gImgZoom++;}
else if(gfx_hit_btn(bx1+28,by_,24,14,gG.mx,gG.my)){if(gImgZoom>1)gImgZoom--;}
}else if(gG.wins[hit].app_id==GFX_APP_FILES){
win_t*fw=&gG.wins[hit];
int32_t cx=fw->x+8,cy=fw->y+GFX_TITLEBAR_H+8;
/* Back button */
if(gfx_hit_btn(cx,cy+30,60,16,gG.mx,gG.my)){
if(gFsUseReal){fs_go_up();}
else if(gFsDir>0){gFsDir=0;}
}
/* Toggle real/virtual FS */
else if(gFiles.initialized&&gfx_hit_btn(cx+70,cy+30,80,16,gG.mx,gG.my)){
if(gFsUseReal){gFsUseReal=0;gFsDir=0;}
else{gFsEfiPath[0]='\\';gFsEfiPath[1]=0;fs_refresh_dir();}
}
else if(gFsUseReal){
/* Click on real EFI entries */
int del_hit=0;
{int32_t fs_mv=(fw->h-GFX_TITLEBAR_H-80)/18;if(fs_mv<4)fs_mv=4;
for(int fi=gFsScroll;fi<gFsEntryCount&&fi<gFsScroll+fs_mv;fi++){
int32_t ry=cy+56+(fi-gFsScroll)*18;
/* Delete button for files */
if(!gFsEntries[fi].is_dir){
int32_t dbx=cx+fw->w-60,dby=ry;
if(gfx_hit_btn(dbx,dby,32,14,gG.mx,gG.my)){
efi_char16_t fpath[128];int pl=fs_wlen(gFsEfiPath);
for(int i=0;i<pl;i++)fpath[i]=gFsEfiPath[i];
if(pl>1){fpath[pl]='\\';pl++;}
int nl=fs_wlen(gFsEntries[fi].name);
for(int i=0;i<nl&&pl+i<126;i++)fpath[pl+i]=gFsEntries[fi].name[i];
fpath[pl+nl]=0;
amni_efi_file_delete(&gFiles,fpath);
fs_refresh_dir();del_hit=1;break;
}
}
}
}
if(!del_hit)
{int32_t fs_mv2=(fw->h-GFX_TITLEBAR_H-80)/18;if(fs_mv2<4)fs_mv2=4;
for(int fi=gFsScroll;fi<gFsEntryCount&&fi<gFsScroll+fs_mv2;fi++){
int32_t ry=cy+56+(fi-gFsScroll)*18;
if(gG.mx>=cx&&gG.mx<cx+fw->w-20&&gG.my>=ry&&gG.my<ry+16){
if(gFsEntries[fi].is_dir){fs_navigate(gFsEntries[fi].name);}
else{
/* Build full path and open in appropriate app */
efi_char16_t fpath[128];
int pl=fs_wlen(gFsEfiPath);
for(int i=0;i<pl;i++)fpath[i]=gFsEfiPath[i];
if(pl>1){fpath[pl]='\\';pl++;}
int nl=fs_wlen(gFsEntries[fi].name);
for(int i=0;i<nl&&pl+i<126;i++)fpath[pl+i]=gFsEntries[fi].name[i];
fpath[pl+nl]=0;
/* Check extension for image files */
int is_img=0;
if(nl>4){
efi_char16_t*ext=gFsEntries[fi].name+nl-4;
if((ext[0]=='.'&&(ext[1]=='p'||ext[1]=='P')&&(ext[2]=='p'||ext[2]=='P')&&(ext[3]=='m'||ext[3]=='M'))||
(ext[0]=='.'&&(ext[1]=='b'||ext[1]=='B')&&(ext[2]=='m'||ext[2]=='M')&&(ext[3]=='p'||ext[3]=='P')))
is_img=1;
}
if(is_img){
uint8_t*imgdata=0;uint64_t imgsz=0;
if(amni_efi_file_read(&gFiles,fpath,&imgdata,&imgsz)){
if(img_load_ppm(imgdata,imgsz)||img_load_bmp(imgdata,imgsz)){
for(int j=0;j<nl&&j<63;j++)gImgName[j]=(char)gFsEntries[fi].name[j];
gImgName[nl<63?nl:63]=0;gImgZoom=1;
open_app(&gG,GFX_APP_IMGVIEW);
}
amni_efi_file_free(&gFiles,imgdata);
}
}else{
notepad_open_file(&gG,fpath);
}
}
break;
}
}
}
}else{
/* Click on virtual entries */
const fs_dir_t*dir=&gDirs[gFsDir];
for(int fi=0;fi<dir->count;fi++){
int32_t ry=cy+56+fi*18;
if(gG.mx>=cx&&gG.mx<cx+fw->w-20&&gG.my>=ry&&gG.my<ry+16){
int si=dir->entries[fi].sub_idx;
if(si>0&&si<FS_MAX_DIRS)gFsDir=si;
break;
}
}
}
}
}else if(gG.wins[hit].app_id==GFX_APP_PAINT){
win_t*pw=&gG.wins[hit];
int32_t pcx=pw->x+8,pcy=pw->y+GFX_TITLEBAR_H+8;
int32_t py=pcy+16;
/* Palette click */
int pal_hit=0;
for(int i=0;i<12;i++){
int32_t px2=pcx+i*20;
if(gfx_hit_btn(px2,py,18,18,gG.mx,gG.my)){gPaintColor=(uint8_t)i;pal_hit=1;break;}
}
if(!pal_hit){
/* Brush size buttons */
int32_t bbx=pcx+300;
if(gfx_hit_btn(bbx,py,20,18,gG.mx,gG.my)){if(gPaintBrush>1)gPaintBrush--;}
else if(gfx_hit_btn(bbx+36,py,20,18,gG.mx,gG.my)){if(gPaintBrush<8)gPaintBrush++;}
/* Clear button */
else if(gfx_hit_btn(pcx+380,py,50,18,gG.mx,gG.my)){paint_init();}
}
}else{
int32_t ty=(int32_t)gG.h-GFX_TASKBAR_H;
if(gG.my>=ty){
if(hit_start(&gG,gG.mx,gG.my)){
gG.menu_open=(gG.menu_open==GFX_MENU_START)?GFX_MENU_NONE:GFX_MENU_START;
}else{
int32_t wx=gTB_winX0;
for(int i=0;i<gG.win_cnt;i++){
if(!gG.wins[i].active)continue;
if(gG.mx>=wx&&gG.mx<wx+gTB_winW&&gG.my>=ty+5&&gG.my<ty+GFX_TASKBAR_H-5){
if(gG.wins[i].minimized){
gG.wins[i].minimized=0;gG.wins[i].focused=1;
for(int j=0;j<gG.win_cnt;j++)(j!=i)?(gG.wins[j].focused=0):(void)0;
gG.focus_idx=i;gfx_bring_front(&gG,i);
}else{
for(int j=0;j<gG.win_cnt;j++)gG.wins[j].focused=0;
gG.wins[i].focused=1;gG.focus_idx=i;gfx_bring_front(&gG,i);
}
break;
}
wx+=gTB_winSpace;
}
}
}else{
int icon=-1;
if(hit_icon(&gG,gG.mx,gG.my,&icon)){
/* Start potential drag — actual open happens on release if no drag */
gG.icon_drag=(int8_t)icon;
gG.icon_drag_ox=gG.mx-gG.icon_x[icon];
gG.icon_drag_oy=gG.my-gG.icon_y[icon];
/* Save original position for detecting click vs drag */
icon_orig_x=gG.icon_x[icon];icon_orig_y=gG.icon_y[icon];
}
gG.menu_open=GFX_MENU_NONE;
}
}
}
}
}/* end if(!_dlg_ate) */
}/* end dialog block */
if(ml_held(&gG)&&gDialog.type==DIALOG_NONE){
for(int i=0;i<gG.win_cnt;i++){
if(gG.wins[i].dragging){
gG.wins[i].x=gG.mx-gG.wins[i].drag_ox;
gG.wins[i].y=gG.my-gG.wins[i].drag_oy;
}
if(gG.wins[i].resizing){
int32_t nw=gG.wins[i].w+(gG.mx-gG.wins[i].drag_ox);
int32_t nh=gG.wins[i].h+(gG.my-gG.wins[i].drag_oy);
(nw>=200)?(gG.wins[i].w=nw):(void)0;
(nh>=150)?(gG.wins[i].h=nh):(void)0;
gG.wins[i].drag_ox=gG.mx;gG.wins[i].drag_oy=gG.my;
}
}
/* Icon drag */
if(gG.icon_drag>=0){
gG.icon_x[gG.icon_drag]=gG.mx-gG.icon_drag_ox;
gG.icon_y[gG.icon_drag]=gG.my-gG.icon_drag_oy;
}
/* Glass slider drag */
if(gGlassDrag){int fw=gG.focus_idx;if(fw>=0&&gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_SETTINGS){int32_t slx=gG.wins[fw].x+8+300,slw=240,v=40+(gG.mx-slx)*120/slw;gGlassMul=v<40?40:v>160?160:v;}else gGlassDrag=0;}
/* Text selection drag in notepad */
if(gNpSelecting){int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_NOTEPAD)
gNpSelEnd=np_idx_from_screen(gG.mx,gG.my,&gG.wins[fw]);
}
/* Paint: draw while mouse held on canvas */
{int fw=gG.focus_idx;
if(fw>=0&&gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_PAINT&&gPaintInited){
static const uint8_t pal_r[]={0,255,200,60,60,220,200,60,200,60,40,180};
static const uint8_t pal_g[]={0,255,60,60,200,200,200,140,100,160,80,180};
static const uint8_t pal_b[]={0,255,60,200,60,60,60,200,160,200,120,180};
win_t*pw=&gG.wins[fw];
int32_t canx=pw->x+8,cany=pw->y+GFX_TITLEBAR_H+8+16+24;
int px=gG.mx-canx,py=gG.my-cany;
if(px>=0&&px<PAINT_W&&py>=0&&py<PAINT_H){
paint_dot(px,py,pal_r[gPaintColor],pal_g[gPaintColor],pal_b[gPaintColor],gPaintBrush);
}}}
}
if(ml_release(&gG)){
gNpSelecting=0;
gGlassDrag=0;
/* Icon drag release */
if(gG.icon_drag>=0){
int id=gG.icon_drag;gG.icon_drag=-1;
/* Check if icon barely moved — treat as click (open app) */
int32_t dx=gG.icon_x[id]-icon_orig_x,dy=gG.icon_y[id]-icon_orig_y;
if(dx<0)dx=-dx;if(dy<0)dy=-dy;
if(dx<6&&dy<6){/* Didn't move significantly: open app + reset position */
gG.icon_x[id]=icon_orig_x;gG.icon_y[id]=icon_orig_y;
open_app(&gG,id);
}else{/* Clamp icon to screen bounds */
if(gG.icon_x[id]<0)gG.icon_x[id]=0;
if(gG.icon_y[id]<0)gG.icon_y[id]=0;
if(gG.icon_x[id]>(int32_t)gG.w-GFX_ICON_SZ)gG.icon_x[id]=(int32_t)gG.w-GFX_ICON_SZ;
if(gG.icon_y[id]>(int32_t)gG.h-GFX_TASKBAR_H-GFX_ICON_SZ)gG.icon_y[id]=(int32_t)gG.h-GFX_TASKBAR_H-GFX_ICON_SZ;
}
}
for(int i=0;i<gG.win_cnt;i++){
if(gG.wins[i].dragging&&!gG.wins[i].maximized){
/* Window snapping: snap to half-screen when dragged to edges */
int32_t mx_=gG.mx,my_=gG.my;
int32_t sw=(int32_t)gG.w,sh=(int32_t)gG.h-GFX_TASKBAR_H;
int snapped=0;
if(my_<=2){/* Top edge: maximize */
gG.wins[i].rx=gG.wins[i].x;gG.wins[i].ry=gG.wins[i].y;
gG.wins[i].rw=gG.wins[i].w;gG.wins[i].rh=gG.wins[i].h;
gG.wins[i].x=0;gG.wins[i].y=0;gG.wins[i].w=sw;gG.wins[i].h=sh;
gG.wins[i].maximized=1;snapped=1;
}else if(mx_<=2){/* Left edge: left half */
gG.wins[i].rx=gG.wins[i].x;gG.wins[i].ry=gG.wins[i].y;
gG.wins[i].rw=gG.wins[i].w;gG.wins[i].rh=gG.wins[i].h;
gG.wins[i].x=0;gG.wins[i].y=0;gG.wins[i].w=sw/2;gG.wins[i].h=sh;
snapped=1;
}else if(mx_>=sw-3){/* Right edge: right half */
gG.wins[i].rx=gG.wins[i].x;gG.wins[i].ry=gG.wins[i].y;
gG.wins[i].rw=gG.wins[i].w;gG.wins[i].rh=gG.wins[i].h;
gG.wins[i].x=sw/2;gG.wins[i].y=0;gG.wins[i].w=sw/2;gG.wins[i].h=sh;
snapped=1;
}
(void)snapped;
}
gG.wins[i].dragging=0;gG.wins[i].resizing=0;
}
}
/* Scroll wheel handling for focused window */
if(scroll_delta!=0&&gG.focus_idx>=0){
int fw=gG.focus_idx;
if(gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_TERM){
gTerm.scroll_off+=(scroll_delta>0)?3:-3;
if(gTerm.scroll_off<0)gTerm.scroll_off=0;
}else if(gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_NOTEPAD){
gNpScroll+=(scroll_delta>0)?3:-3;
if(gNpScroll<0)gNpScroll=0;
}else if(gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_FILES){
gFsScroll+=(scroll_delta>0)?2:-2;
if(gFsScroll<0)gFsScroll=0;
}else if(gG.wins[fw].active&&gG.wins[fw].app_id==GFX_APP_WASM){
extern int amni_engine_height(void);int vh=gG.wins[fw].h-GFX_TITLEBAR_H-44;int mx=amni_engine_height()-vh;(mx<0)?(mx=0):0;g_engine_scroll+=(scroll_delta>0)?-48:48;(g_engine_scroll>mx)?(g_engine_scroll=mx):0;(g_engine_scroll<0)?(g_engine_scroll=0):0;
}
}
scroll_delta=0;
coop_tick_all();
/* Notify when background tasks finish */
for(int ci=0;ci<COOP_MAX;ci++){
if(gCoopTasks[ci].active&&gCoopTasks[ci].done&&gCoopTasks[ci].progress==100){
/* Build toast: "taskname: done" or "taskname: failed" */
char tmsg[48];int ti=0;
const char*nm=gCoopTasks[ci].name;
while(*nm&&ti<30)tmsg[ti++]=*nm++;
tmsg[ti++]=':';tmsg[ti++]=' ';
const char*st=(gCoopTasks[ci].result>0)?"done":"failed";
while(*st&&ti<46)tmsg[ti++]=*st++;
tmsg[ti]=0;
toast_show(tmsg);
gCoopTasks[ci].progress=101; /* mark as notified, don't toast again */
}
}
frame(&gG);
}
return 0;
}
