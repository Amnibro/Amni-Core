# Task: Phase1 Backend Selector + Real Stubs
## Version: v1.3 (February 21, 2026)

## Pre-Change Safety
- [x] Create versioned backups in `backups/`
- [x] Create this continuation checklist

## Core Implementation
- [x] Add backend selector API for PCI/MMIO (`sim`/`real`)
- [x] Add real backend stubs (`pci_real.c`, `mmio_real.c`)
- [x] Keep existing sim backend fully functional
- [x] Wire `pipeline_phase1.c` to selected backend only
- [x] Support environment selection (`AMNI_BACKEND=sim|real`)

## Build + Project Wiring
- [x] Update `Makefile` to build selector + both backend modules
- [x] Ensure entrypoint and scripts still run without call-site changes

## Documentation
- [x] Update architecture map with backend abstraction and growth path
- [x] Update checklist v1.2 with v1.3 completion items
- [x] Append `changelog.md` entry for v1.3

## Validation
- [x] Run static error checks on changed files
- [x] Attempt compile/run path and capture status (blocked: `clang` not found in current shell)
