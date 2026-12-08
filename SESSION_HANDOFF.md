# Padavan 4.4 — SESSION HANDOFF

## Repository state

- Live main before this checkpoint: 2907b3800bcd52cce65ad26877c7524038db47bf. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains at 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable. PR #1 remains closed/unmerged; its unique patch still needs compatibility review before any port. Develop on main only.
- The active audit has fixed post-enumeration process-generation drift in AliyunDrive, AdGuardHome, AliDDNS, DNS Forwarder and DDNSTO. These are source/host results unless exact same-source firmware Build, TRX verification and artifact upload are recorded.

## Scanner checkpoints

- AliyunDrive: production fix c35b308288592d75de2711989f9cd02e706c9e6b, test follow-ups through 55d6e76f88ba18c9888f1b831852658f1130bd19; exact lifecycle #48009982797, Process #48009983017, AI docs #48009982865 and XY-C1 #48009982809 passed on the recorded exact SHAs.
- AdGuardHome: production fix 88f6afd0787c78ce9ff26c061fc8d3833c245fb3; process identity #48010564606 and config/security #48010564827 passed on that SHA. Target runtime/L4 not verified.
- AliDDNS: production fix 133e316735504dbfb540200dabb8828ad18ebb44 with test/checker descendants through 296e05573b32ec6be8a7b0d93f917ed657c9089a; exact run #48011527735 passed on 296e055.
- DNS Forwarder: source fix 46d83b8d3f6e1ee5b47e04359c35d127f9fea8f1 adds full-scan PID:start_time revalidation; 79964efaab583f04ce890644380fff6b5fe1e647 only removes an apostrophe from a source comment so the checker parser can read it. Exact launch run #48012869203 passed the source contract and all compiled policy/constructor/event-loop tests, then failed in the lifecycle shell test with NF: parameter not set. This checkpoint changes only that generated fixture's quoting and pins the safe form; exact-head launch rerun remains pending.
- DDNSTO: production fix 2907b3800bcd52cce65ad26877c7524038db47bf rechecks each pidof PID/start_time, UID and executable inode after the complete candidate list is inspected. An extant changed/unreadable candidate returns UNKNOWN; vanished candidates are dropped; the published PID/signal snapshots are built only from the verified pass. Exact DDNSTO #48013252889, Process inventory #48013252767 and XY-C1 #48013252925 are running on this SHA.
- The previous main's process inventory #48012869174 and AI docs #48012869117 were running on 79964 at last poll. XY-C1 #48012869115 on 79964 was running; it cannot validate the additional DDNSTO product source in 2907.
- DNS Forwarder launch run #48012529551 is superseded by #48012869203: the first failed in the source parser; the latter reached and failed only at the new fixture command. This checkpoint needs exact-head DNS and AI docs results.
- Do not claim L3 until Build, TRX and artifact all pass on the current production-source tree. Physical router L4 remains NOT VERIFIED.

## Exact next engineering task

After the DNS Forwarder launch-path and AI docs Actions for this checkpoint are green, continue the remaining add-on scanner audit at trunk/user/aria2/aria.sh:

1. aria_process_state_once() checks each PID while traversing /proc and stores PID:start_time, but does not revisit early matches after later directories are inspected.
2. Add a post-scan pass over every saved generation. Keep aria_process_pids empty until the full pass succeeds; drop a PID only if its proc directory vanished; an extant changed generation/executable or unreadable identity must return UNKNOWN and publish no partial list. Recheck the installed executable identity before publication.
3. Add a deterministic race that changes PID 123's start_time while PID 124 is inspected; require UNKNOWN and an empty published list. Extend scripts/check_aria2_process_identity.py. The existing .github/workflows/aria2-process-identity.yml already covers the source, test and checker on push and pull_request.

Continue other independent scanners while Actions are pending. Do not re-audit completed items. Preserve UNKNOWN/fail-closed semantics.

## Verification boundary

No local checkout was available in this session; do not claim local shell tests or firmware build. MIPS/uClibc target runtime and physical-router L4 remain NOT VERIFIED unless exact evidence is recorded.
