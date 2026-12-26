# Cross-session execution mandate

Continue on live main as the same autonomous developer. Recover repository state once, then implement concrete defects. Every logical slice is one atomic main commit: create all required blobs, one complete Git tree and one commit, then update main using expected_sha and force=false. Pending Actions do not block independent work. Never force-push, mutate the frozen backup, create development branches or PRs, publish partial multi-file changes, ask what to do next, or claim unobserved results.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Only main is authorized for development.
- Parent for the current MTD Optware runtime-revocation repair: `9fb44ea12fb6eafa1039ae53863b8dabb599be62`. The implementation, policy regression, source checker and CI filters are published together in THIS COMMIT. Fetch live main before each later write.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, recreate, delete, rename, or develop from it.
- Preserve Linux 4.4, MIPS/uClibc, GNU89 and BusyBox ash. No physical-router L4 validation is claimed.

## Active task

The previous Optware startup hardening prevented MTD/RWFS and removable-storage init.d worker creation while protected-listener firewall authorization was denied, but already-running MTD Optware hooks were not stopped on runtime revocation.

This commit wires MTD/RWFS Optware into `services_stop_protected_listeners_on_revoke()` using a nonblocking request callback. The callback records whether a worker/start request needs resuming and schedules PID 1 deferred work; it does not invoke arbitrary `/opt/etc/init.d` stop hooks and does not synchronously wait in the firewall notification path. The deferred retry path uses the existing owned private process-group stop routine, refuses restart while child/group absence is not confirmed, and only then restores a pending start request. Reauthorization is rechecked by the existing MTD start retry before a new worker is launched.

The pure policy helper `storage_optware_revoke_resume_allowed()` and C regression cases pin successful resume and fail-closed stop-error behavior. The Process source checker validates callback wiring, deferred ordering and the no-synchronous-stop boundary.

Scope boundary: this closes runtime revocation only for the tracked MTD/RWFS Optware worker. Removable-storage Optware has no equivalent retained process-group ownership after daemonized hooks start; it remains startup-gated, but runtime teardown on revoke is not implemented. Do not claim otherwise or call arbitrary user stop scripts synchronously from PID 1.

## Previous validated checkpoint

On parent `9fb44ea12fb6eafa1039ae53863b8dabb599be62`, 38 of 39 push-triggered workflows had completed successfully at the last observation. Process inventory/lifecycle run `51932523994`, AI handoff docs `51932523919`, and USB storage hotplug `51932523641` passed. XY-C1 firmware validation run `51932523678` remained in progress (Build XY-C1 job `160564555737`); no artifact or L3 result was available. Recheck that result if useful, but do not wait for it before independent development.

## Verification boundary

- L1: source review confirms the runtime firewall callback only queues revoke work; deferred retry calls the existing bounded stop routine before resetting pending state and before normal result/start processing. C policy regression and source-contract checks were added.
- Local C/Python execution: NOT RUN (no local checkout/toolchain in this session).
- Exact-head push Actions for THIS COMMIT: PENDING. Prioritize Process/Optware lifecycle and AI handoff checks; diagnose failures from exact-SHA job logs.
- No L3 firmware build or L4 hardware validation is claimed for this commit.

## Exact first action for the next GPT

Fetch live main, inspect every push-triggered Action whose `head_sha` exactly equals THIS COMMIT, and confirm Process/Optware lifecycle plus AI handoff docs pass. Fix any first-causal failure in a separate atomic commit. Then continue the remaining USB/removable-storage runtime-revocation gap using retained process ownership and bounded deferred cleanup; do not invoke arbitrary stop scripts synchronously.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, compare live main, exact-head Actions, production-source baseline, validation limits, blockers and next task. Update this file only if resumable facts materially change; do not create a no-op commit.
