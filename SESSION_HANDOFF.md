# Current handoff — 2026-11-30

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`; live main at this checkpoint parent: `6f053e714e7c6e62b23c2854afeb4ad0af920200` (`test(rc): align conntrack refresh source contracts`).
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it read-only.
- Startup recovery and bootstrap/protocol/handoff reading were completed once in this continuing project. Do not repeat those completed audits.
- The netfilter conntrack gate is implemented in `e1d82bf5ad4bd1a3251473fd02148fd79ddf3a48`; the follow-up `6f053e714e7c6e62b23c2854afeb4ad0af920200` repaired the notification path list, router-mode source contract and active handoff contract.

## Active task
- Repair a stale source assertion in `scripts/check_modem_wan_start_status.py`. The `RCN_RESTART_NETFILTER` handler correctly captures `reload_nat_modules()` in `nat_module_status` so conntrack flushing can require mode, NAT-helper and firewall success. The separate `RCN_RESTART_FIREWALL` event still directly merges `reload_nat_modules()`. The checker incorrectly required two identical direct-call expressions and zero assignment-form calls; it must assert one direct call and one captured-and-merged status.
- This is a checker correction only. Do not change the production conntrack gate unless a new source defect is demonstrated.

## Verification boundary
- On `6f053e714e7c6e62b23c2854afeb4ad0af920200`:
  - PID 1 notification queue #46552362699 PASS, including all GNU89/ASan/UBSan policy tests and the conntrack gate regression.
  - AI handoff documentation #46552362378 PASS.
  - Router-mode update #46552362479 PASS.
  - MiniUPnP select #46552362519, MiniUPnP NFQUEUE/SSDP #46552362681, MiniUPnP UDP #46552362414 and 802.1x #46552362604 PASS.
  - Firewall Startup #46552362475 FAIL and USB modem identity #46552362481 FAIL at the same stale `check_modem_wan_start_status.py` assertion near line 1478. Their preceding C tests, firewall runtime regressions and other source contracts passed. The remaining assertion expected two direct `reload_nat_modules()` merge expressions; the actual production code has one direct standalone-firewall merge plus one captured netfilter status merge.
  - XY-C1 Firmware Validation #46552362493 was IN_PROGRESS at the last observation. WAN route #46552362521 and Process inventory #46552362372 were also IN_PROGRESS. No Build/TRX/artifact PASS is claimed for this head.
- Earlier source SHA `24e111fc18cb24d5989602721846407bb47c36ae` has exact XY-C1 run #46550682044 SUCCESS, but it predates the later conntrack-gate production change and does not validate `e1d82bf` or its descendants.
- No local checkout, local C compilation or local firmware build is claimed. GitHub Actions are the test/build evidence available in this session; physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT
1. Refresh live main and inspect exact-SHA Firewall Startup, USB modem identity and XY-C1 Actions for the checker correction commit. If any fails, inspect the first failing job step and correct only the demonstrated contract/defect.
2. For the exact current source SHA, require XY-C1 Build, TRX verification and artifact upload all PASS before claiming firmware L3.
3. Recheck the NVRAM transaction boundary run and remaining pending current-head checks; pending unrelated jobs do not block independent work.
4. Then continue with the next concrete userland stability/security defect, with a focused regression and one complete atomic commit.

## Mandatory handoff checkpoint
The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Constraints
- Do not modify the frozen backup branch.
- Do not force-push, publish partial multi-file commits or infer PASS from PENDING/CANCELLED runs.
- Prefer source fixes and regression tests over repeated analysis, audits or documentation-only churn.

# Cross-session execution mandate
Continue the same implementation stream across GPT conversations. For one logical change, create all blobs, one complete Git tree and one commit parented to live main; update main with `force:false` and `expected_sha`. Before context exhaustion, finish the safe slice, verify exact-SHA Actions and leave the next GPT a precise first action. Do not ask the user what to do next.
