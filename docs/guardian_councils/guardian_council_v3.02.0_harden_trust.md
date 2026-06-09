# Guardian Council — v3.02.0 Harden Trust + Embed Roots + Fail-Closed Opt-In

**Task:** Embed github (USERTrust ECC) + example.com (AAA Certificate Services) roots so they verify TRUSTED; add OPT-IN fail-closed `requireTrust` mode plumbed `fetch()` -> scheme `amnisv://` -> `https_run_to` (REJECT chain-UNVERIFIED); add `apiPost` telemetry-client helper.

## Architect
Keep the policy split clean: chain verification result (`trusted`) is computed once; `require_trust` only changes whether UNVERIFIED becomes a REJECT. Encode opt-in as a distinct URL scheme (`amnisv://`) so the boundary is explicit and existing `amnis://` demos keep accept-with-warning behavior. **Approve.**

## Sentinel
Fail-closed must be unambiguous: when `require_trust && !trusted`, set `reject=1` BEFORE any data is returned. Verify with a NEGATIVE test — an un-embedded-root host + requireTrust must REJECT (open fails), not silently accept. A passing positive test alone does not prove enforcement. **Approve, demand the negative test.**

## Scholar
github tops at "USERTrust ECC Certification Authority"; example.com (SSL.com) chains up to "AAA Certificate Services". Both are in the host CA bundle — extract by CN, DER-encode, xxd -i into trust_roots[]. Confirm count = 9 and each der_len matches. **Approve.**

## Engineer
Thread the new `int require_trust` param through the full call path with zero behavior change at default 0: efi_syscalls.h fn-ptr, https_run_to, amni_net_https_req, efi_sys_open (`amnisv://`), fetch.js. Host-test pure routes still build; suite stays >=5399; boot_smoke green. **Approve.**

## Pathfinder
This is the real security milestone: opt-in fail-closed trust enforcement on a from-scratch stack. Next rungs open up — pinning, OCSP/expiry hardening, a clean `apiPost` telemetry client for Claude-on-Amni-Core. **Approve.**

## Verdict
**5/5 APPROVE.** Proceed: 9 roots embedded; requireTrust opt-in via `amnisv://`; verify github/example.com TRUSTED + positive requireTrust (postman-echo) works + negative requireTrust (un-embedded host) REJECTED.
