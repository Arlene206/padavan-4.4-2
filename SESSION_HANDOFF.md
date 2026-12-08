# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Main before the current SmartDNS slice: `21916f5466a52762face4f694aa4d7c133fb5c84`, which includes full-scan PID-generation fixes for AliyunDrive WebDAV, AdGuardHome, AliDDNS, DNS Forwarder, DDNSTO, Aria2, Transmission, Dropbear, FRP, iperf3, Ralink IAPP, Redsocks, Adbyby and ZeroTier.
- Develop on main only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged; review its unique patch for target OpenSSL/API compatibility before any port.
- No local checkout is available in this session. Do not claim local shell tests, MIPS firmware builds, target runtime or router validation.

## Active task

Complete Shadowsocks full-scan PID-generation validation and exact-head CI, then use the current exact-source inventory to select the next uncovered process scanner.

Completed source slices:
- AliyunDrive WebDAV: `c35b308288592d75de2711989f9cd02e706c9e6b`, tests through `55d6e76f88ba18c9888f1b831852658f1130bd19`.
- AdGuardHome: `88f6afd0787c78ce9ff26c061fc8d3833c245fb3`.
- AliDDNS: `133e316735504dbfb540200dabb8828ad18ebb44`, checker/test follow-up through `296e05573b32ec6be8a7b0d93f917ed657c9089a`.
- DNS Forwarder: `46d83b8d3f6e1ee5b47e04359c35d127f9fea8f1` plus parser and fixture follow-ups; exact launch workflow #48013849430 passed on `2dc0442cf207e0f1e3216e77601cc53c8f9bb914`.
- DDNSTO: `2907b3800bcd52cce65ad26877c7524038db47bf`; exact DDNSTO run #48013252889 passed.
- Aria2: `8bab74ad328665c37a6ca66d387c35d13f1220c7`; private candidates, full-scan identity revalidation, final executable fence and PID 123/124 race.
- Transmission: `42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b`; full-scan identity revalidation and deterministic late-PID race.
- Dropbear: `862d1c9711659c8192749af7dcc42f2e0b6e7243`; full-scan identity and installed binary fence with late-PID regression.
- FRP: `4a7e7e8025ecb98e91ce27ef3b12192a0d39af01` full-scan snapshot fix; `e85ec2f285a0cb18dd8fd4ba550204ee3c9d6b0d` preserves the separate signal-time reuse regression after the added post-scan read.
- iperf3: `645b73f4d2613434f3173069d8b02842b4ce359e`; private candidates, complete after-scan PID/start_time revalidation, canonical binary path fence, and PID 330/331 deterministic race test. Exact iperf3, Process inventory, Process fail-closed and AI docs runs all passed on that SHA.

Current Ralink IAPP slice:
- `trunk/user/ralinkiappd/iappd.sh:process_state()` formerly appended matching PIDs to `iapp_process_ids` during the initial procfs walk; it did not revisit earlier process generations after inspecting later executable symlinks.
- This slice buffers `PID:start_time` privately, revalidates every original candidate with `iappd_process_identity` after full enumeration, drops only vanished directories, returns UNKNOWN with no public PID list for an extant changed/unreadable identity, and only publishes the complete verified set.
- The lifecycle regression mutates PID 123's start_time while PID 234's executable is inspected. It requires the injection marker, replacement record, UNKNOWN status and empty `iapp_process_ids`. Existing `.github/workflows/iappd-lifecycle.yml` already covers source/test shell syntax and lifecycle execution for push and pull_request.

The process scanner audit has since advanced through Redsocks and into Adbyby. The most recent inventory artifact is #16149260801 for exact SHA `ebdb160c4b677f655eb9025264d8cc3d06657356`; subsequent scanner conclusions must use the artifact generated for the corresponding exact source SHA.

## Completed Redsocks slice

- `trunk/user/redsocks/redsocks.sh` previously published each validated PID/start_time immediately, so later pidof/procfs candidate inspection could recycle an earlier PID after its first check. Both pidof-success and procfs-fallback paths now stage candidate pairs and share a complete second identity pass before publishing.
- Any extant changed/unreadable generation returns UNKNOWN with empty public PID arrays; only vanished/zombie candidates can be dropped. The regression deliberately changes PID 12345 while PID 23456's executable is inspected in both inventory paths and requires UNKNOWN with no partial arrays.
- Existing `.github/workflows/redsocks-lifecycle.yml` includes the source, lifecycle test and checker for push/pull_request.
- Exact Redsocks lifecycle #48018944016, Process lifecycle inventory #48018943898 (artifact #16149260801, revision `ebdb160c4b677f655eb9025264d8cc3d06657356`) and AI handoff #48018943890 passed on that exact SHA. HTTPD Authentication/Security #48018943916 also passed; XY-C1 #48018943906 remained in progress at last poll.

## Completed Adbyby slice

- Inventory artifact #16149260801 records source SHA `ebdb160c4b677f655eb9025264d8cc3d06657356`. The scanner now stages `PID:start_time` records and publishes only after complete second-pass identity validation; extant changed/unreadable candidates remain UNKNOWN with empty public arrays.
- Stop regression on source SHA `091fe1584cc32d663a3c1a32326df1a45a809614` proved PID 123 reuse while PID 456 was inspected blocks TERM/killall and DNS/firewall/cron cleanup. Checker and roadmap follow-up corrected the static contract and size cap.
- Exact follow-up SHA `533787c5f1521266f22206b22ceac041cb53c8a6`: Adbyby config #48020500720 and AI handoff #48020500801 PASS; 802.1x #48020500836, HTTPD security #48020500757 and MiniUPnP #48020500742/#48020500735/#48020500663 also PASS.
- Process lifecycle umbrella #48019893732 and inventory #48019893784 passed on Adbyby source SHA `091fe1584cc32d663a3c1a32326df1a45a809614`. XY-C1 #48019893845 remained in progress at the last poll; check separately and do not infer L3.

## Completed ZeroTier slice

- Inventory artifact #16147989998 is tied to source revision `091fe1584cc32d663a3c1a32326df1a45a809614`. It identifies `trunk/user/zerotier/zerotier.sh:zerotier_process_pids()` as still emitting each PID immediately after its individual identity check.
- This slice buffers each matched PID and `zt_match_start_final`, then performs a second complete identity pass before emitting any PID. Only a vanished original candidate can be dropped; a still-present changed/unreadable generation returns UNKNOWN without a partial PID list.
- A deterministic test mutates earlier PID 4321's `stat` generation and executable while later PID 4322 is inspected; `kill_z` refuses to signal either PID or wait/escalate from a mixed snapshot. Exact ZeroTier lifecycle #48021706308, Process inventory #48021711767 (artifact #16149948900) and AI docs #48021706294 passed on SHA `21916f5466a52762face4f694aa4d7c133fb5c84`. XY-C1 #48021706306 remains in progress; other concurrent current-head regressions #48021712014/#48021711544/#48021706304/#48021706446/#48021706262/#48021706282 passed.




## Completed SmartDNS slice

- Exact-source inventory artifact #16149948900 was generated by Process lifecycle inventory run #48021711767 for SHA `21916f5466a52762face4f694aa4d7c133fb5c84`.
- It identifies `trunk/user/smartdns/smartdns_process_lifecycle.sh:smartdns_process_scan_procfs()` as publishing each validated PID/start_time during the first procfs walk, without revisiting earlier generations after later executable/argv inspection.
- The fix stages private `PID:start_time` candidates and performs a full second identity pass before publishing `smartdns_process_ids` / `smartdns_process_pids`. An extant changed/unreadable candidate returns UNKNOWN with both public arrays empty; only vanished candidates can be dropped, and a scan whose entire original candidate set vanished remains UNKNOWN.
- The first SmartDNS commit `251ccec2827d091544cf41503ab790070826673a` contained an over-escaped Python checker delimiter; a follow-up corrects the checker to use actual newline escapes. Product source/test content is unchanged by that checker-only correction.
- A deterministic regression injects replacement of earlier PID 2355's start_time and executable while later PID 2356 is inspected. The required outcome is UNKNOWN with no partial public snapshot. The existing process lifecycle workflow includes SmartDNS source/test/checker paths for push and pull_request.
- Source/test commit `251ccec2827d091544cf41503ab790070826673a`; checker newline-escape correction `ea177d36ecf880a4540207f1f9df3f7dc6c7a21b`. On the latter SHA, AI handoff docs #48022869394 passed; SmartDNS lifecycle regression completed successfully within process-lifecycle job #48022869398, which remained in progress on its unrelated later checks.



## Current Shadowsocks slice

- `trunk/user/shadowsocks/scripts/shadowsocks_process_lifecycle.sh:ss_process_identity_snapshot()` already bracketed each candidate's executable/argv reads with a stable start_time, but it did not revalidate earlier accepted PIDs after later candidates were inspected.
- The current slice keeps the original `PID START_TIME` candidates private and performs a second full identity pass before publishing the snapshot. An extant changed/unreadable candidate produces UNKNOWN; only vanished candidate directories can be dropped, and all-candidate disappearance remains UNKNOWN.
- The deterministic regression changes earlier PID 5208's start_time while the later PID 5209 executable is inspected. It requires status UNKNOWN and verifies that the process snapshot did not publish the stale generation. The existing `.github/workflows/shadowsocks-lifecycle.yml` covers source/test/checker on push and pull_request.

## Verification boundary

- Ralink IAPP lifecycle #48017784661, Process inventory #48017784347 (artifact #16147384085), process fail-closed umbrella #48017784704 and AI docs #48017784565 passed on exact SHA `fc1cd4dc31c6b17c5847b73dc33f7305959a4ebc`.
- Redsocks lifecycle #48018944016, Process inventory #48018943898 (artifact #16149260801), AI handoff #48018943890 and HTTPD Authentication/Security #48018943916 passed on exact SHA `ebdb160c4b677f655eb9025264d8cc3d06657356`.
- Adbyby lifecycle/fail-closed umbrella #48019893732 and Process inventory #48019893784 (artifact #16147989998) passed on exact source SHA `091fe1584cc32d663a3c1a32326df1a45a809614`; checker/roadmap follow-up Adbyby config #48020500720 and AI docs #48020500801 passed on exact SHA `533787c5f1521266f22206b22ceac041cb53c8a6`.
- HTTPD security #48020500757, 802.1x #48020500836, MiniUPnP select #48020500742, NFQUEUE #48020500735 and UDP framing #48020500663 also passed on exact SHA `533787c5f1521266f22206b22ceac041cb53c8a6`.
- XY-C1 #48019893845 remained in progress on Adbyby SHA `091fe1584cc32d663a3c1a32326df1a45a809614` at last poll; inspect its final state separately.
- ZeroTier lifecycle #48021706308, Process inventory #48021711767 (artifact #16149948900) and AI docs #48021706294 passed on exact SHA `21916f5466a52762face4f694aa4d7c133fb5c84`. XY-C1 Firmware Validation #48021706306 remained in progress at last poll; its current job had only reached dependency installation, so no L3 result is claimed.
- SmartDNS helper/test regression passed its dedicated step in process-lifecycle job #48022869398 on exact SHA `ea177d36ecf880a4540207f1f9df3f7dc6c7a21b`; AI handoff docs #48022869394 passed. The broad process-lifecycle job #48022869398 remained in progress through later independent checks at last poll.
- Shadowsocks lifecycle, Process lifecycle inventory/fail-closed and AI docs exact-head checks are pending for the current source/test/checker/docs commit at creation. No local checkout/shell test, full firmware/TRX build or physical-router L4 is claimed.

## Exact first action for the next GPT

1. Fetch live main and inspect the exact-head Shadowsocks process lifecycle workflow, Process lifecycle inventory/fail-closed umbrella and AI docs; fix any failure on the exact SHA.
2. If Shadowsocks passes, inspect the freshest inventory artifact and choose the next unhandled concrete process-discovery race; do not treat lexical hits alone as defects.
3. Recheck XY-C1 #48022733149 for its final Build/TRX/artifact state. Preserve the frozen backup and do not claim local, firmware image or physical-router validation that was not performed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave this file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.
