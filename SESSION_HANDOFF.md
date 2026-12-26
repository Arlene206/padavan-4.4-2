# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Only main is authorized for development.
- Parent before this Optware authorization repair: `5d120d004b8b93ee0b3ad898d3fe2821e6ed6c95`. The source and regression-contract changes are published together in the single commit immediately following this parent; fetch live main before every subsequent write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify, recreate, delete, rename, or develop from it.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. Physical-router L4 is not verified.

## Active task

Optware custom `/opt/etc/init.d` hooks bypassed the router's existing protected-listener boot authorization. Such hooks are user-controlled and can start wildcard-bound listeners, while the built-in listener startup paths are gated by `services_protected_listener_start_status()`.

This commit adds authorization checks before both MTD/RWFS and removable-storage Optware worker creation. MTD denial preserves the pending request and uses PID 1's existing deferred retry/poll; every relaunch rechecks authorization. Removable-storage denial returns before pipe/fork creation; the existing `try_start_stor_apps()` path keeps `usb_opt_start` pending for retry. The existing Optware lifecycle lock and no-external-hook-under-storage-lock contract are unchanged.

This does NOT stop Optware services that were already running when runtime firewall authorization is revoked. The built-in `services_stop_protected_listeners_on_revoke()` does not include arbitrary Optware hooks. The next security task is a bounded asynchronous teardown design; do not call arbitrary user stop hooks synchronously from PID 1 or claim they are contained.

## Previous validated checkpoint

On parent `5d120d004b8b93ee0b3ad898d3fe2821e6ed6c95`, all 8 push-triggered Actions completed successfully:
- MiniUPnP options parser: `51930740067`
- MiniUPnP UDP datagram receive framing: `51930740144`
- AI handoff documentation: `51930740171`
- 802.1x event-loop/descriptor/RADIUS: `51930740111`
- MiniUPnP NFQUEUE SSDP framing: `51930740101`
- MiniUPnP select descriptor bounds: `51930740129`
- MiniUPnP SSDP M-SEARCH header bounds: `51930740123`
- MiniUPnP network/lease text input safety: `51930740169`

The prior LAN bridge guest-isolation gate and bridge-wait source-contract repairs are complete; do not repeat their audits without new failure evidence.

## Verification boundary

- L1: live sources show MTD start and retry check authorization before `rwfs_optware_start_worker()`; removable storage checks before pipe/fork. Source-contract assertions verify both paths and pending retry behavior.
- The existing Process lifecycle workflow already watches `common_ex.c`, `services_stor.c`, and `check_optware_lifecycle_lock.py` on push and pull request events.
- Local Python/C execution: NOT RUN (no local checkout/toolchain in this session). Exact-head Actions for THIS COMMIT are required.
- No L3 firmware build or L4 hardware validation is claimed.

## Exact first action for the next GPT

Fetch live `main` and inspect every push-triggered Actions run whose `head_sha` exactly equals THIS COMMIT. Confirm the Process/Optware regression and AI handoff documentation checks pass. Fix any first-causal failure in a separate atomic commit. After green, investigate a bounded asynchronous runtime-revocation teardown for already-running Optware hooks; avoid blocking PID 1 on user-controlled stop scripts.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, compare live main, production-source baseline, exact-head Actions, validation boundaries, blockers and next task. Update this file only if facts materially change; do not create a no-op commit.
