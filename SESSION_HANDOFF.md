# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; main before this cleanup slice was `43ce76b5f6d1b2b91402bbfce8af8a57a1611b0d`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup recovery and the AI handoff checkpoint contract were completed once; exact-head AI docs run #46564265743 passed on `43ce76b5f6d1b2b91402bbfce8af8a57a1611b0d`. Do not repeat the broad startup audit.
- Main-only atomic work; no branches, PRs, force-pushes or partial multi-file commits.

## Active task

- **QMI private credentials I/O resilience.** Commit `d3fe7ab511acbb804008e22d7a40f1d52d773211` bounded consecutive write EINTR retries to eight and added transient/persistent write-injection regressions. The exact-head USB modem identity workflow #46564150365 passed; all included QMI parser, credential-staging, no-secret-argv and related modem tests completed successfully.
- A follow-up review found cleanup's inode-checked `unlinkat()` was attempted only once per cleanup call, while `modem_qmi_credentials_file_cleanup_retry()` only makes two cleanup calls. Repeated signal interruption could leave a secret in its private runtime directory. This slice reuses `config_file_unlink_staged_at()` for bounded eight-retry unlink handling and adds transient/persistent cleanup EINTR regressions.

## Verification boundary

- The write-EINTR fix has exact USB host-suite PASS #46564150365 on source SHA `d3fe7ab511acbb804008e22d7a40f1d52d773211`.
- AI handoff documentation failure #46564150345 on `d3fe7ab...` was due the exact required phrase `one atomic main commit`; the handoff wording was repaired and exact-head AI docs #46564265743 passed on `43ce76b5f6d1b2b91402bbfce8af8a57a1611b0d`.
- XY-C1 run #46564150385 remained in progress at the last check for write-EINTR source SHA `d3fe7ab...`; do not claim L3 until cross-build, Build XY-C1, TRX verification and artifact upload pass on an applicable source SHA.
- The new cleanup retry test reuses existing bounded unlink utility and is covered by the USB workflow's existing compile/run step; XY-C1 path filters already include both modified QMI files. Require exact-head USB, AI docs and XY-C1 runs for this commit.
- No physical-router L4 validation is claimed. Prior FRP, NFS and MTK work remains closed absent new failing evidence.

## Exact first action for the next GPT

1. Refresh `main`; require the exact-head USB modem identity workflow to pass, including both credential write and unlink interruption tests under GNU89, Werror, ASan and UBSan. Inspect logs for any failure.
2. Require exact-head AI handoff docs PASS; then check XY-C1 Build, TRX and artifact upload for this source commit before claiming L3.
3. If any exact-head job is pending, continue an independent userland stability/security task rather than waiting idly.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical task: source change, regression, validation, then one atomic Git tree/commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes must share one complete tree and commit; never publish intermediate per-file commits.
- Preserve security, architecture, compatibility and required tests. Never infer PASS from PENDING or skipped work.

# Cross-session execution mandate

Continue the same implementation stream across GPT conversations. For each logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions, and leave the next GPT a precise first action. Do not ask the user what to do next.
