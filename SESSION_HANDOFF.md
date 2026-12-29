# Cross-session execution mandate

Continue development on `main`, one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main source/checker baseline for this checkpoint: `f348352a68648a35b06adbe56c87fdbffc91e6ab`. The present documentation commit is based on the live main SHA fetched at startup (`04d6e10eaa5798dbb7f4537d1647191a9f2df4a7`); fetch live `main` before every subsequent write.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not mutate this branch.
- Use one complete Git tree and one atomic main commit; advance the branch with `force:false` and the fetched SHA as `expected_sha`. No force push or development branch.
- PR #1 is closed; its valid CA trust-store change was ported to main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Completed work carried forward

- Runtime protected-listener revocation preserves positive errno-style callback statuses; Firewall Startup Stability run `52526373202` passed 33/33 on `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565`.
- SMB fastpath refresh failure propagation was fixed at `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`.
- Samba daemon first-error capture was fixed at `35e4a2530985ed3eb6d5271563999855a7544afc`; the updated transaction checker passed run `52530630989` on `a3c6fcfe9b36ad7330a0bc4145b62587a034b55c`.
- USB deferred-start checker correction passed run `52531218832` on `eda988824a32544fd46d89caabf83b903e7eaef2`.
- Wireless startup status/errno capture and marker failure normalization were implemented in `488d0ef4122c4ee2c056a1eae9547da79ce84784` and `ac9fc6fd6ce9aaa73a31dd8325facea39869c712`. They preserve the first AP/WDS/AP-client or authenticator error through rollback and retain marker callback errno.
- No physical-router L4 validation is claimed. Earlier firmware L3 result `52527718146` applies only to source SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`, not the later wireless changes.

## Active task

The AP-client WAN reconcile source slice is complete at `4ad25190d640f202e0deb885d461334b83f1d1a4`.

- Confirmed race: `check_apcli_wan_reconcile()` used to read `wan_route_x` separately from the AP-client WISP selector and `wan0_ifname`; a concurrent WebUI apply could combine different NVRAM generations and make the wrong router-only WAN decision.
- Production now captures AP/router mode, WISP band and MAN interface inside one NVRAM transaction via `wireless_restart_apcli_wan_snapshot_read()`. The legacy snapshot API remains compatible. Six callback-driven tests cover ordering, AP-mode short-circuit, begin/read/end failures, first-error preservation, invalid mode and output invalidation.
- Checker/workflow follow-ups: `3cee3018c8c9f7d16a31e5652f3c3c2f18c6f35a`, `7e43bd5a362248777a5be078db3f0c6c95a80ad3`, `5eaf6110ae8d4be9a52b89b9e1f26014fdee517d`, `cc796f15708098179e7ac1bec2453d144a0940c0`, `f348352a68648a35b06adbe56c87fdbffc91e6ab`.
- The requested status/errno and transaction-boundary audit found no additional demonstrated production defect. Transaction begin/end, positive errno normalization, first-error dominance, output clearing, AP-mode short-circuit and caller-side primary restart error preservation were inspected; do not invent a speculative fix.
- Next work: continue at the next concrete WAN/APCLI restart transition or caller contract defect supported by source/CI evidence. Keep each source/test/checker slice atomic.

## Verification boundary

- AP-client coherent snapshot source/test change: `4ad25190d640f202e0deb885d461334b83f1d1a4`; follow-up descendants listed above changed workflow/checker contracts, not runtime C behavior.
- Exact-head marker gate: run `52548797771`, Wireless restart NVRAM marker regression, completed/success on `f348352a68648a35b06adbe56c87fdbffc91e6ab`.
- Wireless radio state regression `52548190918` and XY-C1 Firmware Validation `52548190932` completed/success on `7e43bd5a362248777a5be078db3f0c6c95a80ad3`. Those checks validate the same APCLI production snapshot implementation; later descendants corrected source-contract assertions. The marker run is the exact `f348...` check.
- Earlier failures were stale checker contracts: radio workflow looked in the wrong test source; modem/WISP scripts still expected split mode/MAN/WISP reads; WISP checker expected negative EINVAL although the API returns positive EINVAL. Follow-up checker changes and the exact `f348...` marker gate pass resolved the reported failures.
- No local checkout/host test, session-local MIPS cross-build, or physical-router test is claimed. XY-C1 is GitHub Actions firmware-validation evidence only, not hardware validation.

## Exact first action for the next GPT

1. Fetch live `main` and inspect Actions for the latest handoff checkpoint SHA; investigate only a concrete failing job.
2. Continue the WAN/APCLI audit at the next transition-action/caller boundary; first prove a reproducible status or errno mismatch and add a focused regression before changing production code.
3. A PENDING workflow does not block another independent safe task.
4. Before context exhaustion, finish the active source slice, commit its complete tree atomically, and update this handoff plus `dev_log.md` with exact SHA/test/CI evidence.

## Mandatory handoff checkpoint

At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. The checkpoint is mandatory; a document edit is conditional.

## Required execution rules

- Every logical fix is one atomic main commit, assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Before context exhaustion, finish the current safe slice and leave the precise next action here.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push or write the frozen backup branch. Fetch live `main` immediately before every write and set `expected_sha` to that head.
- Do not claim tests, commits, CI, firmware builds, artifacts, or hardware checks that were not actually completed.


## 2026-12-29 — Guest isolation first-errno and lock hardening checkpoint

- Live `main` at checkpoint: `103f47b826a034347158c6bc5f774193bd6a9b4e` (`test(wifi): preserve snapshot read error on release failure`). Parent: not reported.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; it was not modified.
- Wireless restart tail errno work: `79eae1b7ec88b40871a9d491417c3423b477c267` preserves the first failure errno across guest isolation, APCLI WAN reconciliation and IAPP; policy tests were added. Checker follow-ups: `4abb9691988b35b43db64364df95cf0f5f96acec`, `d6486010a051366acf1f766da023e8cc688935c8`, `7a331691bac51dbc8e743996c6cb328f6a19fb13`, `066dc655f50855f34ee06651b4a58d122cefe1e3`.
- iNIC lock security: `0b64984681da6461f73185e0cff96be55e76900e` requires root-owned sticky `/tmp` before opening the lifecycle lock inode and adds metadata regression cases.
- Guest isolation errno: `90691a5748fe94b059842215edd7735a391906af` records the original errno before diagnostic logging, carries it through fail-closed aggregation, and adds policy regressions. A follow-up checker-only commit `6b4d27583c19e831ea2229d46a53d749fdc804d4` updated the rollback assertion.
- The current continuation is to reset errno immediately before every guest isolation shell/module/config-state operation whose `-1` result is recorded, so stale errno cannot be mistaken for the cause. Its source/checker/test commit is the current `main` head recorded above; confirm its exact-SHA Actions before treating it as passing.
- Exact-head Actions on current `main`: HTTPD Authentication and Security Regression: in_progress (run 52544737493); AP/router mode checked-consumer regression: in_progress (run 52544737368); XY-C1 Firmware Validation: in_progress (run 52544737361); Process lifecycle inventory - 103f47b826a034347158c6bc5f774193bd6a9b4e: in_progress (run 52544737379); NVRAM transaction boundary audit: in_progress (run 52544737354); Wireless radio state regression: in_progress (run 52544737417); Process inventory and lifecycle fail-closed regression: in_progress (run 52544737348).
- Guest policy/rollback source commit `90691a5748fe94b059842215edd7735a391906af`: NVRAM transaction boundary audit: completed/success (run 52543076226); Process inventory and lifecycle fail-closed regression: completed/success (run 52543076504); Wireless DBDC production cross-build: in_progress (run 52543076431); XY-C1 Firmware Validation: in_progress (run 52543076336); iNIC signal lifecycle stability regression: completed/success (run 52543076210); Process lifecycle inventory - 90691a5748fe94b059842215edd7735a391906af: completed/success (run 52543076256); watchdog signal lifecycle stability regression: completed/success (run 52543076265); Wireless 802.1X boot rollback fail-closed regression: completed/success (run 52543076634); AP/router mode checked-consumer regression: completed/success (run 52543076212); Wireless radio state regression: completed/failure (run 52543076287); Wireless restart NVRAM marker failure regression: completed/success (run 52543076188); USB modem WDM/NDIS physical identity stability: completed/success (run 52543076666); HTTPD Authentication and Security Regression: completed/success (run 52543076310).
- iNIC lifecycle lock commit `0b64984681da6461f73185e0cff96be55e76900e`: iNIC signal lifecycle stability regression: completed/success (run 52541464222); AP/router mode checked-consumer regression: completed/success (run 52541464224); Process lifecycle inventory - 0b64984681da6461f73185e0cff96be55e76900e: completed/success (run 52541464275); HTTPD Authentication and Security Regression: completed/success (run 52541464220); NVRAM transaction boundary audit: completed/success (run 52541464311); Wireless DBDC production cross-build: completed/success (run 52541464517); XY-C1 Firmware Validation: completed/success (run 52541464356).
- Earlier product validation run states queried at handoff: DBDC cross-build jobs Build JCG-836PRO (BOARD_MT7615_DBDC)=in_progress/pending, Build JCG-Q10Pro (BOARD_MT7915_DBDC)=in_progress/pending; XY-C1 jobs Cross-build XY-C1 firmware=in_progress/pending; NVRAM boundary jobs nvram-transaction-boundary=completed/success.
- No local checkout/host execution, MIPS cross-build by this session, or physical-router validation is claimed. Only report firmware build or hardware validation when the relevant exact-SHA workflow/job has completed successfully.
- The checkpoint is mandatory; a document edit is conditional.
- First next action: inspect exact-SHA Actions for the current `main` head; fetch failed job logs and repair a concrete failure before starting another independent source slice. Then re-poll any earlier DBDC/XY-C1/NVRAM jobs still marked pending.

## 2026-12-29 — AP-client WAN coherent snapshot and audit checkpoint

- Source/test commit `4ad25190d640f202e0deb885d461334b83f1d1a4` fixes the APCLI split-generation mode/MAN/WISP read; the old snapshot ABI remains available.
- Six callback-driven regressions cover transaction ordering, AP-mode short-circuit, begin/read/end failures, invalid mode, cleared outputs and first-error preservation when release also fails.
- Checker/workflow descendants: `3cee3018c8c9f7d16a31e5652f3c3c2f18c6f35a`, `7e43bd5a362248777a5be078db3f0c6c95a80ad3`, `5eaf6110ae8d4be9a52b89b9e1f26014fdee517d`, `cc796f15708098179e7ac1bec2453d144a0940c0`, `f348352a68648a35b06adbe56c87fdbffc91e6ab`.
- Actions: run `52548797771` passed on exact SHA `f348...`; runs `52548190918` and `52548190932` passed on `7e43...`.
- APCLI status/errno audit found no further proven production defect; no speculative edits. No local build or physical-router verification is claimed.
- This checkpoint was prepared from source/checker baseline `f348352a68648a35b06adbe56c87fdbffc91e6ab`; its documentation commit is parented to the live main SHA fetched at checkpoint start.
- The checkpoint is mandatory; a document edit is conditional.
