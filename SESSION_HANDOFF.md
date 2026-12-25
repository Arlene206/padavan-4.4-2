# SESSION HANDOFF — 2026-12-25 (COMGT dial-number pseudo-modem regression)

# Cross-session execution mandate

Continue the existing development stream without repeating completed recovery or audits. Make one atomic main commit per logical source/test slice: create all blobs, one complete Git tree and one commit, then update main with force=false and the expected parent SHA. Before context exhaustion, leave this handoff accurate and executable. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- The live `main` parent before this regression-harness correction was `7e88da49615d18c04a84037d73c7aa72e5e1bd2b`. This correction is one atomic test/handoff commit and advances main; the next GPT must resolve live main for the exact new SHA.
- Protected `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; confirmed unchanged at the start of this correction and must remain untouched.
- The one-time startup recovery, bootstrap/protocol review and branch audit were already completed. Do not repeat broad startup audits unless new evidence indicates drift.
- The source/test correction, dev log and this handoff are published together in one complete Git tree with a non-forced expected-SHA update. No force push or backup-branch write.

## Active task

The USB modem RAS dial-number security fix remains implemented in `7e88da49615d18c04a84037d73c7aa72e5e1bd2b`:

- The six dynamic COMGT scripts (Generic, EVDO, TD-SCDMA, Verizon, Rogers and T0) reject empty values, values longer than 32 bytes, and all characters except ASCII digits, `*` and `#` before sending `ATD`/`ATDT`. Existing error paths hang up and fail. Fixed dial-script T500 is unchanged.
- UI field length and format validation match that RAS grammar; runtime COMGT validation remains the security boundary.
- Added a pseudo-modem test that builds the real COMGT interpreter, checks source integrations and ISP preset compatibility, then tests successful and malicious dial numbers through a pseudo terminal.
- The first exact-head COMGT run exposed a harness issue: its valid Generic pseudo-modem test timed out before any modem traffic was observed. The harness had retained the `openpty()` slave descriptor while COMGT opened the terminal with `O_EXCL`; the test now closes that descriptor before starting COMGT. This suspected fixture cause is not yet verified.
- The current atomic correction changes only the Python pseudo-modem harness plus this handoff and dev log; production dial validation is unchanged.

## Verification boundary

- Exact source SHA `7e88da49615d18c04a84037d73c7aa72e5e1bd2b`: COMGT build succeeded; pre-existing baud, duration, sleep, integer and bounded modem GET regressions passed; new dial-number source/UI/preset checks passed. New runtime step failed with `Generic_conn.scr: pseudo-modem timed out` (run `51789694477`). Do not mark the new pseudo-modem test PASS based only on static checks.
- On `7e88da...`, AI handoff contract `51789694542`, workflow file-size guard `51789694481`, MiniUPnP UDP framing `51789694471`, NFQUEUE packet framing `51789694491`, select descriptor bounds `51789694493`, SSDP M-SEARCH bounds `51789694472`, MiniUPnP parser whitespace `51789694553`, and 802.1x regression `51789694551` completed PASS.
- At last poll on `7e88da...`, XY-C1 `51789694583`, HTTPD `51789694519`, process inventory `51789694704`, and MiniUPnP network/lease `51789694470` were still in progress. Inspect exact job steps before claiming a result.
- Earlier relevant exact-SHA workflows: USB modem identity `51787410969` and PPP options file stability `51787411052` passed on `60c49e68ef22609047ef040ba3351d9632ca3eb2`; PPPD dial-number/path `51788132072` and PPPD PID-file I/O `51788131938` passed on `3a53eade01368eab53da74d026695916057ddcb8`. XY-C1 runs `51787411181` and `51788131928` were in progress at last observation (Build in progress, TRX/artifact pending).
- The regression-harness correction's exact-head COMGT workflow, AI handoff contract and XY-C1 run must be fetched after commit. Firmware L3 requires Build, TRX verification and artifact upload all PASS on the same exact source SHA. No physical-router test was performed; L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Resolve live `main`, then inspect exact-head COMGT run for the harness correction. If it still fails, read the exact job logs and repair the PTY lifecycle/emulation until the runtime behavior is genuinely observed.
2. Inspect the same SHA's AI handoff and XY-C1 runs. Separately recheck XY-C1 runs `51789694583` for `7e88da...`, `51787411181` for `60c49...`, and `51788131928` for `3a53...`; for each, verify Build, TRX and artifact upload.
3. Once the modem regression is actually passing and pending CI is accounted for, move to a distinct caller-backed P1 source defect, add a focused regression, and publish one complete atomic main commit. Do not duplicate the modem/PPPD tasks above.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, protected backup state, current source/test commit, exact-head Actions, validation boundary, blockers and first next task before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. Update this handoff when any of those facts or the first action changes. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Never create a no-op commit or claim an unobserved test, build, artifact or hardware result.
