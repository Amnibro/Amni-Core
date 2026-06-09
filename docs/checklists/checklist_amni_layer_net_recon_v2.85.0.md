# Checklist — Amni-Layer/Linux: networking recon + confirmed transport + net test VM v2.85.0

- [x] Guardian council (brief) -- networking is a multi-pass effort; this pass = recon + verified infra
- [x] Investigated the net pump: efi_main.c has net_send/net_recv (SNP transmit/receive) + ARP/ICMP/
      DHCP/DNS, driven by the MAIN-LOOP net poll; src/networking/{tcp,ip,...}.c is a parallel impl;
      https_client.c does HTTPS. The default qshot has NO NIC.
- [x] CONFIRMED REAL TRANSPORT (verified in-VM): ran scripts/qnet_test.ps1 -> OS `dhcp` got 10.0.2.15,
      `nslookup example.com` resolved (DNS done), `arpcache` = gateway 10.0.2.2 52:55:0a:00:02:02.
      The net stack does real DHCP/DNS/ARP over a real e1000 NIC. The target for Linux sockets is REAL.
- [x] scripts/qshot_net.ps1: net-enabled qshot (e1000 user-net) for testing the Linux personality WITH
      networking; verified `linux linuxnet` runs in it (socket() fd 3, connect -101, exit 0,
      build/linuxnet_net.png)
- [x] docs/socket_plan.md updated with confirmed findings + the precise pump path (efi_main net_send/
      net_recv + main-loop poll) -- the core challenge: a blocking Linux guest pauses the main-loop net
      poll, so connect/send/recv must pump net_recv themselves
- [x] NO kernel change this pass (recon + infra) -> BOOTX64.EFI unchanged -> suite 5399/0 +
      test_linuxabi 44/44 carry over; boot_smoke PASS
- [x] changelog + architecture-map; engineering build v2.85.0 (on-screen OS v0.17.0); USB unchanged
      (no kernel/program change)
- [ ] NEXT (socket_plan.md): expose efi_main's net_send/net_recv + a net-tick pump to efi_syscalls;
      efi_sys_connect: send ARP+SYN, pump net_recv until SYN-ACK/ESTABLISHED (timeout) -> first real
      TCP from the Linux personality (run in qshot_net.ps1) -> send/recv -> a real HTTP GET
