#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_fills = 0, g_rounds = 0, g_rects = 0, g_strs = 0, g_toasts = 0;
void gfx_fill(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t cl) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)cl; g_fills++; }
void gfx_rect(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t cl) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)cl; g_rects++; }
void gfx_fill_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; g_rounds++; }
void gfx_rect_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; g_rects++; }
void gfx_str(uint64_t c, int32_t x, int32_t y, uint64_t s, uint32_t fg, uint32_t bg, int32_t sc) { (void)c;(void)x;(void)y;(void)s;(void)fg;(void)bg;(void)sc; g_strs++; }
void gfx_str_ui(uint64_t c, int32_t x, int32_t y, uint64_t s, uint32_t fg) { (void)c;(void)x;(void)y;(void)s;(void)fg; g_strs++; }
int32_t gfx_str_ui_w(uint64_t s) { return s ? (int32_t)strlen((const char *)(uintptr_t)s) * 8 : 0; }
static uint8_t g_fui_stub[128] = {0};
uint64_t gfx_fui_adv_ptr(void) { return (uint64_t)(uintptr_t)g_fui_stub; }
uint64_t gfx_fui_gw_ptr(void) { return (uint64_t)(uintptr_t)g_fui_stub; }
uint64_t gfx_fui_gh_ptr(void) { return (uint64_t)(uintptr_t)g_fui_stub; }
uint64_t gfx_fui_xoff_ptr(void) { return (uint64_t)(uintptr_t)g_fui_stub; }
uint64_t gfx_fui_yoff_ptr(void) { return (uint64_t)(uintptr_t)g_fui_stub; }
uint64_t gfx_fui_data_ptr(void) { return (uint64_t)(uintptr_t)g_fui_stub; }
uint32_t gfx_fui_off(int32_t i) { (void)i; return 0; }
void amni_heui_toast_push(uint64_t msg, int32_t kind, int32_t ttl) { (void)msg;(void)kind;(void)ttl; g_toasts++; }
void amni_diag_log(int32_t lvl, uint64_t tag, uint64_t msg) { (void)lvl;(void)tag;(void)msg; }

extern void amni_web_reset(void);
extern int32_t amni_web_load_html(uint64_t html, int32_t ln, uint64_t base_url);
extern int32_t amni_web_eval_js(uint64_t code, int32_t clen);
extern int32_t amni_web_draw(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h);
extern int32_t amni_web_key(uint16_t sc, uint16_t uc);
extern int32_t amni_web_has_focus(void);
extern int32_t amni_web_take_nav(uint64_t out, int32_t cap);
extern int32_t amni_web_get_title(uint64_t out, int32_t cap);
extern void amni_web_stats(uint64_t onodes, uint64_t ocss, uint64_t ocons, uint64_t ocv);
extern int32_t amni_web_console_get(int32_t idx, uint64_t out, int32_t cap);
extern int32_t amni_web_get_text_by_id(uint64_t id, uint64_t out, int32_t cap);
extern int32_t amni_web_click_id(uint64_t id);
extern void amni_web_add_css(uint64_t css, int32_t ln);
extern int32_t amni_web_extract_css_link(uint64_t html, int32_t ln, uint64_t base_url, int32_t idx, uint64_t out, int32_t cap);
extern int32_t amni_web_try_hydrate(uint64_t url, uint64_t html, int32_t ln, uint64_t out, int32_t cap);
extern int32_t amni_web_get_img_url(int32_t idx, uint64_t out, int32_t cap);
extern void amni_img_reset(void);
extern int32_t amni_img_find(uint64_t url);
extern int32_t amni_img_dims(int32_t slot, uint64_t ow, uint64_t oh);
extern int32_t amni_img_decode_jpeg(uint64_t url, uint64_t data, int32_t ln);
extern void amni_img_blit(uint64_t c, int32_t slot, int32_t dx, int32_t dy, int32_t dw, int32_t dh, int32_t rad, int32_t vy0, int32_t vy1);

static int fails = 0, passes = 0;
static int has_sub(const char *h, const char *n) {
    size_t nl = strlen(n);
    for (size_t i = 0; h[i]; i++) if (strncmp(h + i, n, nl) == 0) return 1;
    return 0;
}
static void check(int cond, const char *name) {
    if (cond) { passes++; }
    else { fprintf(stderr, "FAIL: %s\n", name); fails++; }
}

int main(void) {
    const char *doc =
        "<html><head><title>Amni &amp; Helium</title>"
        "<style>"
        "body { background: #112233; color: white; padding: 10px; }"
        ".row { display: flex; gap: 8px; }"
        ".card { background: rgb(20, 30, 50); border: 1px solid #38bdf8; border-radius: 8px; padding: 8px; }"
        "</style></head><body>"
        "<div class=\"row\">"
        "<div class=\"card\"><h1 id=\"hdr\">A &lt; B &amp; C</h1>"
        "<p id=\"out\">init</p>"
        "<button id=\"btn\" onclick=\"bump()\">Go</button>"
        "<input id=\"chk\" type=\"checkbox\" onclick=\"onChk()\">"
        "<a id=\"lnk\" href=\"/next\">Next</a></div>"
        "<div class=\"card\">"
        "<form action=\"https://example.com/search\">"
        "<input id=\"q\" type=\"text\" name=\"q\" oninput=\"onType()\">"
        "<input id=\"sub\" type=\"submit\" value=\"Find\"></form>"
        "<canvas id=\"cv\" width=\"200\" height=\"80\"></canvas>"
        "</div></div>"
        "<script>"
        "let n = 0;"
        "function bump() { n = n + 2; document.getElementById(\"out\").textContent = \"val=\" + n; alert(\"bumped\"); console.log(\"bump=\" + n); }"
        "function onType() { let v = document.getElementById(\"q\").value; document.getElementById(\"hdr\").textContent = \"Q:\" + v; }"
        "function onChk() { let c = document.getElementById(\"chk\").checked; document.getElementById(\"out\").textContent = \"chk=\" + c; }"
        "let i = 0; let sum = 0; while (i < 5) { i++; sum = sum + i; }"
        "console.log(\"sum=\" + sum);"
        "let cv = document.getElementById(\"cv\"); let ctx = cv.getContext(\"2d\");"
        "ctx.fillStyle = \"#38bdf8\"; ctx.fillRect(0, 0, 100, 40); ctx.arc(150, 40, 12); ctx.fillText(\"Hi\", 4, 4);"
        "</script>"
        "<script type=\"text/helium\">print(17 * 17)</script>"
        "</body></html>";

    int32_t nodes = amni_web_load_html((uint64_t)(uintptr_t)doc, (int32_t)strlen(doc), (uint64_t)(uintptr_t)"https://amni.local/home");
    check(nodes >= 12, "DOM node count >= 12");

    char buf[160] = {0};
    amni_web_get_title((uint64_t)(uintptr_t)buf, sizeof(buf));
    check(has_sub(buf, "Amni"), "title extracted");

    amni_web_get_text_by_id((uint64_t)(uintptr_t)"hdr", (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "A < B & C") == 0, "HTML entity decoding");

    int32_t wn = 0, wc = 0, wcons = 0, wcv = 0;
    amni_web_stats((uint64_t)(uintptr_t)&wn, (uint64_t)(uintptr_t)&wc, (uint64_t)(uintptr_t)&wcons, (uint64_t)(uintptr_t)&wcv);
    check(wc == 3, "CSS rules parsed (body, .row, .card)");
    check(wcv == 3, "Canvas 2D commands recorded (fillRect, arc, fillText)");
    check(wcons >= 2, "console.log + text/helium output logged");

    amni_web_console_get(0, (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(has_sub(buf, "289"), "native text/helium script executed");
    amni_web_console_get(1, (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "sum=15") == 0, "JS while loop + arithmetic");

    amni_web_click_id((uint64_t)(uintptr_t)"btn");
    amni_web_click_id((uint64_t)(uintptr_t)"btn");
    amni_web_get_text_by_id((uint64_t)(uintptr_t)"out", (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "val=4") == 0, "JS onclick button mutation");
    check(g_toasts == 2, "JS alert() fired toast");

    amni_web_click_id((uint64_t)(uintptr_t)"chk");
    amni_web_get_text_by_id((uint64_t)(uintptr_t)"out", (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "chk=1") == 0, "checkbox toggle + JS .checked read");

    amni_web_click_id((uint64_t)(uintptr_t)"q");
    check(amni_web_has_focus() == 1, "input focused on click");
    const char *kw = "helium os";
    for (size_t i = 0; kw[i]; i++) amni_web_key(0, (uint16_t)kw[i]);
    amni_web_get_text_by_id((uint64_t)(uintptr_t)"hdr", (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "Q:helium os") == 0, "input oninput live JS handler");

    amni_web_click_id((uint64_t)(uintptr_t)"sub");
    amni_web_take_nav((uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "https://example.com/search?q=helium+os") == 0, "HTML form GET query encoding");

    amni_web_click_id((uint64_t)(uintptr_t)"lnk");
    amni_web_take_nav((uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "https://amni.local/next") == 0, "relative href URL resolution");

    uint8_t fake_ctx[128];
    memset(fake_ctx, 0, sizeof(fake_ctx));
    amni_web_draw((uint64_t)(uintptr_t)fake_ctx, 10, 10, 600, 420);
    check(g_fills > 0 && g_rounds > 0 && g_rects > 0 && g_strs > 0, "viewport layout & Helium GPU paint");

    const char *ext_css = ":root { --bg: #08090B; --accent: #C89B4E; } body { background: var(--bg); } a { color: var(--accent); }";
    amni_web_add_css((uint64_t)(uintptr_t)ext_css, (int32_t)strlen(ext_css));
    amni_web_stats((uint64_t)(uintptr_t)&wn, (uint64_t)(uintptr_t)&wc, (uint64_t)(uintptr_t)&wcons, (uint64_t)(uintptr_t)&wcv);
    check(wc >= 5, "external CSS + :root vars loaded");

    const char *link_html = "<head><link rel=\"stylesheet\" href=\"css/style.css?v=b270\"></head>";
    amni_web_extract_css_link((uint64_t)(uintptr_t)link_html, (int32_t)strlen(link_html), (uint64_t)(uintptr_t)"https://amni-scient.com/", 0, (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(strcmp(buf, "https://amni-scient.com/css/style.css?v=b270") == 0, "external stylesheet URL resolved");

    const char *yt_raw = "<html><script>var ytInitialPlayerResponse = {\"videoDetails\":{\"videoId\":\"abc12345678\",\"title\":\"Helium OS Demo\",\"lengthSeconds\":\"125\",\"author\":\"Amni\",\"viewCount\":\"42000\",\"shortDescription\":\"Pure Helium\"}}; var ytInitialData = {\"lockupViewModel\":{\"lockupMetadataViewModel\":{\"title\":{\"content\":\"Next Video\"},\"metadataRows\":[{\"content\":\"Amni Channel\"}]},\"contentId\":\"xyz98765432\",\"contentType\":\"LOCKUP_CONTENT_TYPE_VIDEO\"}};</script></html>";
    char hyd[8192] = {0};
    int32_t hn = amni_web_try_hydrate((uint64_t)(uintptr_t)"https://www.youtube.com/watch?v=abc12345678", (uint64_t)(uintptr_t)yt_raw, (int32_t)strlen(yt_raw), (uint64_t)(uintptr_t)hyd, sizeof(hyd));
    check(hn > 100 && has_sub(hyd, "Helium OS Demo") && has_sub(hyd, "2:05") && has_sub(hyd, "Next Video") && has_sub(hyd, "maxresdefault.jpg"), "YouTube watch + lockupViewModel hydrated");

    amni_web_load_html((uint64_t)(uintptr_t)hyd, hn, (uint64_t)(uintptr_t)"https://www.youtube.com/watch?v=abc12345678");
    amni_web_get_img_url(0, (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(has_sub(buf, "i.ytimg.com/vi/abc12345678/maxresdefault.jpg"), "DOM image URL 0 extracted from canvas data-img");
    amni_web_get_img_url(1, (uint64_t)(uintptr_t)buf, sizeof(buf));
    check(has_sub(buf, "i.ytimg.com/vi/xyz98765432/mqdefault.jpg"), "DOM image URL 1 extracted from Up Next img src");

    const char *gh_raw = "<html><head><meta property=\"og:title\" content=\"Amnibro/Amni-Core\"><meta property=\"og:description\" content=\"Pure Helium OS\"></head><body><a href=\"/Amnibro/Amni-Core/tree/master/helium\">helium</a><a href=\"/Amnibro/Amni-Core/tree/master/helium\">helium</a></body></html>";
    memset(hyd, 0, sizeof(hyd));
    hn = amni_web_try_hydrate((uint64_t)(uintptr_t)"https://github.com/Amnibro/Amni-Core", (uint64_t)(uintptr_t)gh_raw, (int32_t)strlen(gh_raw), (uint64_t)(uintptr_t)hyd, sizeof(hyd));
    check(hn > 100 && has_sub(hyd, "Amnibro/Amni-Core") && has_sub(hyd, "[dir] helium") && has_sub(hyd, "ghlang"), "GitHub repo + clean file table hydrated");

    static const uint8_t red_jpg[631] = {
        0xff, 0xd8, 0xff, 0xe0, 0x00, 0x10, 0x4a, 0x46, 0x49, 0x46, 0x00, 0x01, 0x01, 0x00, 0x00, 0x01,
        0x00, 0x01, 0x00, 0x00, 0xff, 0xdb, 0x00, 0x43, 0x00, 0x03, 0x02, 0x02, 0x03, 0x02, 0x02, 0x03,
        0x03, 0x03, 0x03, 0x04, 0x03, 0x03, 0x04, 0x05, 0x08, 0x05, 0x05, 0x04, 0x04, 0x05, 0x0a, 0x07,
        0x07, 0x06, 0x08, 0x0c, 0x0a, 0x0c, 0x0c, 0x0b, 0x0a, 0x0b, 0x0b, 0x0d, 0x0e, 0x12, 0x10, 0x0d,
        0x0e, 0x11, 0x0e, 0x0b, 0x0b, 0x10, 0x16, 0x10, 0x11, 0x13, 0x14, 0x15, 0x15, 0x15, 0x0c, 0x0f,
        0x17, 0x18, 0x16, 0x14, 0x18, 0x12, 0x14, 0x15, 0x14, 0xff, 0xdb, 0x00, 0x43, 0x01, 0x03, 0x04,
        0x04, 0x05, 0x04, 0x05, 0x09, 0x05, 0x05, 0x09, 0x14, 0x0d, 0x0b, 0x0d, 0x14, 0x14, 0x14, 0x14,
        0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14,
        0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14,
        0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0x14, 0xff, 0xc0,
        0x00, 0x11, 0x08, 0x00, 0x08, 0x00, 0x08, 0x03, 0x01, 0x11, 0x00, 0x02, 0x11, 0x01, 0x03, 0x11,
        0x01, 0xff, 0xc4, 0x00, 0x1f, 0x00, 0x00, 0x01, 0x05, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09,
        0x0a, 0x0b, 0xff, 0xc4, 0x00, 0xb5, 0x10, 0x00, 0x02, 0x01, 0x03, 0x03, 0x02, 0x04, 0x03, 0x05,
        0x05, 0x04, 0x04, 0x00, 0x00, 0x01, 0x7d, 0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21,
        0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xa1, 0x08, 0x23,
        0x42, 0xb1, 0xc1, 0x15, 0x52, 0xd1, 0xf0, 0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0a, 0x16, 0x17,
        0x18, 0x19, 0x1a, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a,
        0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a,
        0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a,
        0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99,
        0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7,
        0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5,
        0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf1,
        0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9, 0xfa, 0xff, 0xc4, 0x00, 0x1f, 0x01, 0x00, 0x03,
        0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0xff, 0xc4, 0x00, 0xb5, 0x11, 0x00,
        0x02, 0x01, 0x02, 0x04, 0x04, 0x03, 0x04, 0x07, 0x05, 0x04, 0x04, 0x00, 0x01, 0x02, 0x77, 0x00,
        0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13,
        0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xa1, 0xb1, 0xc1, 0x09, 0x23, 0x33, 0x52, 0xf0, 0x15,
        0x62, 0x72, 0xd1, 0x0a, 0x16, 0x24, 0x34, 0xe1, 0x25, 0xf1, 0x17, 0x18, 0x19, 0x1a, 0x26, 0x27,
        0x28, 0x29, 0x2a, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
        0x4a, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69,
        0x6a, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88,
        0x89, 0x8a, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9a, 0xa2, 0xa3, 0xa4, 0xa5, 0xa6,
        0xa7, 0xa8, 0xa9, 0xaa, 0xb2, 0xb3, 0xb4, 0xb5, 0xb6, 0xb7, 0xb8, 0xb9, 0xba, 0xc2, 0xc3, 0xc4,
        0xc5, 0xc6, 0xc7, 0xc8, 0xc9, 0xca, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd7, 0xd8, 0xd9, 0xda, 0xe2,
        0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0xe8, 0xe9, 0xea, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf7, 0xf8, 0xf9,
        0xfa, 0xff, 0xda, 0x00, 0x0c, 0x03, 0x01, 0x00, 0x02, 0x11, 0x03, 0x11, 0x00, 0x3f, 0x00, 0xe3,
        0x2b, 0xf2, 0x43, 0xfb, 0x4c, 0xff, 0xd9
    };
    amni_img_reset();
    check(amni_img_decode_jpeg((uint64_t)(uintptr_t)"bad", (uint64_t)(uintptr_t)"NOTJPEG", 7) < 0, "invalid JPEG rejected");
    int32_t jslot = amni_img_decode_jpeg((uint64_t)(uintptr_t)"https://test.local/red.jpg", (uint64_t)(uintptr_t)red_jpg, sizeof(red_jpg));
    uint32_t jw = 0, jh = 0;
    amni_img_dims(jslot, (uint64_t)(uintptr_t)&jw, (uint64_t)(uintptr_t)&jh);
    check(jslot >= 0 && jw == 8 && jh == 8 && amni_img_find((uint64_t)(uintptr_t)"https://test.local/red.jpg") == jslot, "freestanding Helium baseline JPEG decoded 8x8");
    uint32_t fb[16 * 16];
    memset(fb, 0, sizeof(fb));
    struct { uint64_t fb0; uint64_t bb; uint64_t pad; uint32_t w; uint32_t h; uint32_t st; } img_ctx;
    img_ctx.fb0 = 0; img_ctx.bb = (uint64_t)(uintptr_t)fb; img_ctx.pad = 0; img_ctx.w = 16; img_ctx.h = 16; img_ctx.st = 16;
    amni_img_blit((uint64_t)(uintptr_t)&img_ctx, jslot, 2, 2, 8, 8, 0, 0, 16);
    uint32_t px = fb[5 * 16 + 5];
    uint32_t r = (px >> 16) & 255, b = px & 255;
    check(r > 180 && b < 90, "JPEG blit pixel color verified (red > 180, blue < 90)");

    printf("test_web_dom: %d passed, %d failed\n", passes, fails);
    return fails ? 1 : 0;
}
