#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

extern void amni_control_init(void);
extern void amni_control_set_tab(int32_t tab);
extern void amni_control_set_light(int32_t on);
extern void amni_control_set_accent(int32_t idx);
extern void amni_control_set_peer(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t port);
extern int32_t amni_control_sync(void);
extern int32_t amni_control_snapshot(uint64_t desc);
extern int32_t amni_control_launch_app(uint64_t app);
extern int32_t amni_wallet_set(int32_t seat, uint64_t key);
extern int32_t amni_wallet_get(int32_t seat, uint64_t out, int32_t cap);
extern int32_t amni_ability_exec(uint64_t cmd, uint64_t out, int32_t cap);
extern int32_t amni_control_status(uint64_t out, int32_t cap);

uint32_t gTH_accent = 0xFFC89B4Eu;
static int g_theme = 0, g_corners = 0;
uint64_t hr_gfx_sym(int32_t k) { (void)k; return (uint64_t)(uintptr_t)&gTH_accent; }
void gfx_set_theme(int32_t t) { g_theme = t; }
void gfx_set_corners(int32_t m) { g_corners = m; }
void gfx_fill(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t cl) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)cl; }
void gfx_rect(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t cl) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)cl; }
void gfx_fill_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; }
void gfx_rect_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; }
uint32_t gfx_blend(uint32_t bg, uint32_t fg, uint8_t a) { (void)fg;(void)a; return bg; }
void gfx_str_ui(uint64_t c, int32_t x, int32_t y, uint64_t s, uint32_t fg) { (void)c;(void)x;(void)y;(void)s;(void)fg; }
void gfx_str_ui_h1(uint64_t c, int32_t x, int32_t y, uint64_t s, uint32_t fg) { (void)c;(void)x;(void)y;(void)s;(void)fg; }
int32_t gfx_str_ui_w(uint64_t s) { return s ? (int32_t)strlen((const char *)(uintptr_t)s) * 7 : 0; }
void amni_heui_toast_push(uint64_t m, int32_t k, int32_t t) { (void)m;(void)k;(void)t; }

static int g_fds[8] = {-1,-1,-1,-1,-1,-1,-1,-1};
int32_t amni_net_sock_new(int32_t nb) {
    (void)nb;
    for (int i = 0; i < 8; i++) {
        if (g_fds[i] < 0) {
            int fd = socket(AF_INET, SOCK_STREAM, 0);
            if (fd < 0) return -1;
            struct timeval tv; tv.tv_sec = 2; tv.tv_usec = 0;
            setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
            g_fds[i] = fd;
            return i;
        }
    }
    return -1;
}
int32_t amni_net_sock_connect(int32_t sid, uint64_t ip, uint16_t port) {
    if (sid < 0 || sid >= 8 || g_fds[sid] < 0) return -1;
    uint8_t *b = (uint8_t *)(uintptr_t)ip;
    struct sockaddr_in sa; memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET; sa.sin_port = htons(port);
    sa.sin_addr.s_addr = htonl(((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3]);
    return connect(g_fds[sid], (struct sockaddr *)&sa, sizeof(sa)) == 0 ? 0 : -1;
}
int32_t amni_net_sock_send(int32_t sid, uint64_t buf, uint32_t len) {
    if (sid < 0 || sid >= 8 || g_fds[sid] < 0) return -1;
    return (int32_t)send(g_fds[sid], (const void *)(uintptr_t)buf, len, 0);
}
int32_t amni_net_sock_recv(int32_t sid, uint64_t buf, uint32_t cap) {
    if (sid < 0 || sid >= 8 || g_fds[sid] < 0) return -1;
    return (int32_t)recv(g_fds[sid], (void *)(uintptr_t)buf, cap, 0);
}
void amni_net_sock_close(int32_t sid) {
    if (sid >= 0 && sid < 8 && g_fds[sid] >= 0) { close(g_fds[sid]); g_fds[sid] = -1; }
}

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, msg) do { if (cond) g_pass++; else { fprintf(stderr, "FAIL: %s\n", msg); g_fail++; } } while (0)

static int has_sub(const char *h, const char *n) {
    for (; *h; h++) {
        const char *a = h, *b = n;
        while (*a && *b && *a == *b) { a++; b++; }
        if (!*b) return 1;
    }
    return 0;
}

int main(void) {
    amni_control_init();
    const char *keys[6] = {
        "agy-pqe-token-01", "sk-ant-pqe-02", "cur-pqe-03",
        "xai-grok-pqe-04", "oai-codex-pqe-05", "oc-pqe-06"
    };
    for (int s = 0; s < 6; s++) {
        CHECK(amni_wallet_set(s, (uint64_t)(uintptr_t)keys[s]) == 1, "PQE Wallet seal AI seat key");
        char out[128] = {0};
        CHECK(amni_wallet_get(s, (uint64_t)(uintptr_t)out, sizeof(out)) == (int32_t)strlen(keys[s]) && strcmp(out, keys[s]) == 0, "PQE Wallet open roundtrip matches");
    }

    char ab[256] = {0};
    CHECK(amni_ability_exec((uint64_t)(uintptr_t)"gold", (uint64_t)(uintptr_t)ab, sizeof(ab)) > 0 && g_theme == 1, "Ability[gold] applies Amni Gold #C89B4E");
    CHECK(amni_ability_exec((uint64_t)(uintptr_t)"sharp", (uint64_t)(uintptr_t)ab, sizeof(ab)) > 0 && g_corners == 1, "Ability[sharp] applies Amni-OS 3px sharp corners");
    CHECK(amni_ability_exec((uint64_t)(uintptr_t)"dark", (uint64_t)(uintptr_t)ab, sizeof(ab)) > 0 && g_theme == 0, "Ability[dark] applies Obsidian Ink #08090B");
    CHECK(amni_ability_exec((uint64_t)(uintptr_t)"round", (uint64_t)(uintptr_t)ab, sizeof(ab)) > 0 && g_corners == 0, "Ability[round] applies Liquid Glass corners");
    CHECK(amni_ability_exec((uint64_t)(uintptr_t)"louder", (uint64_t)(uintptr_t)ab, sizeof(ab)) > 0 && has_sub(ab, "Audio"), "Ability[louder] adjusts volume");
    CHECK(amni_ability_exec((uint64_t)(uintptr_t)"firewall", (uint64_t)(uintptr_t)ab, sizeof(ab)) > 0 && has_sub(ab, "PQE-STRICT=ON"), "Ability[firewall] reports PQE+Firewall+AppArmor");
    CHECK(amni_ability_exec((uint64_t)(uintptr_t)"printers", (uint64_t)(uintptr_t)ab, sizeof(ab)) > 0 && has_sub(ab, "Printers"), "Ability[printers] reports CUPS printers");
    CHECK(amni_ability_exec((uint64_t)(uintptr_t)"snapshots", (uint64_t)(uintptr_t)ab, sizeof(ab)) > 0 && has_sub(ab, "Snapshots"), "Ability[snapshots] reports Btrfs+Pacman+Flatpak");
    CHECK(amni_ability_exec((uint64_t)(uintptr_t)"light", (uint64_t)(uintptr_t)ab, sizeof(ab)) > 0 && has_sub(ab, "#F3F2EF"), "Ability[light] enables Amni Light #F3F2EF");
    amni_control_set_light(0);
    amni_control_set_accent(1);
    CHECK(gTH_accent == 0xFFA88FE8u, "Control accent swatch 1 (Braid) applies #A88FE8");
    amni_control_set_accent(0);
    CHECK(gTH_accent == 0xFFC89B4Eu, "Control accent swatch 0 (Gold) applies #C89B4E");
    amni_control_set_tab(6);
    amni_control_set_tab(0);
    char st[256] = {0};
    amni_control_status((uint64_t)(uintptr_t)st, sizeof(st));
    CHECK(has_sub(st, "Amni Control") && has_sub(st, "PQE=STRICT"), "amni_control_status reports PQE=STRICT");

    const char *ps = getenv("AMNI_HW_TEST_PORT");
    if (ps && atoi(ps) > 0) {
        amni_control_set_peer(127, 0, 0, 1, (uint16_t)atoi(ps));
        CHECK(amni_control_sync() == 1, "Live Control SYS_INFO sync over TCP :1721");
        CHECK(amni_control_snapshot((uint64_t)(uintptr_t)"ci-check") == 1, "Live Btrfs snapshot dispatch");
        CHECK(amni_control_launch_app((uint64_t)(uintptr_t)"firefox") == 1, "Live app launch dispatch");
        amni_control_status((uint64_t)(uintptr_t)st, sizeof(st));
        printf("LIVE CONTROL SYNC: %s\n", st);
    }

    printf("test_control_parity: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
