# Guardian Council v1.0.55 — ML Frameworks

## Tier
pytorch_gw, tensorflow_gw, jax_gw, mxnet_gw, chainer_gw, flax_gw (replaces paddle_gw), mindspore_gw

## Pre-check Collisions
- paddle_gw.h ALREADY SHIPPED (amni_padg_t, tier_mask) — replaced with flax_gw
- channels_gw.h uses amni_chng_ → chainer_gw pivoted chng→chnr
- Final prefixes: ptcg, tfwg, jaxg, mxng, chnr, flxg, msrg

## Guardian Proposals
- **Architect**: Preserve ML Frameworks tier semantics by swapping paddle for flax (JAX ecosystem NN lib). Pivot chainer prefix.
- **Sentinel**: 5 cap/bitmap + 2 EQ for +33. Counters: rejected_tensor/graph/device/context/link/op/parameter.
- **Scholar**: ML frameworks fit capacity (tensors/contexts/parameters) + allowlists (devices/ops) + pinning (graph/link handles).
- **Engineer**: Standard struct+init+verb fn. No heap.
- **Pathfinder**: Next tier v1.0.56 should be **GNN Libraries** (dgl_gw, pyg_gw, spektral_gw, graph_nets_gw, stellargraph_gw, jraph_gw, karateclub_gw).

## Vote
All 5 aligned. Proceed.

## Final Sentinel Plan
- pytorch_gw (ptcg): tensor_count_cap — rejected_tensor — `forward(tensors)` — cap
- tensorflow_gw (tfwg): graph_pin — rejected_graph — `run(graph)` — EQ
- jax_gw (jaxg): device_mask — rejected_device — `jit(device)` — bitmap
- mxnet_gw (mxng): context_count_cap — rejected_context — `bind(contexts)` — cap
- chainer_gw (chnr): link_pin — rejected_link — `chain(link)` — EQ
- flax_gw (flxg): op_mask — rejected_op — `apply(op)` — bitmap
- mindspore_gw (msrg): parameter_count_cap — rejected_parameter — `train(parameters)` — cap
