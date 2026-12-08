# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Current main before this Transmission slice: 8bab74ad328665c37a6ca66d387c35d13f1220c7. This main includes the Aria2 post-enumeration PID-generation fix and its source contract/test.
- Develop on main only. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. PR #1 remains closed/unmerged; review its unmerged patch for target compatibility before any port.
- No local checkout is available in this session; do not claim local shell tests, target builds or router validation.

## Active task

Continue the add-on service process-identity audit: prevent a daemon PID validated early in a procfs enumeration from being reused while later processes are inspected, then accidentally retained in the completed snapshot.

Completed source slices include AliyunDrive WebDAV, AdGuardHome, AliDDNS, DNS Forwarder, DDNSTO and Aria2:
- Aria2 commit 8bab74ad328665c37a6ca66d387c35d13f1220c7 keeps matching PID:start_time candidates private, rechecks every generation after the full scan, drops only vanished proc directories, fails closed for extant changed/unreadable candidates, and checks the installed executable inode/path before publication. Its deterministic PID 123/124 race test and static source-contract workflow are included.
- DNS Forwarder post-scan source fix is 46d83b8d3f6e1ee5b47e04359c35d127f9fea8f1 with parser/test follow-ups; exact launch workflow #48013849430 passed on 2dc0442cf207e0f1e3216e77601cc53c8f9bb914.
- DDNSTO's full pidof candidate validation is 2907b3800bcd52cce65ad26877c7524038db47bf; exact DDNSTO run #48013252889 passed. AliyunDrive/AdGuardHome/AliDDNS details remain in the newest dev-log entries.

Current Transmission task:
- trunk/user/transmission/transmission.sh:transmission_process_state_once() still appends matching PID:start_time entries to transmission_process_pids during the /proc walk. It does not revisit early matches after later executable lookups complete.
- This slice adds a private candidate list and a complete post-scan generation pass using transmission_process_identity_matches with each saved PID/start_time. Vanished proc directories are dropped; any extant changed/unreadable candidate returns UNKNOWN, with no partial public snapshot. The installed daemon executable inode is rechecked before publication.
- The focused regression changes PID 123's start_time while PID 124's executable is inspected, then requires the trigger, UNKNOWN, the replacement start_time and an empty transmission_process_pids. The static contract checks ordering; the existing .github/workflows/transmission-process-identity.yml has matching source/test/checker path filters for push and pull_request.
- After Transmission, inspect remaining add-on process scanners for the same completed-scan generation race before starting new broad work.

## Verification boundary

- Aria2 executable identity lifecycle #48014349140 passed on exact source SHA 8bab74ad328665c37a6ca66d387c35d13f1220c7. Process lifecycle inventory #48014349055, Process regression #48014349190, XY-C1 #48014349183 and Aria2 path-confinement regression #48014349048 were pending at last poll on that SHA.
- AI docs #48014349133 failed because the previous handoff lacked the literal # Cross-session execution mandate; this commit restores it and all canonical required section headings. Exact-head AI docs rerun is required.
- DNS Forwarder launch workflow #48013849430 passed on exact SHA 2dc0442cf207e0f1e3216e77601cc53c8f9bb914. Older exact checks do not validate the combined latest product tree.
- Transmission lifecycle, Process inventory, AI docs and XY-C1 checks for THIS COMMIT are pending at commit creation. Do not claim L3 unless XY-C1 Build, TRX verification and artifact upload all pass on this product-source tree. Target BusyBox/MIPS runtime and physical-router L4 remain NOT VERIFIED.
- No local Transmission shell test, firmware build, target runtime or router test was performed.

## Exact first action for the next GPT

1. Fetch live main and inspect push Actions with head_sha equal to the Transmission commit from THIS COMMIT. Inspect the first causal failure and repair it; do not treat a pending run as green.
2. If Transmission's focused lifecycle and static checker pass, continue the whole-tree add-on process-inventory rotation and fix the next proven post-enumeration race with a deterministic later-PID regression.
3. Preserve the immutable backup and fail-closed UNKNOWN behavior.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff before ending. Verify source baseline, active task, relevant exact-head Actions, validation boundary, blockers and the exact first action. If they remain accurate, leave this file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head push Actions, continue independent work while checks are pending, and finish a safe slice before context exhaustion. Do not ask the user what to do next.
