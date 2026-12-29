# Cross-session execution mandate

Continue development in one atomic main commit per logical source/test/checker slice. Before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. This VPN firewall errno slice is based on parent `9ee5eb12523274fc15ce70ac33e4945af950650f`; fetch live HEAD before the next write and use its exact SHA.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable: never write, rename, reset, merge, prune or delete it.
- No development branches or PRs. Create all blobs, one complete tree, one commit and use non-force `update_ref` with exact `expected_sha`.
- Closed PR #1 valid CA trust-store work was ported to main in `74b66ff960457379518d13c723c44a3515e6a228`; no PR action remains.

## Active task

VPN PPP callback error propagation.

This slice fixes stale errno leakage around `vpns_firewall_permission()`:
- `_eval()` returns a child exit status for normally exited `/bin/iptables`; a normal nonzero exit does not set parent errno. The old helper could report stale caller errno as the firewall failure cause.
- Clear errno before both `_eval()` calls. On failure, preserve an explicit `_eval()` infrastructure errno only when it matches the returned status; otherwise use EIO for ordinary nonzero child status. Restore it after logging. Invalid interface rejection now restores EINVAL.
- `ipdown_vpns_main()` captures firewall failure as its first callback errno before continuing lease and relay cleanup.
- The lease cleanup callback now uses the same return-contract normalization instead of interpreting every positive iptables exit code as errno.
- Added callback policy regression coverage and exact-source checks for both command calls, the cleanup caller and down-callback propagation.

## Verification boundary

- Parent `4e31ba09992c3e681a13ac1834a2e34e4a4d2c72` had 15/15 push workflows pass, including XY-C1 cross-build, TRX verification and artifact upload (L3 for that SHA only).
- Exact SHA `a4caba61fac86e5468335589744b2a1256e58397`: VPN server lifecycle and AI handoff both passed.
- Exact SHA `a64e731523b40984371f7239b58cafc3236f830f`: VPN server lifecycle passed.
- Exact SHA `504c0799fcd45c605c6ca12e50ddfed142133c03`: VPN server lifecycle and AI handoff both passed.
- Exact SHA `bc4f024da677ef9963a330db07704e9eff568bb7`: VPN server lifecycle and AI handoff both passed.
- Exact SHA `f40458a0b54c062acc3231295558e0eddab756a8`: AI handoff passed; VPN lifecycle failed only at the invalid-peer source-order assertion, with all prior compile/regression steps passing. Commit `6a072423cc37be1dd6218ff59c748259761d62eb` moved the EINVAL assignment/capture before the diagnostic to match that required order; its Actions must be checked.
- Earlier callback-policy regressions passed GNU89/Werror with ASan/UBSan in focused CI/local harness runs. This firewall command errno regression requires exact-head VPN CI. No full firmware image or physical-router flash/boot test (L4) is claimed.

## Exact first action for the next GPT

1. Verify exact-head VPN lifecycle and AI handoff Actions for this firewall errno commit. Inspect the first failing step/log; do not infer success from earlier SHAs.
2. Continue auditing `vpns_firewall_permission()` callers and adjacent VPN teardown only if a distinct concrete errno/status loss remains. Do not map positive `_eval()` child exit codes directly to errno; the shared policy maps normal command failures to EIO and preserves only matching infrastructure errno.
3. If VPN callback error handling is closed, continue to a different service lifecycle boundary with a focused source-level defect and regression.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end inspect live main, exact-head Actions, available worktree state, blockers and the first actionable next step. Update this file only when one of those facts materially changes. Do not create a no-op documentation commit for an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic main commit; blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, test, commit and inspect Actions for the exact SHA. PENDING does not block independent work.
- Run `python3 scripts/check_vpn_server_lifecycle.py` and relevant GNU89/Werror tests in CI; run locally when a full checkout is not available.
- Do not repeat startup recovery, backup audit, NVRAM lock-release work, WAN-up notification fix or WAN-down route/conntrack audit absent new evidence.
