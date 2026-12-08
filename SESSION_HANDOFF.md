# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Main before the current Redsocks slice: `fc1cd4dc31c6b17c5847b73dc33f7305959a4ebc`, which includes post-enumeration process-generation fixes for AliyunDrive WebDAV, AdGuardHome, AliDDNS, DNS Forwarder, DDNSTO, Aria2, Transmission, Dropbear, FRP, iperf3 and Ralink IAPP.
- Develop on main only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged; review its unique patch for target OpenSSL/API compatibility before any port.
- No local checkout is available in this session. Do not claim local shell tests, MIPS firmware builds, target runtime or router validation.

## Active task

Complete Redsocks post-scan PID-generation validation and exact-head CI, then continue with the next uncovered add-on process scanner from the newest exact-source inventory artifact.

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

After IAPP passes, continue from the Process lifecycle inventory artifact on SHA `645b73f4d2613434f3173069d8b02842b4ce359e`; inspect remaining add-on daemons (for example redsocks/adbyby) for a proven full-scan race. Do not repeat completed scanners.

## Current Redsocks slice

- `trunk/user/redsocks/redsocks.sh` previously published each validated PID/start_time immediately, so later pidof/procfs candidate inspection could recycle an earlier PID after its first check. Both pidof-success and procfs-fallback paths now stage candidate pairs and share a complete second identity pass before publishing.
- Any extant changed/unreadable generation returns UNKNOWN with empty public PID arrays; only vanished/zombie candidates can be dropped. The regression deliberately changes PID 12345 while PID 23456's executable is inspected in both inventory paths and requires UNKNOWN with no partial arrays.
- Existing `.github/workflows/redsocks-lifecycle.yml` includes the source, lifecycle test and checker for push/pull_request.

## Verification boundary

- IAPP exact lifecycle #48017784661 passed on `fc1cd4dc31c6b17c5847b73dc33f7305959a4ebc`, including shell syntax, the complete PID-generation regression, header dependency checks and optional IAPP event-log host/MIPS compile.
- Process lifecycle inventory #48017784347 (artifact #16147384085), process inventory/fail-closed umbrella #48017784704 and AI handoff documentation #48017784565 passed on exact IAPP SHA `fc1cd4dc31c6b17c5847b73dc33f7305959a4ebc`.
- XY-C1 full firmware validation #48017784405 on that exact SHA was still `in_progress` at the latest poll. Do not claim L3 until the exact-SHA build, TRX verification and artifact upload all conclude successfully.
- Redsocks lifecycle, process inventory/umbrella and AI docs are pending for the current source/test commit at commit creation; its existing workflow covers source, regression and checker on push/pull_request.
- No local checkout or local shell run was available. No full firmware/TRX build or physical-router L4 is claimed except the optional IAPP event-log MIPS source compile performed by the IAPP workflow.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head push Actions for the Redsocks source/test/checker commit: Redsocks lifecycle, Process inventory, Process fail-closed umbrella and AI docs; inspect job logs on any failure. Check XY-C1 only if the production-input detector schedules it.
2. If Redsocks passes, inspect the inventory artifact generated for that exact SHA and continue with Adbyby: `adbyby_process_snapshot()` currently exposes matched PIDs during the pidof loop without a post-scan PID-generation recheck.
3. Preserve the frozen backup and UNKNOWN/fail-closed semantics. Do not claim local, MIPS firmware image or router validation that has not been run.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave this file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.
