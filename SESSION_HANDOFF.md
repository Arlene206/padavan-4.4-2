# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent for SSHD checker correction: `33efe93ce4835ff64a126f3cbc89ab7ce91495fd`. The SSHD source change in `33efe93ce4835ff64a126f3cbc89ab7ce91495fd` adds a final selected-daemon postcondition and preserves startup errno across firewall reconciliation.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched/read-only. Main-only atomic commits; complete Git tree before commit; non-forced expected-parent CAS; no branches, PRs or force-push.
- AliyunDrive lifecycle #47581877655, Process inventory #47581877648 and AI docs #47581877664 PASS on `a3671de`. Aliyun firmware XY-C1 L3 for production source `9588b53` is not verified yet; run #47581713569 was still at Build when last checked. Prior XY #47580448227 on source `8dd74d1` SUCCESS, but confirm detailed Build/TRX/artifact steps before citing that older L3.

## Active task

- SSHD restart now rechecks the exact configured backend after startup; mode 0 requires both daemons absent, mode 1 Dropbear only, mode 2 OpenSSH only. It saves the primary startup/postcondition errno across subsequent firewall reconciliation.
- Exact run #47582411512 on `33efe93`: GNU89 SSHD policy regression PASS; ASan/UBSan cross-process lock regression PASS; source checker failed only because the checker found the earlier variable declaration `firewall_refresh_needed = 0` rather than the actual firewall refresh assignment when checking source order. This checkpoint narrows that matcher to the actual assignment; no C/test logic changes.

## Exact-head verification

- AI handoff #47582411247 PASS on `33efe93`; exact SSHD source-check rerun required. Process inventory #47582411591 and XY-C1 #47582411534 were queued at last poll.
- Inspect all exact-head SSHD steps after checker fix. If failures remain, use job logs and repair.
- L3 requires Build, TRX verification and artifact upload PASS on one identical production-source SHA. Physical-router L4 remains NOT VERIFIED.

## Verification boundary

SSHD host policy and process-lock checks are L2. Do not claim firmware L3 until Build/TRX/artifact all pass on one source SHA. Host tests never establish physical-device L4.

## Exact first action for the next GPT

1. Fetch live `main` and inspect SSHD rollback, Process inventory, AI handoff and XY-C1 Actions for the checker correction.
2. Verify SSHD source contract PASS; repair any remaining actual failures.
3. Poll the Aliyun production-source XY-C1 #47581713569 and record Build, TRX and artifact separately.
4. Continue the next open P1 network/service consistency source slice while unrelated Actions are pending.

## Cross-session execution mandate

One complete Git tree/commit per logical task; update `main` with non-forced compare-and-swap using exact expected parent SHA. Use one atomic main commit per logical slice; do not split multi-file changes into intermediate commits. Never touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
