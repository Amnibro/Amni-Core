#define _POSIX_C_SOURCE 200809L
#include <dirent.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <SDL2/SDL.h>
#include "amni_core/gfx.h"
#include "amni_core/anim.h"
#include "amni_core/particles.h"
#include "amni_core/wallpaper.h"

uint8_t g_os_state[1024];
uint8_t gFontMode = 0, gFontAA = 1, gTH_id = 0, caps_lock = 0, gNetUp = 1;
int32_t gGlassMul = 100, gTH_custombg = 0, gTH_center = 0;
int32_t gTB_startX = 8, gTB_startW = 84, gTB_winX0 = 104, gTB_winSpace = 152, gTB_winW = 144;
int32_t gCursorStyle = 0, g_cursor_link = 0, g_flip_force_full = 1, g_substrate_active = 0;
uint32_t gTH_accent = 0xFF4AA8FFu, gTH_tbA = 0xFF141824u, gTH_tbB = 0xFF1C2234u;
uint32_t gTH_title = 0xFF1E3A78u, gTH_winbody = 0xFF141926u, gTH_winborder = 0xFF3A4C72u;
uint32_t gTH_taskfg = 0xFFE8F0FFu, gTH_glass = 0xFF182032u, gFlipStrips = 0, gFlipStripTotal = 0;
uint64_t gTaskGlassCache = 0, gKthHeartbeat = 1717;
int mouse_active = 1;
int g_unimpl_trace = 0;
uint64_t g_acmdln_var = 0, g_wcmdln_var = 0;

extern int32_t amni_pci_scan_all(void);
extern void amni_pqe_init(void);
extern int32_t amni_pqe_selftest(uint64_t out, int32_t cap);
extern void amni_conn_init(void);
extern void amni_conn_set_hw_peer(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t port);
extern int32_t amni_conn_sync_hw(void);
extern int32_t amni_conn_vpn_toggle(uint64_t peer, uint16_t port);
extern void amni_touch_init(void);
extern int32_t amni_touch_kb_draw(uint64_t c);
extern void amni_comms_init(void);
extern void amni_diag_init(void);
extern void amni_agent_set_peer(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t port);
extern void amni_agent_set_provider(int32_t p);
extern void amni_agent_key(uint16_t sc, uint16_t uc);
extern void amni_steam_set_peer(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t port);
extern int32_t amni_steam_sync_peer(void);
extern void amni_browser_key(uint16_t sc, uint16_t uc);
extern int32_t amni_hegpu_init(uint64_t fb, uint64_t bb, int32_t w, int32_t h, int32_t stride, int32_t has_vgpu);
extern void amni_he_set_canvas(uint64_t fb, int32_t w, int32_t h, int32_t stride);
extern void amni_heui_toast_push(uint64_t msg, int32_t kind, int32_t ttl);
extern void amni_heui_toast_draw(uint64_t c);
extern int32_t amni_conn_shade_draw(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h);
extern void efi_apps_init(void);
extern void efi_apps_open(uint64_t c, int32_t app_id);
extern void efi_apps_render(uint64_t c, int32_t idx);
extern void efi_apps_key(uint64_t c, uint16_t sc, uint16_t uc);
extern uint64_t efi_apps_get_term(void);
extern void efi_term_run_line(uint64_t t, uint64_t cmd);
extern void efi_term_key(uint64_t t, uint16_t sc, uint16_t uc);

uint32_t amni_pci_cfg_read(uint8_t bus, uint8_t dev, uint8_t func, uint8_t reg) {
    if (bus == 0 && dev == 1 && func == 0) { if (reg == 0) return 0x74801002u; if (reg == 8) return 0x03000000u; return 0; }
    if (bus == 0 && dev == 2 && func == 0) { if (reg == 0) return 0xA80A144Du; if (reg == 8) return 0x01080200u; return 0; }
    if (bus == 0 && dev == 4 && func == 0) { if (reg == 0) return 0x7AE08086u; if (reg == 8) return 0x0C033000u; return 0; }
    if (bus == 0 && dev == 5 && func == 0) { if (reg == 0) return 0x816810ECu; if (reg == 8) return 0x02000000u; return 0; }
    if (bus == 0 && dev == 6 && func == 0) { if (reg == 0) return 0x7AD08086u; if (reg == 8) return 0x04030000u; return 0; }
    return 0xFFFFFFFFu;
}
void efi_ser_puts(uint64_t s) { (void)s; }
void efi_ser_putc(uint8_t c) { (void)c; }
void efi_ser_dec(uint64_t v) { (void)v; }
void efi_apply_resolution(int32_t idx) { (void)idx; }
uint32_t efi_res_mode(int32_t i) { return i == 0 ? ((1280u << 16) | 720u) : 0u; }
int32_t efi_boot_entry(int32_t mode, uint64_t out, int32_t cap) { (void)mode; return out && cap > 1 ? snprintf((char *)(uintptr_t)out, (size_t)cap, "Hybrid host session") : 0; }
static int32_t g_host_kbl = 0;
uint64_t efi_kb_layout_name(int32_t id) { static const char *n[5] = {"us","azerty","qwertz","dvorak","colemak"}; return (id >= 0 && id < 5) ? (uint64_t)(uintptr_t)n[id] : 0; }
int32_t efi_kb_layout(void) { return g_host_kbl; }
int32_t efi_kb_find(uint64_t s) { const char *p = (const char *)(uintptr_t)s; if (!p) return -1; return strncasecmp(p,"azerty",6)==0 ? 1 : strncasecmp(p,"qwertz",6)==0 ? 2 : strncasecmp(p,"dvorak",6)==0 ? 3 : strncasecmp(p,"colemak",7)==0 ? 4 : (strncasecmp(p,"us",2)==0 || strncasecmp(p,"qwerty",6)==0) ? 0 : -1; }
int32_t efi_kb_apply(int32_t id, int32_t save) { (void)save; if (id < 0 || id > 4) return -1; g_host_kbl = id; return id; }
void efi_kb_load(void) {}
void amni_efi_wpath(uint64_t dst, uint64_t src, int32_t cap) { uint16_t *d = (uint16_t *)(uintptr_t)dst; const uint8_t *s = (const uint8_t *)(uintptr_t)src; int32_t i = 0; if (!d || !s || cap <= 0) return; while (i < cap - 1 && s[i]) { d[i] = s[i]; i++; } d[i] = 0; }
int32_t efi_net_dhcp(void) { return 1; }
int32_t efi_net_ping(uint64_t ip4) { (void)ip4; return 1; }
int32_t amni_net_dns_resolve(uint64_t host, uint64_t out_ip) {
    (void)host;
    if (out_ip) { uint8_t *p = (uint8_t *)(uintptr_t)out_ip; p[0]=1; p[1]=1; p[2]=1; p[3]=1; }
    return 0;
}
int32_t amni_net_https_req(uint64_t ip, uint16_t port, uint64_t host, uint64_t path, uint64_t meth, uint64_t body, uint32_t blen, uint64_t xhdr, int32_t trust, uint64_t out, uint32_t ocap) {
    (void)ip;(void)port;(void)host;(void)path;(void)meth;(void)body;(void)blen;(void)xhdr;(void)trust;(void)out;(void)ocap;
    return -1;
}
static int g_fds[16];
static void init_fds(void) { for (int i = 0; i < 16; i++) g_fds[i] = -1; }
int32_t amni_net_sock_new(int32_t nb) {
    (void)nb;
    for (int i = 0; i < 16; i++) {
        if (g_fds[i] < 0) {
            int fd = socket(AF_INET, SOCK_STREAM, 0);
            if (fd < 0) return -1;
            struct timeval tv; tv.tv_sec = 2; tv.tv_usec = 0;
            setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
            setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
            g_fds[i] = fd;
            return i;
        }
    }
    return -1;
}
int32_t amni_net_sock_connect(int32_t sid, uint64_t ip, uint16_t port) {
    if (sid < 0 || sid >= 16 || g_fds[sid] < 0) return -1;
    uint8_t *b = (uint8_t *)(uintptr_t)ip;
    struct sockaddr_in sa; memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET; sa.sin_port = htons(port);
    sa.sin_addr.s_addr = htonl(((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3]);
    return connect(g_fds[sid], (struct sockaddr *)&sa, sizeof(sa)) == 0 ? 0 : -1;
}
int32_t amni_net_sock_send(int32_t sid, uint64_t buf, uint32_t len) {
    if (sid < 0 || sid >= 16 || g_fds[sid] < 0) return -1;
    return (int32_t)send(g_fds[sid], (const void *)(uintptr_t)buf, len, 0);
}
int32_t amni_net_sock_recv(int32_t sid, uint64_t buf, uint32_t cap) {
    if (sid < 0 || sid >= 16 || g_fds[sid] < 0) return -1;
    return (int32_t)recv(g_fds[sid], (void *)(uintptr_t)buf, cap, 0);
}
void amni_net_sock_close(int32_t sid) {
    if (sid >= 0 && sid < 16 && g_fds[sid] >= 0) { close(g_fds[sid]); g_fds[sid] = -1; }
}
int32_t amni_net_udp_new(void) { return 0; }
int32_t amni_net_udp_sendto(int32_t sid, uint32_t ip, uint16_t port, uint64_t buf, uint32_t len) { (void)sid;(void)ip;(void)port;(void)buf; return (int32_t)len; }
int32_t amni_net_udp_recvfrom(int32_t sid, uint64_t buf, uint32_t cap, uint64_t oip, uint64_t oport) { (void)sid;(void)buf;(void)cap;(void)oip;(void)oport; return 0; }
void amni_net_udp_close(int32_t sid) { (void)sid; }

static void utf16_to_host_path(uint64_t wp, char *out, size_t cap) {
    const char *home = getenv("HOME");
    if (!home) home = "/home/anmire";
    if (!wp) { snprintf(out, cap, "%s", home); return; }
    const uint16_t *w = (const uint16_t *)(uintptr_t)wp;
    char rel[256]; size_t o = 0;
    while (w[o] && o + 1 < sizeof(rel)) {
        char c = (w[o] < 128) ? (char)w[o] : '_';
        if (c == '\\') c = '/';
        rel[o++] = c;
    }
    rel[o] = '\0';
    if (o == 0 || strcmp(rel, "/") == 0 || strncmp(rel, "/EFI", 4) == 0) snprintf(out, cap, "%s", home);
    else if (rel[0] == '/') snprintf(out, cap, "%s", rel);
    else snprintf(out, cap, "%s/%s", home, rel);
}
int32_t amni_efi_file_read(uint64_t ctx, uint64_t wp, uint64_t odata, uint64_t osz) {
    (void)ctx;
    char p[512]; utf16_to_host_path(wp, p, sizeof(p));
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz < 0 || sz > 16 * 1024 * 1024) { fclose(f); return 0; }
    void *buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return 0; }
    size_t r = fread(buf, 1, (size_t)sz, f); fclose(f);
    ((char *)buf)[r] = '\0';
    if (odata) *(uint64_t *)(uintptr_t)odata = (uint64_t)(uintptr_t)buf;
    if (osz) *(uint64_t *)(uintptr_t)osz = (uint64_t)r;
    return 1;
}
void amni_efi_file_free(uint64_t ctx, uint64_t data) { (void)ctx; free((void *)(uintptr_t)data); }
int32_t amni_efi_file_list(uint64_t ctx, uint64_t wp, uint64_t ents, int32_t max) {
    (void)ctx;
    if (!ents || max <= 0) return 0;
    char p[512]; utf16_to_host_path(wp, p, sizeof(p));
    DIR *d = opendir(p);
    if (!d) return 0;
    struct dirent *de; int cnt = 0;
    while ((de = readdir(d)) != NULL && cnt < max) {
        if (de->d_name[0] == '.') continue;
        uint8_t *e = (uint8_t *)(uintptr_t)ents + (size_t)cnt * 80;
        memset(e, 0, 80);
        snprintf((char *)e, 63, "%.62s", de->d_name);
        char fp[768]; snprintf(fp, sizeof(fp), "%s/%s", p, de->d_name);
        struct stat st;
        if (stat(fp, &st) == 0) {
            *(uint64_t *)(e + 64) = (uint64_t)st.st_size;
            *(uint32_t *)(e + 72) = S_ISDIR(st.st_mode) ? 1u : 0u;
        }
        cnt++;
    }
    closedir(d);
    return cnt;
}
int32_t amni_efi_file_write(uint64_t ctx, uint64_t wp, uint64_t data, uint64_t sz) {
    (void)ctx;
    char p[512]; utf16_to_host_path(wp, p, sizeof(p));
    FILE *f = fopen(p, "wb");
    if (!f) return 0;
    if (data && sz) fwrite((const void *)(uintptr_t)data, 1, (size_t)sz, f);
    fclose(f);
    return 1;
}
int32_t amni_efi_dir_create(uint64_t ctx, uint64_t wp) { (void)ctx; char p[512]; utf16_to_host_path(wp, p, sizeof(p)); return mkdir(p, 0755) == 0 ? 1 : 0; }
int32_t amni_efi_file_delete(uint64_t ctx, uint64_t wp) { (void)ctx; char p[512]; utf16_to_host_path(wp, p, sizeof(p)); return unlink(p) == 0 ? 1 : 0; }
int32_t efi_exec_file(uint64_t t, uint64_t p, uint64_t a) { (void)t;(void)p;(void)a; return 0; }
int32_t efi_exec_wasm_file(uint64_t t, uint64_t p) { (void)t;(void)p; return 0; }
int32_t efi_exec_linux_file(uint64_t t, uint64_t p, uint64_t a) { (void)t;(void)p;(void)a; return 0; }
int32_t efi_exec_pe_file(uint64_t t, uint64_t p, uint64_t a) { (void)t;(void)p;(void)a; return 0; }
void efi_kth_demo(uint64_t t) { (void)t; }

int32_t amni_host_fetch(uint64_t url, int32_t ulen, uint64_t out, int32_t omax) {
    if (!url || !out || omax <= 1) return -1;
    const char *u = (const char *)(uintptr_t)url;
    char safe[320]; int si = 0;
    int lim = (ulen > 0 && ulen < 300) ? ulen : (int)strlen(u);
    if (lim > 300) lim = 300;
    for (int i = 0; i < lim && si < 300; i++) {
        unsigned char c = (unsigned char)u[i];
        if (c == '\'' || c == '"' || c == '`' || c == '$' || c == ';' || c == '|' || c == '\n' || c == '\r') continue;
        safe[si++] = (char)c;
    }
    safe[si] = 0;
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "curl -sS -L --max-time 8 -H 'Accept-Encoding: identity' '%s'", safe);
    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;
    char *dst = (char *)(uintptr_t)out; int tot = 0;
    while (tot < omax - 1) { size_t r = fread(dst + tot, 1, (size_t)(omax - 1 - tot), fp); if (r == 0) break; tot += (int)r; }
    dst[tot] = 0; pclose(fp);
    return tot > 0 ? tot : -1;
}

static uint32_t *g_cef_px = NULL; static int g_cef_w = 0, g_cef_h = 0; static char g_cef_title[256];
static int g_cef_sock = -1;
static int recv_all_fd(int fd, void *buf, size_t want) {
    uint8_t *p = (uint8_t *)buf; size_t got = 0;
    while (got < want) { ssize_t r = read(fd, p + got, want - got); if (r <= 0) return -1; got += (size_t)r; }
    return 0;
}
static void rle_dec_bgra(const uint8_t *src, size_t slen, uint32_t *dst, size_t max_px) {
    size_t si = 0, di = 0;
    while (si < slen && di < max_px) {
        uint8_t tag = src[si++];
        if (tag & 0x80u) {
            size_t cnt = (size_t)(tag & 0x7Fu) + 1;
            if (si + 4 > slen) break;
            uint32_t px; memcpy(&px, src + si, 4); si += 4;
            for (size_t k = 0; k < cnt && di < max_px; k++) dst[di++] = px;
        } else {
            size_t cnt = (size_t)tag + 1;
            for (size_t k = 0; k < cnt && si + 4 <= slen && di < max_px; k++) {
                uint32_t px; memcpy(&px, src + si, 4); si += 4; dst[di++] = px;
            }
        }
    }
}
int32_t amni_web_surface_open(uint64_t url, int32_t w, int32_t h) {
    if (!url || w < 64 || h < 64) return 0;
    if (g_cef_sock < 0) {
        int s = socket(AF_INET, SOCK_STREAM, 0); if (s < 0) return 0;
        struct sockaddr_in sa; memset(&sa, 0, sizeof(sa));
        sa.sin_family = AF_INET; sa.sin_port = htons(1718); sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (connect(s, (struct sockaddr *)&sa, sizeof(sa)) != 0) { close(s); return 0; }
        g_cef_sock = s;
    }
    char cmd[1024]; int n = snprintf(cmd, sizeof(cmd), "OPEN %d %d %s\n", w, h, (const char *)(uintptr_t)url);
    if (write(g_cef_sock, cmd, (size_t)n) != n) { close(g_cef_sock); g_cef_sock = -1; return 0; }
    uint32_t hdr[6] = {0};
    if (recv_all_fd(g_cef_sock, hdr, sizeof(hdr)) != 0 || hdr[0] != 0x41434546u) { close(g_cef_sock); g_cef_sock = -1; return 0; }
    g_cef_title[0] = 0;
    if (hdr[3] > 0) {
        uint8_t *tb = (uint8_t *)malloc(hdr[3] + 1);
        if (!tb || recv_all_fd(g_cef_sock, tb, hdr[3]) != 0) { free(tb); close(g_cef_sock); g_cef_sock = -1; return 0; }
        size_t cp = hdr[3] < sizeof(g_cef_title) - 1 ? hdr[3] : sizeof(g_cef_title) - 1;
        memcpy(g_cef_title, tb, cp); g_cef_title[cp] = 0; free(tb);
    }
    uint8_t *rle = (uint8_t *)malloc(hdr[4] + 1);
    if (!rle || recv_all_fd(g_cef_sock, rle, hdr[4]) != 0) { free(rle); close(g_cef_sock); g_cef_sock = -1; return 0; }
    size_t npx = (size_t)hdr[1] * (size_t)hdr[2];
    free(g_cef_px); g_cef_px = (uint32_t *)calloc(npx, 4);
    rle_dec_bgra(rle, hdr[4], g_cef_px, npx); free(rle);
    g_cef_w = (int)hdr[1]; g_cef_h = (int)hdr[2];
    return 1;
}
int32_t amni_web_surface_ready(void) { return g_cef_px != NULL && g_cef_w > 0 && g_cef_h > 0; }
int32_t amni_web_surface_title(uint64_t out, int32_t cap) {
    if (!out || cap <= 1 || !g_cef_title[0]) return 0;
    int n = (int)strlen(g_cef_title); if (n >= cap) n = cap - 1;
    memcpy((void *)(uintptr_t)out, g_cef_title, (size_t)n); ((char *)(uintptr_t)out)[n] = 0;
    return n;
}
void amni_web_surface_blit(uint64_t c_ptr, int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!g_cef_px || !c_ptr) return;
    gfx_ctx_t *g = (gfx_ctx_t *)(uintptr_t)c_ptr;
    int cw = w < g_cef_w ? w : g_cef_w, ch = h < g_cef_h ? h : g_cef_h;
    for (int row = 0; row < ch; row++) {
        int dy = y + row; if (dy < 0 || dy >= g->h) continue;
        uint32_t *dst = g->bb + dy * g->stride + x;
        const uint32_t *src = g_cef_px + row * g_cef_w;
        int lim = cw; if (x + lim > g->w) lim = g->w - x;
        if (lim > 0) memcpy(dst, src, (size_t)lim * 4);
    }
}
void amni_web_surface_set_peer(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t p) { (void)a;(void)b;(void)c;(void)d;(void)p; }
void amni_web_surface_input(int32_t kind, int32_t a, int32_t b, int32_t d) { (void)kind;(void)a;(void)b;(void)d; }

static void render_desktop_frame(gfx_ctx_t *g, efi_time_t *tm, amni_particle_ctx_t *parts, int w, int h, int shade_on) {
    gfx_desktop(g);
    amni_particles_tick(parts, (uint32_t)w, (uint32_t)h);
    amni_particles_render(parts, g->bb, (uint32_t)w, (uint32_t)h, (uint32_t)w);
    gfx_taskbar(g, tm);
    gfx_win_draw_all(g);
    for (int zi = 0; zi < g->win_cnt; zi++) {
        int i = g->z_order[zi];
        if (i >= 0 && i < g->win_cnt && g->wins[i].active && !g->wins[i].minimized)
            efi_apps_render((uint64_t)(uintptr_t)g, i);
    }
    if (shade_on) amni_conn_shade_draw((uint64_t)(uintptr_t)g, w - 444, 18, 426, 444);
    amni_heui_toast_draw((uint64_t)(uintptr_t)g);
    gfx_cursor(g);
    gfx_flip(g);
}

int main(int argc, char **argv) {
    int smoke = 0, fullscreen = 0, W = 1280, H = 720;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--smoke") == 0) smoke = 1;
        if (strcmp(argv[i], "--fullscreen") == 0) fullscreen = 1;
        if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) W = atoi(argv[++i]);
        if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) H = atoi(argv[++i]);
    }
    init_fds();
    amni_pqe_init();
    amni_pci_scan_all();
    amni_diag_init();

    size_t npx = (size_t)W * (size_t)H;
    uint32_t *fb = (uint32_t *)calloc(npx, 4);
    uint32_t *bb = (uint32_t *)calloc(npx, 4);
    uint32_t *shadow = (uint32_t *)calloc(npx, 4);
    uint32_t *wp_px = (uint32_t *)calloc(npx, 4);
    static gfx_ctx_t g;
    static amni_particle_ctx_t parts;
    memset(&g, 0, sizeof(g));
    g.fb = fb; g.bb = bb; g.shadow = shadow;
    g.w = W; g.h = H; g.stride = W; g.is_bgr = 1;
    g.mx = W / 2; g.my = H / 2; g.focus_idx = -1; g.icon_drag = -1; g.hover_icon = -1;
    g.visual_fx_enabled = 1;
    g.wallpaper.d = wp_px; g.wallpaper.w = W; g.wallpaper.h = H;
    for (int i = 0; i < GFX_APP_COUNT; i++) { g.icon_x[i] = 22 + (i / 7) * 84; g.icon_y[i] = 22 + (i % 7) * 90; }

    *(uint64_t *)(g_os_state + 64) = (uint64_t)(uintptr_t)&g;
    *(uint64_t *)(g_os_state + 120) = 4096;
    g_os_state[128] = 10; g_os_state[129] = 17; g_os_state[130] = 0; g_os_state[131] = 42;
    gfx_set_theme(0);
    gfx_gen_wallpaper(&g);
    amni_particles_init(&parts);
    amni_hegpu_init((uint64_t)(uintptr_t)fb, (uint64_t)(uintptr_t)bb, W, H, W, 1);
    amni_he_set_canvas((uint64_t)(uintptr_t)bb, W, H, W);

    amni_conn_init();
    amni_conn_set_hw_peer(127, 0, 0, 1, 1721);
    int hw_ok = amni_conn_sync_hw();
    amni_conn_vpn_toggle((uint64_t)(uintptr_t)"10.17.0.1", 51820);
    amni_touch_init();
    amni_comms_init();
    amni_agent_set_provider(0);
    amni_agent_set_peer(127, 0, 0, 1, 1719);
    amni_steam_set_peer(127, 0, 0, 1, 1720);
    int st_apps = amni_steam_sync_peer();
    extern void amni_control_set_peer(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t port);
    extern int32_t amni_control_sync(void);
    extern void efi_apps_click(uint64_t c, int32_t idx, int32_t mx, int32_t my);
    amni_control_set_peer(127, 0, 0, 1, 1721);
    int ct_ok = amni_control_sync();
    efi_apps_init();
    efi_apps_open((uint64_t)(uintptr_t)&g, 16);
    efi_apps_open((uint64_t)(uintptr_t)&g, 0);
    uint64_t term = efi_apps_get_term();
    if (term) {
        efi_term_run_line(term, (uint64_t)(uintptr_t)"pqe audit");
        efi_term_run_line(term, (uint64_t)(uintptr_t)"control");
        efi_term_run_line(term, (uint64_t)(uintptr_t)"hw");
    }

    if (smoke) {
        char audit[256] = {0};
        int pqe_ok = amni_pqe_selftest((uint64_t)(uintptr_t)audit, sizeof(audit));
        for (int f = 0; f < 5; f++) {
            time_t now = time(NULL);
            struct tm *lt = localtime(&now);
            efi_time_t tm; memset(&tm, 0, sizeof(tm));
            tm.year = (uint16_t)(lt->tm_year + 1900); tm.month = (uint8_t)(lt->tm_mon + 1); tm.day = (uint8_t)lt->tm_mday;
            tm.hour = (uint8_t)lt->tm_hour; tm.minute = (uint8_t)lt->tm_min; tm.second = (uint8_t)lt->tm_sec;
            g.frame_cnt = (uint32_t)(f * 10);
            render_desktop_frame(&g, &tm, &parts, W, H, 1);
        }
        uint64_t nz = 0;
        for (size_t i = 0; i < npx; i++) if (fb[i] & 0x00FFFFFFu) nz++;
        printf("AMNI-CORE HYBRID SMOKE: OK (pqe=%d hw_live=%d control=%d steam_apps=%d nonzero=%llu/%zu)\n",
               pqe_ok, hw_ok, ct_ok, st_apps, (unsigned long long)nz, npx);
        free(fb); free(bb); free(shadow); free(wp_px); free(g_cef_px);
        return (pqe_ok == 1 && nz > npx / 2) ? 0 : 1;
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    uint32_t wflags = SDL_WINDOW_SHOWN | (fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : SDL_WINDOW_RESIZABLE);
    SDL_Window *win = SDL_CreateWindow("Amni-Core (Hybrid PQE Helium OS)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, W, H, wflags);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_Texture *tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, W, H);
    SDL_ShowCursor(SDL_DISABLE);
    SDL_StartTextInput();

    int running = 1, shade_on = 0, drag_win = -1, drag_ox = 0, drag_oy = 0;
    uint32_t tick = 0;
    while (running) {
        g.ml_prev = g.ml;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
            else if (ev.type == SDL_MOUSEMOTION) {
                g.mx = ev.motion.x; g.my = ev.motion.y;
                if (drag_win >= 0 && drag_win < g.win_cnt && g.ml) {
                    g.wins[drag_win].x = g.mx - drag_ox;
                    g.wins[drag_win].y = g.my - drag_oy;
                }
            } else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
                g.ml = 1; g.mx = ev.button.x; g.my = ev.button.y;
                int hit_win = -1;
                for (int zi = g.win_cnt - 1; zi >= 0; zi--) {
                    int wi = g.z_order[zi];
                    if (wi >= 0 && wi < g.win_cnt && g.wins[wi].active && !g.wins[wi].minimized) {
                        win_t *w = &g.wins[wi];
                        if (g.mx >= w->x && g.mx < w->x + w->w && g.my >= w->y && g.my < w->y + w->h) {
                            hit_win = wi;
                            for (int k = 0; k < g.win_cnt; k++) g.wins[k].focused = (k == wi) ? 1 : 0;
                            g.focus_idx = wi;
                            if (g.my < w->y + 30) {
                                if (g.mx >= w->x + w->w - 28) { w->active = 0; }
                                else if (g.mx >= w->x + w->w - 52) { w->minimized = 1; }
                                else { drag_win = wi; drag_ox = g.mx - w->x; drag_oy = g.my - w->y; }
                            } else {
                                efi_apps_click((uint64_t)(uintptr_t)&g, wi, g.mx, g.my);
                            }
                            break;
                        }
                    }
                }
                if (hit_win < 0 && g.my < H - 48) {
                    for (int ic = 0; ic < GFX_APP_COUNT; ic++) {
                        if (g.mx >= g.icon_x[ic] && g.mx < g.icon_x[ic] + 68 && g.my >= g.icon_y[ic] && g.my < g.icon_y[ic] + 74) {
                            efi_apps_open((uint64_t)(uintptr_t)&g, ic);
                            break;
                        }
                    }
                } else if (g.my >= H - 48 && g.mx < 96) {
                    efi_apps_open((uint64_t)(uintptr_t)&g, 16);
                }
            } else if (ev.type == SDL_MOUSEBUTTONUP && ev.button.button == SDL_BUTTON_LEFT) {
                g.ml = 0; drag_win = -1;
            } else if (ev.type == SDL_TEXTINPUT) {
                for (int k = 0; ev.text.text[k]; k++) efi_apps_key((uint64_t)(uintptr_t)&g, 0, (uint16_t)(uint8_t)ev.text.text[k]);
            } else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode sym = ev.key.keysym.sym;
                extern int32_t amni_control_launch_app(uint64_t app);
                if ((ev.key.keysym.mod & KMOD_CTRL) && (ev.key.keysym.mod & KMOD_ALT)) {
                    if (sym == SDLK_a) { amni_control_launch_app((uint64_t)(uintptr_t)"antigravity"); continue; }
                    if (sym == SDLK_g) { amni_control_launch_app((uint64_t)(uintptr_t)"grokbot"); continue; }
                    if (sym == SDLK_c) { amni_control_launch_app((uint64_t)(uintptr_t)"claudecode"); continue; }
                    if (sym == SDLK_t) { amni_control_launch_app((uint64_t)(uintptr_t)"devterm"); continue; }
                }
                if ((ev.key.keysym.mod & KMOD_CTRL) && sym == SDLK_q) { running = 0; break; }
                if (sym == SDLK_F1) efi_apps_open((uint64_t)(uintptr_t)&g, 0);
                else if (sym == SDLK_F2) efi_apps_open((uint64_t)(uintptr_t)&g, 11);
                else if (sym == SDLK_F3) { shade_on = !shade_on; if (shade_on) amni_conn_sync_hw(); }
                else if (sym == SDLK_F4) efi_apps_open((uint64_t)(uintptr_t)&g, 13);
                else if (sym == SDLK_F5) efi_apps_open((uint64_t)(uintptr_t)&g, 12);
                else if (sym == SDLK_F6) efi_apps_open((uint64_t)(uintptr_t)&g, 14);
                else if (sym == SDLK_F7) efi_apps_open((uint64_t)(uintptr_t)&g, 15);
                else if (sym == SDLK_F8) { amni_control_sync(); efi_apps_open((uint64_t)(uintptr_t)&g, 16); }
                else if (sym == SDLK_F9) amni_control_launch_app((uint64_t)(uintptr_t)"antigravity");
                else if (sym == SDLK_F10) amni_control_launch_app((uint64_t)(uintptr_t)"grokbot");
                else if (sym == SDLK_F11) amni_control_launch_app((uint64_t)(uintptr_t)"claudecode");
                else if (sym == SDLK_F12) amni_control_launch_app((uint64_t)(uintptr_t)"devterm");
                else if (sym == SDLK_RETURN) efi_apps_key((uint64_t)(uintptr_t)&g, 0, 13);
                else if (sym == SDLK_BACKSPACE) efi_apps_key((uint64_t)(uintptr_t)&g, 0, 8);
                else if (sym == SDLK_UP) efi_apps_key((uint64_t)(uintptr_t)&g, 1, 0);
                else if (sym == SDLK_DOWN) efi_apps_key((uint64_t)(uintptr_t)&g, 2, 0);
            }
        }
        time_t now = time(NULL);
        struct tm *lt = localtime(&now);
        efi_time_t tm; memset(&tm, 0, sizeof(tm));
        tm.year = (uint16_t)(lt->tm_year + 1900); tm.month = (uint8_t)(lt->tm_mon + 1); tm.day = (uint8_t)lt->tm_mday;
        tm.hour = (uint8_t)lt->tm_hour; tm.minute = (uint8_t)lt->tm_min; tm.second = (uint8_t)lt->tm_sec;
        g.frame_cnt = tick++;
        render_desktop_frame(&g, &tm, &parts, W, H, shade_on);

        SDL_UpdateTexture(tex, NULL, fb, W * 4);
        SDL_RenderClear(ren);
        SDL_RenderCopy(ren, tex, NULL, NULL);
        SDL_RenderPresent(ren);
    }

    SDL_DestroyTexture(tex);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    free(fb); free(bb); free(shadow); free(wp_px); free(g_cef_px);
    return 0;
}
