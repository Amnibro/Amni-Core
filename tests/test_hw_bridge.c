#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

extern void amni_conn_init(void);
extern void amni_conn_set_hw_peer(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint16_t port);
extern int32_t amni_conn_sync_hw(void);
extern int32_t amni_conn_hw_live(void);
extern int32_t amni_conn_bt_count(void);
extern int32_t amni_conn_bt_info(int32_t idx, uint64_t oname, int32_t cap, uint64_t orssi, uint64_t opaired);
extern int32_t amni_conn_bt_connect(int32_t idx);
extern int32_t amni_conn_audio_get(uint64_t ovol, uint64_t omute, uint64_t osink, int32_t cap);
extern int32_t amni_conn_audio_set(int32_t pct, int32_t mute_tog);
extern int32_t amni_conn_power_get(uint64_t obat, uint64_t oac, uint64_t obright, uint64_t oifaces, int32_t cap);
extern int32_t amni_conn_vpn_toggle(uint64_t peer, uint16_t port);
extern int32_t amni_conn_vpn_active(void);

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

int main(void) {
    amni_conn_init();
    CHECK(amni_conn_vpn_toggle((uint64_t)(uintptr_t)"10.17.0.1", 51820) == 1 && amni_conn_vpn_active() == 1, "PQE ML-KEM-768 VPN handshake succeeds");

    uint32_t vol = 0, mute = 0, bat = 0, ac = 0, br = 0;
    char sink[64] = {0}, ifaces[128] = {0};
    amni_conn_audio_get((uint64_t)(uintptr_t)&vol, (uint64_t)(uintptr_t)&mute, (uint64_t)(uintptr_t)sink, sizeof(sink));
    CHECK(vol <= 150 && sink[0] != 0, "Audio state initialized cleanly");
    CHECK(amni_conn_audio_set(70, 0) == 70, "Audio volume set updates state");
    CHECK(amni_conn_audio_set(70, 1) == 1 && amni_conn_audio_set(70, 1) == 0, "Audio mute toggle roundtrip");
    amni_conn_power_get((uint64_t)(uintptr_t)&bat, (uint64_t)(uintptr_t)&ac, (uint64_t)(uintptr_t)&br, (uint64_t)(uintptr_t)ifaces, sizeof(ifaces));
    CHECK(bat <= 100 && ifaces[0] != 0, "Power and NIC telemetry readable");

    const char *ps = getenv("AMNI_HW_TEST_PORT");
    if (ps && atoi(ps) > 0) {
        amni_conn_set_hw_peer(127, 0, 0, 1, (uint16_t)atoi(ps));
        CHECK(amni_conn_sync_hw() == 1 && amni_conn_hw_live() == 1, "Live HW bridge TCP sync succeeds");
        amni_conn_audio_get((uint64_t)(uintptr_t)&vol, (uint64_t)(uintptr_t)&mute, (uint64_t)(uintptr_t)sink, sizeof(sink));
        amni_conn_power_get((uint64_t)(uintptr_t)&bat, (uint64_t)(uintptr_t)&ac, (uint64_t)(uintptr_t)&br, (uint64_t)(uintptr_t)ifaces, sizeof(ifaces));
        CHECK(ifaces[0] != 0 && strcmp(ifaces, "UEFI-SNP") != 0, "Real host NICs discovered via /sys/class/net");
        int bcnt = amni_conn_bt_count();
        char bname[64] = {0}; uint32_t brssi = 0, bpair = 0;
        if (bcnt > 0) amni_conn_bt_info(0, (uint64_t)(uintptr_t)bname, sizeof(bname), (uint64_t)(uintptr_t)&brssi, (uint64_t)(uintptr_t)&bpair);
        CHECK(bcnt > 0 && bname[0] != 0, "Real Bluetooth devices synced via bluetoothctl");
        CHECK(amni_conn_bt_connect(0) == 1, "Real Bluetooth connect command dispatched");
        printf("LIVE HW SYNC: ifaces='%s' audio=%u%%(%s) bt0='%s' (cnt=%d)\n", ifaces, vol, sink, bname, bcnt);
    }

    printf("test_hw_bridge: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
