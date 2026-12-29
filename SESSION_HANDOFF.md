# Cross-session execution mandate

Continue development in one atomic main commit per logical source/test/checker slice. Before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. This runtime listener status fix is based on parent `856eec6cb08e2f8d459762c17ceb134ac3128605`; fetch the live HEAD before the next write and use the exact expected SHA.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable: never write, rename, reset, merge, prune or delete it.
- No development branches or PRs. Create all blobs, one complete tree, one commit and use non-force `update_ref` with exact `expected_sha`.
- Closed PR #1 valid CA trust-store work was ported to main in `74b66ff960457379518d13c723c44a3515e6a228`; no PR action remains.

## Active task

### Firewall startup runtime listener errno propagation

The runtime protected-listener revocation path had an inconsistency with the boot listener-group path. Stop callbacks return positive errno-style statuses (existing test callbacks return EIO/ENOENT without setting errno). The boot group helper falls back to the positive status when errno is zero, but `firewall_startup_policy_stop_protected_listeners_if_denied()` only synthesized EIO for negative statuses. It therefore returned a failure with errno cleared, and the runtime caller subsequently restored errno=0 after diagnostics.

This slice applies the same positive-status fallback to runtime revocation, adds a test that begins with stale EBUSY and verifies errno becomes EIO, and extends the source checker to require the production fallback.


VPN PPP callback error propagation.

This slice fixes stale errno leakage around `vpns_firewall_permission()`:
- `_eval()` returns a child exit status for normally exited `/bin/iptables`; a normal nonzero exit does not set parent errno. The old helper could report stale caller errno as the firewall failure cause.
- Clear errno before both `_eval()` calls. On failure, preserve an explicit `_eval()` infrastructure errno only when it matches the returned status; otherwise use EIO for ordinary nonzero child status. Restore it after logging. Invalid interface rejection now restores EINVAL.
- `ipdown_vpns_main()` captures firewall failure as its first callback errno before continuing lease and relay cleanup.
- The lease cleanup callback now uses the same return-contract normalization instead of interpreting every positive iptables exit code as errno.
- Added callback policy regression coverage and exact-source checks for both command calls, the cleanup caller and down-callback propagation.

Follow-up caller audit found that `ipup_vpns_main()` could return failure with no useful errno: failed multicast ifconfig, remote-route install, bcrelay stop/start, bridge readiness rejection and optional up-hook execution set `cleanup_failed` without consistently populating `saved_errno`. The callback now captures first route/readiness/stop errors and normalizes synchronous command failures through `vpn_server_callback_command_failure_errno()` before later cleanup/logging. A regression and exact-source order checks cover those operations.

## Verification boundary
- Exact SHA `313f7248aafddcf42f5d23d1fc2bbcd090dd4b42`: VPN server lifecycle run `52525680223` was completed at last poll (its source was subsequently identified as retaining a one-line expectation in the up-callback assertion); AI handoff run `52525680374` in_progress; process inventory run `52525680227` pending. This checker correction changes only the up-callback assertion to accept the actual multi-line first-errno call. The down-hook/relay-stop source fix is included in this SHA and remains unvalidated pending exact-head Actions.
- Exact SHA `ceac5e851e3ea6e45c0f9040c3f638d4aa3c8d67`: AI handoff documentation contract run `52525221232` success. VPN server lifecycle run `52525221280` FAILED after all GNU89/Werror/ASan/UBSan C policy binaries passed; source checker check_vpn_server_lifecycle.py expected a one-line saved_errno = vpn_server_callback_first_errno(saved_errno, errno);, but production code uses a valid multi-line call in the relay-stop failure branch. This checker-only correction matches the actual multi-line source. Process inventory run `52525221337` in_progress.
- Exact SHA `b4882718f51bdc3a3448344c1e96cebc0cd83a03`: VPN server lifecycle run `52524099423` SUCCESS. AI handoff run `52524099446` and Process lifecycle inventory run `52524099407` were in progress at last poll; these are not reported as passing. This validates the firewall errno slice only, not this VPN-up caller change.

- Parent `4e31ba09992c3e681a13ac1834a2e34e4a4d2c72` had 15/15 push workflows pass, including XY-C1 cross-build, TRX verification and artifact upload (L3 for that SHA only).
- Exact SHA `a4caba61fac86e5468335589744b2a1256e58397`: VPN server lifecycle and AI handoff both passed.
- Exact SHA `a64e731523b40984371f7239b58cafc3236f830f`: VPN server lifecycle passed.
- Exact SHA `504c0799fcd45c605c6ca12e50ddfed142133c03`: VPN server lifecycle and AI handoff both passed.
- Exact SHA `bc4f024da677ef9963a330db07704e9eff568bb7`: VPN server lifecycle and AI handoff both passed.
- Exact SHA `f40458a0b54c062acc3231295558e0eddab756a8`: AI handoff passed; VPN lifecycle failed only at the invalid-peer source-order assertion, with all prior compile/regression steps passing. Commit `6a072423cc37be1dd6218ff59c748259761d62eb` moved the EINVAL assignment/capture before the diagnostic to match that required order; its Actions must be checked.
- Earlier callback-policy regressions passed GNU89/Werror with ASan/UBSan in focused CI/local harness runs. This firewall command errno regression requires exact-head VPN CI. No full firmware image or physical-router flash/boot test (L4) is claimed.

## Exact first action for the next GPT

1. Verify the exact-head Firewall Startup stability workflow for the positive-status errno fix. Inspect and repair the first failing step if needed; do not infer success from earlier SHAs.
2. Continue the adjacent service-stop status audit only where a callback return contract is known. Preserve positive errno-style statuses as errno when the callback leaves errno unset; do not convert raw child exit codes into errno without checking their helper contract.
3. When no concrete listener lifecycle defect remains, move to a separate service startup/stop boundary with focused regression coverage.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end inspect live main, exact-head Actions, available worktree state, blockers and the first actionable next step. Update this file only when one of those facts materially changes. Do not create a no-op documentation commit for an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic main commit; blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, test, commit and inspect Actions for the exact SHA. PENDING does not block independent work.
- Run `python3 scripts/check_vpn_server_lifecycle.py` and relevant GNU89/Werror tests in CI; run locally when a full checkout is not available.
- Do not repeat startup recovery, backup audit, NVRAM lock-release work, WAN-up notification fix or WAN-down route/conntrack audit absent new evidence.
