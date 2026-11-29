# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized branch: `main`.
- Parent main SHA for this 802.1x event-loop hardening: `781fd47760a0de67e261eaea59cd4fe65a4d62df`; production source, regression workflow, source contract, handoff and log update are THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve; do not modify.
- One-time startup/protocol recovery is complete. Continue directly from live main.

# Cross-session execution mandate

Continue one implementation stream across GPT conversations. Prefer source fixes and focused regression tests over planning. Use one complete Git tree and one atomic main commit per logical task; update main with `force:false` and `expected_sha`. Never force-push, create working branches or open PRs. Check each landed SHA's Actions. PASS continues, FAIL is diagnosed and repaired, PENDING permits independent work. Before context exhaustion, leave a precise first action and verification boundary.

## Active task

### Defer 802.1x application signal callbacks and bound select descriptors

- `eloop_handle_signal()` directly invoked user callbacks from a POSIX signal handler. The actual `SIGUSR1`/`SIGHUP` callback `Handle_usr1()` performs configuration parsing, heap allocation/free, socket initialization, station cleanup and RADIUS initialization. Those operations are not async-signal-safe and could re-enter libc allocator/state while interrupted.
- The event loop now uses `sigaction()` with a minimal handler that only sets a `volatile sig_atomic_t` pending flag. Application callbacks are snapshotted and dispatched from normal event-loop context. `pselect()` atomically restores the caller's signal mask during the wait, closing the signal-arrives-between-flag-check-and-select lost-wakeup race; signals remain blocked while application callbacks run.
- `eloop_register_read_sock()` now rejects negative descriptors, descriptors at or above `FD_SETSIZE`, and NULL handlers before storing them, preventing invalid `FD_SET` memory access and undefined select behavior.
- Added a GNU89/Werror ASan/UBSan test linked against production `eloop.c`: descriptor boundary/invalid handler cases, uncatchable/invalid signal registration, proof that a raised signal doesn't call application code until `eloop_run()`, and a forked sender signal while `pselect()` is sleeping to exercise wakeup and deferred callback processing.
- The 802.1x production caller still binds SIGUSR1/SIGHUP to `Handle_usr1()`; the new dispatch layer moves that callback out of signal context without changing its application semantics.

## Exact-head parent verification — `781fd47760a0de67e261eaea59cd4fe65a4d62df`

- 802.1x event-loop regression/source contract introduced in THIS COMMIT: pending.
- MiniUPnP NFQUEUE parser regression #46320510093 PASS; MiniUPnP UDP receive regression #46320510006 PASS; MiniUPnP select bounds #46320510120 PASS.
- MiniUPnP event-subscription #46320510046 PASS; atomic config publication #46320510024 PASS; AI handoff contract #46320509978 PASS; Process inventory #46320510285 PASS.
- NVRAM transaction audit #46320510023 PASS, including raw userland ioctl/kernel-caller audit.
- XY-C1 firmware run #46320510005 was still at `Build XY-C1` when last inspected; Verify TRX/artifact-upload had not yet completed. This is parent-source validation only; no matching-source L3 claim for this commit.
- Inventory artifact #15333349907 is lexical tracked-source inventory (10,220 entries), not AST/call-graph or compiler proof.

## Verification boundary

- New production event-loop regression: exact-head workflow pending.
- No full MIPS/uClibc XY-C1 result for this commit yet; inspect matching-source Build, Verify TRX and artifact steps separately.
- Signal deferral is host-tested only until CI finishes. Physical router 802.1x/RADIUS interoperability remains NOT VERIFIED.
- MiniUPnP optional `ENABLE_NFQUEUE` full target compile and router runtime remain NOT VERIFIED despite its parser/source-contract workflow PASS.

## Exact first action for the next GPT

1. Inspect exact-head `802.1x event-loop signal and descriptor safety`; fix any GNU89/Werror, sanitizer, fork/pselect or source-contract failure.
2. Inspect this commit's matching-source XY-C1 Build, Verify TRX and artifact-upload status; do not reuse parent #46320510005.
3. Continue another P1 userland stability/security repair while pending Actions run; preserve the frozen backup and use expected-SHA fast-forward commits.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST compare live repository state with this checkpoint: source/test/build baseline, active task, relevant exact-head Actions, validation boundary, unresolved blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update the handoff when those facts materially change; if still accurate, state that explicitly and do not create a no-op commit. This is a required accuracy check, not a requirement to edit documentation every session.
