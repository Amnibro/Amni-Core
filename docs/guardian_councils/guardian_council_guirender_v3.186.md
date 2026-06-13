# Guardian Council — v3.186.0: software 2D render (the render layer toward a GUI)

Question: the maintainer course-corrected — "the GUI is the climb, not the CLI." Advance the GUI/render path toward a real graphical window on screen. The highest-leverage general unlock (glibc dynamic linking) needs glibc binaries, but WSL's disk is broken + no Docker — unverifiable this iteration. So take the visible, verifiable render-layer rung.

## Architect
A real GUI is the client-renders-pixels / compositor-presents model: an app software-rasterizes its own pixel buffer (gradients, alpha-composited layers, shapes, text) and hands it to the compositor, which blits it to the framebuffer. We already have the WM + framebuffer + bigger 320x240 surfaces (the compositor + render target). The missing piece is a real software RASTERIZER doing the rich 2D a GUI/Blink needs — beyond our text+solid-fill windows. Do it in userspace (exactly how real GUI apps render). Vote: a userspace software-2D-render demo → present.

## Sentinel
ZERO kernel change — guirender.c renders entirely in its own buffer (gradient lerp, alpha `over()` compositing, filled discs, lines) then presents via the existing WM ioctl. boot/kernel/every probe byte-identical to v3.185. It only USES the WM present/text/title ioctls (already exercised by wmbig/wmtiled). No syscall added. Vote: YES, zero-kernel-risk, userspace render.

## Scholar
Verify host-side two ways: (1) the prog self-checks its rasterized buffer — gradient varies top-to-bottom (bgt != bgb), the alpha panel is a real blend (channel-sum > the bg beneath it AND != pure white), the header differs from the body, the avatar disc is orange (R>G>B, R>180) → `guirender-17 software-2d-render gradient+alpha-composite+shapes ok`. (2) a SCREENSHOT shows a graphical "Amni GUI" window: a gradient title bar, a gradient background, a translucent panel with the gradient visible THROUGH it (the alpha-compositing proof), a two-tone avatar disc, divider lines, text labels. Vote: rasterizer self-check + screenshot.

## Engineer
guirender.c: `lerp()` (gradient), `over(dst,src,alpha)` (Porter-Duff source-over compositing), `rectover()` (alpha-blended rect), `disc()` (filled circle). Scene: vertical bg gradient + horizontal orange header gradient + a 92/255 white panel composited over the bg + a two-tone avatar disc + divider lines; present; overlay text via efi_wm_text. Pure userspace, no .c kernel edit. Vote: one render prog.

## Pathfinder
This is the render LAYER every GUI stands on — software rasterization with alpha compositing is exactly what Blink/Chromium's software compositor and any GUI toolkit do to paint a window. With the WM (compositor) + framebuffer (output) + now a client doing real 2D rendering, Amni-Core hosts a genuine graphical GUI window in software (no GPU). Honest scope: this is OUR demo client proving the render path, not yet a real third-party GUI binary (that needs glibc dynamic linking — deferred until a glibc rootfs is reachable) — but the render model + capability are real and reusable. Vote: ship guirender-17, screenshot the graphical window.

## Verdict — UNANIMOUS
Ship `guirender-17` (software 2D render → a graphical GUI window): a userspace app software-rasterizes a gradient + alpha-composited panel + filled shapes into its own buffer and the WM compositor presents it — the real client-renders / compositor-presents model, software-only (no GPU). ZERO kernel change → byte-identical to v3.185. Verified by the rasterizer self-check + a screenshot of the "Amni GUI" graphical window (the gradient visible through the translucent panel = real compositing). Honest scope: our demo client proves the render layer; running a real third-party GUI binary awaits glibc dynamic linking (deferred — WSL/Docker unavailable to source glibc this iteration). Re-verify qwmbig/qwmsnap/qnode + qreg ALL-REG-PASS.
