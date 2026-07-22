## 2026-07-21 r324 wineboot PE fill LIVE
- Force-map wineboot at 0x140; LDR link attempted then reverted (PF); still post-NLS c000007b; set_event=0.

## 2026-07-16 r323 QIP image + UD-RET0
- Past KEEP (r322); QIP ImageInformation filled; soft raise ret still SPAWN; set_event=0.

## 2026-07-16 r322 NLS private-page LIVE past KEEP
- Fixed shared-zero corruption; VBox survives NLS-KEEP into wait; residual c000007b UD; set_event=0.

