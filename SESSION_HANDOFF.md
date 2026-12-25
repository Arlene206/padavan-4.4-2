# Cross-session execution mandate

## SESSION HANDOFF — 2026-12-25 (LAN DHCP-stop rollback safety)

Continue the same repository work on main only. Startup recovery, branch inventory and protected-backup checks were completed earlier; do not repeat them without drift evidence. Keep implementing bounded source defects with regression coverage. For each logical slice, create all blobs, one complete Git tree and one atomic commit; update main with force=false and expected_sha equal to the fetched parent. Never create branches or PRs, force-push, or publish partial commits. Check Actions for the exact resulting main SHA. PENDING checks do not block independent work. Before context exhaustion, leave one atomic main commit for each completed logical slice and an accurate checkpoint. Do not claim a local compile, firmware build, CI result or hardware validation that was not observed.

## Current repository state

- Repository: Arlene206/padavan-4.4-2. Main immediately before THIS FOLLOW-UP: a14956f26f42d513ed950151f9ced1b66b194313. The next session must fetch the live main ref; the handoff intentionally does not self-reference its own commit.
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

- Source: trunk/user/rc/src/net_lan.c, stop_lan() and full_restart_lan().
- stop_lan() receives the target operating mode. During AP-to-router transition it first stops the old AP DHCP client (udhcpc). If stop_udhcpc_lan() fails, stop_lan() returns before routes or the bridge/address are changed. However full_restart_lan() previously treated every router-mode stop_lan() error as a partial teardown and unconditionally called start_lan(0, 1), then restarted DNSMasq in router mode. That could reconfigure an interface still owned by the surviving/unknown old AP DHCP client, defeating the explicit fail-closed stop check.
- The fix moves implementation into private stop_lan_with_teardown_state(), resets an optional out-flag before preflight and sets it only after successful stop_udhcpc_lan(). The exported stop_lan(int) ABI remains as a wrapper. full_restart_lan() now restores router LAN addressing and DNSMasq only when teardown passed that client-stop gate; on early client-stop failure it preserves bridge/address state and leaves DNSMasq stopped. AP-mode restoration remains in its existing in-function recovery path.
- Regression: lan_restart_policy.h and tests/lan_restart_policy.c cover router/AP target mode and preflight-complete/incomplete combinations. lan-bridge-init-waits.yml compiles the GNU89/Werror/ASan/UBSan policy test and runs scripts/check_lan_restart_dhcp_stop_recovery.py, with both new inputs included in push and PR path filters.
- Source-structure checks for the stop-stage transition and fail-closed router/DNSMasq recovery passed. On exact SHA 166264abdb84cb6dc6748e764101065aec64a7a1, the new GNU89/Werror/ASan/UBSan LAN stop-stage test and scripts/check_lan_restart_dhcp_stop_recovery.py passed. Follow-up commit a14956f26f42d513ed950151f9ced1b66b194313 fixed the first set of dependent contracts: detect-internet-signal-stability run 51834841027, lan-bridge-init-waits run 51834841023, dnsmasq-lifecycle run 51834840893 and ai-handoff-docs run 51834841026 passed; the handoff validator is now green. WAN DHCP run 51834841090 still failed at `scripts/check_lan_dhcp_deconfig.py:816` because two additional assertions still referred to the removed public stop_lan implementation and an unconditional router-mode restore gate. HTTPD security run 51834840992 failed in step 22 because its embedded DNSMasq source checker still required the old unconditional `if (dnsmasq_status == 0)` condition. XY-C1 firmware validation run 51834841073 remained IN_PROGRESS at latest poll. This follow-up updates those two remaining source contracts and adds assertions for the explicit LAN restart policy gates. No local full firmware build/compiler run is claimed.

## Exact first action for the next GPT

1. Inspect exact-head wan-dhcp-callback-stability, httpd-security and ai-handoff-docs Actions for this follow-up. The WAN DHCP checker must retain its AP client-stop and postcondition order checks while parsing the stage-aware private core; HTTPD must require the router/DNSMasq policy gates, not an unconditional restart. Inspect any other action triggered by these checker/workflow changes.
2. Recheck XY-C1 run 51834841073 for exact SHA a14956f26f42d513ed950151f9ced1b66b194313 and the new exact-head production build after this follow-up. L3 remains established only by the separate 3b277 production SHA whose build, TRX and artifact all passed; do not infer it from checker-only jobs.
3. Continue P1 network/wireless/router-state review with a distinct caller-backed defect. Do not re-audit completed WAN6/WDS snapshots absent new evidence.

### Mandatory handoff checkpoint

Every session MUST inspect the live repository state and reconcile exact-head Actions before ending or before context exhaustion. The checkpoint is mandatory; a document edit is conditional. If the handoff, roadmap and dev log remain accurate, leave them untouched and do not create a documentation-only commit. Record a material CI transition or new first action with the next code milestone.

## Verification boundary

- This commit changes production RC C and host policy coverage, not the WDS/WAN6 snapshot baselines. Its full firmware build and all exact-head Actions are pending until observed.
- No physical router test was performed. L4 remains NOT VERIFIED.
- Preserve public RC entry points and GNU89 compatibility. Keep related tests and workflow path filters as first-class dependencies.
- Do not add a documentation-only commit merely to write the resulting main SHA or CI completion back into this file. Reconcile exact results live on the next pass and include any material correction with the next code milestone.
