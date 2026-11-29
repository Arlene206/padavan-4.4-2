## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; work continues on `main`.
- Source baseline for the next atomic correction: `b545de347f69018ff179dbece87d8ce06c474c53`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable; never modify.
- Startup protocol and handoff recovery were completed once. Do not repeat the already-completed branch/PR audit.
- No local checkout/toolchain is available. Publish each logical fix with one complete Git tree, one commit and a non-forced expected-SHA ref update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

# Cross-session execution mandate

Continue the same development stream across conversations. Use one atomic main commit per logical fix/test pair. Before context exhaustion, preserve exact source SHA, tests, exact-head Actions, remaining risks and the next first action.

## Active task

Four bounded-retry slices are implemented:

- PID 1 SIGCHLD WNOHANG reaping: eight EINTR retries in signal context, with deferred main-loop draining after budget exhaustion.
- Bridge-port M2U sysfs parameter reads: shared bounded EINTR-safe open/read operations, with fault-injected regression coverage.
- Synchronous `_eval()` child waiting: bounded exact-PID wait while SIGCHLD is blocked; exhaustion restores the prior signal mask before returning EINTR.
- USB printer failed-exec cleanup: replaced an unbounded exact-child waitpid EINTR loop with the shared eight-retry policy; the regression covers retries, exhaustion, ECHILD, invalid arguments and actual child reaping.

The current source-contract correction updates two downstream audits to follow the new `_eval()` wait abstraction and the bridge sysfs I/O helpers. These checkers had still encoded the old direct syscall spellings.

## Verification boundary

- Exact source SHA `c5ccdac96ec443babab83194555139ec92018b30`: WAN route #46225518658 PASS and AI handoff #46225518630 PASS. Process lifecycle #46225518653 was IN_PROGRESS at the last poll; its updated `_eval()` policy integration checker had not yet completed.
- Exact source SHA `b545de347f69018ff179dbece87d8ce06c474c53`: Process inventory #46225419572 PASS, USB storage #46225419580 PASS and AI handoff #46225419613 PASS. Process lifecycle #46225419598 failed because its checker still asserted the removed direct `waitpid(pid, &status, 0)` call; c5 updates that checker. USB modem #46225419594 failed at `scripts/check_usb_printer_nvram.py:122` because that independent contract still demanded the former unbounded EINTR loop. This commit updates it to require the shared bounded policy and exhaustion regression.
- b545 NVRAM #46225419614 and XY-C1 firmware #46225419616 remained IN_PROGRESS at the last poll; USB modem failure above is a stale source-contract mismatch, not a demonstrated production regression. No L3 result is claimed for post-c12 production sources. Physical L4 remains NOT VERIFIED.
- c5 must be checked again by exact SHA after its Process run finishes; its checker fix for the WAN M2U path has already passed in WAN route #46225518658.
- Earlier source-SHA CI outcomes are historical and must not substitute for current exact-head validation. No local checkout/toolchain is available, so no local compile result is claimed.

## Exact first action for the next GPT

1. Inspect exact-head Actions for this checker-correction commit. Confirm Process lifecycle, WAN route and AI handoff pass. If any fail, inspect the failing assertion/log and fix the actual contract rather than weakening unrelated checks.
2. Check the queued b545 Process run #46225419598 and then the new source-contract run; ensure the USB printer retry t## Exact first action for the next GPT

1. Poll exact-head Process #46225518653 for c5 and verify the bounded `_eval()` source-contract change. Check this USB-printer contract correction's own exact-SHA Process/USB modem/AI runs; diagnose any failed assertion from logs.
2. Confirm XY-C1 Build, TRX and artifact upload on a single source SHA containing PID1, bridge sysfs, synchronous `_eval()`, and USB printer reaper fixes before claiming L3. Do not reuse the older c12 success.
3. Continue the cross-userland lifecycle audit beyond these bounded waits; preserve exact-child ownership, signal-mask restoration, bounded EINTR and reaping semantics.
4. Continue directly on `main` with one complete tree/atomic commit per task and a non-forced expected-SHA update. Do not create branches/PRs or modify the frozen backup.

Before context exhaustion, keep handoff status exact and factual; do not claim local tests, CI, firmware or hardware results without evidence.
