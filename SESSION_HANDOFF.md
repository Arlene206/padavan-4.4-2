# SESSION HANDOFF

## Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: create all changed blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent before this slice: 345aa0db94c1af7d797edf1d18dd617d5356a482.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup protocol and branch recovery were completed once; do not repeat broad audit.
- Root `dev_log.md` has 46 records before this commit and 47 after it, below the 120-record rotation threshold.

## Active task

1. P1 — Make `_eval()` fail closed when requested output redirection setup fails. Previously, failed `open()` only called `perror()` and the child still reached `execvp()`; both `dup2()` results and descriptor close were ignored. This could execute commands without requested stdout/stderr redirection.
2. Added `shutils_eval_redirect_policy.h` with injectable open/dup2/close operations; preserves existing plain-path, `>` truncate and `>>` append behavior. `_eval()` exits the child with setup errno before exec on any failure. GNU89 ASan/UBSan regression covers open, stdout dup, stderr dup, close, standard-fd reuse and invalid-target failures.
3. Parent `930753c2475497fb26d393554999d84233bf7ab2` had exact shared-stdio #47706822122 PASS, timezone #47706822014 PASS, NVRAM audit #47706822104 PASS, process inventory #47706822008 PASS, AI handoff #47706822132 PASS and XY-C1 #47706822420 still IN_PROGRESS at its last poll. These do not validate this slice.
4. A concurrent independent commit `345aa0db94c1af7d797edf1d18dd617d5356a482` added trusted-owner/mode checks for both FRP sensitive storage path components. Its FRP lifecycle Actions #47707234646 PASS, including the new persistent-storage/CA trust-store regression and source contract. AI handoff #47707234718 PASS; process inventory #47707234702 PASS; the expanded process lifecycle #47707234694 and XY-C1 #47707234683 were still in progress at last poll.
5. This slice adds shared production code/header, C regression, Python source checker, dedicated Actions workflow and XY-C1 production header path. Require exact-head dedicated regression and XY-C1 Build, TRX verification, artifact upload before marking L3.
6. Physical router L4 remains NOT VERIFIED.

## Verification boundary

- The redirect policy C regression is included in exact-source Actions; no local run has been claimed.
- No full firmware build or complete repository source-check run was performed locally.
- Exact-head host Actions plus exact-source XY-C1 Build/TRX/artifact are required. Parent SHA Actions do not transfer.
- Host Actions L2, firmware artifact L3 and physical router L4 are separate evidence levels.

## Exact first action for the next GPT

Fetch live main and exact-push Actions for this slice. First inspect the dedicated `_eval` workflow: sanitizer regression and source contract must pass; fix the first causal failure if any. Confirm exact-head XY-C1 Build, TRX verification and artifact upload all SUCCESS before marking L3. Continue another source-backed task while independent workflows are pending.

## Verification discipline

Report exact SHA/run evidence only. Do not infer firmware L3 from host tests or hardware L4 from CI.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root dev-log record count and frozen-backup SHA. Update this handoff/log only when facts or the first action materially change. Do not create no-op commits.
