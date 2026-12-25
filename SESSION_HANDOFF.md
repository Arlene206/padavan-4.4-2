# SESSION HANDOFF — 2026-12-25 (PPPoE selector validation and checker repair)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`. This handoff is included in the commit immediately following base SHA `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`; the resulting commit is THIS COMMIT.
- Protected backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, merge from, or delete it.
- Startup recovery and the legacy branch/PR inventory were completed once earlier in this conversation. Do not rerun a broad repository audit merely because a new chat starts.

## Active task

- Active main at the start of this repair: `21987f676147ec9a625d0e673f0c3388cf8bf1c5`.
- The PPPoE selector production changes are in both regular PPP and USB RAS startup (source SHA `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`). Both validate `pppoe_man` before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- Commit `21987f676147ec9a625d0e673f0c3388cf8bf1c5` corrected a first whitespace check but its exact-head Actions proved the comparison still retained formatting around the opening parenthesis. Firewall Startup `51816180081` (job `160192291837`, step 26) and USB modem identity `51816180138` (job `160192291185`, step 21) both failed at the same `pppoe_manual_mode_call in ppp_branch` assertion. The current repair normalizes both operands at C-token level and keeps ordering checks for PPP and USB RAS.
- Exact-head results already observed for `21987f6`: WAN route `51816180038` PASS; WAN DHCP callback `51816179950` PASS; AI handoff `51816179989` PASS; all listed MiniUPnP, HTTPD and 802.1x jobs PASS. Firewall/USB failed at the checker as above. Process lifecycle `51816179997` and XY-C1 `51816179967` were in progress at the last poll.
- Earlier inspection of PID 1 `setsid()/EPERM` gating and process PID-file ENOENT inventory/revalidation found no reproducible defect. Do not reopen those closed slices without new evidence; continue with a distinct caller-backed P1 issue after fixing and validating this checker.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- Base SHA `6ef1791f06d205cad2628af2d33ffb20fe8d3ec0`: WAN route `51815672195` PASS; WAN DHCP `51815672271` PASS; Firewall `51815672289`, USB modem `51815672245`, Process lifecycle `51815672263`, and XY-C1 `51815672284` failed at the then-current PPPoE source checker; AI docs `51815672252` failed because the mandatory checkpoint section was missing.
- Exact SHA `21987f676147ec9a625d0e673f0c3388cf8bf1c5`: WAN route `51816180038`, WAN DHCP `51816179950`, and AI handoff `51816179989` PASS. Firewall `51816180081` and USB modem `51816180138` FAIL at the same checker whitespace assertion, which this repair addresses. The Process lifecycle `51816179997` and XY-C1 `51816179967` were pending at the last recorded poll; query their final states and inspect exact-head runs for THIS COMMIT.
- No L3 is claimed for PPPoE production SHA `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b`; firmware CI had stopped before a successful same-SHA Build/TRX/artifact proof. The prior L3 evidence applies only to production SHA `ad98e691414f32d92007b0e7bc2c6fb87741e26f`, artifact `17858549356`, SHA-256 `17a1d0d45dd429e2cd9926c45acb6c60726df6ad6e167b8da32f75933959a875`.
- Physical router validation was not performed. L4 remains NOT VERIFIED. No local checkout/tests are available in this environment; do not report local execution.

## Exact first action for the next GPT

1. Fetch live `main` and exact `push` Actions for the new repair SHA. Verify the token-normalized PPP and USB RAS source assertions now pass in Firewall Startup, USB modem identity, Process lifecycle and XY-C1.
2. Check whether XY-C1 runs Build, TRX verification and artifact upload on the exact production-source SHA. A checker-only SHA does not establish L3; keep the current PPPoE production L3 unverified until all three stages pass on one source SHA.
3. Diagnose any remaining failure from its final traceback and repair only the demonstrated defect. Continue independent P1 work while unrelated Actions are pending.
4. Select a distinct caller-backed P1 service lifecycle or network/router-state issue from `REFACTOR_ROADMAP.md`; the earlier setsid/EPERM and pidfile ENOENT review found no reproducible defect.
5. Keep hardware L4 NOT VERIFIED until physical-router testing is recorded; never touch the protected backup.
## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
