# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Parent main before this Ralink IAPP slice: 645b73f4d2613434f3173069d8b02842b4ce359e. The tree includes completed post-enumeration PID-generation fixes for AliyunDrive WebDAV, AdGuardHome, AliDDNS, DNS Forwarder, DDNSTO, Aria2, Transmission, Dropbear, FRP and iperf3.
- Develop on main only. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged; review its unique patch for target OpenSSL/API compatibility before any port.
- No local checkout is available in this session. Do not claim local shell tests, MIPS firmware builds, target runtime or router validation.

## Active task

Continue the add-on daemon process-inventory audit: a PID accepted early in procfs enumeration must be revalidated after later entries are inspected, before any public snapshot can be trusted.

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

## Verification boundary

- Exact iperf3 lifecycle #48016875477, Process inventory #48016875407, Process fail-closed #48016875221 and AI docs #48016875211 passed on `645b73f4d2613434f3173069d8b02842b4ce359e`.
- XY-C1 #48016875675 on `645b73f4d2613434f3173069d8b02842b4ce359e` was `in_progress` (conclusion: `pending`) at this checkpoint. No L3 claim until Build, TRX verification and artifact upload all pass on the same current product-source SHA.
- FRP exact lifecycle #48016634234, AI docs #48016633907 and Process inventory #48016633842 passed on `e85ec2f285a0cb18dd8fd4ba550204ee3c9d6b0d`.
- This IAPP commit's lifecycle, Process inventory/fail-closed, AI docs and XY-C1 runs are pending at commit creation. No local IAPP shell execution, firmware build, target BusyBox/MIPS runtime or physical-router L4 was performed.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head push Actions for this IAPP commit: Ralink IAPP lifecycle, Process inventory, Process fail-closed, AI docs and XY-C1. Diagnose the first causal failure from its job log; PENDING is not PASS.
2. If IAPP's exact lifecycle passes, continue the next proven scanner from the process inventory artifact (redsocks/adbyby are candidates) and add a deterministic late-PID reuse regression.
3. Preserve the backup branch and UNKNOWN/fail-closed semantics.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave this file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions, continue independent tasks while checks are pending, and finish a safe slice before context exhaustion. Before context exhaustion, leave an accurate first action and verification record. Do not ask the user what to do next.
