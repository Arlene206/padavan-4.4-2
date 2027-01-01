# Cross-session execution mandate

## Current repository state

- Live source baseline: 39afa78ecd8b672205e4e309bebd1c89a4890ba7. This handoff repair is a documentation-only child commit. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable and read-only.
- The previous product slice, service lifecycle snapshot-release errno preservation, is complete: source commit 5969e5091d2c419d19e36e08cce3fd20f85250a4; test/checker/workflow follow-up 18ce03a4b04db049e9c1b64bb5519baac742dd8d. Its exact Service lifecycle ESRCH regression #53198143190 PASS, including GNU89 compile, ASan/UBSan runtime and source contract. Process lifecycle inventory #53198143171 PASS; process inventory/fail-closed #53198143157 ultimately PASS; watchdog #53198143169, LLTD #53198143159, AP/router #53198143239, HTTPD #53198143199 and workflow-size guard #53198143210 PASS on 18ce03a. XY-C1 #53198143183 succeeded but Build XY-C1/TRX/artifact steps were skipped because the production-input detector found no changed production inputs relative to its comparison base; this is not L3.
- Current product source commit 39afa78ecd8b672205e4e309bebd1c89a4890ba7 (fix(rc): preserve firewall restore command errno) fixes firewall_restore_core_table(): it now captures errno immediately after doSystem(), allows diagnostic logging to run, then maps the command status and restores the originating errno through firewall_command_status_callback_result(). The helper and test cover system(-1)/EACCES, ordinary nonzero child exit, signal termination, and successful no-op preserving errno. Exact Firewall Startup run #53198393451 PASS, including the new callback errno source contract and focused policy regression.
- Other exact 39afa actions already PASS: Process lifecycle inventory audit #53198393513; IPv6 service-type checked-read #53198393458; AP/router checked-consumer #53198393524; HTTPD #53198393552; FULLCONENAT lifecycle #53198393463; VPN server lifecycle #53198393549; WAN DHCP callback state #53198393501; workflow file-size guard #53198393468. At last poll XY-C1 #53198393537 and Wireless DBDC #53198393508 were IN_PROGRESS; NVRAM audit #53198393502 and WAN route #53198393526 were IN_PROGRESS. Poll by exact head SHA before reporting them.
- AI handoff documentation contract had a confirmed documentation-only FAIL twice: #53198288108 on f4edac3 and #53198393527 on 39afa78. Both failed the same check because the current handoff omitted the required “Mandatory handoff checkpoint” section. This commit restores the exact required section and headings; its own exact-head AI documentation Action must pass before marking repaired.
- Earlier Firewall Startup history: e2d432a added independent RWFS/USB-storage Optware listener-revoke probes; 03b60bf and 7c9a551 corrected stale source contracts; 5708aab extended errno boundary tests. Firewall Startup #53197862869 PASS on 5708aab; #53197399442 PASS on 7c9a551. These are historical, not current-main build validation.
- GPIO/RC LED regression successes remain tied to older SHAs: GPIO scanner #53195805655 on aef17c8 and #53195897475 on 3b936f5; RC LED boot #53195805621 on aef17c8.
- No local checkout/compiler/cross-toolchain or physical router is available. No hardware L4 result is claimed. Current exact-main XY-C1 Build/TRX/artifact L3 is pending until the current production-input run executes all three steps successfully on one exact SHA.

## Active task

### Finish exact-head CI and continue P1 service/network status propagation

The firewall restore errno fix is committed at 39afa78 and its focused Firewall Startup workflow passes. The service lifecycle probe errno fix and its tightened injected-release tests also pass on 18ce03a.

First repair the handoff CI failure with this document-only commit, then confirm the exact-head AI documentation contract. Poll XY-C1 #53198393537, DBDC #53198393508, NVRAM #53198393502 and WAN route #53198393526 on 39afa78; inspect any failed job's first causal step and logs. While jobs are pending, continue a distinct caller-backed P1 review from REFACTOR_ROADMAP.md, preserving first-error and fail-closed behavior. Do not reopen the completed WAN/DHCP/WINS identity audits, GPIO/RC LED slice, service lifecycle snapshot-release errno paths, or the firewall restore errno path without new evidence.

## Verification boundary

- Service lifecycle fix: #53198143190 PASS on 18ce03a, and process inventory tests #53198143157 / #53198143171 PASS on that SHA.
- Firewall restore errno fix: #53198393451 PASS on 39afa78, including the new callback errno source contract and policy regression.
- Exact 39afa PASS: #53198393513, #53198393458, #53198393524, #53198393552, #53198393463, #53198393549, #53198393501, #53198393468. Exact 39afa IN_PROGRESS at checkpoint: XY-C1 #53198393537, Wireless DBDC #53198393508, NVRAM audit #53198393502, WAN route #53198393526. Exact AI doc run #53198393527 FAILED on the missing handoff checkpoint heading; fixed by this commit, but not yet validated on this commit.
- Exact XY-C1 #53198143183 on 18ce03a was host-only: Build XY-C1, TRX output verification and artifact upload were skipped. Do not classify this as L3. A previous XY-C1 #53197862647 completed all production build/TRX/artifact steps on 5708aab but predates later production changes and cannot validate current main.
- DBDC #53198028794 and XY-C1 #53198028804 remained stale IN_PROGRESS records on 5969e509 at the last poll; current source validation is #53198393537 / #53198393508 on 39afa78.
- No local C/Python tests or firmware builds are claimed. Completed host tests above ran in GitHub Actions. Physical-router L4 is NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and backup refs; never assume this handoff repair remains the tip.
2. Poll the AI handoff documentation Action triggered by this commit. If it fails, read the first failing step/log and correct the handoff/checker contract.
3. Poll XY-C1 #53198393537, DBDC #53198393508, NVRAM #53198393502 and WAN route #53198393526; confirm each head_sha remains 39afa78 or identify its new current-main replacement. Continue independent work while pending.
4. Start one distinct caller-backed P1 slice from REFACTOR_ROADMAP.md. Inspect caller, callee, existing tests and workflow coverage; modify source, add focused regression, atomically commit, then check exact-SHA Actions.
5. Before context exhaustion, checkpoint exact main SHA, test/CI results and one concrete next task. Never report skipped firmware build, TRX, artifact or hardware steps as PASS.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and relevant exact-head Actions before ending. Record material transitions such as a relevant exact-head Action moving from PENDING to PASS or FAIL. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to synchronize this document with main.

## Continuous execution rules

- Develop on main only. One logical slice, one atomic main commit: create all blobs and one complete Git tree from the exact current parent, then update main by non-forced expected-SHA compare-and-swap. Never force-push or publish partial multi-file commits.
- PENDING does not block independent work. Diagnose FAIL from the first causal step and keep moving on independent tasks.
- Preserve the frozen backup and historical archives byte-for-byte.
- No local test, cross-build, firmware artifact or hardware result may be claimed unless actually performed.
- Before context exhaustion, finish the current safe slice, commit it, verify exact-SHA Actions as far as available, and leave the next GPT the first task and evidence boundary.
