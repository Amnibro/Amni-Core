# Checklist — Amni-Layer/Linux: REAL network from a program + from JavaScript (MILESTONE) v2.87.0

- [x] Guardian council (brief) + backups (*.v2.87.0.bak)
- [x] efi_main.c: amni_net_tcp_fetch(ip,port,req,reqlen,out,cap) -- SYNCHRONOUS HTTP-over-TCP using the
      existing net helpers (net_send_arp/net_check_arp_reply gateway -> net_send_tcp SYN -> poll
      net_check_tcp for SYN-ACK -> ACK -> send GET (PSH) -> poll net_check_tcp + ACK data -> FIN);
      pumps with stall_ms since the main-loop net poll is paused during a blocking guest
- [x] efi_syscalls.h: ctx += tcp_fetch fn ptr; efi_main `linux` cmd sets gSyscallCtx.tcp_fetch
- [x] efi_syscalls.c: fd slot += mmaped; efi_sys_open detects "amni://IP:PORT/path" -> builds a GET ->
      tcp_fetch -> stores the response as a read-whole-"file" buffer (kind=FK_FILE, mmaped) -> read()
      serves the HTTP response; close frees via free_pages. Honest error returns (-2 ARP/-3 SYN-ACK)
- [x] programs/linuxget.c (raw-syscall open amni:// + read) + programs/jsfetch.js (std.open("amni://")
      .readAsString()); build.sh + build_all stage them
- [x] build_all OK (BOOTX64.EFI 578048 bytes); run_tests green (5399 + ALL groups); boot_smoke PASS
- [x] VERIFY LIVE (HUGE MILESTONE): host python http.server on 127.0.0.1:8099 (reachable at 10.0.2.2:8099
      via QEMU SLIRP); in scripts/qshot_net.ps1:
      - `linux linuxget` -> open() fd 3, read 1212 bytes "HTTP/1.0 200 OK ... Directory listing",
        REAL HTTP bytes received by a program on Amni-Core, exit 0 (build/linuxget_fetch.png)
      - `linux qjs -m jsfetch.js` -> JavaScript fetched 1212 bytes "HTTP/1.0 200 OK ... <!DOCTYPE HTML>",
        "JavaScript on Amni-Core made a REAL HTTP request -- ALL OK", exit 0 (build/jsfetch.png)
- [x] changelog + architecture-map + memory; engineering build v2.87.0 (on-screen OS v0.17.0)
- [x] refresh USB D: (BOOTX64 + linuxget + jsfetch.js)
- [ ] NEXT: HTTPS (route amni:// over the in-kernel TLS so a JS program fetches https:// -> POST to a
      real API -> the telemetry foundation); DNS-by-hostname in tcp_fetch; a JS fetch() helper module
