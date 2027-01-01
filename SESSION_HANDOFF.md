# Cross-session execution mandate

## Current repository state

- Live `main` base for this source fix: `5c19725601787ff070402191a5ceb427c65ef7ff`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- Current source product history includes the user-added RT3352 iNIC selector snapshot at `a3a642f2f960251a7534aff3143c3dfe121cd9d7`. Later commits `1d596203`, `e3627d64` and `d6033b46` repaired stale wireless/USB source contracts; no production C changed in those checker-only descendants.
- Exact push Actions on `d6033b463d50db2818c6c04e4e0698633cd84ce9`: Wireless radio #53179907087 PASS, 802.1X event-loop #53179907109 PASS, AI handoff docs #53179907042 PASS, HTTPD #53179907064 PASS, six MiniUPnP regressions #53179907080/#53179907067/#53179907068/#53179907020/#53179907070/#53179907130 PASS. No exact-head XY-C1 Build/TRX/artifact is claimed for this checker-only tree.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Complete the failed-hotplug WINS DHCP reconciliation checker migration

- Commit `1752e307a65a8037ed255dc39df4bc23e5d88867` adds the stable-absent failed-start case to `samba_nmbd_dhcp_refresh_required()` and its GNU89 regression. The exact-head Samba policy compile/run passed, including those added cases.
- Samba share run #53183103275 then failed in the later source-contract step because its inline checker still searched `start_stor_apps()` for the removed `samba_nmbd_presence_may_have_changed()` gate. The implementation now calls the new helper with before state, after state and `service_status`; update the checker to that contract.
- Storage hotplug #53183103293 was still executing the Transmission/Aria startup status checks at last poll; its preceding source-contract checks had no reported failure.

## Verification boundary

- New product/test commit `1752e307...`: Samba share run #53183103275 passed the GNU89 Samba config publication regression, detached-daemon rollback regression and earlier source checks, then failed only because its inline source contract still expected the old nmbd presence helper. This commit updates that stale assertion.
- Storage hotplug #53183103293 on `1752e307...` was in progress; its active step was Transmission/Aria launcher syntax and startup status propagation, with no prior failed step.
- Previous WINS selector-generation source fix #53181656332 PASS (22 steps) and workflow-size #53181656429 PASS. Prior AI docs #53181884107, MiniUPnP #53181884083 and 802.1X event-loop #53181884110 PASS.
- Local tests NOT RUN (no checkout). No fresh target firmware build/TRX/artifact or L4 hardware validation claimed.

## Exact first action for the next GPT

1. Inspect Samba share stability on this checker-fix SHA; confirm the new nmbd failed-start source order assertion passes and all remaining Samba checks complete.
2. Recheck storage hotplug #53183103293, workflow-size, AI docs and XY-C1 runs on `1752e307...`; do not claim firmware build unless Build XY-C1, TRX verification and artifact upload all pass.
3. Continue an independent P1 network/service-lifecycle fix after this WINS source-contract slice is green; keep the frozen backup unchanged.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, finish the active safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit.

Inspect live main and exact-head relevant Actions before ending. Record material CI transitions and the next unfinished source task. Finish the current safe slice and leave an explicit SHA-scoped validation boundary. If these facts remain accurate, do not create a no-op documentation commit.

## Continuous execution rules

- one atomic main commit: stage all changed blobs in one complete tree and create one commit, then update main with the expected parent SHA using a non-forced compare-and-swap. Never publish per-file partial commits or force-push. Preserve unchanged tree entries.
- PENDING does not block independent work. Diagnose FAIL from full logs. Never claim unrun tests, firmware artifacts or hardware checks.
- Recover the project once per handoff. Do not ask what to do next or request repeated authorization. Preserve the frozen backup and all historical handoff archives byte-for-byte.
