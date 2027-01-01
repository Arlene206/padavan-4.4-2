# Cross-session execution mandate

## Current repository state

- Live `main` base for this checker repair: `1d596203a9e0d5ad883d1f838d66201de9255c3f`.
- Owner commit `a3a642f2f960251a7534aff3143c3dfe121cd9d7` introduced the RT3352 iNIC coherent NVRAM selector snapshot. First checker repair `1d596203a9e0d5ad883d1f838d66201de9255c3f` aligned duplicate iNIC and MAN teardown source-contract blocks with the current snapshot code.
- The frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Complete the remaining wireless 802.1X/iNIC checker migration

- On `1d596203a9e0d5ad883d1f838d66201de9255c3f`, Wireless radio state run #53179398577 passed the first late iNIC source-contract assertions and compiled/ran the guest schedule and 802.1X authentication-mode policy regressions.
- It then failed at step 12, `Verify 802.1X startup fails closed on authentication-mode read errors`, embedded Python line 72 (workflow line 4025). The checker still expected a second independent `wireless_nvram_get_text_status("rt_auth_mode", &auth_mode)` and `wireless_auth_mode_resolve_status()` call directly in `start_wifi_ap_rt_internal()`. The owner commit intentionally moved both `inic_disable` and `rt_auth_mode` into `wireless_inic_start_config_snapshot_read(&inic_snapshot)`, and startup consumes both candidate fields before iNIC startup. The checker is updated to require the new shared snapshot, candidate assignments, failure return before `start_inic_mii()`, and absence of the removed scalar auth-mode resolver.
- In the same exact-head run, previous step 11's 802.1X authentication-mode C regression completed PASS; the subsequent source contract, not that C regression, failed.
- USB modem source-contract follow-up is on `1d596203a9e0d5ad883d1f838d66201de9255c3f` in workflow run #53179398628 and was queued/in progress at last observation; check its terminal result and full logs if needed.
- AI handoff documentation #53179398578 PASS and workflow-size guard #53179398651 PASS on `1d596203a9e0d5ad883d1f838d66201de9255c3f`.
- XY-C1 firmware validation #53179398648 was in progress on `1d596203a9e0d5ad883d1f838d66201de9255c3f`; record build/TRX/artifact steps separately. DBDC #53178833264 and process lifecycle #53178833390 refer to parent `a3a642f...`; process lifecycle completed PASS, DBDC was still in progress at last observation.

## Verification boundary

- Earlier exact-head #53178833254 on `a3a642f...` failed because a duplicate late source contract expected the old scalar `inic_disable` read. Commit `1d596203...` corrected that duplicate and the USB MAN stale getter assertion.
- On `1d596203...`, Wireless run #53179398577 then passed the new iNIC duplicate-block contract and existing C regressions through the 802.1X authentication-mode test, but failed at the separate legacy source block described above. It did not complete all remaining wireless steps; the fresh SHA needs validation.
- The USB modem workflow on `1d596203...` must be checked independently; its parent failure #53178833235 passed compiled steps 3–18 and stopped only at the removed direct MAN modem getter assertion.
- AI docs and workflow-size guard PASS on `1d596203...` (#53179398578 and #53179398651). The exact XY-C1 run #53179398648 was PENDING at last poll.
- Local tests NOT RUN (no checkout). Target firmware / L4 physical-router validation NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head Wireless, USB modem, AI handoff, workflow-size and XY-C1 Actions for the resulting commit. The wireless checker must now reach the remaining regression steps and the GNU89 ASan/UBSan snapshot helper test; USB MAN teardown source contract must pass.
2. Recheck DBDC run #53178833264 on its original SHA; process lifecycle #53178833390 already completed PASS on `a3a642f...`.
3. Once all relevant CI is green, continue the next unfinished P1 service-lifecycle or network-state defect in `REFACTOR_ROADMAP.md`. Do not reopen iNIC or MAN snapshot logic without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live main and exact-head relevant Actions before ending. Record material CI transitions and the next actual source task. Before context exhaustion, finish the current safe slice and leave an explicit SHA-scoped validation boundary. If checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed local tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and all historical handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
