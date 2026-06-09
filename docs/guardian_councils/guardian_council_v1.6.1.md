# Guardian Council v1.6.1 — Oracle-libs tier
## Proposal
7 sentinel shims: chainlink_ccip (clcp cap), pyth_lazer (pylz EQ 0x7A10u), redstone_push (rspu bitmap), api3_airnode (ap3a cap), band_protocol (bdpr EQ 0xBA10u), tellor_tributes (tltr bitmap), umbrella_feeds (umfd cap). Rotation: cap/EQ/bitmap/cap/EQ/bitmap/cap. Side-steps 4 existing variants (pyth_pull/pthp, redstone_modular/rstm, api3_dapi/ap3d, umbrella_network/umbn).
## Votes
- Architect: APPROVE — oracle domain orthogonal to prior DA tier; distinct filenames + prefixes honor extant base variants (chainlink_gw, pyth_gw, redstone_gw, api3_gw, band_gw, tellor_gw, umbrella_gw).
- Sentinel: APPROVE — typed counters; hex pins 0-9/A-F clean (0x7A10u, 0xBA10u).
- Scholar: APPROVE — CCIP/Lazer/push-feeds/Airnode/Band/Tributes/umbrella-feeds span 7 production oracle products.
- Engineer: APPROVE — fixed-size struct, zero heap, single-file .h/.c pair.
- Pathfinder: APPROVE — tier target 11403→11436 (+33); 61st consecutive tier.
## Decision
UNANIMOUS — ship v1.6.1.
