## Current repository state

- Live main is `3ded0252bc029910eaf1a2062c409252170931c1`; it is a documentation-only descendant of production-source SHA `9e0898800a92bb920ac9ffa326271b0581752456`.
- PPP/L2TP WAN process UNKNOWN and neutral state-10 UI were added in `b912884a8e3af89de40248523147c1b45363f424`, corrected by `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`; the PDNSD registered ASP status hook was fixed in `9e0898800a92bb920ac9ffa326271b0581752456`. `web_ex.c` now has no legacy `pids()` call; all process probes use tri-state `pids_presence()`.
- Exact HTTPD #47636643374 PASS on source SHA `9e0898800a92bb920ac9ffa326271b0581752456`, including PPP WAN UNKNOWN and generic service-status integration; workflow-size #47636643365 PASS. Exact AI handoff #47636773196 PASS on current docs commit `3ded0252bc029910eaf1a2062c409252170931c1`.
- XY-C1 #47636643426 validates production source SHA `9e0898800a92bb920ac9ffa326271b0581752456`; last inspection had Build XY-C1 in progress, while TRX verification and artifact upload were pending. This is the only outstanding firmware L3 gate for both WAN and PDNSD changes; do not infer L3 from host checks.
- WDS1–WDS3 selector is L3 VERIFIED on `e1c9598829175dd731116ad6b4f8bf076d00b4fc`, XY-C1 #47632605309 Build/TRX/artifact PASS. MLME display/LED is L3 VERIFIED on `7a56680cef167907a6422c32f5e811c8c7427e41`, XY-C1 #47633450798 Build/TRX/artifact PASS. Seven-VIF aggregate test/check exact-main Wireless #47634299283 PASS.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. Main-only, one atomic main commit per logical task, full Git tree and non-forced expected-SHA update; no branches/PRs/force-push.

## Active task

1. `web_ex.c` now uses tri-state process presence for PPP/L2TP and every registered process-status hook, including legacy `pdnsd_status`. The current `Shadowsocks.asp` does not call `pdnsd_status`; the hook is retained for compatibility with older/custom templates.
2. Harden the HTTPD source contract so any future `pids()` Boolean-adapter call anywhere in `web_ex.c` fails the regression. This is test-only; it does not change firmware production inputs.
3. Keep checking XY-C1 #47636643426 on production SHA `9e0898800a92bb920ac9ffa326271b0581752456`; claim L3 only after Build, TRX verification and artifact upload all pass. Hardware/router L4 remains unverified.

## Verification boundary

- PPP WAN UNKNOWN policy, renderer and source/path contract: HTTPD #47636385054 PASS on `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`.
- PDNSD + all HTTPD process-status contracts: HTTPD #47636643374 PASS on `9e0898800a92bb920ac9ffa326271b0581752456`; focused PPP and generic process status steps both passed. Workflow-size #47636643365 PASS.
- AI handoff initially failed #47636643322 on `9e0898800a92bb920ac9ffa326271b0581752456` because the handoff omitted the exact validator phrase. The documentation-only commit `3ded0252bc029910eaf1a2062c409252170931c1` restored the literal `one atomic main commit` wording; exact AI run #47636773196 PASS.
- XY-C1 #47636643426 on production SHA `9e0898800a92bb920ac9ffa326271b0581752456`: Build was in progress at last inspection; TRX and artifact pending. This is not yet L3 VERIFIED.
- Seven-VIF Wireless #47634299283 PASS; WDS and MLME remain L3 VERIFIED on their exact source SHAs as listed above. Hardware/router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and exact-head Actions for the test-contract commit from this session. Verify HTTPD #47636643374 and AI #47636773196 remain PASS; verify the new whole-`web_ex.c` no-`pids()` assertion passes; check workflow-size. Then inspect XY-C1 #47636643426 on production SHA `9e0898800a92bb920ac9ffa326271b0581752456` until Build, TRX verification and artifact upload all reach PASS. Do not claim L3 before that same-SHA evidence. Then continue a distinct caller-backed reliability fix.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and exact-head CI. Record PENDING→PASS/FAIL only when it changes the active task or next action. If all facts remain accurate, make no checkpoint commit.

# Cross-session execution mandate

Every logical task must produce one atomic main commit: create one complete Git tree containing all files for that task and create one commit from that tree; update main non-forcibly with the expected previous SHA. Never split one task into per-file commits, never force-push, and never modify the frozen backup.

Before context exhaustion, finish a safe slice, commit it, inspect exact-SHA Actions and leave the next GPT a concrete first action, commit SHA, test result and CI boundary.
