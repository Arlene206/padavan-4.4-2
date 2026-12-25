# SESSION HANDOFF — 2026-12-25 (USB modem RAS dial-number boundary)

# Cross-session execution mandate

Continue the existing development stream without repeating completed recovery or audits. Make one atomic main commit per logical source/test slice: create all blobs, one complete Git tree and one commit, then update main with force=false and the expected parent SHA. Before context exhaustion, leave this handoff accurate and executable. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- The live `main` parent before this source/test/handoff slice was `653edb7465eea28095b5376bec58ea361a073737`. This atomic commit advances main; the next GPT must resolve the live main ref for its exact SHA rather than treating the parent as the current head.
- Protected `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and must remain untouched.
- The one-time startup recovery, bootstrap/protocol review, branch inventory and backup warning were already completed in this workstream. Do not repeat broad startup audits unless new evidence indicates drift.
- All files in this logical source/test slice and this handoff were published as one complete Git tree and one non-forced main update. No feature branch, force push or backup-branch write was used.

## Active task

USB modem RAS dial-number command injection and bounds are now addressed:

- The `modem_dialnum` NVRAM setting was traced from `trunk/user/www/n56u_ribbon_fixed/Advanced_Modem_others.asp` into the installed COMGT scripts. Generic, EVDO, TD-SCDMA, Verizon, Rogers and T0 previously inserted the raw value into `ATD`/`ATDT` without a length or character gate. A CR could terminate the dial command and append another modem command.
- Each dynamic consumer now enforces 1–32 bytes containing only ASCII digits, `*` or `#`. Empty, oversized, CR-containing, whitespace, punctuation and alphabetic values reach the script's existing failure/hang-up path before the dial command. The fixed T500 dial script is unchanged.
- The web input now has `maxlength=32` and client-side validation for the same RAS alphabet. COMGT-side validation is the security boundary; client-side checks are only usability feedback.
- Added `trunk/user/comgt-0.32/tests/comgt_dial_number_policy_test.py`. It checks all six script integrations and current ISP presets, builds a real COMGT interpreter in Actions, and drives each consumer through a pseudo terminal with a simulated modem. It verifies allowed dials succeed, a CR-injected `ATZ` is never transmitted as an ATD payload, invalid values fail and hang up, and the 32-byte boundary remains accepted.
- Extended `.github/workflows/comgt-get-buffer.yml` path filters and added the interpreter/pseudo-modem regression. Existing XY-C1 path filters already include both `trunk/user/comgt-0.32/**` and `trunk/user/www/**`.

## Verification boundary

- At the parent `653edb7465eea28095b5376bec58ea361a073737`, AI handoff documentation run `51788384964` completed PASS. The earlier handoff-marker failure on the preceding documentation SHA was corrected by that parent checkpoint.
- USB modem WDM/NDIS identity workflow `51787410969` and PPP options-file stability workflow `51787411052` completed PASS on `60c49e68ef22609047ef040ba3351d9632ca3eb2`. PPPD dial-number/path regression `51788132072` and PPPD PID-file I/O regression `51788131938` completed PASS on `3a53eade01368eab53da74d026695916057ddcb8`.
- XY-C1 run `51787411181` for `60c49e68ef22609047ef040ba3351d9632ca3eb2` was still in the Build XY-C1 step at last inspection; TRX verification and artifact upload were pending. XY-C1 run `51788131928` for `3a53eade01368eab53da74d026695916057ddcb8` was also still building; TRX verification and artifact upload were pending.
- The COMGT pseudo-modem workflow, AI handoff check and XY-C1 validation for this new atomic commit were not yet available at the time this handoff content was prepared. Inspect their exact-head push runs and job logs before claiming PASS.
- Firmware L3 requires Build XY-C1, TRX verification and artifact upload all to PASS on the same exact source SHA. No physical router test was performed; physical-device runtime/L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and identify this atomic commit's exact SHA. Inspect its COMGT dial-number pseudo-modem workflow, AI handoff contract and XY-C1 run. For XY-C1, check Build, TRX verification and artifact upload as separate steps.
2. Recheck whether XY-C1 runs `51787411181` and `51788131928` have completed. Investigate any failure from its exact job logs. A pending firmware build does not block independent work.
3. If any host/source-contract check failed, fix it and rerun the exact affected workflow. Once current checks are accounted for, select the next caller-backed P1 item from the current roadmap, modify source, add a regression, commit atomically and inspect the corresponding SHA's Actions. Do not repeat the modem/PPPD work above.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, protected backup, current source/test commit, exact-head Actions, validation boundary, blockers and first next task before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update this handoff when any of those facts or the first action changes. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Never create a no-op commit or claim a test, build, artifact or hardware result that was not observed.
