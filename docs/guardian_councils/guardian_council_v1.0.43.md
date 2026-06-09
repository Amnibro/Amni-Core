---
version: 1.0.43
tier: Mocking Libraries
date: 2026-04-19
modules: mock_gw / sinon_gw / gomock_gw / mockito_gw / jmock_gw / easymock_gw / nsubstitute_gw
---

# Guardian Council — v1.0.43 Mocking Libraries

## Architect
Mocks support the test layer landed in v1.0.42. Mix shapes: cap (mock, sinon, jmock), bitmap (mockito, nsubstitute), equality-pin (gomock, easymock). 5 × 5 + 2 × 4 = 33.

## Sentinel
Prefix axis: mokg / snng / **gomg** / **mtog** / jmkg / esmg / nsbg. **2 prefix pivots**: `gmkg` collided with gnumake_gw → pivoted gomock_gw to `gomg`; `mktg` collided with marketo_gw → pivoted mockito_gw to `mtog`. Verified clean.

## Scholar
Mocks ride alongside frameworks — pytest-mock, sinon-for-mocha, gomock-for-gtest. The pairing is canonical.

## Engineer
Same proven pattern. 14 Writes + 3 Edits + compile. Estimated 7839 → 7872.

## Pathfinder
**v1.0.44 nomination: Property Testing** — hypothesis_gw, quickcheck_gw, fast_check_gw, proptest_gw, jqwik_gw, scalacheck_gw, fscheck_gw. Natural follow-on (units → property-based tests).

**Decision**: 5–0 ship.
