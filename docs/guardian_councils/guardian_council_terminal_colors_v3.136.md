# Guardian Council — v3.136.0: terminal colors (per-line color in the console)

Question: the console renders every line in one color (wm_render took a single fg and repainted all lines with it). Make each line keep its own color — the basis for ANSI-colored output / log levels / syntax highlighting.

## Architect
The PUTS/WRITE ioctls already carry an fg, but wm_render ignored per-line color: it redrew ALL lines in the last call's fg. Fix: store a per-window per-line color ring g_wtcol[8][6] alongside g_wtext; wm_pushline captures the current fg into it (and the scroll shift moves the color with the line); wm_render draws each line in g_wtcol[id][i] (and the cursor in the last line's color). Drop fg from wm_render's signature (now (id, bg)). Vote: per-line color ring.

## Sentinel
The change touches wm_pushline/wm_pushline1/wm_render + the two callers efi_wm_puts/efi_wm_write — used by EVERY console (wmterm, wmpipe, wmwrap, wmstream, wmexec, wmtwo). It must be behavior-identical for single-color content: a window written with one fg yields all lines in that fg, exactly as before. Re-verify all six console probes. Back up efi_syscalls.c (from the committed v3.135). Vote: SAFE if all console probes stay green (they did — wmterm top0=19/top1=38, wmpipe rows=6, etc. unchanged).

## Scholar
Verify by per-row color pixels: PUTS "red line" (red), "green line" (green), "blue line" (blue); count exact-color matches in each row band — assert red in row 0 > 0, green in row 1 > 0, blue in row 2 > 0. The screenshot shows the three lines in their colors with a blue cursor (matching the last line). Vote: per-row exact-color count + visual.

## Engineer
g_wtcol[8][6]; wm_pushline1(id,s,n,col) stores g_wtcol[id][ln]=col + shifts it on scroll; wm_pushline threads col; wm_render(id,bg) draws each line in its color + the cursor in the last color; efi_wm_puts/write pass fg as the line color and bg to wm_render. wmcolor.c: PUTS 3 colored lines, bandc per row+color, assert all three present -> wmcolor-17. Vote: ship.

## Pathfinder
Colors move the console from a monochrome dump toward a real terminal — log levels (red errors, green ok), prompts, eventually ANSI escape parsing of a real program's colored output. A small, visible, high-value polish on the terminal arc. Vote: ship; ANSI escape parsing is the natural follow-up.

## Verdict
UNANIMOUS: add a per-line color ring (g_wtcol) so each console line keeps the color it was written with — additive, behavior-identical for single-color content. Verify wmcolor-17 (three colored lines, per-row color readback) + a screenshot + NO regression across all six console probes + boot/node/fork/TLS/claude + qreg + suite.
