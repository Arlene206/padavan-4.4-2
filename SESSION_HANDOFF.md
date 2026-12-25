# Cross-session execution mandate

## SESSION HANDOFF — 2026-12-25 (LAN DHCP-stop rollback safety)

Continue the same repository work on main only. Startup recovery, branch inventory and protected-backup checks were completed earlier; do not repeat them without drift evidence. Keep implementing bounded source defects with regression coverage. For each logical slice, create all blobs, one complete Git tree and one atomic commit; update main with force=false and expected_sha equal to the fetched parent. Never create branches or PRs, force-push, or publish partial commits. Check Actions for the exact resulting main SHA. PENDING checks do not block independent work. Before context exhaustion, leave one atomic main commit for each completed logical slice and an accurate checkpoint. Do not claim a local compile, firmware build, CI result or hardware validation that was not observed.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Main immediately before THIS FOLLOW-UP: d12ae5dcf148806e4eabcd4f3b98db045f135e44. The next session must fetch the live main ref; the handoff intentionally does not self-reference its own commit.
- Protected archival backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never modify it.
- Startup protocol and one-time recovery are complete. Main-only atomic commits; expected-SHA non-force ref updates.
- Meaningful production source baselines: WDS atomic startup-selector snapshot 49d1dcd7d0ec14871f089049c9a1bb98f1618c04; transactional WAN6 startup snapshot b05d71105a31c4e39569565a98ef02a7ca268bc8.
- L3 production validation is CONFIRMED on production SHA 3b277fbaab8ca63717039dbcacec90a0b6caa1da: XY-C1 run 51831220389 passed Build, TRX verification and artifact upload. Artifact 17865658984 is 13,030,570 bytes, digest sha256:64fbdc8931dbd5acad7394d3d2495ba49e0a65ddd5976cb0ad7e6aeda2c316d0. On the same SHA, IPv6 run 51831220431 passed service-type plus GNU89/Werror/ASan/UBSan WAN6 startup-snapshot regression and integration.
- Physical-router L4 remains NOT VERIFIED.

## Completed immediately before the current LAN fix

- Commit cf847d461089b028c8e7cc62400674be80c4e5d5 corrected the remaining inline SIT function extractor in .github/workflows/wan-route-status.yml to inspect start_sit_tunnel_with_snapshot() rather than the public compatibility wrapper.
- Exact push-head checks for cf847d461089b028c8e7cc62400674be80c4e5d5: 12/12 workflows completed successfully. WAN route run 51832149312 passed step 70, including result propagation and cleanup ordering. AI handoff, HTTPD, 802.1x, workflow-size and all completed MiniUPnP suites also passed.
- XY-C1 run 51832149132 passed host validation but correctly skipped Build, TRX and artifact upload because cf847 was checker/workflow-only and had no production-source change. Do not treat it as new L3 evidence; the separate 3b277 production SHA above is the verified build baseline.

## Active task

- Process inventory exact-head run 51835569978 on checker-only SHA 813e706f0d891032097eaceebaf70b09fde03b failed only in a late LAN transaction assertion: line 1890 still extracted `stop_lan(int is_ap_mode)`, which is now an ABI wrapper and therefore contains no `notify_pause_detect_internet()` call. The preceding process, DHCP identity, WAN/LAN stop-order and stage-aware restart assertions all passed. This follow-up retargets the final transaction slice to the private `stop_lan_with_teardown_state()` body. The production LAN source remains validated at L3 by XY-C1 run 51834276503 on SHA 166264abdb84cb6dc6748e764101065aec64a7a1 (Build/TRX/upload PASS; artifact 17867674282).


- Source: trunk/user/rc/src/net_lan.c, stop_lan() and full_restart_lan().
- stop_lan() receives the target operating mode. During AP-to-router transition it first stops the old AP DHCP client (udhcpc). If stop_udhcpc_lan() fails, stop_lan() returns before routes or the bridge/address are changed. However full_restart_lan() previously treated every router-mode stop_lan() error as a partial teardown and unconditionally called start_lan(0, 1), then restarted DNSMasq in router mode. That could reconfigure an interface still owned by the surviving/unknown old AP DHCP client, defeating the explicit fail-closed stop check.
- The fix moves implementation into private stop_lan_with_teardown_state(), resets an optional out-flag before preflight and sets it only after successful stop_udhcpc_lan(). The exported stop_lan(int) ABI remains as a wrapper. full_restart_lan() now restores router LAN addressing and DNSMasq only when teardown passed that client-stop gate; on early client-stop failure it preserves bridge/address state and leaves DNSMasq stopped. AP-mode restoration remains in its existing in-function recovery path.
- Regression: lan_restart_policy.h and tests/lan_restart_policy.c cover router/AP target mode and preflight-complete/incomplete combinations. lan-bridge-init-waits.yml compiles the GNU89/Werror/ASan/UBSan policy test and runs scripts/check_lan_restart_dhcp_stop_recovery.py, with both new inputs included in push and PR path filters.
- The LAN stop-stage production fix remains commit 166264abdb84cb6dc6748e764101065aec64a7a1. Checker follow-ups a14956f26f42d513ed950151f9ced1b66b194313, 600b4cf2f0012cefd10d5a8c3d65802f46c39206 and 813e706f0d891032097eaceebbeaf70b09fde03b retargeted the DHCP, bridge, DNSMasq, detect-internet, HTTPD and Process lifecycle contracts. On exact SHA 813e706f0d891032097eaceebbeaf70b09fde03b, workflow-size guard 51835570017, HTTPD security 51835570014, AI handoff 51835569993, service-lifecycle ESRCH 51835569999, LLTD lifecycle 51835569917, all triggered MiniUPnP suites and 802.1x 51835569949 passed. WAN route run 51835569966 failed at inline checker line 503 because a second AP-gateway cleanup extractor still selected the public stop_lan() wrapper; this follow-up retargets that extractor to the private core. Process lifecycle run 51835569978 and XY-C1 build run 51835569942 were IN_PROGRESS at last poll.
## Exact first action for the next GPT

1. Inspect exact-head WAN route run for this follow-up; require the LAN stop and AP gateway cleanup source contracts to read the private staged body while retaining the public ABI delegation assertion. Also inspect Process lifecycle run 51835569978 for exact SHA 813e706f0d891032097eaceebbeaf70b09fde03b.
2. Recheck XY-C1 run 51835569942 on exact SHA 813e706f0d891032097eaceebbeaf70b09fde03b. Record L3 only when Build, TRX verification and artifact upload all pass on that same SHA; 3b277fbaab8ca63717039dbcacec90a0b6caa1da remains the independently confirmed prior L3 baseline.
3. Continue with a distinct caller-backed P1 network/wireless/router-state defect, without repeating the completed WAN6/WDS snapshot audits.

### Mandatory handoff checkpoint

Every session MUST inspect the live repository state and reconcile exact-head Actions before ending or before context exhaustion. The checkpoint is mandatory; a document edit is conditional. If the handoff, roadmap and dev log remain accurate, leave them untouched and do not create a documentation-only commit. Record a material CI transition or new first action with the next code milestone.

## Verification boundary

- This follow-up changes only source-contract checkers, workflow validation and handoff records; no production C was changed. The production LAN stop-stage fix remains at 166264abdb84cb6dc6748e764101065aec64a7a1.
- No local checkout/compiler or full firmware toolchain was available; no local compile or firmware build is claimed. Exact-head GitHub Actions after this follow-up are pending.
- No physical router test was performed. L4 remains NOT VERIFIED.
- Preserve public RC entry points and GNU89 compatibility. Keep checker scripts and workflow path filters synchronized. Never modify the protected backup.
- Do not create a documentation-only commit merely to record a resulting main SHA or CI completion. Reconcile material changes with the next code milestone.
