# Current session handoff — 2026-12-05 UTC

## Current repository state

- Main parent before the SSH restart postcondition slice: `a3671de7affbcaab97fedae35980f3b8cb7e0716`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched/read-only. Main-only atomic commits; complete tree before commit; non-forced expected-parent CAS; no feature branches, PRs or force-push.
- AliyunDrive final PID UID/generation recheck is committed in `9588b5351d808d41b33c4413066a32102b43041e`; fixture correction `a3671de7affbcaab97fedae35980f3b8cb7e0716` has Aliyun lifecycle #47581877655 PASS, Process inventory #47581877648 PASS, AI docs #47581877664 PASS and MiniUPnP/802.1x PASS. XY-C1 #47581877615 on test/docs SHA was host-only (Build/TRX/artifact skipped); production-source run #47581713569 on `9588b53` was still building at last poll.
- Prior source SHA `8dd74d121c36492afe8aec37a1f618d4d4fe7f79` XY-C1 #47580448227 SUCCESS; recheck its Build/TRX/artifact steps before relying on it for earlier IPv6/ZeroTier L3. Router L4 remains NOT VERIFIED.

## Active task

- SSH daemon RC lifecycle: `restart_sshd_unlocked()` previously sampled only merged RUNNING after `start_sshd_with_mode()`. It could report success if the selected daemon exited after readiness but the alternate daemon appeared before the later merged snapshot. This slice adds a final mode-specific check: disabled=both ABSENT; Dropbear=Dropbear only; OpenSSH=OpenSSH only.
- SSH restart now preserves the original startup/postcondition errno across later firewall work. New GNU89 policy tests cover disabled mode, wrong backend, both active and UNKNOWN; source checker pins final detailed inventory before firewall reconciliation.

## Exact-head verification

- This SSH source/test/checker/roadmap/handoff slice requires exact-head `.github/workflows/sshd-start-rollback.yml`, Process inventory, AI handoff and XY-C1. Inspect run logs; repair real failures before proceeding.
- Firmware L3 requires Build, TRX verification and artifact upload PASS on one identical production-source SHA. New SSH source changes need their own XY-C1 production build. Physical-router L4 remains NOT VERIFIED.

## Verification boundary

Host tests and source contracts establish L2 only. Do not infer router behavior or MIPS firmware L3 from host-only runs. SSH restart returns failure if configured mode is no longer satisfied; process inventory UNKNOWN remains fail-closed.

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head SSHD rollback workflow, Process inventory, AI handoff and XY-C1 runs.
2. Fix the first real failure from its job log; confirm GNU89 policy and cross-process lock regressions pass.
3. Confirm XY-C1 Build, TRX and artifact on the exact production-source SHA before an L3 claim.
4. Continue the next open P1 service/network consistency source slice while unrelated Actions remain pending.

## Cross-session execution mandate

One complete Git tree/commit per logical task; update `main` with non-forced compare-and-swap using exact expected parent SHA. Use one atomic main commit per logical slice; do not split multi-file changes into intermediate commits. Never touch the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion or every normal session end, compare live main, active task, exact-head Actions, validation boundary, blockers and the exact first action for the next GPT. If all are accurate, explicitly conclude with no file change and no commit.
