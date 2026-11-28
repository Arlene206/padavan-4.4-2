# Session Handoff

## 2026-11-29 — LAN DHCP option recovery and exact-head validation

- Repository `Arlene206/padavan-4.4-2`; develop only on `main`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; leave it untouched.
- LAN production fix: `f5f67d2dc299adb1bf532880aa0f6e8d79feb2c3` (parent `5392b2c`) makes `udhcpc_lan_bound()` preserve syntax-valid last-known-good DNS/WINS/domain when malformed non-empty DHCP renewal options arrive. Missing/valid-empty remains an explicit withdrawal; corrupted previous values are cleared.
- Checker correction `6b2c218b3e72ededbc663c75970dc97b837dfcb2` aligns the source contract with `compact()` whitespace normalization. Exact-head WAN DHCP run `#46194202250` on `6b2c218` is SUCCESS, including the GNU89 ASan/UBSan lease-policy regression and the LAN source checker.
- The AI handoff run `#46194342589` on `a532375c` FAILED because the handoff lacked the literal phrase `Before context exhaustion`. This checkpoint adds it. The previous AI check also required and now has both `The checkpoint is mandatory; a document edit is conditional.` and `one atomic main commit`.
- Process lifecycle run `#46194049649` on source SHA `f5f67d2` is SUCCESS. The earlier synchronous `_eval()`/PID1 SIGCHLD race fix is `8327215fe4fce0a1f3ed8310c4ae7e5b4c9c24d7`; checker follow-ups `05d2e7b` and `5392b2c` produced Process run `#46193887367` SUCCESS on exact `5392b2c`.
- XY-C1 firmware source run `#46194049713` is for production SHA `f5f67d2`; last checked it remained IN_PROGRESS at Build XY-C1, with TRX and artifact steps pending. The later docs/checker-only XY run `#46194202225` on `6b2c218` was SUCCESS but Build/TRX/upload were SKIPPED by path filtering; it is not L3 evidence. Do not claim L3 until the `f5f67d2` Build, TRX verification and artifact upload all pass.
- PR #1 preservation inventory is complete: its non-document implementation/test/workflow/checker paths are represented on main; the two Makefiles match and main contains subsequent hardening. It is closed/unmerged. Do not reopen its branch or port stale PR handoff/roadmap snapshots.
- No local checkout is available in this API-only session; no local compile is claimed. Physical-router DHCP/resolver behavior remains NOT VERIFIED.

## Current repository state

- The last observed live `main` SHA at this checkpoint is parent `a532375c46e0ccb86cc03f7a8553801062d81f01`; always fetch the live ref before the next write.
- Exact-head evidence that is closed: WAN callback PASS on `6b2c218`; Process lifecycle PASS on `f5f67d2`; Process inventory, HTTPD security and WAN route checks PASS on `f5f67d2`.
- Exact-head evidence still to close: AI handoff on `a532375c` after the present wording correction; XY-C1 product Build/TRX/artifact on source `f5f67d2`. Do not carry results from older SHA or from path-filtered SKIPPED steps.

## Active task

- First verify the new AI handoff run for this checkpoint commit. If it fails, inspect the precise missing contract and fix it without broad handoff churn.
- In parallel, revisit XY-C1 run `#46194049713`; if it is still pending, continue an independent source task. If it fails, inspect the failed build job logs and fix the causal source/build issue.
- After those active gates, continue the next unreviewed reliability task: RAETH DMA/RX descriptor and ring ownership. Read the roadmap's current module status and exact driver implementation before selecting a concrete defect; do not modify code based on speculation.
- Do not repeat the USB storage/hotplug, LAN optional-field, PID1 SIGCHLD, or PR #1 preservation audits unless new evidence identifies a new defect.

## Verification boundary

- L1: malformed LAN DHCP DNS/WINS/domain values retain validated last-known-good values; explicit withdrawals and corrupted-old-value fail-closed behavior are preserved.
- L2: exact WAN DHCP run `#46194202250` PASS on `6b2c218`, including the regression binary and source checker. Exact AI handoff checks before this correction failed on missing contract wording; rerun required.
- L3: NOT YET VERIFIED. Product source SHA `f5f67d2` run `#46194049713` was still building at last observation. Require Build XY-C1, Verify TRX output, and artifact upload all SUCCESS on that source SHA.
- L4: physical-router LAN DHCP renewal, resolver propagation and malformed DHCP server behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and backup refs; inspect the exact-head AI handoff run triggered by this checkpoint commit. Confirm it reaches PASS, or repair the next reported contract failure.
2. Inspect XY-C1 run `#46194049713` and its job steps/artifacts. Claim L3 only if Build, TRX and upload all succeeded for `f5f67d2`. If still pending, proceed with independent RAETH source inspection.
3. Read the RAETH row in `REFACTOR_ROADMAP.md`, then inspect the exact RX/TX descriptor ownership and cleanup path. Establish a concrete failure before coding; add a focused regression and complete an atomic main commit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending. Verify the source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

The mandatory execution rule is one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update `main` using `force:false` and the expected parent SHA. Preserve the frozen backup and executable file modes.

Before context exhaustion, finish a safe bounded source slice, publish the atomic commit, inspect Actions for that exact SHA and leave the next GPT an accurate first action. Recover once, then implement. PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting. Never fabricate tests, commits, Actions results, firmware artifacts, target builds or physical-device checks.
