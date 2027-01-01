# Cross-session execution mandate

## Current repository state

- Live `main` base: `d6033b463d50db2818c6c04e4e0698633cd84ce9`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- Current source product history includes the user-added RT3352 iNIC selector snapshot at `a3a642f2f960251a7534aff3143c3dfe121cd9d7`. Later commits `1d596203`, `e3627d64` and `d6033b46` repaired stale wireless/USB source contracts; no production C changed in those checker-only descendants.
- Exact push Actions on `d6033b463d50db2818c6c04e4e0698633cd84ce9`: Wireless radio #53179907087 PASS, 802.1X event-loop #53179907109 PASS, AI handoff docs #53179907042 PASS, HTTPD #53179907064 PASS, six MiniUPnP regressions #53179907080/#53179907067/#53179907068/#53179907020/#53179907070/#53179907130 PASS. No exact-head XY-C1 Build/TRX/artifact is claimed for this checker-only tree.
- No local checkout, target cross-toolchain or physical router is available.

## Active source task

### Close the WINS selector-generation race in Samba restart DHCP refresh

- `restart_smbd()` reads `wins_enable` before stopping daemons, but `run_samba()` / `start_wins()` take their own checked selector snapshot while rendering/starting the daemon.
- The existing refresh decision used only the preflight value. If the preflight read is 0 and the independent start snapshot observes 1, nmbd can restart with WINS enabled while DNSMasq refresh is skipped. This leaves DHCP option 44 inconsistent with the post-restart configuration.
- This commit adds a checked post-transition selector read and a policy requiring refresh when either the pre- or post-state is enabled, or either read is unknown/invalid. Stable known 0 -> 0 retains the no-refresh fast path. Regression covers both transition directions, unknown/invalid reads, and an unattempted restart.
- No broad daemon behavior changes: the refresh remains after releasing the storage eject barrier, and its failure still propagates without replacing an earlier restart failure.

## Verification boundary

- The previous exact-head wireless/iNIC checker slice is green on `d6033b463d50db2818c6c04e4e0698633cd84ce9`, as listed above.
- This commit's Samba GNU89/ASan/UBSan process-policy test and source contract, storage-hotplug checks and exact-head relevant Actions must be inspected after publication.
- No local host tests (no checkout), no new target firmware/TRX artifact, and no physical-router L4 validation are claimed until the corresponding exact-SHA Actions/device evidence exists.

## Exact first action for the next GPT

1. Inspect this commit's Samba share stability, storage-hotplug, workflow-size, AI handoff and XY-C1 Actions. Read full job logs for any failure; confirm the new before/after WINS selector regression and source contract pass.
2. If XY-C1 Build/TRX/artifact is PENDING, continue a separate source task rather than waiting.
3. Continue P1 network/service lifecycle consistency review at the first caller-backed defect outside the already closed WINS, iNIC snapshot, MAN snapshot and wireless notification slices.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Inspect live main and exact-head relevant Actions before ending. Record material CI transitions and the next unfinished source task. Finish the current safe slice and leave an explicit SHA-scoped validation boundary. If these facts remain accurate, do not create a no-op documentation commit.

## Continuous execution rules

- One logical task = all blobs, one complete tree, one commit, then a non-forced main update with the expected parent SHA. Never publish per-file partial commits or force-push. Preserve unchanged tree entries.
- PENDING does not block independent work. Diagnose FAIL from full logs. Never claim unrun tests, firmware artifacts or hardware checks.
- Recover the project once per handoff. Do not ask what to do next or request repeated authorization. Preserve the frozen backup and all historical handoff archives byte-for-byte.
