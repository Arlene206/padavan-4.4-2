# SESSION HANDOFF — 2026-12-25 (VPN listener authorization and stale-state cleanup)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: Arlene206/padavan-4.4-2.
- Active branch: main; checker-fix base SHA: 7148cc9e4084bf20a6ee0de839b120714e183314.
- Protected archival branch: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807; immutable.
- Startup recovery, required docs and branch inventory completed once. Do not repeat broad recovery without drift evidence.
- Main-only source work; no work branches, PRs or force pushes.

## Active task

- Runtime VPN listener containment remains active. Production SHA 5743b564a259640cb1bd8a48b4c8c56647ec8dac contains the disabled-start teardown fix and AP-mode serialized teardown.
- VPN Server lifecycle run 51819445335 PASS on that unchanged VPN source SHA. AI handoff 51819623778 PASS on checker descendant 7148cc9e4084bf20a6ee0de839b120714e183314.
- Firewall Startup run 51819623781 failed at scripts/check_firewall_remote_service_revocation.py:115 because compacted C text removed spaces inside the "VPN server" string literal in the OpenVPN reapply check. This correction checks the service-name literal against the raw body; call/phase ordering remains token-normalized.
- The prior Firewall Startup failure at line 92 was corrected by checking the disabled-start phase call in the compacted token stream; this exposed the analogous reapply assertion.
- Next verify exact-head Firewall Startup. PENDING checks do not block independent tasks. No local checkout/compiler is available; local tests NOT RUN.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- SHA 7148cc9e4084bf20a6ee0de839b120714e183314: Firewall Startup 51819623781 FAIL at a source-checker assertion for the OpenVPN reapply service label. Prior steps passed; this checker-only repair awaits exact-head rerun.
- VPN Server lifecycle 51819445335 PASS on production-source SHA 5743b564a259640cb1bd8a48b4c8c56647ec8dac; the following checker/log commits do not alter VPN production source.
- Exact-head MiniUPnP, HTTPD, 802.1x, and AI handoff checks on 7148cc9e4084bf20a6ee0de839b120714e183314 passed; no local checkout exists, so local tests were not run.
- XY-C1 51819445282 and Process runs 51819445274 / 51819445220 on 5743b564a259640cb1bd8a48b4c8c56647ec8dac were pending at last poll. L3 and L4 remain NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head Firewall Startup Actions for THIS checker correction. If another source-contract assertion fails, verify the live C control flow and preserve literal bytes while normalizing only formatting whitespace.
2. Check XY-C1 and Process-inventory Actions for production source SHA 5743b564a259640cb1bd8a48b4c8c56647ec8dac; record final Build/TRX/artifact state on the same SHA.
3. After Firewall and VPN gates pass, select a separate P1 service/network-state defect from the roadmap. Keep L3/L4 claims evidence-bound and preserve the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
