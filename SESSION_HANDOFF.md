# SESSION HANDOFF — 2026-12-25 (PPPoE selector validation and checker repair)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current main before this repair: `bb62e719ce9f11c083e7f150e08f9c0e40595c00`; this repair is committed as one complete tree with that SHA as its parent and expected ref.
- Protected backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Startup recovery, handoff read, and branch inventory were completed once at the start of this workstream. No broad re-audit is needed absent drift evidence.
- The previous exact-SHA WAN route, Firewall Startup, USB modem identity, and AI handoff regression workflows all passed on `bb62e719...`; the process integration checker repair in this commit triggers a fresh run.
## Active task

- Latest validated main before this repair: `bb62e719ce9f11c083e7f150e08f9c0e40595c00`.
- This repair updates `scripts/check_process_lifecycle_integration.py` to follow the checked WAN authentication selector flow added in the production slice. The old integration assertion at line 1707 expected the pre-hardening `nvram_status == 0 && wan_auth_mode > 1` condition and therefore rejected the correct new read → `rc_wan_nvram_auth_mode_status()` → validated launch-gate sequence.
- Exact-head Process inventory/lifecycle run `51817565888` on `bb62e719...` completed FAILURE only at that stale Python assertion; all preceding C tests, process fault-injection regressions, lifecycle preflight tests, WAN/LAN policy tests, optional daemon checks, and shared source integration checks passed. Final traceback: `check_process_lifecycle_integration.py:1707`, `assert "if (nvram_status == 0 && wan_auth_mode > 1)" in wan_start_compact`.
- Exact-head XY-C1 run `51817565918` for `bb62e719...` was still IN_PROGRESS at Build XY-C1 (all earlier host/source steps had completed). It must be checked after this patch; no current-SHA firmware L3 claim is made.
- Production WAN mode validation in `84784469ddb2863dc3f831a59b866c6569321266` is unchanged: `pppoe_man` is validated for both PPP and USB RAS; WAN auth mode 0–7 is validated in normal IPoE EAPOL startup and both firmware rollback EAPOL/KABINET callers. Current checker-only commit must not be described as a production-source change.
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

1. Fetch live `main` and inspect exact-head push Actions for the process-checker repair SHA. Confirm Process inventory/lifecycle, WAN route, Firewall Startup, USB modem identity, AI handoff and XY-C1 outcomes.
2. For XY-C1, verify Build XY-C1, TRX output and artifact upload all pass on the same production-source SHA before recording L3. If still pending, continue a distinct task; if failed, use the actual job log.
3. If the process integration checker still fails, diagnose the next traceback rather than assuming it is the same stale WAN assertion. The prior failure was at line 1707 and all preceding C regression suites passed.
4. After the exact-SHA gate clears, pick a separate demonstrable P1 source/test issue from `REFACTOR_ROADMAP.md`; do not repeat the closed setsid/EPERM or pidfile ENOENT audits.
5. Keep L4 NOT VERIFIED until an actual physical-router test is recorded; do not touch the protected backup branch.
## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
