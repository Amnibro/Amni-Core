# Guardian Council — v2.0.1 Wallet-Infra Sentinel Tier

**Lineup (cap-EQ-bitmap-cap-EQ-bitmap-cap):**
1. phantom_solana_gw (phsl, cap) — Phantom Solana wallet cap
2. rainbow_wallet_gw (rbwl, EQ 0xBAF0u) — Rainbow wallet pin
3. okx_web3_gw (okxw, bitmap) — OKX Web3 wallet bitmap
4. keplr_cosmos_gw (kpcs, cap) — Keplr Cosmos wallet cap
5. zerion_portfolio_gw (zrpf, EQ 0xCF01u) — Zerion portfolio pin
6. leap_cosmos_gw (lpcs, bitmap) — Leap Cosmos wallet bitmap
7. debank_cloud_gw (dbcl, cap) — DeBank wallet-index cap

**Architect:** Rollup-framework saturated (arbitrum_orbit/astria_sequencer/base_op_stack/caldera/conduit/gelato_auto/gelato_rollup/madara_orchestrate/op_stack/polygon_cdk/stackr/starknet_madara/zora_op_stack). Pivoted to Wallet-Infra — 7 distinct clients open after argent/ledger/metamask/rabby/trezor/walletconnect base-saturation.
**Sentinel:** Prefix scan clean: phsl/rbwl/okxw/kpcs/zrpf/lpcs/dbcl all unused. Hex pins 0xBAF0u and 0xCF01u unique vs prior tiers.
**Scholar:** Covers the client wallet surface — Solana-native (Phantom), EVM-UX (Rainbow), CEX-wallet (OKX), Cosmos-native (Keplr, Leap), portfolio-viewer (Zerion), wallet-index cloud (DeBank).
**Engineer:** Same shim. Typed rejection counters: rejected_solana_phsl / rejected_wallet_rbwl / rejected_web3_okxw / rejected_cosmos_kpcs / rejected_portfolio_zrpf / rejected_cosmos_lpcs / rejected_cloud_dbcl. Note kpcs/lpcs share "cosmos" term — counter suffixes differ (_kpcs vs _lpcs) so field names distinct.
**Pathfinder:** Majority GREEN. Ship.
