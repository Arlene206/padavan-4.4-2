## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, do not modify.
- Startup recovery, handoff read and branch inventory were completed once for this session. Do not repeat completed recovery.
- The current commit repairs a real LPRng cross-build compile error discovered by XY-C1 Actions. No local full checkout or target toolchain is available; all source/test/build evidence must be attributed to the exact GitHub SHA that produced it.
- Multi-file work is committed as one complete Git tree and one commit directly to main with a non-forced expected-SHA ref update.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

# Cross-session execution mandate

Each logical source/test task is one atomic main commit, published with a non-forced expected-SHA update.

Continue the same userland stability/security stream across conversations. Prefer bounded production fixes with regression coverage; do not turn the work into repeated status audits or documentation-only churn. Complete one coherent source/test milestone per atomic main commit.

## Active task

- LPRng's shared exact-child wait wrapper, `plp_waitpid_with_retry()`, passed five arguments to `lpd_wait_exact_child_with_retry()`; the policy header declares only four (child PID, opaque status pointer, callback and context). The policy itself supplies blocking options `0` to the callback.
- Removed the extra argument from the production call in `trunk/user/LPRng/src/src/common/child.c`. Updated `scripts/check_lprng_sigchld.py` to normalize whitespace and assert the actual four-argument wrapper call.
- Existing LPRng GNU89/ASan/UBSan policy tests exercise callback forwarding with options `0`, bounded EINTR retries, status preservation, invalid inputs and ECHILD. Focused host tests passed on predecessor `aab732023fafc604e63f3bf5abf3d6306480a108`, but those tests do not compile the production translation unit; the XY-C1 cross-build exposed the arity mismatch.
- The preceding exact-main commit `c6f5e7f4632c52cfdea97aafc89f254c2aef0907` repairs the separate PPPD source checker false-positive by masking C comments and string/character literals before matching direct waitpid calls. That change has checker self-tests and needs exact-head Process workflow verification.

## Verification boundary

- XY-C1 run #46227703608 on source SHA `ede04197329f4ba82de9971a3611856290463b39` failed at Build XY-C1, `common/child.c:88`: too many arguments to `lpd_wait_exact_child_with_retry`. This is a real production compile failure, not a checker failure.
- The same erroneous LPRng call remained in main through parent SHA `c6f5e7f4632c52cfdea97aafc89f254c2aef0907`; this commit removes the extra argument. Its exact-head LPRng regression, Process inventory, AI handoff and XY-C1 Build/TRX/artifact checks must be inspected independently.
- LPRng focused workflow #46227345589 and AI handoff #46227345577 both PASS on exact SHA `aab732023fafc604e63f3bf5abf3d6306480a108`; this is host-policy/source-contract validation only, not a production MIPS compile.
- Process lifecycle run #46228405321 FAIL on `e53aac72e81d6c299860e2c8135dbfcad5bbd0a2` because a diagnostic string was mistaken for a raw syscall. Its correction is included in parent `c6f5e7f4632c52cfdea97aafc89f254c2aef0907`; exact-head Actions for that correction were not yet returned when this handoff was written.
- Earlier source slices include bounded PID1 SIGCHLD reaping, bridge M2U sysfs EINTR handling, synchronous `_eval()` exact-child waits, USB-printer failed-exec reaping, PPPD central child ownership, PPTP bounded waits, crond uncertain-completion handling, and LPRng bounded waits/complete TCP response writes.
- No local compile, current-main MIPS build, TRX artifact, or hardware behavior is claimed. L3 is not verified for this source line; physical L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head LPRng, Process inventory, AI handoff and XY-C1 Actions for this commit. The LPRng correction is not closed until Build XY-C1, Verify TRX output and artifact upload all PASS on the same exact source SHA.
2. Inspect the exact-head Process run for parent `c6f5e7f4632c52cfdea97aafc89f254c2aef0907`; fix any remaining false-positive or real source-contract failure using actual job logs.
3. Continue the repository-wide userland stability/security stream beyond the recently bounded wait/reap sites; prefer concrete fault paths and tests.
4. Continue only on `main`, one complete tree/atomic commit per logical task, with non-forced expected-SHA updates. Never create branches/PRs or alter the frozen backup.

Before context exhaustion, keep this handoff factual. Do not fabricate test results, Actions outcomes, firmware artifacts or hardware verification.
