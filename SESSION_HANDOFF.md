# Cross-session execution mandate

Continue development in one atomic main commit per logical source/test/checker slice. Before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. This source slice is based directly on parent `60348cde69d5e3e0b98cb8123b68885c7a3e6cd6`; fetch the live HEAD before the next write and use it as the expected SHA. The commit that updates this handoff is the new source baseline; do not infer its SHA from this text.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never write, rename, reset, merge, prune or delete it.
- Do not create development branches or PRs. Build the complete Git tree and one commit, then update `main` non-forcibly with exact `expected_sha`.
- Closed PR #1's valid CA trust-store work was already ported to main in `74b66ff960457379518d13c723c44a3515e6a228`; no PR inventory work remains.

## Active task

VPN server PPP callback errno propagation.

The prior source fix at `8608915607b753e5cd08a26169f22ae566e8d87f` corrected errno loss in `ipdown_vpns_main()`: a checked callback-mode NVRAM snapshot failure is captured with EIO fallback and restored after route, firewall, lease, hook, relay and lifecycle-lock cleanup. It added `vpn_server_callback_first_errno()`, a policy regression and an exact-source order assertion.

This slice addresses the adjacent confirmed failure in `ipup_vpns_main()`:

- `vpn_server_lease_lock_release()` returns `-1` with its saved unlock/close errno. On the successful lease-record path, the up callback logged that error and continued multicast configuration, route installation, relay handling and the optional hook; the original errno was not retained.
- `vpn_server_lifecycle_lock_release()` also returns `-1` with errno. Its diagnostic could overwrite that errno immediately before the callback returned `-1`.
- The up callback now captures both failures through the shared first-errno selector, retains the earliest raw errno, and restores it immediately before the aggregate error return. Early append/acquire rollback paths are unchanged.
- Added a focused policy regression simulating lease-lock release failure followed by a later cleanup/lifecycle-unlock errno. Added a source-order contract requiring both lock-release captures and final restoration.
- The earlier down callback errno regression and its source checker assertion remain in place. The lifecycle checker was also corrected to accept the explicit down-callback final failure block while retaining the unchanged up-hook contract.

Both PPP callback identity gates now preserve the original validation errno when identity rejection and lifecycle-lock release fail together. For a stale callback (validation status zero), failed lock release is the only error and its errno is returned. A shared policy regression covers negative and zero validation status, real and missing errno, and both server/client source-order contracts.

The VPN client up/down callbacks also preserve authentication errno across their own log call: they capture the gate error before logging and restore it immediately before returning -1. Stale callbacks still return zero.

## Verification boundary

- Parent main `4e31ba09992c3e681a13ac1834a2e34e4a4d2c72` had 15/15 push-triggered workflows complete successfully, including XY-C1 cross-build, TRX verification and artifact upload (L3 evidence for that parent SHA only).
- Exact SHA `8608915607b753e5cd08a26169f22ae566e8d87f`: all VPN unit/regression steps preceding the lifecycle source checker passed; the job failed because the checker still expected the old down-callback ternary return. The AI handoff job failed because the handoff was missing the required checkpoint headings/section.
- Correction commit `60348cde69d5e3e0b98cb8123b68885c7a3e6cd6` passed the AI handoff documentation contract. Its VPN workflow's final state was superseded by the later source commit; do not treat that older run as validation of the connect-callback fix.
- Exact SHA `f2845d96faff8eb0476c31096d7987db0d4c1fcc`: AI handoff documentation contract passed (run `52520295923`) and Process lifecycle inventory passed (run `52520295874`). VPN server lifecycle failed (run `52520295822`) after all policy tests passed, at the down-callback route-result source assertion, which still expected the obsolete ternary return. This correction changes that assertion only; verify the new exact SHA's VPN and AI runs. Other firmware/cross-build Actions for `f2845d96...` were still in progress at the last check.
- The focused callback-policy test passed locally with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan using the production policy/test sources and the matching lifecycle errno helper contract. Rerun it after this up-callback extension. No full local firmware build or physical-router flash/boot test (L4) is claimed.

- Exact SHA `a64e731523b40984371f7239b58cafc3236f830f`: VPN server lifecycle run `52521337685` passed and HTTPD security run `52521337735` passed. This validated the route checker and callback gate source-order assertions; it did not include the subsequent VPN client authentication-log change.
- The client authentication-log fix is committed in the current slice. Its exact-head VPN lifecycle and AI handoff runs must be checked after this commit. No full firmware/device validation is claimed.

## Exact first action for the next GPT

1. Inspect exact-head Actions for this VPN client callback slice. The VPN server lifecycle workflow and the AI handoff contract must pass; inspect the first failing job step/log if either fails.
2. After validation, audit `ipdown_vpnc_main()` for first-error preservation across route-lease and hook cleanup, distinguishing positive status APIs from raw `-1`/errno helpers before changing code.
3. Do not re-audit already fixed `ipdown_vpns_main()` snapshot errno handling, `ipup_vpns_main()` lock-release errno, server/client PPP identity-gate precedence, VPN client authentication logging, NVRAM transaction lock release or WAN teardown status paths absent new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end, inspect the live branch SHA, exact-head Actions state, uncommitted work (if a local checkout exists), current blockers and the first actionable next step. Update this handoff only when one of those facts materially changes. Do not create a no-op commit merely to repeat an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic main commit; use complete blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, run focused tests, commit, and inspect Actions for the exact commit SHA. PENDING does not block independent work.
- Run `python3 scripts/check_vpn_server_lifecycle.py` and relevant GNU89/Werror tests in CI; run locally when a complete checkout is available.
- Do not repeat startup recovery, backup audit, NVRAM lock-release fix, WAN-up notification fix or WAN-down route/conntrack audit absent new evidence.
