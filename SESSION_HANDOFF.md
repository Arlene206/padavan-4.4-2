# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Main before the current Adbyby slice: `ebdb160c4b677f655eb9025264d8cc3d06657356`, which includes post-enumeration process-generation fixes for AliyunDrive WebDAV, AdGuardHome, AliDDNS, DNS Forwarder, DDNSTO, Aria2, Transmission, Dropbear, FRP, iperf3, Ralink IAPP and Redsocks.
- Develop on main only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged; review its unique patch for target OpenSSL/API compatibility before any port.
- No local checkout is available in this session. Do not claim local shell tests, MIPS firmware builds, target runtime or router validation.

## Active task

Complete Adbyby post-scan PID-generation validation and exact-head CI, then select the next uncovered add-on process scanner from the newest exact-source inventory artifact.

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

## Current Adbyby slice

- Inventory artifact #16149260801 records revision `ebdb160c4b677f655eb9025264d8cc3d06657356`. Inspection confirms `adbyby_process_snapshot()` validates each `pidof` PID independently and immediately appends it to public `adbyby_pids`/`adbyby_process_ids`; a later candidate executable lookup can reuse an earlier PID before the set is consumed.
- This slice stages the first-pass `PID:start_time` records privately, performs a complete second identity pass, drops only vanished PIDs and returns UNKNOWN for any still-existing candidate whose executable/generation no longer matches. Public arrays are published only after the full set succeeds.
- The stop-postcondition regression injects PID 123 reuse while PID 456's executable is inspected and requires UNKNOWN, no TERM/killall, and no DNS/firewall/cron cleanup. The existing process-lifecycle umbrella already runs both Adbyby start/stop tests on changes to these files.


## Verification boundary

- Ralink IAPP lifecycle #48017784661, Process inventory #48017784347 (artifact #16147384085), process fail-closed umbrella #48017784704 and AI docs #48017784565 passed on exact SHA `fc1cd4dc31c6b17c5847b73dc33f7305959a4ebc`.
- Redsocks lifecycle #48018944016, Process inventory #48018943898 (artifact #16149260801), AI handoff #48018943890 and HTTPD Authentication/Security #48018943916 passed on exact SHA `ebdb160c4b677f655eb9025264d8cc3d06657356`.
- On Adbyby SHA `091fe1584cc32d663a3c1a32326df1a45a809614`, the Adbyby stop lifecycle regression itself passed (including full-scan PID reuse and no-signal/no-cleanup assertions); Process inventory #48019893784 passed and produced artifact #16147989998.
- That Adbyby SHA's config workflow #48019893822 failed only at its static source contract, which still expected direct PID publication inside `adbyby_process_snapshot()`; the scanner now publishes from `adbyby_validate_process_candidates()`, and this follow-up updates the checker to enforce that contract. AI docs #48019893895 failed because the roadmap was 131758 UTF-8 bytes against its 131072-byte hard limit; this follow-up compacts the two overlapping newest entries.
- Process lifecycle umbrella #48019893732 and XY-C1 #48019893845 were still in progress at the latest poll. The next commit's exact-head checks must close the checker and documentation failures.
- No local checkout or local shell test was available. No full firmware/TRX build or physical-router L4 is claimed except the optional IAPP event-log host/MIPS compile step that passed in the IAPP workflow.

## Exact first action for the next GPT

1. Verify exact-head Adbyby config/checker, process lifecycle umbrella, Process inventory and AI docs for the checker/roadmap follow-up commit; inspect logs if any fail.
2. Confirm the inventory artifact #16147989998 is recorded against revision `091fe1584cc32d663a3c1a32326df1a45a809614`; after current Adbyby CI closes, use the latest exact-SHA inventory to pick the next uncovered scanner.
3. Check pending XY-C1 #48019893845 for the prior SHA separately; preserve frozen backup and do not claim target validation that was not performed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave this file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.
