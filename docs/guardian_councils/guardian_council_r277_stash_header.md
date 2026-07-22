# Guardian Council r277

## Problem
r276 cleared stash on FILL (fixed 0x014c8664 poison) but unpatched wait_reply second-read then blocks (bytes already consumed). Child can hang after init_first with no open_mapping.

## Vote
**Engineer+Sentinel+Architect:** On `read(len==0x40)` clear stash (new fixed header). On FILL, stash+fill rd. Variable `read(len!=0x40)` may TAKE. Patched skip still OK (stash discarded at next header). Unpatched second-read TAKE works.
