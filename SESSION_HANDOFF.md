# Current handoff — 2026-12-01

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`; current implementation parent before this slice: `aa6d047d8fddd717d4f76734f519d0ca5700bc5c` (`fix(adbyby): preflight static policies before firewall changes`).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; keep read-only.
- Startup protocol/handoff recovery was completed once. Do not repeat broad completed audits.

## Active task
- **MTK bridge/VLAN recovery following partial forwarding changes.** Prior commits `1df2ea9390369e8bc9313e6e717df460f73d84f7` and `ba6b35e7a19c83403fcc1b433f7d39cf13aca6df` made bridge changes fail closed by quiescing WAN PHYs, including isolation-only changes.
- This slice restores the last committed bridge/VLAN configuration after a failed topology update: temporarily replace requested VLAN rules with committed `g_vlan_rule[]`, replay previous port masks, force the previous VLAN/IGMP/MLD mode, then restore requested rules so the failed change stays retryable. WAN PHYs are restored only if the previous-policy replay succeeds; otherwise they stay quiesced.
- This is best-effort policy replay rather than register-level snapshot restore. Rollback errors are reported and do not overwrite the original transition error. Learned MAC-table entries are not restored.

## Verification boundary
- MTK isolation-only quiesce commit `ba6b35e7a19c83403fcc1b433f7d39cf13aca6df`: Switch CLI #46555482316 PASS; it ran GNU89/ASan/UBSan link-mode, MAC-table and bridge power-safety tests. XY-C1 #46555482462 was IN_PROGRESS at last poll; no Build/TRX/artifact claim for this or later SHA.
- Previous product/checker SHA `c99668eb1b8de3482604501dbf1efdce35d01fd2`: XY-C1 #46552794858 PASS (Build, TRX verification and artifact upload); artifact #15442476556, 12,880,440 bytes. This validates earlier source, not MTK rollback changes.
- Firewall VTS #46550876213 PASS; PID1 conntrack regression #46552362699 PASS; DDNSTO retry #46552026058 attempt 2 PASS on identical SHA.
- No local kernel build, local C test, firmware build or physical-router L4 run is claimed.

## Exact first action for the next GPT
1. Refresh current main and inspect exact-SHA Switch CLI and XY-C1 Actions for this rollback commit. Validate tests compile/run and XY-C1 Build, TRX verification and artifact upload.
2. If CI fails, inspect the first failing step's log. Do not report full rollback; this change replays previous configuration and keeps WAN PHYs down if reapplication fails.
3. Further work should consider hardware register snapshots and explicit rollback failure injection (mask write, VLAN table/PVID, IGMP/MLD, MAC-table timeout), without weakening WAN quiescence.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Constraints
- Keep frozen backup read-only.
- Never force-push, publish partial multi-file commits or infer PASS from PENDING/CANCELLED.
- Prefer implementation and focused regression tests over repeated analysis and documentation-only work.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations. For each logical source/test/workflow slice, create all blobs, one complete Git tree and one atomic main commit parented to live main; update main with `force:false` and `expected_sha`. Before context exhaustion, finish a safe slice, verify exact-SHA Actions and leave a precise first task. Do not ask the user what to do next.
