## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; development branch `main`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable and untouched.
- Startup recovery and branch inventory were completed once in this session. Do not repeat recovery or re-audit completed milestones.
- QDMA TX reclaim-chain/queue-index tests and source contract pass on `722a22a2c434f823a0cd39460fb714218de01699` (Actions #46232876220); AI handoff also passed there (#46232876281).
- This session's QMI EINTR change is on `c8ae1fbe2a1819acd7c7b96b9ea7de5256763ac8`. Its first exact-head USB/QMI run exposed a defect in the injected write-test fixture; production tests before that final case passed. The first AI handoff run exposed omitted mandatory checkpoint wording, now corrected in this commit.

## Active task

- Bound the QMI status-file read/write EINTR retry loops in `trunk/user/rc/src/modem_qmi_status_file.h` to the shared policy's eight consecutive retries, resetting after positive I/O progress.
- Regression cases inject repeated EINTR into both production I/O sites, test success at the retry boundary and test retry-budget reset across short reads/writes and the overflow probe.
- The first fixture failure was test-only: the one-byte write adapter kept injecting EINTR after the final byte, leaving its artificial counter nonzero. The adapter now disables partial-write mode on its last byte. The first documentation failure was also contract-only: this handoff now restores the mandatory checkpoint section and exact required wording.
- A local sparse clone could not be created because the GitHub clone endpoint was unreachable. Exact-head Actions provide host and target evidence.

## Verification boundary

- QMI commit `c8ae1fbe2a1819acd7c7b96b9ea7de5256763ac8`: USB workflow #46233477426 failed at `modem_qmi_status_file.c:362` because the injected partial-write fixture left eight synthetic EINTRs queued after the final byte. The preceding USB/WDM/NDIS tests, QMI credential tests, atomic status-file publication test, and other earlier checks passed. This is a test-fixture failure, not a reported production-source failure.
- AI handoff workflow #46233477403 failed because the replacement handoff omitted the required mandatory-checkpoint statement/section. The checker identified that exact missing contract.
- Process inventory workflow #46233477370 passed on the same SHA. NVRAM transaction audit #46233477383 and XY-C1 firmware validation #46233477459 were in progress at last inspection.
- No local build, successful XY-C1 build/TRX/artifact for this QMI source SHA, or physical hardware/L4 result is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before context exhaustion, inspect the latest main SHA and exact-head Actions for the active slice. Incorporate any material PASS/FAIL/PENDING transition into the next action. If all checkpoint facts and the first action remain accurate, leave the handoff untouched and do not create a no-op commit.

# Cross-session execution mandate

Continue stability and security fixes across userland and kernel code. Prefer bounded production fixes with regression coverage. Each logical task is one atomic main commit: create all blobs, one complete Git tree, one commit, then a non-forced expected-SHA update. Never create development branches or PRs and never modify the frozen backup. Pending CI does not block independent work.

## Exact first action for the next GPT

1. Inspect USB/QMI workflow, AI docs, Process inventory, NVRAM audit and XY-C1 Build/TRX/artifact runs for the corrective commit from this checkpoint. Fix any actual failed step from its first causal log.
2. If the bounded QMI regression/source contract passes, move to a separate stability/security defect outside the QMI status-file I/O slice; do not wait on pending XY-C1 checks.
3. Maintain the exact-SHA boundary: XY-C1 for an earlier source SHA does not verify newer product-source changes. Hardware L4 remains unverified.

Do not fabricate commits, test results, firmware artifacts or hardware checks. Before context exhaustion, keep this checkpoint accurate; do not churn the roadmap unless a whole-repository priority or module status materially changes.
