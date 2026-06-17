# Amni-Core native-code hardening audit (2026-06-17)

A logic audit of native apps, buffer handling, and especially UNTRUSTED-INPUT parsers (verifiable by
reasoning + clean boot, since headless screenshot automation is blocked). Found and fixed **10 real
bugs** (v3.327-v3.335), including two heap OUT-OF-BOUNDS WRITES. Dominant root cause across the network/
loader bugs: **a length or offset from an untrusted source (packet, cert, binary header) used to copy/
index without validating it against BOTH the input size AND the destination buffer.** The remaining
parsers were verified correctly bounded.

## Untrusted-input bugs (network / TLS / loaders)
- **v3.330 — DNS response parser OOB read**: answer-loop bounds checked before the name-skip advanced
  the offset; a crafted label could overshoot -> read past rbuf[1536].
- **v3.331 — DHCP option parser OOB read**: option data length not validated vs received packet.
- **v3.332 — TCP & UDP recv OOB read**: payload length taken from the attacker-controlled IP/UDP header
  length field instead of actual bytes received (rlen). On every packet. Clamped to rlen-headers.
- **v3.333 — X.509 SAN parser OOB read**: SAN entry length not checked to fit before copy (cert parsed
  on every HTTPS handshake).
- **v3.334 — PE loader heap OOB WRITE**: section copy validated source (file_offset+file_size<=size) but
  not dest; SizeOfRawData>VirtualSize wrote past the allocated image. Attacker-controlled bytes.
- **v3.335 — ELF loader heap OOB WRITE**: same, both 32 & 64-bit segment copies (p_filesz>p_memsz).
- AUDITED SAFE: ARP/ICMP (fixed offsets in rlen>=42 guard); ALL of tls.c (record/handshake/cert parse --
  every wire length validated vs its buffer); x509 read_len/der_field/find_cn_in_name/parse_utc;
  **Mach-O loader (already validates source + underflow + dest -- the correctly-written one)**;
  HTTP/TLS response path (bl vs fullrec, unwrap clamps to pt, out copy clamps to outcap); PE/ELF header
  + section-header + reloc bounds.

## Native-app bugs (logic / buffer)

## Bugs found & fixed
- **v3.327 — calculator divide-by-zero**: `op2=='/' && cur!=0` silently SKIPPED division by zero, so
  `5 / 0 =` displayed `5` (the dividend). Now shows "Error" and recovers. (calc_err)
- **v3.328 — Files app path buffer overflow**: `fs_navigate` clamped the copy loop to `pl+i<126` but
  wrote the NUL at the UNCLAMPED `gFsEfiPath[pl+nl]`; a deep path (pl+nl >= 128) corrupted memory past
  the 128-wchar buffer. Rewrote with a single running clamped index.
- **v3.329 — systemic terminal cmd[128] overflow (3 sites)**: the command buffer is `char cmd[128]`
  (interactive typing correctly bounds <126), but three writers assumed ~254 and could overflow by
  ~126 bytes: script-line exec (`cl<254`, also cascaded into hist[][128]), `watch <cmd>` (`i<254` +
  unclamped NUL), and clipboard paste (`avail=254-cmd_len`). All fixed to the real 126 bound; also
  defensively bounded the history-recall and tab-completion append loops.

## Audited SAFE (already correctly bounded)
- Notepad: backspace checks `gNpLen>0`; typing/newline/paste clamp to `NP_BUF_SZ-1`; find search guarded.
- Files: `fs_go_up` clamps to existing length.
- Paint: `paint_dot` clamps x,y to the canvas before writing.
- Image viewer: `img_load_ppm` rejects `w>IMG_MAX_W || h>IMG_MAX_H` before filling gImgData.
- Settings: `apply_resolution(i)` bounds `i` to `[0,gModeCount)`; GOP mode enum bounded `gModeCount<16`.
- Aliases: name copy `< ALIAS_NAME_SZ-1`, value copy `< ALIAS_CMD_SZ-1`.
- Clipboard: copy clamps `len > CLIP_SZ-1`.
- HTTP request builder (`req[640]`): bounds at each variable copy (path<300, host<360, xhdr<560,
  body<620), fixed strings fit the gaps.
- Claude chat (`turn[4608]`): q `<2000`, a `<4600`, room for the fixed labels/newlines.
- DNS query builder: bounded by the (short) domain name; number/`res_label`/base-17 formatters bounded
  by digit count.
- Task manager: `gProcs[PROC_MAX=8]`, all loops `< PROC_MAX`, index access guarded.

## Conclusion
Both the native-app/buffer layer AND the untrusted-input parser surface (network stack, TLS, X.509,
HTTP, the PE/ELF/Mach-O loaders) are now hardened. **10 real bugs fixed** (v3.327-v3.335), two of them
heap OOB writes (PE/ELF loaders). The final iteration (Mach-O loader + HTTP response path) found NO new
bug -- both were already correctly bounded -- confirming the bug-finding vein is exhausted; the remaining
parsers consistently validate untrusted lengths against both input and destination.

The remaining high-value functionality is ARCHITECTURAL and best landed in a live session with visual
verification (see docs/exec_functionality_roadmap.md): **interactive GUI** (app-as-coroutine + GetMessage
yield + click routing), **fault isolation** (needs owning the IDT, which firmware holds under Boot
Services), and the **window-glass cache** (perf, visual). Recommendation: pair on one of these next.
