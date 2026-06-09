# Guardian Council v1.0.56 — GNN Libraries

## Tier
dgl_gw, pyg_gw, spektral_gw, graph_nets_gw, stellargraph_gw, jraph_gw, karateclub_gw

## Pre-check Collisions
- jraph_gw jrpg → jrph (jrpg taken by jsonrpc_gw v1.0.24)
- Final prefixes: dglg, pygg, sktg, gnsg, slgg, jrph, kccg

## Guardian Proposals
- **Architect**: Keep tier intact, single prefix pivot.
- **Sentinel**: 5 cap/bitmap + 2 EQ for +33. Counters: rejected_edge/node/layer/block/metapath/aggregator/community.
- **Scholar**: GNN libs fit capacity (edges/blocks/communities) + allowlists (layers/aggregators) + pinning (node id, metapath template).
- **Engineer**: Standard struct+init+verb fn.
- **Pathfinder**: Next tier v1.0.57 should be **RL Libraries** (stable_baselines_gw, ray_rllib_gw, tianshou_gw, cleanrl_gw, acme_gw, dopamine_gw, coach_gw).

## Vote
All 5 aligned. Proceed.

## Final Sentinel Plan
- dgl_gw (dglg): edge_count_cap — rejected_edge — `message(edges)` — cap
- pyg_gw (pygg): node_pin — rejected_node — `propagate(node)` — EQ
- spektral_gw (sktg): layer_mask — rejected_layer — `convolve(layer)` — bitmap
- graph_nets_gw (gnsg): block_count_cap — rejected_block — `step(blocks)` — cap
- stellargraph_gw (slgg): metapath_pin — rejected_metapath — `walk(metapath)` — EQ
- jraph_gw (jrph): aggregator_mask — rejected_aggregator — `pool(aggregator)` — bitmap
- karateclub_gw (kccg): community_count_cap — rejected_community — `detect(communities)` — cap
