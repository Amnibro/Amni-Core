# Guardian Council — v1.0.84 Decentralized Identity / DID Libs

**Scope:** Ship 7 DID/identity sentinel shims: ens_gw, unstoppable_gw, lens_gw, ceramic_gw, spruce_gw, veramo_gw, polygonid_gw. Expect 9192 → 9225 (+33) passes.

## Architect
Rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap. Assign: ens (ensr cap name-count), unstoppable (udng EQ chain-id), lens (lnsg bitmap profile-mask), ceramic (crmg cap stream-count), spruce (spcg EQ credential-id-pin), veramo (vrmg bitmap resolver-mask), polygonid (plig cap claim-count).

## Sentinel
Three collisions — pivots clean:
- **ens**: `ensg` taken by enas_gw (NAS framework). Pivot **ensr** (ENS Resolver).
- **unstoppable**: `unsg` taken by unsloth_gw. Pivot **udng** (Unstoppable Domain Name Gateway).
- **polygonid**: `pidg` taken by ping_identity_gw. Pivot **plig** (POLygon ID Gateway).
Hex pins: unstoppable 0xDDD5u (chain-id placeholder hex-safe), spruce 0x5FCEu (SPRUCE-ish hex-safe). Masks default 0xFFu.

## Scholar
All seven are real DID/identity systems. ENS (.eth names), Unstoppable Domains (.crypto .nft), Lens (social graph profiles), Ceramic (mutable streams), Spruce ID (verifiable credentials), Veramo (DID SDK resolvers), Polygon ID (zk claims).

## Engineer
Same ceremony. 14 .h/.c pairs, 7 Makefile appends, 7 test_kernel fns + invocations.

## Pathfinder
After this, **v1.0.85 Decentralized Social / Pub-Sub Libs** (farcaster_gw, bluesky_gw, nostr_gw, mastodon_gw, activitypub_gw, deso_gw, steemit_gw).

**Verdict: Unanimous. Ship v1.0.84.**
