# Current handoff — 2026-12-01

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`; implementation parent before this slice: `df93ce9022863d87b8566ef55d8e7c3a114033cd` (`fix(p910nd): avoid blocking on FIFO PID paths`).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep read-only.
- Bootstrap/protocol/handoff recovery was completed once. Do not repeat those completed audits.
- Recent production source commits include Firewall VTS checked-read fail-closed `24e111fc18cb24d5989602721846407bb47c36ae` and PID 1 conntrack gate `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48`.

## Active task
- **MTK bridge isolation — do not re-enable WAN links after partial topology failure.** The old `change_bridge_mode()` best-effort powered WAN PHYs back up unconditionally after a topology error. If VLAN, port-matrix, IGMP or MAC-table programming had partially applied, that re-exposed the external WAN while isolation was incomplete.
- The implementation adds `mtk_esw_bridge_wan_power_restore_allowed()`: a failed WAN power-down before topology mutation may be unwound; after isolation writes start, any failure keeps WAN PHYs powered down. Follow-up review also ensures a `br_iso_changed`-only request powers WAN PHYs down before changing port masks, so this failure gate applies to every isolation path. Successful transition restores WAN service; bridge-mode software cache remains retryable. GNU89 regression and source-order workflow contract cover the guard.
- This is fail-closed link quiescing, not full hardware rollback: already-applied VLAN/mask writes are not reversed, and LAN-side partial topology remains a known residual limitation.

## Verification boundary
- Exact source/checker SHA `c99668eb1b8de3482604501dbf1efdce35d01fd2`: XY-C1 #46552794858 completed SUCCESS. Step 43 Build XY-C1 PASS, step 44 TRX verification PASS, step 45 artifact upload PASS. Artifact id `15442476556`, name `XY-C1-firmware-c99668eb1b8de3482604501dbf1efdce35d01fd2`, size 12,880,440 bytes, not expired. This validates that earlier source SHA, not this MTK change.
- Prior Firewall VTS exact-SHA workflow #46550876213 PASS; PID 1 notification/conntrack policy #46552362699 PASS with GNU89, ASan and UBSan. DDNSTO #46552026058 attempt 1 failed its startup postcondition; attempt 2 rerunning the same failed job on identical SHA PASSed.
- The current parent `df93ce9022863d87b8566ef55d8e7c3a114033cd` adds p910nd FIFO PID-path safety and does not touch MTK ESW files.
- No local kernel compile, local host test, or physical-router L4 validation is claimed. The new Switch CLI and XY-C1 Actions must validate this slice's SHA.

## Exact first action for the next GPT
1. Refresh live main and exact-SHA Actions for this MTK bridge fail-closed commit. Inspect Switch CLI GNU89/ASan/UBSan test and embedded source contract, then XY-C1 Build, TRX verification and artifact upload.
2. If either fails, inspect the first failing job step and fix only the demonstrated cause. Do not restore unconditional WAN power-up after isolation failure.
3. Next substantial MTK ESW task: a hardware snapshot/rollback strategy for partial VLAN/mask/IGMP writes. Do not claim full rollback is solved; preserve safe WAN-link quiescing.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit.

## Constraints
- Keep frozen backup read-only.
- Never force-push, publish partial multi-file commits or infer PASS from PENDING/CANCELLED.
- Prefer implementation and focused regressions over repeated audits or documentation-only work.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations. For each logical source/test/workflow slice, create all blobs, one complete Git tree and one atomic main commit parented to live main; advance main with `force:false` and `expected_sha`. Before context exhaustion, finish the safe slice, verify exact-SHA Actions, and leave a precise next task. Do not ask the user what to do next.
