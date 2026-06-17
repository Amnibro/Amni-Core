# Amni-Core native-code hardening audit (2026-06-17)

A logic audit of the native apps and buffer-handling code (verifiable by reasoning + clean boot, since
headless screenshot automation is blocked). Found and fixed 3 real bugs; verified the rest bounded.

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
The native-app and buffer-handling layer is now hardened; the bug-finding vein is largely exhausted
(the code is consistently careful). The remaining high-value functionality is architectural and best
landed in a live session with visual verification — see docs/exec_functionality_roadmap.md:
**interactive GUI** (app-as-coroutine + GetMessage yield + click routing), **fault isolation** (needs
owning the IDT, which firmware holds under Boot Services), and the **window-glass cache** (perf, visual).
