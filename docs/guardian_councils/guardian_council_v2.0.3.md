# Guardian Council v2.0.3 — Wallet-Infra (continuation 2)

Tier: Wallet-Infra cont. 2 (ambire/enkrypt/xdefi/mew/keystone/safeheron/coinbase). Rotation cap-EQ-bitmap-cap-EQ-bitmap-cap.

## Architect
Continuing Wallet-Infra. Heavier collision pressure this tier — argent/rabby/tally/zengo/frame/fireblocks/gnosis all pre-existed. Pivoted to ambire/enkrypt/xdefi/mew/keystone/safeheron/coinbase (all clean). Approve.

## Sentinel
Glob scan: all 7 chosen base prefixes return no-files. Grep scan: no amni_<prefix>_ hits for ambr/enkw/xdwl/mwcr/kshw/shmp/cbwl. Hex pins 0xEAC7u (enkw) + 0xCEA5u (kshw) unique within tier, hex-discipline clean. Approve.

## Scholar
Shared "wallet" across xdwl/cbwl → counters rejected_wallet_xdwl vs rejected_wallet_cbwl (typed structs — no clash). Other modules use unique action nouns (smart/web3/crypto/hardware/mpc). Approve.

## Engineer
+7 srcs → 2076. +35 asserts → 12838. Compile pipeline unchanged. Approve.

## Pathfinder
Wallet-Infra yielding 3 tiers now (v2.0.1/v2.0.2/v2.0.3). Remaining: bitski/obvious/torus/uniswap_wallet/spot/magic_link etc. Can likely do one more tier before pivot. Approve.

**Verdict: 5/5 proceed.**
