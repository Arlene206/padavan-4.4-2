# Cross-session execution mandate

The repository is maintained continuously across GPT conversations. Recover once, then execute. An audit is a means, not the default endpoint. Each logical task uses one atomic main commit; create all changed blobs and one complete Git tree before creating the commit, then use a non-forced compare-and-swap update of `main` with the expected parent SHA. Never create a development branch, force-push, or modify the frozen backup. Before context exhaustion, finish a safe slice and leave this record accurate.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live main at this checkpoint: `c455737e8b076291dad2dad8327c27d0b30d6c94`.
- Immutable archive branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not update, rename, merge, or delete it.
- PR #1 remains closed and unmerged; do not bulk-merge its stale branch. Relevant trust/HMAC work is already present in main.
- Use `AI_BOOTSTRAP_PROMPT.md`, `AI_DEVELOPMENT_PROTOCOL.md`, and `REFACTOR_ROADMAP.md` as the repository operating contract. The root `dev_log.md` keeps newest entries first; see `docs/dev-log/INDEX.md` for archived history.
- This session has no complete local checkout. Do not claim local firmware builds, local GNU89/ASan tests, TRX verification, or hardware results. Use exact-SHA GitHub Actions evidence.

## Active task

### Recent commits

- `3124122fb9c3261ff27a3b6560bbdff8f02fd885`: corrected the Storage unmount source checker to locate the actual function definition. Exact-SHA Storage daemon stop errno run #52130739805 passed both the GNU89 policy test and source checker.
- `c74abef3546330d2748eaa1b9835c39e13fe26b4`: preserved stop errno across Firefly, Transmission, and Aria storage-lock cleanup. Storage #52131435388, Aria2 #52131435298, and Transmission #52131435373 passed.
- `8d1ad6be1d5f0c9973efa5a903697de1ec8aa840`: fixed `restart_nmbd()` to preserve the originating errno across inventory/config/reload diagnostics, process-snapshot release, and storage-lock release. The first Samba run #52131991856 failed before evaluating assertions because two new Python assertions had an extra closing parenthesis; it was a checker syntax failure, not a C compile/test failure.
- `ee4ac936ec9e709c72531a32f15737da674580d6`: updated the Process lifecycle checker for the actual Inadyn status/errno precedence contract. The old c74 fail-closed run #52131435407 failed only because that checker still expected the previous unconditional `saved_errno=errno` implementation. New exact-SHA Process fail-closed run #52132193561 was in progress at the last poll.
- `8e1b3459694c350f8fdad39366e3406568d4b939`: fixed the two Samba Python assertion syntax errors. Its push run set did not include a Samba job, so the regression test was strengthened on the next commit to trigger the suite.
- `c455737e8b076291dad2dad8327c27d0b30d6c94`: expanded the Samba errno test to simulate snapshot-release and storage-lock-release overwriting the operation errno before final restoration. Exact-SHA Samba run #52132485672 was queued at the last poll; AP/router #52132485635, MiniUPnP select #52132485637, HTTPD #52132485718, MiniUPnP options #52132485719, XY-C1 #52132485599, and Process inventory #52132485759 were also queued.

### Exact-SHA notes

- On `92dea87adc20eb14c1744ab108025a38cfbcf5cf`, AP/router, WAN DHCP callback, WAN route, LAN bridge settle, watchdog, NVRAM, Process inventory, XY-C1, and Wireless DBDC runs were all subsequently observed PASS. The earlier Process fail-closed failure #52130580603 was a stale MiniUPnP source-check assertion; its expected contract has since been aligned with `miniupnpd_operation_errno()`.
- On c74, the main service lifecycle inventory and the listed storage wrapper suites passed. XY-C1 #52131435305 and Wireless DBDC #52131435353 were still in progress at the last poll.
- The AI handoff documentation run #52132193509 on `ee4ac936` failed because the accumulated handoff was 67,273 UTF-8 bytes, above the 65,536-byte limit. This checkpoint replaces stale, redundant handoff history with a concise live handoff; the detailed historical records remain in `dev_log.md` and its archives. The corrected handoff must be verified on the new SHA.
- Do not treat queued, pending, cancelled, or in-progress runs as PASS. Always inspect the exact SHA and failing step logs.

## Verification boundary

- Host regression tests are evidenced only by exact-SHA GitHub Actions.
- No current-tree MIPS/uClibc firmware build + TRX verification + artifact-upload chain has been established; firmware L3 is not verified.
- No physical-device test evidence exists for this current tree; L4 is NOT VERIFIED.
- The immutable backup SHA above is a preservation invariant.

## Exact first action for the next GPT

1. Check the current live main SHA and the new exact-SHA Actions for the Samba errno regression (#52132485672) and the AI handoff documentation size/contract check. Fix a failing step from its actual log before closing it.
2. Poll Process lifecycle fail-closed #52132193561 for `ee4ac936`; confirm the Inadyn checker change passes beyond the previously failing assertion. Inspect c74 XY-C1/DBDC final outcomes if they have completed.
3. Check all queued Actions attached to the live SHA. PENDING is not a gate on independent work.
4. Continue caller-backed RC/service lifecycle review from direct `services.c` stop callers not already covered. Trace operation status and errno through diagnostics, rollback, snapshots, and lock cleanup; implement only evidence-backed defects with regression coverage.
5. Continue the loop: source change, relevant test, one atomic commit, then exact-SHA Actions. Before context exhaustion, finish a safe slice and leave this file accurate.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state before ending and accurately record the next task, commit SHA, test results, and exact-SHA CI state. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If the current handoff remains accurate, leave it untouched and do not create a no-op commit.
