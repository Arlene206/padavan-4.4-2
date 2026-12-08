# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Current main before this Dropbear slice: 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b. This includes the Aria2 and Transmission post-enumeration PID-generation source/test fixes.
- Develop on main only. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. PR #1 is closed/unmerged; review its unique patch for target OpenSSL/API compatibility before any port.
- No local checkout is available in this session. Do not claim local shell tests, target builds, firmware artifacts or router validation.

## Active task

Continue the add-on service process-identity audit: prevent a daemon PID accepted early in a procfs enumeration from being reused while later entries are inspected, then accidentally retained in the completed process snapshot.

Completed relevant source slices:
- AliyunDrive WebDAV: c35b308288592d75de2711989f9cd02e706c9e6b, with test follow-ups through 55d6e76f88ba18c9888f1b831852658f1130bd19.
- AdGuardHome: 88f6afd0787c78ce9ff26c061fc8d3833c245fb3.
- AliDDNS: 133e316735504dbfb540200dabb8828ad18ebb44, with checker/test follow-ups through 296e05573b32ec6be8a7b0d93f917ed657c9089a.
- DNS Forwarder: 46d83b8d3f6e1ee5b47e04359c35d127f9fea8f1 plus parser and generated-test/checker follow-ups; exact launch workflow #48013849430 passed on 2dc0442cf207e0f1e3216e77601cc53c8f9bb914.
- DDNSTO: 2907b3800bcd52cce65ad26877c7524038db47bf; exact DDNSTO run #48013252889 passed on that SHA.
- Aria2: 8bab74ad328665c37a6ca66d387c35d13f1220c7; private candidate pass, after-scan PID/start_time/executable verification, final installed binary inode/path check; deterministic later-PID PID-reuse race.
- Transmission: 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b; private candidates, full after-scan PID/start_time revalidation, vanished-only drop, UNKNOWN on extant mismatch/unreadable identity, final installed binary inode recheck; deterministic late-PID reuse race.

Current Dropbear slice:
- trunk/user/dropbear/sshd.sh:dropbear_process_state() had per-candidate comm/start_time/executable/path validation but published matching PIDs during the first procfs walk. Thus a later executable lookup could recycle an earlier PID after its check; an eventual UNKNOWN could also leave a partial public list.
- This slice keeps initial PID:start_time matches private; revalidates every captured generation after complete enumeration; drops only vanished proc directories; returns UNKNOWN with the public list empty for an extant mismatch/unreadable entry; and rechecks the configured executable inode and canonical path before publishing.
- Regression in trunk/user/dropbear/tests/dropbear_daemon_lifecycle.sh changes PID 123's start_time while PID 124's executable is inspected, then asserts the injection, changed record, UNKNOWN and empty public list. Existing .github/workflows/dropbear-process-identity.yml runs shell syntax and this complete lifecycle test on push and pull_request.
- After Dropbear, inspect another independent add-on scanner, starting with the FRP lifecycle inventory or the remaining daemon scripts that publish PID snapshots. Do not re-audit the completed modules above.

## Verification boundary

- Aria2 exact lifecycle #48014349140 passed on 8bab74ad328665c37a6ca66d387c35d13f1220c7.
- Transmission exact lifecycle #48014765047 passed and Process inventory #48014764980 passed on 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b.
- Process fail-closed regression #48014764917 was in progress at last poll on 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b.
- AI handoff run #48014764887 failed on that SHA because the prior handoff did not contain the exact phrase "Before context exhaustion". This handoff restores it in the cross-session mandate; the exact-head AI docs rerun for the Dropbear commit is required.
- XY-C1 #48014764790 remained in progress on 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b. Do not claim L3 unless Build, TRX verification and artifact upload all pass on a single source SHA. Target BusyBox/MIPS runtime and physical-router L4 remain NOT VERIFIED.
- Dropbear lifecycle, Process inventory, Process fail-closed, AI docs and XY-C1 checks for THIS COMMIT are pending at commit creation. No local Dropbear shell execution, firmware build, target runtime or router validation is claimed.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head push Actions for this Dropbear commit: Dropbear executable identity/lifecycle, Process inventory, Process fail-closed, AI docs and XY-C1. Inspect the causal log for any failure; a pending run is not a pass.
2. If the focused Dropbear lifecycle passes, continue the next independent PID-snapshot scanner (FRP is the first candidate) and add a deterministic later-PID reuse regression for any proven race.
3. Keep the backup immutable and preserve UNKNOWN/fail-closed behavior.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave the file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then execute the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit, then update main using a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions; continue independent tasks while checks are pending. Before context exhaustion, complete a safe slice and leave an accurate handoff. Do not ask the user what to do next.
