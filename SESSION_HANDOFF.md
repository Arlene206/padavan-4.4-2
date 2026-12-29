# Cross-session execution mandate

Continue development in one atomic main commit per logical source/test/checker slice. Before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. This checkpoint repair is based on current parent `8608915607b753e5cd08a26169f22ae566e8d87f`; fetch the live HEAD before the next write and use it as the expected SHA. The commit that updates this handoff is the new baseline; do not invent its SHA from this text.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never write, rename, reset, merge, prune or delete it.
- Do not create development branches or PRs. Build complete Git tree and one commit, then update `main` non-forcibly with exact `expected_sha`.
- Closed PR #1's valid CA trust-store work was already ported to main in `74b66ff960457379518d13c723c44a3515e6a228`; no PR inventory work remains.

## Active task

VPN server PPP callbacks.

The previous atomic source slice (`8608915607b753e5cd08a26169f22ae566e8d87f`) corrected errno loss in `ipdown_vpns_main()`:
- A checked NVRAM callback-mode snapshot can fail with `-1` and a real errno. The disconnect callback deliberately continued route, firewall, lease, optional hook, relay and lifecycle-lock cleanup, but the original code never restored that snapshot errno on its eventual failure return.
- It now clears stale errno before the snapshot, retains the first error via `vpn_server_callback_first_errno()` with EIO fallback, and restores it after independent cleanup.
- Added policy regression coverage in `trunk/user/rc/src/tests/vpn_server_callback_policy.c` and source-order assertions in `scripts/check_vpn_server_lifecycle.py`.

Exact-head validation of `8608915607b753e5cd08a26169f22ae566e8d87f` exposed two integration-checker mismatches, not C compilation/test failures:
- The VPN lifecycle job compiled and ran all preceding policy tests successfully, then failed in `scripts/check_vpn_server_lifecycle.py` because its old down-hook contract required the previous ternary final return. The production down callback now uses an explicit final failure block so it can restore errno; this correction updates the checker to assert that form while retaining the original up-hook contract.
- The AI handoff job failed because `SESSION_HANDOFF.md` lacked the required mandatory end-of-session checkpoint section and canonical headings. This checkpoint restores those required fields.
- The callback-policy unit test passed locally under GNU89, `-Wall -Wextra -Werror`, ASan and UBSan using the production policy/test sources and the matching lifecycle errno helper contract.
- A new correction commit is being created directly atop `860891...`; exact-head Actions for it must be checked before calling the integration green.

## Verification boundary

- Parent main `4e31ba09992c3e681a13ac1834a2e34e4a4d2c72` had 15/15 push-triggered workflows complete successfully, including XY-C1 cross-build, TRX verification and artifact upload (L3 evidence for that parent SHA only).
- NVRAM lock-release code is in ancestor `1f2cd86979b0c9419fe306f9746da8241145e863`. Its targeted NVRAM test steps completed successfully, but the overall NVRAM workflow was cancelled in its later broad raw-ioctl audit; do not call that workflow a pass.
- No physical-router flash/boot validation (L4) is claimed.
- The exact-head run `52519573441` for `860891...` failed only at the stale VPN source-checker expectation after all earlier unit-test steps passed. The exact-head AI handoff run `52519573268` failed the missing handoff contract section. Inspect the new SHA's corresponding runs for resolution; inspect logs if either still fails.

## Exact first action for the next GPT

After confirming the new correction SHA's `VPN server lifecycle stability regression` and `AI handoff documentation contract` Actions, continue the adjacent concrete errno audit in `ipup_vpns_main()` in `trunk/user/rc/src/vpn_server.c`:

1. The PPP lease-lock release and final VPN lifecycle-lock release both return `-1` with a saved errno on unlock/close failure. The current up callback logs those errors, sets `cleanup_failed`, continues post-connect work after lease-lock release, and ultimately returns failure without restoring the original errno. This is a confirmed remaining first-errno-loss path.
2. Reuse the callback first-errno policy where appropriate: capture each failed release immediately, preserve the earliest raw errno across later cleanup and diagnostics, and restore it at the final failure return. Keep early append/acquire failure rollback semantics unchanged.
3. Add a focused regression and source checker assertion for lease-lock release followed by later callback cleanup and for final lifecycle-lock release followed by logging. Verify positive status-returning helpers separately; do not misinterpret their command exit codes as errno.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end, inspect the live branch SHA, exact-head Actions state, uncommitted work (if a local checkout exists), current blockers and the first actionable next step. Update this handoff only when one of those facts materially changes. Do not create a no-op commit merely to repeat an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic main commit; use complete blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, run focused tests, commit, and inspect Actions for the exact commit SHA. PENDING does not block independent work.
- Run `python3 scripts/check_vpn_server_lifecycle.py` and the relevant GNU89/Werror tests in CI; run locally when a complete checkout is available.
- Do not repeat startup recovery, backup audit, NVRAM lock-release fix, WAN-up notification fix or WAN-down route/conntrack audit absent new evidence.
