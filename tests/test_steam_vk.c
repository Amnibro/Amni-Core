#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void amni_steam_vk_init(void);
extern uint64_t amni_steam_vk_resolve(uint64_t f);
extern void amni_xinput_set_state(uint16_t btns, int16_t lx, int16_t ly);
extern void amni_vk_stats(uint64_t draws, uint64_t presents, uint64_t clears);
extern int32_t amni_steam_parse_acf(uint64_t acf);
extern int32_t amni_steam_app_count(void);
extern int32_t amni_steam_status(uint64_t out, int32_t cap);
extern int32_t amni_steam_vkinfo(uint64_t out, int32_t cap);

uint32_t gTH_accent = 0xFF3B82F6u;
uint64_t hr_gfx_sym(int32_t k) { (void)k; return (uint64_t)(uintptr_t)&gTH_accent; }
int32_t amni_hw_summary(uint64_t out, int32_t cap) {
    const char *s = "PCI:6 GPU:AMD NVMe:1 AHCI:4p xHCI:16p NIC:Realtek HDA:1";
    int n = (int)strlen(s);
    if (n >= cap) n = cap - 1;
    memcpy((void *)(uintptr_t)out, s, (size_t)n);
    ((char *)(uintptr_t)out)[n] = '\0';
    return n;
}
void amni_diag_log(int32_t l, uint64_t t, uint64_t m) { (void)l;(void)t;(void)m; }
void amni_hegfx_demo_frame(uint64_t fb, int32_t w, int32_t h, int32_t st, int32_t vx, int32_t vy, int32_t vw, int32_t vh, uint32_t tick) { (void)fb;(void)w;(void)h;(void)st;(void)vx;(void)vy;(void)vw;(void)vh;(void)tick; }
int32_t amni_net_sock_new(int32_t nb) { (void)nb; return -1; }
int32_t amni_net_sock_connect(int32_t sid, uint64_t ip, uint16_t port) { (void)sid;(void)ip;(void)port; return -1; }
int32_t amni_net_sock_send(int32_t sid, uint64_t buf, uint32_t len) { (void)sid;(void)buf;(void)len; return -1; }
int32_t amni_net_sock_recv(int32_t sid, uint64_t buf, uint32_t cap) { (void)sid;(void)buf;(void)cap; return 0; }
void amni_net_sock_close(int32_t sid) { (void)sid; }
void gfx_fill_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; }
void gfx_rect_round(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t cl, uint8_t cm) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)r;(void)cl;(void)cm; }
void gfx_str_ui(uint64_t c, int32_t x, int32_t y, uint64_t s, uint32_t fg) { (void)c;(void)x;(void)y;(void)s;(void)fg; }
void amni_heui_card(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint64_t t, uint32_t a) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)t;(void)a; }
int32_t amni_heui_pill(uint64_t c, int32_t x, int32_t y, int32_t w, int32_t h, uint64_t l, uint32_t a, int32_t act) { (void)c;(void)x;(void)y;(void)w;(void)h;(void)l;(void)a;(void)act; return 0; }
void amni_heui_toast_push(uint64_t m, int32_t k, int32_t t) { (void)m;(void)k;(void)t; }

static int has_sub(const char *h, const char *n) {
    if (!h || !n) return 0;
    for (; *h; h++) {
        const char *a = h, *b = n;
        while (*a && *b && *a == *b) { a++; b++; }
        if (!*b) return 1;
    }
    return 0;
}

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, msg) do { if (cond) g_pass++; else { fprintf(stderr, "FAIL: %s\n", msg); g_fail++; } } while (0)

int main(void) {
    amni_steam_vk_init();

    int32_t (*p_st_init)(void) = (int32_t (*)(void))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_Init");
    int32_t (*p_st_run)(void) = (int32_t (*)(void))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_IsSteamRunning");
    uint64_t (*p_st_uid)(uint64_t) = (uint64_t (*)(uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_ISteamUser_GetSteamID");
    uint64_t (*p_st_name)(uint64_t) = (uint64_t (*)(uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_ISteamFriends_GetPersonaName");
    int32_t (*p_rs_w)(uint64_t, uint64_t, uint64_t, int32_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, int32_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_ISteamRemoteStorage_FileWrite");
    int32_t (*p_rs_r)(uint64_t, uint64_t, uint64_t, int32_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, int32_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"SteamAPI_ISteamRemoteStorage_FileRead");
    CHECK(p_st_init && p_st_init() == 1 && p_st_run && p_st_run() == 1, "SteamAPI_Init + IsSteamRunning");
    CHECK(p_st_uid && p_st_uid(0) == 76561198000000017ULL, "SteamID valid");
    CHECK(p_st_name && strcmp((const char *)(uintptr_t)p_st_name(0), "Anthony") == 0, "Steam persona name");
    const char *save = "LEVEL=17;HP=100";
    char rsave[64] = {0};
    CHECK(p_rs_w && p_rs_w(0, (uint64_t)(uintptr_t)"save.dat", (uint64_t)(uintptr_t)save, (int32_t)strlen(save)) == 1, "Steam RemoteStorage FileWrite");
    CHECK(p_rs_r && p_rs_r(0, (uint64_t)(uintptr_t)"save.dat", (uint64_t)(uintptr_t)rsave, 63) == (int32_t)strlen(save) && strcmp(rsave, save) == 0, "Steam RemoteStorage FileRead roundtrip");

    int32_t (*p_vk_ver)(uint64_t) = (int32_t (*)(uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkEnumerateInstanceVersion");
    int32_t (*p_vk_ci)(uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCreateInstance");
    int32_t (*p_vk_epd)(uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkEnumeratePhysicalDevices");
    void (*p_vk_pdp)(uint64_t, uint64_t) = (void (*)(uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkGetPhysicalDeviceProperties");
    int32_t (*p_vk_cd)(uint64_t, uint64_t, uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t, uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCreateDevice");
    void (*p_vk_draw)(uint64_t, uint32_t, uint32_t, uint32_t, uint32_t) = (void (*)(uint64_t, uint32_t, uint32_t, uint32_t, uint32_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkCmdDraw");
    int32_t (*p_vk_pres)(uint64_t, uint64_t) = (int32_t (*)(uint64_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"vkQueuePresentKHR");
    uint32_t vver = 0, pcnt = 1;
    uint64_t inst = 0, pdev = 0, dev = 0;
    uint8_t props[824];
    CHECK(p_vk_ver && p_vk_ver((uint64_t)(uintptr_t)&vver) == 0 && vver == 0x00403000u, "Vulkan 1.3 instance version");
    CHECK(p_vk_ci && p_vk_ci(0, 0, (uint64_t)(uintptr_t)&inst) == 0 && inst != 0, "vkCreateInstance");
    CHECK(p_vk_epd && p_vk_epd(inst, (uint64_t)(uintptr_t)&pcnt, (uint64_t)(uintptr_t)&pdev) == 0 && pdev != 0, "vkEnumeratePhysicalDevices");
    p_vk_pdp(pdev, (uint64_t)(uintptr_t)props);
    CHECK(has_sub((const char *)(props + 20), "Amni-Core Helium Vulkan 1.3") && has_sub((const char *)(props + 20), "GPU:AMD"), "vkGetPhysicalDeviceProperties reports Helium Vulkan 1.3 + PCIe GPU");
    CHECK(p_vk_cd && p_vk_cd(pdev, 0, 0, (uint64_t)(uintptr_t)&dev) == 0 && dev != 0, "vkCreateDevice");
    p_vk_draw(0, 3, 1, 0, 0);
    p_vk_draw(0, 6, 1, 0, 0);
    CHECK(p_vk_pres && p_vk_pres(0, 0) == 0, "vkCmdDraw + vkQueuePresentKHR");
    uint64_t dr = 0, pr = 0, cl = 0;
    amni_vk_stats((uint64_t)(uintptr_t)&dr, (uint64_t)(uintptr_t)&pr, (uint64_t)(uintptr_t)&cl);
    CHECK(dr == 2 && pr == 1, "Vulkan draw and present telemetry tracked");

    uint32_t (*p_xi_get)(uint32_t, uint64_t) = (uint32_t (*)(uint32_t, uint64_t))(uintptr_t)amni_steam_vk_resolve((uint64_t)(uintptr_t)"XInputGetState");
    amni_xinput_set_state(0x1000u, 12000, -4000);
    uint8_t xst[16] = {0};
    CHECK(p_xi_get && p_xi_get(0, (uint64_t)(uintptr_t)xst) == 0 && *(uint16_t *)(xst + 4) == 0x1000u && *(int16_t *)(xst + 8) == 12000, "XInputGetState live gamepad state");

    const char *acf = "\"AppState\"\n{\n\t\"appid\"\t\t\"1493710\"\n\t\"name\"\t\t\"Proton Experimental\"\n\t\"SizeOnDisk\"\t\t\"1542470558\"\n}\n";
    CHECK(amni_steam_parse_acf((uint64_t)(uintptr_t)acf) == 0 && amni_steam_app_count() == 1, "Valve ACF manifest parser");

    char info[256] = {0};
    amni_steam_vkinfo((uint64_t)(uintptr_t)info, sizeof(info));
    CHECK(has_sub(info, "Vulkan 1.3.0") && has_sub(info, "VK_KHR_swapchain"), "vkinfo summary");

    printf("test_steam_vk: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
