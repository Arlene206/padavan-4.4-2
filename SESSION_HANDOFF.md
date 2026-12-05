# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before this SSHD secondary-checker sync: `95af78c18c4a48aa1f73100272242fc0e9043892`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched/read-only. Main-only atomic commits; complete tree before commit; non-forced expected-parent CAS; no branches, PRs or force-push.
- AliyunDrive lifecycle #47581877655, Process inventory #47581877648 and AI docs #47581877664 PASS on `a3671de`.
- Earlier production source SHA `8dd74d121c36492afe8aec37a1f618d4d4fe7f79` XY-C1 #47580448227 SUCCESS; verify Build/TRX/artifact job steps before citing L3. Aliyun production-source XY-C1 #47581713569 and its exact product-input result are under follow-up; test/docs-only #47581877615 is not an L3 build.
- Physical-router L4 remains NOT VERIFIED.

## Active task

- SSHD restart source fix at `33efe93`: mode-specific final backend postcondition (disabled=both absent; Dropbear only; OpenSSH only) and preservation of primary startup/postcondition errno over firewall reconciliation.
- SSHD exact run #47582524459 on `95af78c` PASS (policy sanitizer, cross-process lock and SSH source contract).
- Broader Process lifecycle run #47582411343 on `33efe93` failed only because `scripts/check_sshd_firewall_status.py` still expected the previous firewall errno assignment and located the first, pre-firewall startup-error capture instead of the final return branch. This checkpoint syncs the checker; production C unchanged. Inspect its exact rerun.

## Exact-head verification

- Exact-head Process lifecycle must pass its existing detached-daemon, PPP relay, SSH firewall and other checks after this checker sync.
- Recheck SSHD workflow, AI handoff and XY-C1 on this commit; if CI reports failures, inspect logs and fix.
- Firmware L3 requires Build, TRX and artifact all PASS on the same production-source SHA; no current new-source L3 claim. Router L4 remains NOT VERIFIED.

## Verification boundary

SSHD host policy/source tests establish L2 only. Do not infer MIPS firmware or hardware behavior from host-only regression. The source fix specifically checks the selected backend after startup and maintains primary-error precedence.

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head Process lifecycle and SSHD Actions for this checker sync.
2. Repair the first concrete failing assertion/source contract from its job log; do not relax production invariants.
3. Poll XY-C1 #47581713569 for Aliyun source `9588b53` and #47580448227 for earlier source `8dd74d1`; record Build, TRX and artifact independently.
4. Continue another open P1 service/network slice while unrelated workflows remain pending.

## Cross-session execution mandate

One complete Git tree/commit per logical task; update `main` with non-forced compare-and-swap using exact expected parent SHA. Use one atomic main commit per logical slice; do not split multi-file changes into intermediate commits. Never touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
