# Padavan 4.4 — Session handoff

## Repository state and branch rules

- Repository: `Arlene206/padavan-4.4-2`
- Development branch: `main` only. This atomic source/test/checker/handoff changeset is based directly on parent `4e31ba09992c3e681a13ac1834a2e34e4a4d2c72`. At the next takeover, fetch live `main` and use that exact HEAD for all expected-SHA writes; do not infer the resulting commit SHA from this text.
- Frozen archival branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is immutable: never switch to, write, rename, reset, merge, prune or delete it.
- No development branches or pull requests. Never force-push. Multi-file work must use all blobs → one complete tree → one commit → non-force `update_ref` with the exact expected parent SHA.
- PR #1 is already closed after its valid CA trust-store/bootstrap work was ported to main in the earlier `74b66ff960457379518d13c723c44a3515e6a228` change. No further PR #1 action is required.

## Current engineering checkpoint

The active source area is VPN server PPP callback lifecycle handling.

This checkpoint fixes a concrete errno-loss bug in `trunk/user/rc/src/vpn_server.c`:

- `ipdown_vpns_main()` calls `vpn_server_read_callback_mode_snapshot()`. On a checked NVRAM read failure, that helper returns `-1` with a meaningful errno (or EIO fallback).
- The down callback intentionally continues best-effort route, firewall, lease, optional hook, relay and lifecycle-lock cleanup. It marked the overall callback failed but did not restore the mode-snapshot errno before returning `-1`; a later operation or diagnostic could overwrite the original cause.
- The callback now clears stale errno before the snapshot, captures its first meaningful errno through `vpn_server_callback_first_errno()`, and restores the saved errno only on the aggregate failure return after all independent cleanup. The helper uses EIO when a failed operation supplies no errno.
- Regression coverage was added to `trunk/user/rc/src/tests/vpn_server_callback_policy.c`; the exact-source ordering contract was extended in `scripts/check_vpn_server_lifecycle.py`. The existing `.github/workflows/vpn-server-stability.yml` already includes these source, policy, test and checker paths and compiles/runs the callback test before running the lifecycle checker.
- The local focused callback-policy test passed with GNU89, `-Wall -Wextra -Werror`, AddressSanitizer and UndefinedBehaviorSanitizer. The local harness used the production policy/test sources plus the matching `rc_service_lifecycle_restore_errno()` helper contract; the full repository checker was not run locally because no complete checkout is available.

## Exact validation boundary

- Parent main SHA `4e31ba09992c3e681a13ac1834a2e34e4a4d2c72`: all 15 push-triggered Actions runs completed successfully, including Process inventory, WAN route/DHCP, Firewall Startup, HTTPD security and XY-C1 Firmware Validation. The XY-C1 job on that parent completed cross-build, TRX verification and artifact upload successfully (L3 evidence for that SHA only).
- The NVRAM lock-release implementation is in ancestor commit `1f2cd86979b0c9419fe306f9746da8241145e863`. Its NVRAM workflow was cancelled during the later broad raw-ioctl audit, but every preceding targeted NVRAM test step—including the transaction lock regression—completed successfully. Do not describe that overall workflow as PASS.
- For the new source/checker commit written with this handoff, inspect push-triggered Actions by its exact `head_sha`. The VPN server lifecycle workflow must complete successfully before this slice is called CI-validated. A PENDING workflow does not block other independent work. If it fails, inspect the first failing job step/log and repair on current main.
- No physical-router flash/boot test (L4) is claimed.

## First implementation task for the next session

After verifying the exact-head `VPN server lifecycle stability regression` run for this checkpoint, continue the adjacent callback audit in `ipup_vpns_main()` in `trunk/user/rc/src/vpn_server.c`:

1. Trace the negative status paths from route installation, lease-lock release, multicast configuration, bcrelay stop/start, optional up-hook and final lifecycle-lock release.
2. Determine which helpers can return raw `-1` with meaningful errno versus positive errno-style or wait-status results. Do not add errno capture to helpers that already normalize their result.
3. If a concrete first-errno loss remains, add a focused policy regression and a source-order checker assertion, preserving all existing cleanup and relay/lease semantics. If no reproducible path exists, move to a different service lifecycle boundary rather than repeating this callback-mode snapshot fix.

## Required validation and handoff loop

- Run the focused GNU89/Werror policy regression; run `python3 scripts/check_vpn_server_lifecycle.py` when a checkout is available.
- Commit each bounded source/test/checker slice atomically to `main`, using the exact live parent SHA and `force=false`; verify Actions for the resulting commit SHA.
- Do not repeat the completed startup recovery, backup audit, NVRAM transaction lock-release fix, WAN-up notification fix, or WAN-down route/conntrack audit absent new evidence.
- At the next handoff, update this file only if the active source baseline, exact Actions state, blocker or first next action materially changes. Keep `dev_log.md` newest-first for each coherent milestone; do not refresh the roadmap unless module priority/status changes.
