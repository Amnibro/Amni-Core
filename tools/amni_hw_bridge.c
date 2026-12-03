#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

static volatile sig_atomic_t g_running = 1;
static void on_sig(int s) { (void)s; g_running = 0; }

static int send_all(int fd, const void *buf, size_t n) {
    const uint8_t *p = (const uint8_t *)buf;
    size_t sent = 0;
    while (sent < n) {
        ssize_t w = send(fd, p + sent, n - sent, 0);
        if (w <= 0) return -1;
        sent += (size_t)w;
    }
    return 0;
}

static int recv_line(int fd, char *buf, size_t cap) {
    size_t n = 0;
    while (n + 1 < cap) {
        char ch = 0;
        ssize_t r = recv(fd, &ch, 1, 0);
        if (r <= 0) return -1;
        if (ch == '\r') continue;
        if (ch == '\n') break;
        buf[n++] = ch;
    }
    buf[n] = '\0';
    return (int)n;
}

static int run_cmd_capture(const char *cmd, char *out, size_t cap) {
    out[0] = '\0';
    FILE *fp = popen(cmd, "r");
    if (!fp) return -1;
    size_t n = fread(out, 1, cap - 1, fp);
    out[n] = '\0';
    pclose(fp);
    return (int)n;
}

static void trim_nl(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ')) s[--n] = '\0';
}

static int read_sys_str(const char *path, char *out, size_t cap) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t n = fread(out, 1, cap - 1, f);
    fclose(f);
    out[n] = '\0';
    trim_nl(out);
    return (int)n;
}

static int is_safe_arg(const char *s) {
    if (!s || !s[0]) return 0;
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < 32 || c == '\'' || c == '"' || c == '`' || c == '$' || c == ';' || c == '&' || c == '|' || c == '\\') return 0;
    }
    return 1;
}

static void collect_ifaces(char *out, size_t cap) {
    out[0] = '\0';
    DIR *d = opendir("/sys/class/net");
    if (!d) { snprintf(out, cap, "UEFI-SNP"); return; }
    struct dirent *de;
    size_t off = 0;
    while ((de = readdir(d)) != NULL) {
        if (de->d_name[0] == '.' || strcmp(de->d_name, "lo") == 0) continue;
        char p[320], st[32] = "down";
        snprintf(p, sizeof(p), "/sys/class/net/%.64s/operstate", de->d_name);
        read_sys_str(p, st, sizeof(st));
        int up = (strcmp(st, "up") == 0 || strcmp(st, "unknown") == 0);
        if (off > 0 && off + 2 < cap) out[off++] = ' ';
        int w = snprintf(out + off, cap - off, "%.24s:%s", de->d_name, up ? "UP" : "DN");
        if (w > 0 && (size_t)w < cap - off) off += (size_t)w;
    }
    closedir(d);
    if (out[0] == '\0') snprintf(out, cap, "none");
}

static void collect_power(int *bat_pct, int *ac_on, int *bright_pct) {
    *bat_pct = 100;
    *ac_on = 1;
    *bright_pct = 100;
    DIR *d = opendir("/sys/class/power_supply");
    if (d) {
        struct dirent *de;
        while ((de = readdir(d)) != NULL) {
            if (de->d_name[0] == '.') continue;
            char p[320], val[64];
            if (strncmp(de->d_name, "BAT", 3) == 0) {
                snprintf(p, sizeof(p), "/sys/class/power_supply/%.64s/capacity", de->d_name);
                if (read_sys_str(p, val, sizeof(val)) > 0) *bat_pct = atoi(val);
                snprintf(p, sizeof(p), "/sys/class/power_supply/%.64s/status", de->d_name);
                if (read_sys_str(p, val, sizeof(val)) > 0) {
                    if (strcmp(val, "Discharging") == 0) *ac_on = 0;
                }
            }
        }
        closedir(d);
    }
    DIR *bd = opendir("/sys/class/backlight");
    if (bd) {
        struct dirent *de;
        while ((de = readdir(bd)) != NULL) {
            if (de->d_name[0] == '.') continue;
            char p1[320], p2[320], v1[32], v2[32];
            snprintf(p1, sizeof(p1), "/sys/class/backlight/%.64s/brightness", de->d_name);
            snprintf(p2, sizeof(p2), "/sys/class/backlight/%.64s/max_brightness", de->d_name);
            if (read_sys_str(p1, v1, sizeof(v1)) > 0 && read_sys_str(p2, v2, sizeof(v2)) > 0) {
                int cur = atoi(v1), mx = atoi(v2);
                if (mx > 0) *bright_pct = (cur * 100) / mx;
                break;
            }
        }
        closedir(bd);
    }
}

static void collect_audio(int *vol_pct, int *muted, char *sink, size_t cap) {
    *vol_pct = 50;
    *muted = 0;
    snprintf(sink, cap, "PipeWire");
    char buf[256];
    if (run_cmd_capture("wpctl get-volume @DEFAULT_AUDIO_SINK@ 2>/dev/null", buf, sizeof(buf)) > 0) {
        char *vp = strstr(buf, "Volume:");
        if (vp) {
            double v = strtod(vp + 7, NULL);
            int pct = (int)(v * 100.0 + 0.5);
            if (pct < 0) pct = 0;
            if (pct > 150) pct = 150;
            *vol_pct = pct;
        }
        if (strstr(buf, "MUTED") != NULL) *muted = 1;
    }
    char sbuf[160];
    if (run_cmd_capture("pactl get-default-sink 2>/dev/null", sbuf, sizeof(sbuf)) > 0) {
        trim_nl(sbuf);
        if (sbuf[0]) {
            const char *short_s = strrchr(sbuf, '.');
            snprintf(sink, cap, "%.48s", short_s ? short_s + 1 : sbuf);
        }
    }
}

static int build_sync_payload(char *out, size_t cap, int rescan) {
    size_t off = 0;
    off += (size_t)snprintf(out + off, cap - off, "OK SYNC\n");

    char ifaces[256];
    collect_ifaces(ifaces, sizeof(ifaces));
    off += (size_t)snprintf(out + off, cap - off, "IFACE|%s\n", ifaces);

    int vol = 50, muted = 0;
    char sink[64];
    collect_audio(&vol, &muted, sink, sizeof(sink));
    off += (size_t)snprintf(out + off, cap - off, "AUDIO|%d|%d|%s\n", vol, muted, sink);

    int bat = 100, ac = 1, bright = 100;
    collect_power(&bat, &ac, &bright);
    off += (size_t)snprintf(out + off, cap - off, "POWER|%d|%d|%d\n", bat, ac, bright);

    char wbuf[4096];
    const char *wcmd = rescan
        ? "nmcli -t -f IN-USE,SIGNAL,SECURITY,SSID dev wifi list --rescan yes 2>/dev/null | head -n 8"
        : "nmcli -t -f IN-USE,SIGNAL,SECURITY,SSID dev wifi list --rescan no 2>/dev/null | head -n 8";
    if (run_cmd_capture(wcmd, wbuf, sizeof(wbuf)) > 0) {
        char *line = wbuf;
        int wcnt = 0;
        while (line && *line && wcnt < 8 && off + 120 < cap) {
            char *nl = strchr(line, '\n');
            if (nl) *nl = '\0';
            char *c1 = strchr(line, ':');
            char *c2 = c1 ? strchr(c1 + 1, ':') : NULL;
            char *c3 = c2 ? strchr(c2 + 1, ':') : NULL;
            if (c1 && c2 && c3) {
                *c1 = *c2 = *c3 = '\0';
                int in_use = (line[0] == '*') ? 1 : 0;
                int sig = atoi(c1 + 1);
                int rssi = -100 + (sig / 2);
                int sec = (c2[1] != '\0' && strcmp(c2 + 1, "--") != 0) ? 2 : 0;
                const char *ssid = c3 + 1;
                if (ssid[0] != '\0') {
                    off += (size_t)snprintf(out + off, cap - off, "WIFI|%d|%d|%d|%.31s\n", in_use, rssi, sec, ssid);
                    wcnt++;
                }
            }
            line = nl ? nl + 1 : NULL;
        }
    }

    char bt_all[2048], bt_conn[1024];
    run_cmd_capture("bluetoothctl devices Connected 2>/dev/null", bt_conn, sizeof(bt_conn));
    if (run_cmd_capture("bluetoothctl devices 2>/dev/null | head -n 8", bt_all, sizeof(bt_all)) > 0) {
        char *line = bt_all;
        int bcnt = 0;
        while (line && *line && bcnt < 8 && off + 120 < cap) {
            char *nl = strchr(line, '\n');
            if (nl) *nl = '\0';
            if (strncmp(line, "Device ", 7) == 0 && strlen(line) > 25) {
                char mac[20];
                memcpy(mac, line + 7, 17);
                mac[17] = '\0';
                const char *name = line + 25;
                int conn = (strstr(bt_conn, mac) != NULL) ? 1 : 0;
                off += (size_t)snprintf(out + off, cap - off, "BT|1|%d|%s|%.31s\n", conn, mac, name);
                bcnt++;
            }
            line = nl ? nl + 1 : NULL;
        }
    }
    return (int)off;
}

static int build_sys_info(char *out, size_t cap) {
    size_t off = 0;
    off += (size_t)snprintf(out + off, cap - off, "OK SYS_INFO\n");

    char buf[512];
    int fw_on = 0;
    if (run_cmd_capture("systemctl is-active firewalld ufw nftables 2>/dev/null", buf, sizeof(buf)) > 0) {
        if (strstr(buf, "active") != NULL) fw_on = 1;
    }
    int aa_on = (access("/sys/kernel/security/apparmor", F_OK) == 0) ? 1 : 0;
    off += (size_t)snprintf(out + off, cap - off, "SEC|%d|%d\n", fw_on, aa_on);

    char gpu[128] = "AMD/Mesa Vulkan";
    if (run_cmd_capture("lspci 2>/dev/null | grep -iE 'VGA|3D|Display' | head -n 1 | sed 's/.*: //'", buf, sizeof(buf)) > 0) {
        trim_nl(buf);
        if (buf[0]) snprintf(gpu, sizeof(gpu), "%.90s", buf);
    }
    off += (size_t)snprintf(out + off, cap - off, "GPU|%s\n", gpu);

    int pr_cnt = 0;
    char pr_first[64] = "Print-to-PDF";
    if (run_cmd_capture("lpstat -p 2>/dev/null | awk '{print $2}'", buf, sizeof(buf)) > 0) {
        char *p = buf;
        while (p && *p) {
            char *nl = strchr(p, '\n');
            if (nl) *nl = '\0';
            if (*p) {
                if (pr_cnt == 0) snprintf(pr_first, sizeof(pr_first), "%.56s", p);
                pr_cnt++;
            }
            p = nl ? nl + 1 : NULL;
        }
    }
    off += (size_t)snprintf(out + off, cap - off, "PRINTER|%d|%s\n", pr_cnt, pr_first);

    int snap_cnt = 0;
    if (run_cmd_capture("snapper --no-dbus list 2>/dev/null | tail -n +3 | wc -l", buf, sizeof(buf)) > 0) {
        snap_cnt = atoi(buf);
    }
    int fp_cnt = 0;
    if (run_cmd_capture("flatpak list --app 2>/dev/null | wc -l", buf, sizeof(buf)) > 0) {
        fp_cnt = atoi(buf);
    }
    int pkg_cnt = 0;
    if (run_cmd_capture("pacman -Q 2>/dev/null | wc -l", buf, sizeof(buf)) > 0) {
        pkg_cnt = atoi(buf);
    }
    off += (size_t)snprintf(out + off, cap - off, "SYS|%d|%d|%d\n", snap_cnt, fp_cnt, pkg_cnt);
    const char *home = getenv("HOME");
    char pbuf[256];
    int has_agy = (access("/usr/bin/antigravity", X_OK) == 0);
    if (!has_agy && home) { snprintf(pbuf, sizeof(pbuf), "%s/.local/bin/agy", home); has_agy = (access(pbuf, X_OK) == 0); }
    int has_grok = (access("/opt/Grok Bot/grok-bot", X_OK) == 0);
    if (!has_grok && home) { snprintf(pbuf, sizeof(pbuf), "%s/.local/bin/grok", home); has_grok = (access(pbuf, X_OK) == 0); }
    int has_claude = (access("/usr/bin/claude-desktop", X_OK) == 0);
    if (!has_claude && home) { snprintf(pbuf, sizeof(pbuf), "%s/.local/bin/claude", home); has_claude = (access(pbuf, X_OK) == 0); }
    off += (size_t)snprintf(out + off, cap - off, "AI|%d|%d|%d\n", has_agy, has_grok, has_claude);
    return (int)off;
}

int main(int argc, char **argv) {
    int port = 1721;
    int dry_run = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) port = atoi(argv[++i]);
        if (strcmp(argv[i], "--dry-run") == 0) dry_run = 1;
    }
    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);
    signal(SIGPIPE, SIG_IGN);

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) { perror("socket"); return 1; }
    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);
    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) != 0) { perror("bind"); close(srv); return 1; }
    if (listen(srv, 8) != 0) { perror("listen"); close(srv); return 1; }
    fprintf(stderr, "AMNI_HW_BRIDGE listening on 0.0.0.0:%d (dry_run=%d)\n", port, dry_run);

    while (g_running) {
        int cfd = accept(srv, NULL, NULL);
        if (cfd < 0) {
            if (errno == EINTR) continue;
            break;
        }
        char line[512];
        if (recv_line(cfd, line, sizeof(line)) > 0) {
            if (strcmp(line, "PING") == 0) {
                const char *p = "PONG amni-hw-bridge\n";
                send_all(cfd, p, strlen(p));
            } else if (strcmp(line, "SHUTDOWN") == 0) {
                const char *b = "OK 0\n";
                send_all(cfd, b, strlen(b));
                g_running = 0;
            } else if (strcmp(line, "SYNC") == 0 || strcmp(line, "RESCAN") == 0) {
                char out[8192];
                int n = build_sync_payload(out, sizeof(out), strcmp(line, "RESCAN") == 0);
                send_all(cfd, out, (size_t)n);
            } else if (strncmp(line, "AUDIO_SET ", 10) == 0) {
                int pct = atoi(line + 10);
                if (pct < 0) pct = 0;
                if (pct > 150) pct = 150;
                if (!dry_run) {
                    char cmd[128];
                    snprintf(cmd, sizeof(cmd), "wpctl set-volume @DEFAULT_AUDIO_SINK@ %d%% >/dev/null 2>&1", pct);
                    int rc = system(cmd);
                    (void)rc;
                }
                char resp[64];
                int n = snprintf(resp, sizeof(resp), "OK AUDIO %d\n", pct);
                send_all(cfd, resp, (size_t)n);
            } else if (strcmp(line, "AUDIO_MUTE") == 0) {
                if (!dry_run) {
                    int rc = system("wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle >/dev/null 2>&1");
                    (void)rc;
                }
                const char *ok = "OK MUTE\n";
                send_all(cfd, ok, strlen(ok));
            } else if (strncmp(line, "BT_CONNECT ", 11) == 0) {
                const char *mac = line + 11;
                if (is_safe_arg(mac) && strlen(mac) == 17) {
                    if (!dry_run) {
                        char cmd[192];
                        snprintf(cmd, sizeof(cmd), "bluetoothctl trust '%s' >/dev/null 2>&1; bluetoothctl connect '%s' >/dev/null 2>&1 &", mac, mac);
                        int rc = system(cmd);
                        (void)rc;
                    }
                    const char *ok = "OK BT_CONNECT\n";
                    send_all(cfd, ok, strlen(ok));
                }
            } else if (strncmp(line, "WIFI_CONNECT ", 13) == 0) {
                char *sep = strchr(line + 13, '|');
                char ssid[128] = {0}, psk[128] = {0};
                if (sep) {
                    size_t sl = (size_t)(sep - (line + 13));
                    if (sl >= sizeof(ssid)) sl = sizeof(ssid) - 1;
                    memcpy(ssid, line + 13, sl);
                    snprintf(psk, sizeof(psk), "%.127s", sep + 1);
                } else {
                    snprintf(ssid, sizeof(ssid), "%.127s", line + 13);
                }
                if (is_safe_arg(ssid) && (!psk[0] || is_safe_arg(psk))) {
                    if (!dry_run) {
                        char cmd[384];
                        if (psk[0]) snprintf(cmd, sizeof(cmd), "nmcli dev wifi connect '%s' password '%s' >/dev/null 2>&1 &", ssid, psk);
                        else snprintf(cmd, sizeof(cmd), "nmcli dev wifi connect '%s' >/dev/null 2>&1 &", ssid);
                        int rc = system(cmd);
                        (void)rc;
                    }
                    const char *ok = "OK WIFI_CONNECT\n";
                    send_all(cfd, ok, strlen(ok));
                }
            } else if (strcmp(line, "SYS_INFO") == 0) {
                char out[2048];
                int n = build_sys_info(out, sizeof(out));
                send_all(cfd, out, (size_t)n);
            } else if (strncmp(line, "SNAPSHOT_CREATE ", 16) == 0) {
                const char *desc = line + 16;
                if (is_safe_arg(desc)) {
                    if (!dry_run) {
                        char cmd[256];
                        snprintf(cmd, sizeof(cmd), "pkexec snapper create --description '%s' >/dev/null 2>&1 &", desc);
                        int rc = system(cmd);
                        (void)rc;
                    }
                    const char *ok = "OK SNAPSHOT\n";
                    send_all(cfd, ok, strlen(ok));
                }
            } else if (strncmp(line, "APP_LAUNCH ", 11) == 0) {
                const char *app = line + 11;
                if (is_safe_arg(app)) {
                    if (!dry_run) {
                        const char *home = getenv("HOME");
                        const char *ws = "/mnt/data/ai/Platform/Amni-Core";
                        char cmd[512];
                        if (strcmp(app, "antigravity") == 0) {
                            snprintf(cmd, sizeof(cmd), "nohup /usr/bin/antigravity '%s' >/dev/null 2>&1 &", ws);
                        } else if (strcmp(app, "agy") == 0) {
                            snprintf(cmd, sizeof(cmd), "nohup konsole --workdir '%s' -e '%s/.local/bin/agy' >/dev/null 2>&1 &", ws, home ? home : "/home/anmire");
                        } else if (strcmp(app, "grokbot") == 0 || strcmp(app, "grok-bot") == 0) {
                            snprintf(cmd, sizeof(cmd), "nohup '/opt/Grok Bot/grok-bot' >/dev/null 2>&1 &");
                        } else if (strcmp(app, "grok") == 0) {
                            snprintf(cmd, sizeof(cmd), "nohup konsole --workdir '%s' -e '%s/.local/bin/grok' >/dev/null 2>&1 &", ws, home ? home : "/home/anmire");
                        } else if (strcmp(app, "claudecode") == 0 || strcmp(app, "claude") == 0) {
                            snprintf(cmd, sizeof(cmd), "nohup konsole --workdir '%s' -e '%s/.local/bin/claude' >/dev/null 2>&1 &", ws, home ? home : "/home/anmire");
                        } else if (strcmp(app, "claude-desktop") == 0) {
                            snprintf(cmd, sizeof(cmd), "nohup /usr/bin/claude-desktop >/dev/null 2>&1 &");
                        } else if (strcmp(app, "devterm") == 0 || strcmp(app, "konsole") == 0) {
                            snprintf(cmd, sizeof(cmd), "nohup konsole --workdir '%s' >/dev/null 2>&1 &", ws);
                        } else {
                            snprintf(cmd, sizeof(cmd), "nohup %s >/dev/null 2>&1 &", app);
                        }
                        int rc = system(cmd);
                        (void)rc;
                    }
                    const char *ok = "OK LAUNCH\n";
                    send_all(cfd, ok, strlen(ok));
                }
            } else if (strncmp(line, "APP_SEARCH ", 11) == 0) {
                const char *q = line + 11;
                char out[2048];
                if (is_safe_arg(q)) {
                    char cmd[256], res[1536];
                    snprintf(cmd, sizeof(cmd), "pacman -Ssq '%s' 2>/dev/null | head -n 6", q);
                    run_cmd_capture(cmd, res, sizeof(res));
                    int n = snprintf(out, sizeof(out), "OK SEARCH\n%s", res);
                    send_all(cfd, out, (size_t)n);
                }
            }
        }
        close(cfd);
    }
    close(srv);
    return 0;
}
