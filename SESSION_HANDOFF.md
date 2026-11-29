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

- Exact source SHA `c5ccdac96ec443babab83194555139ec92018b30`: WAN route #46225518658 PASS and AI handoff #46225518630 PASS. Process lifecycle #46225518653 FAIL at `scripts/check_process_lifecycle_integration.py`: its adapter lookup searched for literal backslash-plus-`n` instead of a newline in the C declaration, so it did not extract the real adapter. This commit uses an explicit newline character and then parses the function body.
- Exact source SHA `b545de347f69018ff179dbece87d8ce06c474c53`: Process inventory #46225419572 PASS, USB storage #46225419580 PASS, AI handoff #46225419613 PASS and NVRAM audit #46225419614 PASS. Process #46225419598 failed on the pre-c5 direct-wait checker, corrected in c5. USB modem #46225419594 failed on the pre-1e68 USB-printer NVRAM contract requiring the old unbounded EINTR loop, corrected in 1e68. XY-C1 #46225419616 remained IN_PROGRESS at last poll; no L3 claim is made.
- Exact source SHA `1e68eeb8d3be4ec766f39f765f88bd89b7fb4b13`: AI handoff #46225639367 and USB modem #46225639306 were QUEUED at last poll. The USB-modem run exercises the corrected printer-NVRAM contract. These results are not assumed.
- No local checkout/toolchain is available, so local GNU89/ASan/UBSan is not claimed. Later production-source commits still require one exact SHA with XY-C1 Build, TRX and artifact upload all PASS before L3; physical L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exa## Exact first action for the next GPT

1. Inspect exact-head Actions for this checker correction. Confirm the Process lifecycle source-contract step passes; poll the 1e68 USB-modem and AI runs to validate its printer checker.
2. Confirm XY-C1 Build, TRX and artifact upload on the exact production-source SHA containing the PID1, bridge-sysfs, synchronous `_eval()`, and USB-printer reaper changes before claiming L3.
3. Continue auditing userland process lifecycle beyond those fixed paths. Preserve exact-child ownership, bounded EINTR handling, mask restoration and child-reap bookkeeping.
4. Continue directly on `main`, one complete Git tree and one atomic commit per logical task, with a non-forced expected-SHA update. Never create branches/PRs or modify the frozen backup.

Before context exhaustion, keep handoff status exact and factual; do not invent local tests, Actions, firmware artifacts or hardware results.
