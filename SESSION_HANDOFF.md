## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active development branch is `main`.
- Source baseline for this slice: `a6f59a22826d43df57476368282f85ce764d2c72`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, do not modify.
- Startup recovery and branch/PR audit were completed once. Do not repeat completed recovery.
- No local checkout/toolchain is available. Changes use GitHub's Git data API: complete blobs, one complete tree, one commit, and a non-forced expected-SHA update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

# Cross-session execution mandate

Continue the same engineering stream across conversations. Each logical fix and regression is one atomic main commit. Before context exhaustion, preserve exact source SHA, tests, exact-SHA Actions, risks, and a concrete next action.

## Active task

- PID 1 SIGCHLD WNOHANG child reaping is limited to eight consecutive EINTR retries in signal context; exhaustion defers draining to the main loop.
- Bridge-port M2U sysfs reads use bounded EINTR-safe open/read helpers with injected retry/exhaustion/error tests.
- Synchronous `_eval()` waits use bounded exact-child wait retries while SIGCHLD is blocked; any exhausted wait restores the complete prior mask before returning EINTR.
- USB printer failed-exec cleanup previously retried `waitpid(child, ..., 0)` on EINTR forever. The reaper now uses the shared eight-retry policy; exhaustion reports EINTR rather than allowing an unrelated signal storm to monopolize the cleanup path. Its tests now cover recoverable interruptions, retry exhaustion, non-EINTR errors, invalid inputs, and real child reaping.

## Verification boundary

- Exact source SHA `a6f59a22826d43df57476368282f85ce764d2c72`: AI handoff #46225301434, Process #46225301553 and GPIO #46225301489 were queued at the last check; their completion must not be assumed.
- Prior source SHA `a411ba4eccf7f2040ee19b54f3bb99a3c5cd4d82`: AI handoff #46225162531 PASS; Process #46225162530 and GPIO #46225162529 failed on an assertion that compacted C call whitespace incorrectly. This commit corrects the expected normalized call spelling; exact a6 CI still must validate those checkers.
- Source SHA `6b651df590c8aedc2db59ddf5b1fbc9235a61add`: AI handoff #46224964526 PASS, HTTPD #46224964559 PASS, shared stdio #46224964561 PASS, process inventory #46224964574 PASS, legacy wrapper #46224964531 PASS, WAN DHCP #46224964640 PASS, DNS Forwarder #46224964488 PASS and NVRAM #46224964489 PASS. Process #46224964536 and GPIO #46224964491 failed at the stale source-contract assertions corrected in later commits; XY-C1 #46224964528 remained IN_PROGRESS at last poll.
- No local toolchain/checkout exists; local GNU89/ASan/UBSan results are not claimed. Hardware L4 is NOT VERIFIED. Do not claim firmware L3 until a single exact source SHA has Build, TRX and artifact upload all PASS.

## Exact first action for the next GPT

1. Fetch exact-head Actions for this USB reaper commit. Confirm Process lifecycle and any affected source-contract jobs pass; triage any failure by its log rather than inferring success.
2. Confirm Process/GPIO/AI exact-head outcomes for the current checker correction and check XY-C1 Build, TRX and artifact upload on a source SHA containing all four bounded-retry fixes before claiming L3.
3. Continue the userland lifecycle audit beyond PID1, bridge sysfs, synchronous `_eval()`, and USB printer failed-exec reaping. Inspect remaining direct wait/child lifecycle call sites, preserving exact child ownership and bounded EINTR semantics.
4. Work directly on `main`, one full tree and one atomic commit per task, using non-forced expected-SHA updates. Never create branches/PRs or modify the frozen backup.

Before context exhaustion, update this handoff only when facts or the next task materially change. Do not fabricate any test/CI/firmware/hardware results.
