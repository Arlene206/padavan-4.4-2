## Current repository state

- Live main at the start of this checkpoint: 7a56680cef167907a6422c32f5e811c8c7427e41. The shared WDS1–WDS3 target lookup fix is in b8e77570e20f77b503aec49a992c936b4323947b; host selector regression #47632337617 passed on source-equivalent tree 506c2784e71d75adb547aa4ff21f9360d37f7465.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807 and is read-only.
- Main-only development; use complete Git data trees, one atomic main commit per logical task and non-forced expected-SHA updates. No feature branches, PRs, history rewriting or force pushes.

## Active task

1. This follow-up expands the checked radio aggregate regression to exercise every one of the seven VIF slots, including WDS1, WDS2 and WDS3, and statically binds both 2.4/5 GHz production interface arrays to all seven names.
2. The preceding production fix makes MLME is_radio_on_wl()/is_radio_on_rt() display accessors call wireless_radio_power_status() and fail closed for probe/NVRAM errors; this fixes the WDS-only front-panel LED mismatch in rc.c. Wireless #47633450791 passed on source SHA 7a56680cef167907a6422c32f5e811c8c7427e41, including GNU89 policy build/runtime and LED caller source contract.
3. The WDS selector production source is L3 verified: XY-C1 #47632605309 completed PASS on source SHA e1c9598829175dd731116ad6b4f8bf076d00b4fc, with Build XY-C1, TRX verification and artifact upload all PASS. Artifact #15980399215 is 12,953,769 bytes (SHA-256 be6d4dccbff6e1b931722034f85d6a211df9f9d89eedbbe20cfb1a61a9a03d1e). Later commits through 7a56680 did not alter the WDS production source; the new MLME display fix still needs the exact-head XY-C1 run.
4. XY-C1 #47633450798 on 7a56680cef167907a6422c32f5e811c8c7427e41 remained in Build XY-C1 at last inspection; TRX and artifact are pending. Do not claim L3 for the display fix until all three steps pass on the same production SHA.
5. Continue an independent caller-backed task while CI is pending; inspect exact failed logs before edits. No local target build or router flash is claimed.

## Verification boundary

- Wireless #47633450791 PASS on exact source SHA 7a56680cef167907a6422c32f5e811c8c7427e41. This includes GNU89/Werror compile and runtime of wireless_radio_policy.c, fail-closed display projection cases, all-VIF control contract and actual LED consumer assertions.
- AI handoff #47633450750 PASS and workflow-size #47633450878 PASS on the same SHA.
- WDS selector L3 VERIFIED for b8e77570e20f77b503aec49a992c936b4323947b and its production-source descendant e1c9598829175dd731116ad6b4f8bf076d00b4fc: XY-C1 #47632605309 Build/TRX/artifact all PASS; artifact #15980399215 (12,953,769 bytes).
- Current MLME display/LED source SHA 7a56680cef167907a6422c32f5e811c8c7427e41: Wireless L2 PASS; XY-C1 #47633450798 in progress at Build, TRX/artifact pending.
- HTTPD #47633450792, watchdog #47633450951, iNIC #47633450774, AP/router mode #47633450953, Process lifecycle inventory #47633450836, MiniUPnP UDP/NFQUEUE/select-FD #47633450863/#47633450898/#47633450829, 802.1x #47633450890, Wireless restart markers #47633450853, USB modem #47633450784 and workflow size #47633450878 completed PASS on 7a56680. NVRAM transaction boundary #47633450823 and Process inventory/lifecycle #47633450826 were still in progress at last inspection.
- PPP peer-DNS L3 remains verified only for source fa632c5481caa1a84c1cf2b74d17613e40e14e17 (#47630269143 + #47630269064).
- Production compatibility remains Linux 4.4/MIPS/uClibc/GNU89. Hardware L4 is NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and enumerate push Actions for that exact SHA. Inspect Wireless, AI handoff and workflow-size first, then XY-C1 Build/TRX/artifact for the MLME display source. Verify the expanded seven-slot aggregate regression on its exact Wireless head. Continue independent work while any exact-head run is pending; do not alter the frozen backup or attribute a skipped firmware build to production source.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head CI before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to add a timestamp.

# Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs, one complete tree and one atomic main commit per logical task. Move main only with a non-forced expected-SHA compare-and-swap. Do not alter the frozen backup. Do not ask the user what to do next.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
