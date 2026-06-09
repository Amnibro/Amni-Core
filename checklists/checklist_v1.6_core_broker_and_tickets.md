# Task: Core Broker + Capability Tickets
## Version: v1.6 (February 21, 2026)

## Pre-Change Safety
- [x] Create versioned backups in `backups/`
- [x] Create this checklist

## Security Core
- [x] Add capability ticket interface + implementation module
- [x] Add ticket signing + verification using keyed digest pattern
- [x] Add encrypted metadata-style payload wrapping for ticket body
- [x] Add Core Broker interface + implementation module
- [x] Add broker privilege checks for sensitive operations

## Pipeline Integration
- [x] Initialize broker at phase1 startup
- [x] Issue a capability ticket for a privileged MMIO action
- [x] Verify ticket before performing privileged operation

## Build + Docs
- [x] Update Makefile with new modules
- [x] Update architecture map with broker/ticket boundaries
- [x] Append changelog entry for v1.6

## Validation
- [x] Run static error checks
- [x] Attempt compile/run and record status (blocked: `clang` not found in current shell)
