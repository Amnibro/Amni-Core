# Guardian Council — Wine ntdll.so regression (v3.526)

## Problem
v3.525 replaced the sticky global `g_lx_ppvm` with `amni_cr3_is_ppvm()` (detect ppvm
from PDPT[1] not being a 1GB huge-page). The FIRST wine64 instance now dies at
`could not load ntdll.so`. Hypothesis: the default QEMU `qemu64` CPU lacks `pdpe1gb`,
so OVMF maps 1–2GB with 2MB pages (PDPT[1] = a present PD, NOT a huge-page) →
`amni_cr3_is_ppvm()` misdetects the ORIGINAL CR3 as ppvm → the first instance's mmaps
take the ppvm bump path → ld.so/dlopen of ntdll.so breaks.

## Proposals
- **Architect** — Replace the fragile page-table heuristic with an explicit registry:
  record each CR3 returned by `amni_new_user_cr3()` in a small array; `amni_cr3_is_ppvm()`
  = "current CR3 ∈ registry". Per-process-correct (keyed on CR3 value, not a sticky bool),
  immune to OVMF's page-size choice. Fixes BOTH v3.524's cross-contamination AND v3.525's
  misdetection. **(preferred)**
- **Sentinel** — Whatever the detection, the original/boot CR3 must NEVER read as ppvm.
  A registry guarantees that (boot CR3 is never inserted). Add a guard: registry lookup only.
- **Scholar** — Confirm via probe (MMPROBE ppvm + pdpt1) before changing logic; don't fix
  blind. The heuristic was "validated" at v3.520 by a one-off PML4 dump under possibly
  different CPU flags — not reliable.
- **Engineer** — Registry is O(n) over a handful of CR3s (≤ a few wine processes); trivial
  cost, no page-table walking per mmap (faster than the current 2 derefs + invlpg-free check).
- **Pathfinder** — Alternative: force `-cpu ...,+pdpe1gb` so OVMF uses 1GB pages. REJECTED:
  fixes the symptom only on our QEMU, leaves the heuristic fragile on real HW / other VMs.

## Verdict
Majority → **Architect's CR3 registry**. Robust, fast, fixes both prior bugs. Implement
`amni_ppvm_cr3_register(cr3)` called in `amni_new_user_cr3()`, and rewrite
`amni_cr3_is_ppvm()` to a registry membership test. Confirm root cause with the probe first.
