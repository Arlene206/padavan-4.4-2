# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Main parent before this FRP slice: 862d1c9711659c8192749af7dcc42f2e0b6e7243. It includes the Dropbear, Aria2 and Transmission post-enumeration PID-generation source/test changes.
- Develop on main only. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. PR #1 remains closed/unmerged; its unique patch needs target OpenSSL/API compatibility review before any port.
- No local checkout is available in this session; do not claim local shell tests, target builds or router validation.

## Active task

Continue the add-on daemon process-inventory audit: a PID accepted early in procfs enumeration must not survive as a stale generation if later entries are inspected during reuse.

Completed source fixes include:
- AliyunDrive WebDAV: c35b308288592d75de2711989f9cd02e706c9e6b, with test follow-ups through 55d6e76f88ba18c9888f1b831852658f1130bd19.
- AdGuardHome: 88f6afd0787c78ce9ff26c061fc8d3833c245fb3.
- AliDDNS: 133e316735504dbfb540200dabb8828ad18ebb44, with checker/test follow-ups through 296e05573b32ec6be8a7b0d93f917ed657c9089a.
- DNS Forwarder: 46d83b8d3f6e1ee5b47e04359c35d127f9fea8f1 plus parser and generated-fixture follow-ups; exact launch workflow #48013849430 passed on 2dc0442cf207e0f1e3216e77601cc53c8f9bb914.
- DDNSTO: 2907b3800bcd52cce65ad26877c7524038db47bf; exact DDNSTO run #48013252889 passed.
- Aria2: 8bab74ad328665c37a6ca66d387c35d13f1220c7; private candidates, full-scan PID/start_time revalidation, final installed executable inode/path check and deterministic PID 123/124 reuse regression.
- Transmission: 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b; private candidates, full-scan generation revalidation, final executable inode check and deterministic later-PID reuse regression.
- Dropbear: 862d1c9711659c8192749af7dcc42f2e0b6e7243; private PID:start_time candidates, full post-scan identity check, vanished-only drop, UNKNOWN on extant mismatch/unreadable metadata, and final executable inode/canonical path check. Its exact lifecycle run #48015587691 passed.
- FRP: THIS COMMIT adds a post-enumeration revalidation pass to `frp_service_pids()`. It buffers candidates privately, checks every captured PID:start_time again, drops only vanished proc directories, and emits no output unless the entire snapshot is valid. The regression changes PID 123's start_time while PID 124's executable is inspected and requires UNKNOWN with an empty command-substitution result. The static checker pins the order; the existing workflow has source/test/checker filters for push and pull_request.

The next independent scanner task is to inspect iperf3's lifecycle PID inventory, then other remaining add-on daemons. Do not repeat the fixes above.

## Verification boundary

- Aria2 exact identity lifecycle #48014349140 passed on 8bab74ad328665c37a6ca66d387c35d13f1220c7.
- Transmission exact identity lifecycle #48014765047 and Process inventory #48014764980 passed on 42e8e6a89532fd302146f92c6d5ddaa7b1f61b8b.
- Dropbear exact executable identity lifecycle #48015587691, Process inventory #48015587668 and Process fail-closed regression #48015587604 all passed on 862d1c9711659c8192749af7dcc42f2e0b6e7243.
- AI docs #48015587820 failed on 862d1c9711659c8192749af7dcc42f2e0b6e7243 because root `dev_log.md` had only three records. THIS COMMIT restores the 20 newest complete pre-rotation records verbatim from source blob `3a55f760b6cc5594a3617d34d6424193342824ca`, leaving 25 root entries total; exact-head AI docs rerun is required.
- XY-C1 #48015587757 remained in progress on 862d1c9711659c8192749af7dcc42f2e0b6e7243. Do not claim L3 unless Build, TRX verification and artifact upload all pass on a single current-source SHA.
- FRP lifecycle, Process inventory, Process fail-closed, AI docs and XY-C1 for THIS COMMIT are pending at commit creation. No local FRP shell test, firmware build, MIPS/uClibc target runtime or physical-router L4 is claimed.

## Exact first action for the next GPT

1. Fetch live main and inspect exact-head push Actions for THIS FRP commit: FRP lifecycle, Process inventory, Process fail-closed, AI docs and XY-C1. Inspect causal logs for any failure; PENDING is not PASS.
2. If FRP's exact lifecycle regression passes, continue with `trunk/user/iperf3` PID discovery and its tests; apply the same post-enumeration generation check only if the source proves the race.
3. Preserve the backup branch and UNKNOWN/fail-closed semantics.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state and compare it with this handoff. Verify the source baseline, active task, relevant exact-head Actions, validation boundary, blockers and exact first action. If all facts remain accurate, leave this file untouched and make no no-op commit.

# Cross-session execution mandate

Recover once, then continue the same authorized engineering task across conversations. Use one atomic main commit per logical slice: create all blobs, one complete Git tree and one commit, then update main with a non-forced expected-SHA compare-and-swap. Inspect exact-head Actions and keep working on independent tasks while checks are pending. Before context exhaustion, finish a safe slice and leave an accurate handoff. Do not ask the user what to do next.
