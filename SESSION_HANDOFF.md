# Current handoff — 2026-12-01

## Repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of the current FRP source slice: `7a8d18a7b3c4448ffe769bcd7ffceaef68c4dd41` (`docs(handoff): record verified NFS stability checkpoint`).
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- Startup protocol and prior handoff recovery were completed once. Do not repeat broad completed audits.
- Continue direct, atomic commits on `main`; no feature branch, PR, force-push or partial multi-file commit.

## Current source slice — FRP paired config publication

- Confirmed defect: `frp_publish_enabled_configs()` marked rollback active before validating enabled staged files/targets and before private backup-directory setup. A missing staged file caused preflight to return without mutations, but EXIT cleanup treated the absent stage as a possibly consumed publication and deleted that role's existing last-good config.
- This commit moves rollback activation until after both role preflights, private backup-directory allocation/mode verification and recovery-path initialization.
- Added `frp_config.sh` regressions for both missing FRPC and missing FRPS stages, with both previous live configs present; added a Python source-contract assertion to preserve the ordering.
- The FRP workflow already includes the changed production source, regression and checker in both push and pull-request filters.

## Verification boundary

- A local isolated shell reproduction demonstrated the old ordering deleted the last-good client config and the corrected activation ordering preserved it. This was a focused reproduction, not execution of the repository's complete FRP suite.
- Full FRP lifecycle workflow, exact-head AI handoff check and XY-C1 Build/TRX/artifact validation are pending for the new source commit. The production FRP script is included in the XY-C1 workflow path filter, so L3 must be checked on the exact source commit.
- No physical-router L4 validation is claimed.
- Prior independent NFS stop-race exact-head checks on `bf16aced7e16a77c4d0e74a5d4a31cad9e467333` passed (#46561512284); AI handoff passed (#46561512349). Do not reopen NFS or MTK rollback work without a new failing case.

## Exact first action for the next GPT

1. Refresh live `main` and take its exact HEAD SHA; inspect only Actions whose `head_sha` equals that SHA. Require the FRP lifecycle/config regression and AI handoff checks to pass; inspect logs and fix any failure at its corresponding SHA.
2. Require the XY-C1 run on the same production-source SHA to complete Build, TRX verification and artifact upload before claiming L3. A green host checker or skipped firmware build is not L3 evidence.
3. If any check is pending, continue an independent userland stability/security task rather than waiting. Do not repeat the FRP preflight/rollback case, NFS stop-race work or MTK rollback review unless new evidence appears.

## Operating constraints

- For each logical task: source change, regression, required validation, then one atomic Git tree/commit parented to refreshed `main`; update `main` with `force:false` and `expected_sha`.
- Keep multi-file changes in one complete tree; never publish per-file intermediate commits.
- Preserve security, architecture, compatibility and necessary test rules in the repository protocol.
- Record exact commit SHAs, workflow IDs, tests and unresolved validation boundaries. Never infer PASS from PENDING or a skipped job.
