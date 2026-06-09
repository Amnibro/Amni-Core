# Guardian Council — v1.0.85 Decentralized Social / Pub-Sub Libs

**Scope:** Ship 7 decentralized social sentinel shims: farcaster_gw, bluesky_gw, nostr_gw, mastodon_gw, activitypub_gw, deso_gw, steemit_gw. Expect 9225 → 9258 (+33) passes.

## Architect
Rotation: cap, EQ, bitmap, cap, EQ, bitmap, cap. Assign: farcaster (frcg cap cast-count), bluesky (bskg EQ pds-pin), nostr (nstg bitmap kind-mask), mastodon (mtdg cap toot-count), activitypub (acpg EQ actor-pin), deso (desg bitmap post-type-mask), steemit (stmg cap post-count).

## Sentinel
All 7 prefixes clean on first check — **zero pivots**. Hex pins: bluesky 0xB15Eu (BLUESKY hex-safe), activitypub 0xACEAu (ACTEA hex-safe). Masks default 0xFFu. Caps: frcg 20u, mtdg 32u, stmg 24u.

## Scholar
All seven are real decentralized/federated social protocols. Farcaster uses casts (Hub-posted messages). Bluesky AT Protocol has PDS (Personal Data Servers). Nostr events carry a numeric "kind" field — bitmap fits. Mastodon posts are "toots". ActivityPub has actor URIs. DeSo has native post types. Steemit uses block-posted content on Hive/Steem chains.

## Engineer
Same ceremony. 14 .h/.c pairs, 7 Makefile appends, 7 test_kernel fns + invocations.

## Pathfinder
After this, **v1.0.86 Decentralized Compute / Distributed Infra** (akash_gw, golem_gw, ankr_gw, threefold_gw, iexec_gw, flux_gw, livepeer_gw).

**Verdict: Unanimous. Ship v1.0.85.**
