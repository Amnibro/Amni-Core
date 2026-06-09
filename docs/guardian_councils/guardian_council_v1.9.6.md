# Guardian Council — v1.9.6 Social-Protocol Sentinel Tier

**Lineup (cap-EQ-bitmap-cap-EQ-bitmap-cap):**
1. farcaster_hub_gw (fchb, cap) — Farcaster hub throughput cap
2. lens_post_gw (lnpt, EQ 0x705Du) — Lens post pin
3. cyberconnect_link_gw (cbcl, bitmap) — CyberConnect link-type bitmap
4. friend_tech_key_gw (ftkt, cap) — friend.tech key supply cap
5. towns_channel_gw (twch, EQ 0xC4A9u) — Towns (XCHAT) channel pin
6. phaver_post_gw (phpt, bitmap) — Phaver post bitmap
7. paragraph_publish_gw (pgpb, cap) — Paragraph publish throughput cap

**Architect:** Bridge-Extended + Account-Abstraction both saturated. Social-Protocol has shipped bases (farcaster/lens/cyberconnect-free/friend_tech-free/nostr/bluesky/deso/mastodon/mirror) but qualifier variants open. Pivot corridors are cheap this session.
**Sentinel:** Prefix scan clean: fchb/lnpt/cbcl/ftkt/twch/phpt/pgpb all unused. Hex pins 0x705Du and 0xC4A9u distinct from all prior tiers. EQ tests will use 5-assert pattern (ok + off_high + off_low + zero + rejected) to hit +33 target.
**Scholar:** Social on-chain spans hub throughput (farcaster), post semantics (lens/phaver), graph-links (cyberconnect), bonding keys (friend.tech), channel state (towns), publish throughput (paragraph). Each shim models a distinct protocol layer.
**Engineer:** Same shim shape. Typed rejection counters: rejected_hub_fchb / rejected_post_lnpt / rejected_link_cbcl / rejected_key_ftkt / rejected_channel_twch / rejected_post_phpt / rejected_publish_pgpb. Note phpt uses "post" term like lnpt — counter suffix differs (_phpt vs _lnpt) so no collision.
**Pathfinder:** Majority GREEN. Ship.
