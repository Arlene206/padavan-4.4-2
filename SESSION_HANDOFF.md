## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`.
- Base SHA for this atomic LPRng response-send fix: `527ad0f4be3f2127909b10709d5763d19d4a1b8e`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, do not modify.
- Startup recovery and branch/PR audit were completed once; do not repeat completed recovery.
- No local checkout/toolchain is available. Source changes are committed as one complete Git tree and one atomic commit through GitHub Git Data with a non-forced expected-SHA update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

# Cross-session execution mandate

Continue the same userland stability/security stream across conversations. Each logical source fix and regression is one atomic main commit. Before context exhaustion, preserve the exact source SHA, tests, exact-head Actions state, unresolved risks and the next first action.

## Active task

- PID 1 SIGCHLD reaping is bounded to eight consecutive EINTR retries in signal context; exhaustion defers WNOHANG reaping to the main loop.
- Bridge-port M2U sysfs reads use bounded EINTR-safe open/read helpers and injected tests.
- Synchronous `_eval()` waits use bounded exact-PID wait retries; the original signal mask is restored before reporting exhaustion.
- USB printer failed-exec cleanup uses the shared bounded exact-child wait policy.
- LPRng ASUS LPT responses previously used raw `send()` and one-byte `write()` calls without handling short writes or EINTR. This slice adds a full-buffer sender that drains partial writes, retries a bounded number of consecutive EINTR results, resets its counter after forward progress, and returns errors on zero progress/hard failure. Injected tests cover partial sends, EINTR recovery/exhaustion, EPIPE and invalid input.

## Verification boundary

- Exact source SHA `527ad0f4be3f2127909b10709d5763d19d4a1b8e`: Process lifecycle #46225712361 PASS and AI handoff #46225712377 PASS. USB-printer exact checks on its predecessor 1e68: USB modem #46225639306 PASS and AI handoff #46225639367 PASS.
- The LPRng change in this commit updates production source, new policy/header tests, workflow triggers and source contract. Its exact-head LPRng and AI workflow results are pending until Actions complete; no local GNU89/ASan/UBSan compile is claimed.
- Later production commits still require a single exact source SHA with XY-C1 Build, TRX and artifact upload all PASS before L3 can be claimed. Earlier c12 firmware success is only for that older production baseline. Physical hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head LPRng SIGCHLD regression and AI handoff Actions for this commit. If the new send test or source contract fails, read the exact job log and fix the cause before continuing.
2. Confirm XY-C1 Build, TRX and artifact upload on one exact source SHA containing PID1, bridge sysfs, synchronous `_eval()`, USB-printer and LPRng response-send fixes before claiming L3.
3. Continue the userland stability/security audit beyond those completed fixes; preserve bounded work, complete I/O semantics, child ownership and privilege boundaries.
4. Continue on `main`, one complete tree and one atomic commit per logical task, with non-forced expected-SHA updates. Never create branches/PRs or alter the frozen backup.

Before context exhaustion, keep this handoff factual. Do not fabricate local tests, Actions, firmware artifacts or hardware results.
