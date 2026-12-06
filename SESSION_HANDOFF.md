## Current repository state

- Parent main SHA: `18712a512adf600446c72e4754dca32a07ab3630`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Production fix `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` adds checked readback after ambiguous manual radio/guest NVRAM setter failures; runtime reconciliation is gated by exact target readback and the original setter errno remains primary.
- XY-C1 #47663976954 on exact production SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`: Build, TRX verification and artifact upload all PASS. Artifact: `XY-C1-firmware-d1d1abbdbcb2368921c83f97a8aae5dfd417c186`, 12,956,260 bytes, SHA256 `06ba3027fba168a965517d33b472d9535b7627ceb4d2b6d28695154ac0b8d34c`. This is L3 for that exact production source SHA; L4 remains NOT VERIFIED.
- Wireless #47663977003 on `d1d1abb` initially failed due inline Python indentation. #47664436697 on `d93532d` failed on the old guest `saved_errno` expectation. #47664919030 on `18712a5` then failed at the following obsolete one-line ternary guest delegation assertion. THIS COMMIT replaces the entire stale guest block with ordered checks for checked readback, target gate, runtime reconciliation and primary errno preservation. Exact-head rerun pending.
- Parent `18712a5`: AI docs #47664918953 PASS, workflow size #47664919004 PASS, NFQUEUE #47664919058 PASS, select bounds #47664919045 PASS, 802.1x #47664919020 PASS. UDP #47664918960 and HTTPD #47664919000 still running; XY-C1 #47664918969 in progress.
- NVRAM audit #47663976962 and Process #47663976974 PASS on `d1d1abb`. MTD workflow #47663201248 PASS on ancestor `ae1e573395472925ce58d8070106d9ba42367c2e`.

## Active task

1. Resolve THIS COMMIT to exact main SHA and require Wireless C regressions and all radio/guest source-contract steps to PASS.
2. Poll parent UDP #47664918960, HTTPD #47664919000 and XY-C1 #47664918969; distinguish actual build from host-only/skipped stages.
3. Continue an independent caller-backed reliability/security fix while Actions are pending; do not re-audit completed MTD or touch frozen backup.

## Verification boundary

- Wireless C policy binary on `d1d1abb`: PASS. Subsequent whole-workflow failures were stale Python source contracts; this commit replaces the legacy guest contract. Corrected exact-head run pending.
- XY-C1 L3 PASS on exact source SHA `d1d1abbdbcb2368921c83f97a8aae5dfd417c186`, run #47663976954: Build, TRX and upload PASS; artifact above.
- Parent `18712a5`: AI docs, workflow-size, NFQUEUE, select bounds and 802.1x PASS; UDP/HTTPD/XY-C1 pending.
- MTD storage regression #47663201248 PASS on `ae1e573395472925ce58d8070106d9ba42367c2e`.
- Physical-router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and frozen backup, resolve THIS COMMIT to full SHA, and inspect the exact Wireless run including GNU89 tests and both manual radio/guest source contracts. Poll parent UDP/HTTPD/XY-C1 runs above, confirm their exact-head outcomes and XY Build/TRX/artifact stages, then continue a distinct caller-backed code issue.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST check live main, frozen backup and exact-SHA Actions at session end.
Record PENDING-to-PASS/FAIL status changes. If all checkpoint facts and the first action are already accurate, explicitly conclude with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main using a non-forced expected-SHA compare-and-swap. Never split a logical change into per-file commits, force-push or modify the frozen backup. Before context exhaustion, finish a safe implementation slice, validate it, and leave the next GPT an accurate first task, commit SHA, tests and CI status. Continue source repair, tests, atomic commits and exact-SHA Actions without asking the user to choose the next task.
