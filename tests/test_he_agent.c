#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

extern void amni_agent_init(void);
extern void amni_agent_set_provider(int32_t p);
extern int32_t amni_agent_get_provider(void);
extern void amni_agent_set_key(uint64_t key);
extern void amni_agent_set_peer(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t port);
extern int32_t amni_agent_load_cfg(uint64_t buf, int32_t blen);
extern int32_t amni_agent_json_escape(uint64_t src, uint64_t dst, int32_t cap);
extern int32_t amni_agent_json_extract(uint64_t json, uint64_t field, uint64_t out, int32_t cap);
extern int32_t amni_agent_exec_tool(uint64_t cmd, uint64_t out, int32_t cap);
extern int32_t amni_agent_status(uint64_t out, int32_t cap);
extern int32_t amni_agent_ask(uint64_t prompt, uint64_t out, int32_t ocap);

uint8_t g_os_state[1024];
uint8_t gFontMode = 0, gFontAA = 1, gTH_id = 0, caps_lock = 0, gNetUp = 1;
int32_t gGlassMul = 100, gTH_custombg = 0, gTH_center = 0;
int32_t gTB_startX = 8, gTB_startW = 84, gTB_winX0 = 104, gTB_winSpace = 152, gTB_winW = 144;
int32_t gCursorStyle = 0, g_cursor_link = 0, g_flip_force_full = 1, g_substrate_active = 0;
uint32_t gTH_accent = 0xFF3B82F6u, gTH_tbA = 0, gTH_tbB = 0, gTH_title = 0, gTH_winbody = 0, gTH_winborder = 0;
uint32_t gTH_taskfg = 0, gTH_glass = 0, gFlipStrips = 0, gFlipStripTotal = 0;
uint64_t gTaskGlassCache = 0;
int g_theme_calls = 0, g_corner_calls = 0;
static int g_fds[8] = {-1,-1,-1,-1,-1,-1,-1,-1};

uint64_t hr_os_state(void) { return (uint64_t)(uintptr_t)g_os_state; }
uint64_t hr_gfx_sym(int32_t k) {
    if (k == 3) return (uint64_t)(uintptr_t)&gTH_accent;
    if (k == 27) return (uint64_t)(uintptr_t)&gNetUp;
    return (uint64_t)(uintptr_t)&gTH_glass;
}
int32_t amni_hw_summary(uint64_t out, int32_t cap) {
    const char *s = "PCI:6 GPU:AMD NVMe:1 AHCI:4p xHCI:16p NIC:Realtek HDA:1";
    int n = (int)strlen(s);
    if (n >= cap) n = cap - 1;
    memcpy((void *)(uintptr_t)out, s, (size_t)n);
    ((char *)(uintptr_t)out)[n] = '\0';
    return n;
}
int32_t amni_diag_export(uint64_t out, int32_t cap) {
    const char *s = "BEGIN AMNI-CORE DEBUG REPORT | RAM=4096MB | OK";
    int n = (int)strlen(s);
    if (n >= cap) n = cap - 1;
    memcpy((void *)(uintptr_t)out, s, (size_t)n);
    ((char *)(uintptr_t)out)[n] = '\0';
    return n;
}
void amni_diag_log(int32_t lvl, uint64_t tag, uint64_t msg) { (void)lvl; (void)tag; (void)msg; }
int32_t amni_net_dns_resolve(uint64_t host, uint64_t out_ip) {
    (void)host;
    if (out_ip) {
        uint8_t *p = (uint8_t *)(uintptr_t)out_ip;
        p[0] = 127; p[1] = 0; p[2] = 0; p[3] = 1;
    }
    return 0;
}
static int has_sub(const char *h, const char *n) {
    if (!h || !n) return 0;
    for (; *h; h++) {
        const char *a = h, *b = n;
        while (*a && *b && *a == *b) { a++; b++; }
        if (!*b) return 1;
    }
    return 0;
}
int32_t amni_net_https_req(uint64_t ip, uint16_t port, uint64_t host, uint64_t path, uint64_t meth, uint64_t body, uint32_t blen, uint64_t xhdr, int32_t trust, uint64_t out, uint32_t ocap) {
    (void)ip; (void)port; (void)path; (void)meth; (void)body; (void)blen; (void)xhdr; (void)trust;
    const char *h = (const char *)(uintptr_t)host;
    const char *resp = "{\"content\":[{\"type\":\"text\",\"text\":\"Hello from direct TLS 1.3 Claude!\"}]}";
    if (has_sub(h, "openai.com")) {
        resp = "{\"choices\":[{\"message\":{\"content\":\"Hello from direct TLS 1.3 Cursor!\"}}]}";
    } else if (has_sub(h, "googleapis.com")) {
        resp = "{\"candidates\":[{\"content\":{\"parts\":[{\"text\":\"Hello from direct TLS 1.3 Gemini!\"}]}}]}";
    }
    uint32_t n = (uint32_t)strlen(resp);
    if (n >= ocap) n = ocap - 1;
    memcpy((void *)(uintptr_t)out, resp, n);
    ((char *)(uintptr_t)out)[n] = '\0';
    return (int32_t)n;
}
int32_t amni_net_sock_new(int32_t nb) {
    (void)nb;
    for (int i = 0; i < 8; i++) {
        if (g_fds[i] < 0) {
            int fd = socket(AF_INET, SOCK_STREAM, 0);
            if (fd < 0) return -1;
            g_fds[i] = fd;
            return i;
        }
    }
    return -1;
}
int32_t amni_net_sock_connect(int32_t sid, uint64_t ip, uint16_t port) {
    if (sid < 0 || sid >= 8 || g_fds[sid] < 0) return -1;
    uint8_t *b = (uint8_t *)(uintptr_t)ip;
    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons(port);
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
    if (sid >= 0 && sid < 8 && g_fds[sid] >= 0) {
        close(g_fds[sid]);
        g_fds[sid] = -1;
    }
}
void gfx_fill_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; }
void gfx_rect_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; }
void gfx_str_ui(uint64_t c, int32_t x, int32_t y, uint64_t s, uint32_t fg) { (void)c;(void)x;(void)y;(void)s;(void)fg; }
int32_t gfx_str_ui_w(uint64_t s) { return s ? (int32_t)strlen((const char *)(uintptr_t)s) * 8 : 0; }
void gfx_set_theme(int32_t id) { (void)id; g_theme_calls++; }
void gfx_set_corners(int32_t m) { (void)m; g_corner_calls++; }
void amni_heui_card(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint64_t t, uint32_t a) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)t;(void)a; }
int32_t amni_heui_pill(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint64_t l, uint32_t a, int32_t act) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)l;(void)a;(void)act; return 0; }
void amni_heui_toast_push(uint64_t m, int32_t k, int32_t t) { (void)m;(void)k;(void)t; }

static int32_t g_chat_prov = 1, g_chat_key = 0, g_chat_on = 1;
int32_t amni_chat_ready(int32_t p) { return g_chat_on && p > 0 ? 1 : 0; }
void amni_chat_set(int32_t p, int32_t what, uint64_t v) { if (what == 3) g_chat_prov = p; if (what == 0) g_chat_key = v && *(const char *)(uintptr_t)v ? 1 : 0; }
int32_t amni_chat_cfg(uint64_t p) { return has_sub((const char *)(uintptr_t)p, "claude.key=") ? 1 : 0; }
int32_t amni_chat_prov(void) { return g_chat_prov; }
int32_t amni_chat_ask(uint64_t p, uint64_t out, int32_t cap) { return snprintf((char *)(uintptr_t)out, (size_t)cap, "chat %d: %s", g_chat_prov, (const char *)(uintptr_t)p); }
void amni_chat_draw(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h) { (void)c;(void)x;(void)y;(void)w;(void)h; }
void amni_chat_key(uint16_t sc, uint16_t uc) { (void)sc;(void)uc; }

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, msg) do { if (cond) g_pass++; else { fprintf(stderr, "FAIL: %s\n", msg); g_fail++; } } while (0)

int main(void) {
    *(uint64_t *)(g_os_state + 120) = 8192;
    amni_agent_init();

    char buf[512];
    int n = amni_agent_json_escape((uint64_t)(uintptr_t)"hi \"boss\"\nline2", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(n > 0 && strcmp(buf, "hi \\\"boss\\\"\\nline2") == 0, "json escape quotes & newline");

    const char *claude_json = "{\"id\":\"msg_1\",\"content\":[{\"type\":\"text\",\"text\":\"Line1\\nLine2 \\\"ok\\\"\"}]}";
    n = amni_agent_json_extract((uint64_t)(uintptr_t)claude_json, (uint64_t)(uintptr_t)"text", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(n > 0 && strcmp(buf, "Line1\nLine2 \"ok\"") == 0, "json extract Anthropic text");

    const char *openai_json = "{\"choices\":[{\"message\":{\"role\":\"assistant\",\"content\":\"Cursor ready\"}}]}";
    n = amni_agent_json_extract((uint64_t)(uintptr_t)openai_json, (uint64_t)(uintptr_t)"content", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(n > 0 && strcmp(buf, "Cursor ready") == 0, "json extract OpenAI/Cursor content");

    const char *cfg = "provider=claude\npeer=10.17.0.5:1719\nkey=sk-ant-secret123\n";
    int applied = amni_agent_load_cfg((uint64_t)(uintptr_t)cfg, (int32_t)strlen(cfg));
    CHECK(applied == 3 && amni_agent_get_provider() == 1, "agent.cfg parses provider, peer, key");

    amni_agent_status((uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(has_sub(buf, "provider=Claude") && has_sub(buf, "peer(10.17.0.5:1719)") && has_sub(buf, "key=set") && !has_sub(buf, "secret123"), "status masks API key");

    amni_agent_exec_tool((uint64_t)(uintptr_t)"TOOL:PCI", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(has_sub(buf, "GPU:AMD") && has_sub(buf, "NVMe:1"), "TOOL:PCI returns hardware summary");

    amni_agent_exec_tool((uint64_t)(uintptr_t)"TOOL:HE println(17 * 17)", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(has_sub(buf, "289"), "TOOL:HE runs native Helium code");

    amni_agent_exec_tool((uint64_t)(uintptr_t)"TOOL:THEME 1", (uint64_t)(uintptr_t)buf, sizeof(buf));
    amni_agent_exec_tool((uint64_t)(uintptr_t)"TOOL:CORNERS 1", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(g_theme_calls == 1 && g_corner_calls == 1, "TOOL:THEME and TOOL:CORNERS invoke OS UI hooks");

    amni_agent_set_peer(0, 0, 0, 0, 1719);
    amni_agent_set_provider(1);
    amni_agent_ask((uint64_t)(uintptr_t)"check my laptop", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(has_sub(buf, "chat 1: check my laptop"), "Claude questions reach the streaming assistant");

    amni_agent_set_provider(2);
    amni_agent_ask((uint64_t)(uintptr_t)"check openai", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(has_sub(buf, "chat 2: check openai"), "OpenAI questions reach the streaming assistant");

    amni_agent_set_provider(3);
    amni_agent_ask((uint64_t)(uintptr_t)"check gemini", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(has_sub(buf, "chat 3: check gemini"), "Gemini questions reach the streaming assistant");

    amni_agent_set_key((uint64_t)(uintptr_t)"");
    amni_agent_set_provider(0);
    amni_agent_ask((uint64_t)(uintptr_t)"inspect gpu hardware", (uint64_t)(uintptr_t)buf, sizeof(buf));
    CHECK(has_sub(buf, "GPU:AMD") && has_sub(buf, "8192MB"), "offline bare-metal hardware helper works without internet");

    printf("test_he_agent: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
