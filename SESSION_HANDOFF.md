# SESSION HANDOFF

# Cross-session execution mandate

Recover once, then execute. One logical slice uses one atomic main commit: Git data APIs create all blobs, one tree and one commit; update main only with a non-forced expected-SHA compare-and-swap. Before context exhaustion, close the active safe slice and leave an accurate first action. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; all development remains on `main`.
- Main at this production-slice base: `03e8f27fe1f9645ea40e49d5c2b1b1798ad08714`. Re-fetch live main before further writes.
- Last confirmed product-source baseline before this slice: `ba62bf6ce21629bac3913b3ca03e062c5ebed8cb`; THIS COMMIT updates the XUPnPD production policy header and adds bounded interruption handling. Earlier checker/test/workflow-only descendants did not change product source.
- Frozen `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserved unchanged and read-only.
- Root `dev_log.md` had 29 records before THIS COMMIT; this entry makes 30, below the 120-record rotation threshold.
- Startup protocol, branch inventory and legacy PR #1 were restored once; do not repeat that audit.

## Active task

1. **P0 — Exact-SHA host regression.** THIS COMMIT adds bounded EINTR retries around XUPnPD staged-tree `openat`, `fstatat`, `fstat` and `readdir`. The WAN route workflow is the owning host gate and runs `tests/xupnpd_config_directory_copy_policy.c` plus `scripts/check_xupnpd_startup.py`; inspect the run attached to the new SHA and fix any failure from its first causal step.
2. **P0 — Exact-SHA firmware L3.** The recursive tree-fsync production code and this EINTR hardening are target inputs. XY-C1 must complete Build XY-C1, TRX verification and artifact upload on one exact SHA. The earlier XY-C1 run #47698724376 is attached to pre-EINTR product baseline `ba62bf6ce21629bac3913b3ca03e062c5ebed8cb`; it cannot validate this source change. A new run for THIS COMMIT is required.
3. Host tests inject one EINTR into each operation and require successful publication; a persistent `fstatat` EINTR must stop after the configured bound, discard staging and never publish. These are regression assertions, not a claim of execution until exact-head CI reports PASS.
4. Parent checker repair #22b9 closed the earlier duplicate whitespace-sensitive marker failure: WAN route #47699213474 PASS. The FIFO/special-file rejection case was added at `ae9f61f7af63fdea1d4d9cead795d959f44b1ca6`; that parent’s WAN run #47699379486 passed.
5. **P1 — Continue whole-repository stability rotation** once current exact-head gates are green or pending with no causal failure. Before this slice, main #03e8 had XY #47699538431 (Build/TRX/artifact skipped because no firmware input changed), AI handoff #47699538372 and workflow-size guard #47699538471 in progress. Re-fetch status rather than carrying stale run states.

## Verification boundary

- THIS COMMIT changes a production header, host regression C file and source checker, plus continuity records. It is a real firmware-source change and requires new exact-SHA L2 and L3 evidence.
- No local checkout is available; local compilation and full firmware build were NOT RUN. Do not report test PASS until the new SHA's Actions logs show it.
- Prior exact-head host evidence: WAN route #47699213474 PASS on checker-fixed parent `22b9f339d7bec00018e5b6b735df593394dade1b`; WAN route #47699379486 PASS on FIFO-test parent `ae9f61f7af63fdea1d4d9cead795d959f44b1ca6`.
- The XY-C1 run #47698724376 on `ba62bf6` only covers the pre-EINTR product source. Checker/workflow-only descendants are product-source equivalent, but THIS COMMIT is not. L3 NOT VERIFIED until new Build/TRX/artifact pass.
- Physical router/hardware validation remains **L4 NOT VERIFIED**.

## Exact first action for the next GPT

Fetch live `main` and its exact `push` Actions. Inspect the WAN route regression first (the new transient/persistent EINTR cases and source checker); inspect the exact XY-C1 run and require Build, TRX and artifact success on the same SHA. If a run is pending and no failure exists, continue an independent P1/P2 task rather than waiting. Preserve the source-SHA boundary and do not infer a hardware test.

## Verification discipline

Report only exact-SHA evidence. Host tests/Actions are L2; firmware Build/TRX/artifact on the exact production SHA is L3; physical router testing is L4. Keep these distinct and mark hardware L4 NOT VERIFIED unless actual router validation is recorded.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending, inspect live main, exact-SHA Actions, root log count, CI state and frozen-backup SHA. Update this handoff and `dev_log.md` only when a material fact or first action changes. If facts and first action remain accurate, leave the files untouched and do not create a no-op commit. Preserve truthful commit, test, firmware artifact and hardware boundaries across conversations.
