# Guardian Council — Wine native r257 (VBOX path)

**Question:** How do we advance wine past partial recvmsg / get_handle_fd hang toward Steam, grok-code, Claude on real hardware?

## Architect
Per-process fd tables leave both socketpair ends in one table during SCM send. Prefer message-size-aware epoll and larger pipe pool; do not destroy peer ends.

## Sentinel
PEER auto-detach failed verification (Not a socket). Revert destructive fixes; keep diagnostics. Baseline markers: CURSE-PATCH2, PANIC=0.

## Scholar
Wine 9.17: send_client_fd=4+SCM server->client; receive_fd expects 8-byte send_fd client->server. Same msg_fd duplex. Partial 4 means send_client_fd bytes on server read path or client short-write.

## Engineer
EFI_NPIPE 128, epoll prefer only avail>=8, PEER log only. VBOX Mem=4096 (host pagefile). Port 55660.

## Pathfinder
Prove GUI with VBOX shots now (Win32 path works). Full wine is critical path for Steam; Claude/grok-code can ship CLI/native shell first.

**Majority:** keep non-destructive infrastructure fixes; diagnose dual-end ownership carefully; ship VBOX GUI proof of desktop + native Win32 while wine deepens.
