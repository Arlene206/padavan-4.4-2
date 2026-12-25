# SESSION HANDOFF — 2026-12-25 (COMGT pseudo-modem diagnostic)

# Cross-session execution mandate

Continue the existing development stream without repeating completed recovery or audits. Make one atomic main commit per logical source/test slice: create all blobs, one complete Git tree and one commit, then update main with force=false and the expected parent SHA. Before context exhaustion, leave this handoff accurate and executable. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` parent before this diagnostic harness update: `860d2f03255e653f70378f464a62e6da8700ba7b`. This atomic test/handoff commit advances main; resolve the live ref for the new exact SHA.
- Protected `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; confirmed unchanged. Keep it untouched.
- Startup protocol recovery, bootstrap review and branch audit have already been completed. Do not repeat broad audits.

## Active task

- Production RAS dial-number validation remains at `7e88da49615d18c04a84037d73c7aa72e5e1bd2b`: six dynamic COMGT scripts bound and allowlist `modem_dialnum` (digits, `*`, `#`, 1–32 bytes), and UI validation matches. The fixed T500 script is unchanged.
- The new pseudo-modem test compiled and passed source/UI/preset checks but did not complete the first valid Generic case. Exact COMGT runs `51789694477` on `7e88da...` and `51789953353` on `860d2f...` both failed with `Generic_conn.scr: pseudo-modem timed out`, no serial traffic captured; inspect logs before altering production logic.
- The first PTY adjustment closed the harness's temporary slave fd before COMGT launched but did not fix the timeout. Current test adds COMGT verbose output, gives the script a 20-second full timeout, and sleeps briefly after transient master-side EIO. This should expose whether COMGT opens the PTY and where it stalls.
- Exact first action is to inspect the new-head COMGT workflow log, use the verbose trace to resolve the PTY test fixture, and rerun until the pseudo-modem test genuinely passes. Avoid claiming that the PTY cause is known.

## Verification boundary

- `860d2f03255e653f70378f464a62e6da8700ba7b`: all preceding COMGT C regressions and COMGT compile pass; Python static source/UI/preset checks pass; pseudo-modem runtime fails at Generic (run `51789953353`).
- On `7e88da49615d18c04a84037d73c7aa72e5e1bd2b`, XY-C1 run `51789694583` was still building at last poll. The older XY-C1 runs `51787411181` (`60c49...`) and `51788131928` (`3a53...`) have since completed successfully; each Build XY-C1 and Verify TRX output steps passed.
- On `7e88da...`, AI handoff `51789694542`, Process inventory `51789694704`, MiniUPnP UDP framing, NFQUEUE framing, select bounds, SSDP bounds and parser whitespace, plus 802.1x completed PASS. MiniUPnP network/lease and HTTPD status must be refreshed if needed.
- On the test correction SHA, early push workflows were queued; fetch the current exact run list after commit. Do not infer results from parent SHAs.
- Firmware L3 for a source SHA requires that SHA's Build, TRX verification and artifact upload all complete successfully. No physical-router test was performed; L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch new live main SHA and inspect its COMGT workflow/job log (the Python pseudo-modem test is the next expected job step). Use the verbose trace to identify why the COMGT process does not produce modem data and fix the PTY fixture or invocation; do not suppress the real failure.
2. Check the same SHA's AI handoff and XY-C1 run. Also refresh prior XY-C1 run `51789694583` on `7e88da...`, especially Build and TRX.
3. After pseudo-modem verification is genuinely passing, continue with the next caller-backed P1. A separate modem review found APN NVRAM values inserted into quoted AT command strings in Generic, Sierra, NCM, TD and T0 without consistent character validation; the next distinct source task is to enforce the preset-compatible APN alphabet (current ISP presets all fit ASCII letters/digits/dot/hyphen), preserve optional APN behavior where scripts allow empty, and extend host/pseudo-modem regression coverage.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, protected backup state, current source/test commit, exact-head Actions, validation boundary, blockers and first next task before ending. A material exact-head Action change requires updating this handoff. If all facts remain accurate, no doc commit is warranted. Never create a no-op commit or claim an unobserved test, build, artifact or hardware result.
