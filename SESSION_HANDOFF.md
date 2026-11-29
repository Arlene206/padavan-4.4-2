## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development continues directly on `main`.
- Source baseline for this atomic CI-contract repair: `a411ba4eccf7f2040ee19b54f3bb99a3c5cd4d82`.
- Frozen archive: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, never modify.
- Startup recovery and backup/PR status were completed once in this session. Do not repeat the already-completed audit.
- No local checkout/toolchain is available in this environment; changes are published as one Git tree and one commit through GitHub's Git data API with a non-forced expected-SHA update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

# Cross-session execution mandate

Continue the same userland stability development stream across GPT conversations. Each logical source fix and its regression is one atomic main commit. Before context exhaustion, preserve the exact source SHA, executed tests, exact-head Actions state, remaining risks and next first action.

## Active task

- PID 1 SIGCHLD child reaping is bounded to eight EINTR retries in signal context; exhaustion defers WNOHANG draining to the main loop.
- Bridge-port M2U sysfs parameter reads use the shared bounded EINTR open/read policy, with injected success, exhaustion and error regressions.
- Synchronous `_eval()` child waiting uses a bounded exact-PID wait policy while SIGCHLD is blocked; exhaustion returns EINTR only after the caller restores its prior signal mask.
- Exact-head 6b CI found two downstream source-contracts which still described the old direct `waitpid(pid, &status, 0)` implementation. The production policy tests and the policy integration step ran successfully; the Process source parser itself selected the adapter call instead of its definition, while the GPIO checker asserted the obsolete direct-wait string. This atomic correction updates both consumers to assert the new bounded policy and adapter.

## Verification boundary

- Exact SHA `6b651df590c8aedc2db59ddf5b1fbc9235a61add`:
  - Process lifecycle #46224964536 FAIL and GPIO lifecycle #46224964491 FAIL after reaching the bounded-wait source-contract assertions. The actual `_eval()` call is formatted with a line break immediately after the opening parenthesis; both checkers compact whitespace but expected zero spaces after `(`. The C policy test and helper assertions compile/run before this source-contract failure.
  - AI handoff #46224964526 PASS; HTTPD #46224964559 PASS; shared stdio #46224964561 PASS; process inventory #46224964574 PASS; legacy wrapper #46224964531 PASS; WAN DHCP #46224964640 PASS; DNS Forwarder #46224964488 PASS.
  - NVRAM transaction audit #46224964489 PASS. XY-C1 firmware validation #46224964528 was still IN_PROGRESS at last observation; L3 not yet claimed and physical L4 NOT VERIFIED.
- Exact SHA `a411ba4eccf7f2040ee19b54f3bb99a3c5cd4d82`: AI handoff #46225162531 PASS. Process #46225162530 and GPIO #46225162529 both failed on the same whitespace mismatch described above. This commit changes only the two contracts and handoff/log accuracy.
- Earlier commit checks are historical; they do not replace verification of the current exact source SHA.
- No local checkout/toolchain is available, so local GNU89/ASan/UBSan results are not claimed.

## Exact first action for the next GPT

1. Fetch exact-head Actions for this CI-contract## Exact first action for the next GPT

1. Fetch Actions by the exact SHA of this correction commit. Confirm Process #46225162530 and GPIO #46225162529 source-contract reruns pass, and keep AI handoff validation green.
2. Confirm XY-C1 Build, TRX and artifact upload for the exact source SHA containing PID1, bridge-sysfs and synchronous _eval() fixes before claiming L3; NVRAM passed on the 6b source SHA.
3. Continue the bounded-child-wait audit beyond the now-fixed PID1 and shared _eval() paths. Inspect direct wait operations in remaining rc and userland daemon sources; preserve exact-child ownership, bounded EINTR, signal masks and child bookkeeping.
4. Continue directly on main using one complete Git tree, one atomic commit, and a non-forced expected-SHA update. Do not create branches/PRs or modify the frozen backup.

Before context exhaustion, keep the handoff factually current and do not fabricate test, CI, firmware or hardware results.
