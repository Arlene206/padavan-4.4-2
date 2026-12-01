# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; live main before this NVRAM source slice was `1081a2a6e7149a32d348844b72842f43d93fa42d`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup recovery and handoff contract recovery are complete; do not repeat broad audits. Continue main-only atomic commits, no feature branches/PRs/force-pushes.
- Latest exact-head USB modem run #46565042381 and AI handoff run #46565042397 both passed on `1081a2a6e7149a32d348844b72842f43d93fa42d`.

## Active task

- **Legacy NVRAM migration-plan validation:** `rc_nvram_legacy_publish_then_unset()` used to validate each target immediately before publishing it. A valid first write followed by an invalid second entry could leave a partial NVRAM mutation before returning `EINVAL`. A target name equal to the legacy source key would be written then immediately unset, losing the value.
- This source slice validates the entire write array before any mutation and rejects source-key aliases. Added deterministic tests for malformed second entry and self-alias; both must cause zero set/unset calls. Added the test to the NVRAM transaction boundary workflow with GNU89, Werror, ASan and UBSan.

## Verification boundary

- Prior QMI credential write and cleanup hardening passed the exact-head USB modem workflow #46565042381 on `1081a2a6e7149a32d348844b72842f43d93fa42d`; its QMI staging C regression, private-credentials source contract and all other jobs completed successfully.
- AI handoff docs run #46565042397 passed on the same SHA.
- XY-C1 exact source run #46564150385 passed on `d3fe7ab511acbb804008e22d7a40f1d52d773211`: Build XY-C1, TRX verification and artifact upload all succeeded. Artifact #15447673291, name `XY-C1-firmware-d3fe7ab511acbb804008e22d7a40f1d52d773211`, size 12,880,094 bytes. This firmware production SHA includes the QMI write/unlink production helper changes; later dbf1/1081 commits changed only host-test invocation, source checker and docs.
- XY-C1 run #46564814058 on dbf1 was host-only: Build, TRX and artifact steps were intentionally skipped because no firmware production input changed. Do not treat it as L3 evidence; use the d3fe exact production-source validation above.
- The QMI USB workflow's earlier failures were resolved: #46564623135 had malformed test-call indentation; #46564814089 then passed the QMI C test but hit a stale source-checker assertion; #46565042381 passed after both fixes.
- New NVRAM migration tests and workflow integration are pending exact-SHA validation for this commit. No local firmware build or physical-router L4 validation is claimed.

## Exact first action for the next GPT

1. Refresh main and inspect exact-head NVRAM transaction boundary and AI handoff runs for this commit; require the new legacy migration preflight regression and full NVRAM audit to pass.
2. Inspect exact-head XY-C1 workflow. If only host files changed and it reports production inputs unchanged, record host-only status; if production inputs changed, require Build, TRX and artifact upload to pass.
3. If an exact-head job fails, inspect that job's logs and fix the concrete failure. If pending, continue an independent stability/security source task rather than waiting.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. Relevant exact-head Actions changing from PENDING to PASS/FAIL are checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For each logical task: source change, regression, required validation, then one atomic Git tree/commit parented to refreshed `main`; update with `force:false` and `expected_sha`.
- Multi-file changes must share one complete Git tree and commit; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and required tests. Never infer PASS from PENDING or skipped work.

# Cross-session execution mandate

Continue implementation across GPT conversations. For each logical change, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with a non-forced compare-and-swap. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
