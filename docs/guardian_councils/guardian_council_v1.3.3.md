## Guardian Council — v1.3.3 Wireless-DePIN / Router-Mesh Libs (2026-04-19)

### Architect
Wireless-DePIN is the direct sibling of v1.3.0's location-DePIN tier. Adopt identical 4-char prefix + fixed-size struct + rejected_ counter pattern with no shared state. Lineup: pollen_mobile / xnet / geodnet / dawn_mesh / wingbits / natix / onocoy.

### Sentinel
Counter-name distinctness check: helium already owns `rejected_hotspot`, nodle owns `rejected_bluetooth`, hivemapper owns `rejected_dashcam`. New counters must be semantically orthogonal — use `rejected_cbrs` (Pollen CBRS), `rejected_tower` (XNET), `rejected_rtk` (GEODNET RTK GNSS), `rejected_mesh` (DAWN), `rejected_aircraft` (Wingbits ADS-B), `rejected_camera` (Natix streetcam), `rejected_reference` (Onocoy GNSS ref-station). No collisions.

### Scholar
Hex pin plan: Wingbits EQ tag is `0xF107u` (flight-like hex only 0-9 A-F). XNET EQ tag is `0x7E71u` (tower-like). Both safe.

### Engineer
Shape rotation holds cap/EQ/bitmap/cap/EQ/bitmap/cap → 3×5 + 2×4 + 2×5 = 33 new passes. Target 10479 → 10512.

### Pathfinder
Prediction for v1.3.4: **bandwidth / CDN DePIN** tier — saturn, fleek, media_network, livepeer_gw, thetg, tachyon, meson. All fresh — livepeer/theta not yet shipped.

### Vote
Unanimous 5/5. Ship.
