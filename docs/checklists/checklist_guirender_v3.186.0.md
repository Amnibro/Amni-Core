# Checklist — v3.186.0: software 2D render (the render layer toward a GUI)

- [x] Course-correct (the maintainer): the GUI is the climb, not the CLI -> advance the GUI/render path toward a real graphical window on screen
- [x] Investigated the #1 unlock (glibc dynamic linking): the loader HAS generic interp/AT_BASE machinery (runs musl-dynamic node), but glibc ld-linux-x86-64.so.2 + libc.so.6 + a glibc binary aren't staged AND WSL disk broken + no Docker -> can't source/verify glibc this iter -> DEFERRED (banked in memory)
- [x] Guardian council (docs/guardian_councils/guardian_council_guirender_v3.186.md) — unanimous: take the visible, verifiable render-layer rung; zero kernel risk
- [x] NO kernel edit (pure-userspace render -> WM present) -> boot/kernel/every probe byte-identical to v3.185
- [x] SHIP: guirender.c -- a software 2D rasterizer (lerp gradient + over() source-over alpha compositing + rectover alpha-rect + disc filled-circle) renders a graphical scene (vertical bg gradient + horizontal orange header gradient + 92/255 white panel composited over the bg + two-tone avatar disc + divider lines) into its own buffer, presents via the WM, overlays text via efi_wm_text. The client-renders / compositor-presents model real GUI apps use; software-only (no GPU). Marker guirender-17
- [x] qguirender.ps1 (serial) + qguirender_shot.ps1 (screenshot)
- [x] Build: build_all + fetch_node (guirender staged; kernel byte-identical to v3.185)
- [x] VERIFIED `linux /guirender`: `guirender-17 software-2d-render gradient+alpha-composite+shapes ok` + RESULT True (self-check: gradient varies, alpha panel is a real blend != bg && != white, header != body, avatar disc orange R>G>B>180)
- [x] SCREENSHOT delivered to the maintainer (build/guirender.png): the "Amni GUI" graphical window -- gradient title bar, gradient background, a TRANSLUCENT panel with the gradient visible THROUGH it (alpha-compositing proof), a two-tone avatar disc, divider lines, text labels
- [x] NO regression (NO kernel change): qwmbig + qwmsnap + qnode all True; qreg ALL-REG-PASS
- [x] full qreg ALL-REG-PASS + every probe True (wrapper exit-1 = runner cleanup; ESP untouched during qreg)
- [x] CHANGELOG + arch-map + node_plan updated
- [x] VERSION bump 3.185.0 -> 3.186.0 (OS banner stays v0.17.0)
- [x] commit (NO coauthor trailer; honest note = OUR demo client proves the render layer; running a real 3rd-party GUI binary awaits glibc dynamic linking, deferred) + pushed origin/master
- [x] memory file updated
