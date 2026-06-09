# Guardian Council v1.0.57 — RL Libraries

## Tier
stable_baselines_gw, ray_rllib_gw, tianshou_gw, cleanrl_gw, acme_gw, dopamine_gw, coach_gw

## Pre-check Collisions
- acme_gw acmg → acmeg (acmg taken by activecampaign_gw v0.98.0)
- Final prefixes: sblg, rrlg, tnsg, crlg, acmeg, dpmg, cchg

## Guardian Proposals
- **Architect**: Keep tier intact, single prefix pivot.
- **Sentinel**: 5 cap/bitmap + 2 EQ for +33. Counters: rejected_episode/worker/policy/step/actor/replay/preset.
- **Scholar**: RL libs fit capacity (episodes/steps/replays) + allowlists (workers/actors) + pinning (policy handle, preset name).
- **Engineer**: Standard struct+init+verb fn.
- **Pathfinder**: Next tier v1.0.58 should be **AutoML Frameworks** (autosklearn_gw, autogluon_gw, h2o_automl_gw, tpot_gw, autokeras_gw, flaml_gw, nni_gw).

## Vote
All 5 aligned. Proceed.

## Final Sentinel Plan
- stable_baselines_gw (sblg): episode_count_cap — rejected_episode — `rollout(episodes)` — cap
- ray_rllib_gw (rrlg): worker_mask — rejected_worker — `train(worker)` — bitmap
- tianshou_gw (tnsg): policy_pin — rejected_policy — `update(policy)` — EQ
- cleanrl_gw (crlg): step_count_cap — rejected_step — `step(steps)` — cap
- acme_gw (acmeg): actor_mask — rejected_actor — `dispatch(actor)` — bitmap
- dopamine_gw (dpmg): replay_count_cap — rejected_replay — `buffer(replays)` — cap
- coach_gw (cchg): preset_pin — rejected_preset — `load(preset)` — EQ
