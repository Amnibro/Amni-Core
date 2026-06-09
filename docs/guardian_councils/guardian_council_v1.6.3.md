# Guardian Council v1.6.3 — RPC-infra tier
## Proposal
7 sentinel shims: infura_gateway (ifgw cap), quicknode_stream (qnst EQ 0xC21Du), blockdaemon_rpc (bddr bitmap), chainstack_node (csnd cap), tatum_api (ttmp EQ 0x7A7Au), moralis_streams (mrst bitmap), nownodes_multichain (nwnd cap). Rotation: cap/EQ/bitmap/cap/EQ/bitmap/cap.
## Votes
- Architect: APPROVE — RPC infra layer orthogonal to indexer tier.
- Sentinel: APPROVE — typed counters; hex pins 0-9/A-F clean (0xC21Du, 0x7A7Au).
- Scholar: APPROVE — Infura/QuickNode/Blockdaemon/Chainstack/Tatum/Moralis/NOWNodes span 7 production RPC providers.
- Engineer: APPROVE — fixed-size struct, zero heap.
- Pathfinder: APPROVE — tier target 11469→11502 (+33); 63rd consecutive tier.
## Decision
UNANIMOUS — ship v1.6.3.
