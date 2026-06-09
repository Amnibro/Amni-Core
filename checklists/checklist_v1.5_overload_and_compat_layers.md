# Task: GPU Overload Guard + Compatibility Layer Scaffolding
## Version: v1.5 (February 21, 2026)

## Pre-Change Safety
- [x] Create versioned backups in `backups/`
- [x] Create this checklist

## GPU Overload Prevention
- [x] Add GPU governor interface for load/temperature/fps state decisions
- [x] Add policy states: `ACTIVE_GPU`, `IDLE_FRAMEBUFFER`, `CPU_HANDOFF`
- [x] Add simple policy function for frame-rate capping and load shedding
- [x] Wire phase1 pipeline through governor decision point

## Compatibility Layers (Windows/macOS/Linux)
- [x] Add compatibility ABI interface module
- [x] Add target profiles: Windows/macOS/Linux
- [x] Add syscall/event translation stubs and capability flags
- [x] Keep layer optional and non-breaking for current phase1 path

## Build + Docs
- [x] Update `Makefile` with new modules
- [x] Update architecture map with governor + compat strategy
- [x] Append changelog entry for v1.5

## Validation
- [x] Run static error checks
- [x] Attempt compile/run and record status (blocked: `clang` not found in current shell)
