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

- Exact source SHA `b545de347f69018ff179dbece87d8ce06c474c53`: Process inventory/lifecycle #46225419598 was QUEUED at last check; no result is claimed.
- Exact SHA `a6f59a22826d43df57476368282f85ce764d2c72`: AI handoff #46225301434 PASS and GPIO lifecycle #46225301489 PASS. Process #46225301553 FAIL because `scripts/check_process_lifecycle_integration.py` still required direct `waitpid(pid, &status, 0)` text in `_eval()`; the implementation now correctly delegates to `shutils_sync_waitpid_with_retry()`. This commit updates the checker to assert the helper, adapter, mask ordering and absence of direct unbounded waiting.
- Exact SHA `cc2749a477ff3ea79cae4459a7d525661f550554`: WAN route #46224789195 FAIL because `scripts/check_wan_vlan_setup.py` required the previous direct `open/read` calls in the M2U sysfs snapshot reader. This commit updates that contract to require the bounded shared policy. cc Process #46224789042 PASS; inventory #46224789069 PASS; NVRAM #46224789067 PASS; USB modem #46224789040 PASS. AI handoff #46224789093 failed before the checkpoint headings were corrected in subsequent commits.
- Exact SHA `6b651df590c8aedc2db59ddf5b1fbc9235a61add`: NVRAM #46224964489 PASS; AI handoff #46224964526 PASS; other independent successes recorded in prior log. XY-C1 #46224964528 was still running at last check. Process/GPIO failures from this SHA were checker spelling errors fixed in the a6 follow-up.
- Exact SHA `c12ea61b11c4ae2e8a651da3136003ddb4b6bf68`: XY-C1 validation #46224233628 completed SUCCESS. This is L3 evidence only for that older c12 source baseline, not for later sysfs, _eval or USB-printer production changes.
- No local GNU89/ASan/UBSan result is claimed. Current later production sources still need exact-SHA XY-C1 Build, TRX and artifact validation before any L3 claim. Physical L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head Actions for this checker-correction commit. Confirm Process lifecycle, WAN route and AI handoff pass. If any fail, inspect the failing assertion/log and fix the actual contract rather than weakening unrelated checks.
2. Check the queued b545 Process run #46225419598 and then the new source-contract run; ensure the USB printer retry test actually compiles and executes under GNU89/Werror/ASan/UBSan.
3. Verify XY-C1 Build, TRX and artifact upload for the exact source SHA containing all four production retry fixes. Do not infer L3 from the older c12 success.
4. Continue the cross-userland audit beyond these bounded paths, preserving exact-child ownership and bounded EINTR semantics. Continue on `main`, use atomic trees/commits and expected-SHA non-force updates, and never modify the backup branch.

Before context exhaustion, keep this handoff factual. Do not fabricate tests, Actions, firmware artifacts or hardware results.
