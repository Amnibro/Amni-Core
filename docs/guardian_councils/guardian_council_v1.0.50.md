---
tier: v1.0.50
theme: Distributed Consensus (milestone)
date: 2026-04-19
---

# Guardian Council v1.0.50 — Distributed Consensus (milestone)

## Slate (Pathfinder nomination carried forward from v1.0.49)

raft_gw, paxos_gw, pbft_gw, hotstuff_gw, tendermint_gw, honey_badger_gw, dotted_version_gw

## Prefixes (collision-checked)

- raft_gw → `rftg`
- paxos_gw → `pxsg`
- pbft_gw → `pbtg`
- hotstuff_gw → `htfg`
- tendermint_gw → `tdmg`
- honey_badger_gw → `hbdg` (distinct from honeycomb_gw `hcg`)
- dotted_version_gw → `dvrg`

Zero collisions.

## Sentinel shapes (5 cap/bitmap + 2 equality-pin = +33)

- raft_gw (rftg): term_count_cap — rejected_term
- paxos_gw (pxsg): ballot_pin — rejected_ballot (EQ)
- pbft_gw (pbtg): replica_mask — rejected_replica (bitmap)
- hotstuff_gw (htfg): view_count_cap — rejected_view
- tendermint_gw (tdmg): validator_mask — rejected_validator (bitmap)
- honey_badger_gw (hbdg): proposal_count_cap — rejected_proposal
- dotted_version_gw (dvrg): dot_pin — rejected_dot (EQ)

## Guardians

- **Architect**: Consensus protocols gate around term/view/proposal counts, replica/validator bitmaps, ballot/dot pins — clean shape mapping. Approve.
- **Sentinel**: 5 cap/bitmap + 2 EQ = canonical +33. Approve.
- **Scholar**: honey_badger_gw prefix `hbdg` is distinct from honeycomb_gw `hcg` (different module eras). Approve.
- **Engineer**: Struct/init/op pattern unchanged from prior 49 tiers. Approve.
- **Pathfinder**: v1.0.50 milestone. Next tier v1.0.51 should be **CRDT Libraries** (automerge_gw, yjs_gw, riak_crdt_gw, akka_crdt_gw, rocksdb_crdt_gw, antidote_gw, lseq_gw).

Majority: 5/5 approve. Proceed — 50th tier milestone.
