## Current repository state

- Live main at the start of this task: 119b8b2122223ca892aefbc2bba1d05899fed377. WDS1–WDS3 target-interface lookup is implemented by b8e77570e20f77b503aec49a992c936b4323947b; its focused host regression passes in Wireless run #47632337617 on source-equivalent tree 506c2784e71d75adb547aa4ff21f9360d37f7465.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807 and is read-only.
- Main-only development. Use complete Git data trees, one atomic main commit per logical task and a non-forced expected-SHA update. No feature branches, PRs, history rewriting or force pushes.

## Active task

1. This task fixes the MLME display/LED mismatch: is_radio_on_wl()/is_radio_on_rt() previously gated MLME state on the primary AP VIF only, while wireless_radio_power_status() already takes a checked snapshot of all seven main/guest/APCLI/WDS interfaces. For WDS1–WDS3-only operation, the actual LED caller in rc.c could therefore show OFF while radio state was ON.
2. The MLME branches now use wireless_radio_power_status() and a fail-closed boolean projection. Non-MLME driver branches retain their existing all-VIF OR behavior. Regression covers ON, OFF, positive error and negative error projection; workflow source contract ties both accessors to the actual LED consumer.
3. Verify exact-head Wireless radio Actions, workflow-size guard and AI handoff on the new main SHA. The Wireless job must compile/run wireless_radio_policy.c and pass the accessor/LED contract.
4. The WDS host selector test passed in #47632337617. Its firmware validation run #47632605309 on e1c9598829175dd731116ad6b4f8bf076d00b4fc remains in progress at Build XY-C1 at last inspection; TRX and artifact upload are pending. The documentation-only descendant 119b8b2122223ca892aefbc2bba1d05899fed377 has XY-C1 PASS overall but Build/TRX/artifact were intentionally skipped. Do not claim WDS L3 until the source-equivalent Build/TRX/artifact steps all PASS.
5. Continue an independent caller-backed task while CI is pending; inspect exact failed job logs before edits. Preserve PPP/L2TP conservative UNKNOWN-to-PPP_WAIT behavior absent a concrete defect.

## Verification boundary

- WDS lookup source/header/test are in main. Wireless #47632956039 PASS on 119b8b2122223ca892aefbc2bba1d05899fed377, covering host regression and symmetric push/pull path-contract. AI handoff #47632956050 and workflow size #47632956125 also PASS on that SHA.
- XY-C1 #47632605309 remains IN_PROGRESS on source SHA e1c9598829175dd731116ad6b4f8bf076d00b4fc. Build XY-C1 was still running; TRX verification/artifact upload had not started. XY-C1 #47632956088 on 119b8b2122223ca892aefbc2bba1d05899fed377 completed PASS with Build/TRX/artifact SKIPPED because that commit changed only CI/docs metadata, not firmware source.
- PPP peer-DNS source fa632c5481caa1a84c1cf2b74d17613e40e14e17: WAN callback #47630269143 and XY-C1 #47630269064 Build/TRX/artifact PASS. L3 verified only for that PPP DNS source.
- Radio aggregate source 58061d724a41bd5e51f0ea3d1cd4b8b241c51729: Wireless #47631492207 and XY-C1 #47631492078 Build/TRX/artifact PASS. Later shared WDS selector requires its own exact-source firmware proof.
- Production compatibility remains Linux 4.4/MIPS/uClibc/GNU89. No local target build or physical-router result is claimed. Hardware L4 is NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and enumerate push Actions for that exact SHA. Check Wireless radio state, AI handoff and workflow-size first; inspect the XY-C1 run and determine whether the source-equivalent WDS selector build completed with TRX/artifact PASS. Then verify the new MLME display/LED regression on its exact head. If any required run is pending, continue another independent source caller; never attribute a skipped or unrelated-SHA build to the WDS selector. Keep the backup branch untouched.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to add a timestamp.

# Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs, one complete tree and one atomic main commit per logical task. Move main only with a non-forced expected-SHA compare-and-swap. Do not alter the frozen backup. Do not ask the user what to do next.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
