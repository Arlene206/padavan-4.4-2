# SESSION HANDOFF — 2026-12-26 (USB modeswitch numeric-token checkpoint)

## Cross-session execution mandate

Continue the same engineering workstream on `main` only. Startup recovery and branch inventory were completed previously; do not repeat them without evidence of drift. Read this checkpoint and then work on the first action below.

For each logical source fix: modify production code and its regression tests together; run focused tests; create every changed blob; create one complete tree; create one commit; update `main` non-forcibly with `expected_sha` equal to the fetched parent. Never make per-file partial commits, force-push, create a working branch, or open a PR. If `main` moves, inspect and reconcile before retrying.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- `main`: `6216543c50543c226e4a0e99735cd3b425f18f0d`.
- Protected archive branch: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, do not touch.
- Startup protocol, handoff and development rules have been read. The one-time branch/startup recovery is complete.
- Main-only workflow; PR #1 remains closed/unmerged. No force-pushes or branch creation.
- The repository's GNU89, MIPS/uClibc, Linux 4.4 and BusyBox compatibility constraints remain mandatory.

## Latest source change and exact-head verification

### USB modeswitch strict integer tokens — commit `6216543c50543c226e4a0e99735cd3b425f18f0d`

- `strtol()` skips leading C-locale whitespace. That behavior was too permissive for USB VID/PID and other CLI/config integer tokens, which must be exact.
- `usb_modeswitch_parse_integer()` now rejects a leading whitespace byte with `isspace((unsigned char)text[0])` before calling `strtol()`. The cast is required for the ctype API; the output value remains untouched on parse failure.
- Added regression cases for leading space and tab, in addition to existing trailing-whitespace, empty, overflow and range checks. The source checker now verifies the `ctype.h` include and leading-whitespace guard.
- Exact Actions on this SHA:
  - USB modeswitch argument bounds #51893830139: PASS. Generated the Tcl dispatcher, compiled it against Jim Tcl, syntax-compiled production modeswitch against libusb, compiled and ran the GNU89 ASan/UBSan regression, checked the udev wrapper and passed the production/source-trigger checker.
  - Process lifecycle inventory #51893830186: PASS.
  - HTTPD Authentication/Security #51893830075: PASS.
  - NVRAM transaction boundary audit #51893830017: IN_PROGRESS. All compiled/executed regression steps observed so far passed; the raw userland ioctl/kernel NVRAM caller audit was still running.
  - XY-C1 firmware validation #51893830052: IN_PROGRESS at `Build XY-C1`; all preceding host/source checks passed. TRX verification and artifact upload were pending. Do not claim L3 until those steps pass on this same SHA.
- No local checkout/compiler was available in this session. The listed test results are GitHub Actions results, not local executions.

## Other exact results closed during this pass

- Shadowsocks cleanup: product `7603c358ab64ecfc64150662ecd2b5e1150ef008`, checker `748d780e36c7406333114714088b3601f9927d79`. Corrected lifecycle #51891084417 PASS (all steps); HTTPD Authentication/Security #51891084416 PASS.
- HTTPD HTTPS port collision: product `6a6ec05157dc355554ce44140a40432907998d3c`. Exact XY-C1 #51888829893 PASS, including Build XY-C1, TRX verification and artifact upload.
- AdGuardHome owner revalidation: the first config-security run #51695179066 failed because an older fixture tried to share counters through shell subshells. The fixture was changed to persistent state files; exact corrected config-security #51695958037, Process inventory #51695958043 and XY-C1 #51695958003 all PASS. Do not reopen that fixture issue without new evidence.
- Wireless 802.1X failed-start rollback: `72e19af2aae8f60caf2daa2f39bb776a31a0e3bb` adds the inter-band gate so incomplete 5 GHz rollback prevents the 2.4 GHz authenticator launch. Process inventory #51822096822, 802.1x event-loop #51822096841 and XY-C1 #51822096766 PASS. XY-C1 Build, TRX and artifact upload all passed on that exact source SHA.
- Aria2 package setup ordering: source `09af4f9641d494878deaad7c151bbce21baffdd0`; exact Aria2 host/build-order regression #48667875526 and Process inventory #48667875031 PASS.

## Exact first action for the next GPT

1. Re-poll NVRAM audit #51893830017 and XY-C1 #51893830052 for exact SHA `6216543c50543c226e4a0e99735cd3b425f18f0d`. For NVRAM, inspect the raw ioctl/kernel caller audit step and logs if it fails. For XY-C1, confirm Build, TRX verification and artifact upload. Do not wait if either remains pending.
2. After these checks, take the next distinct, caller-backed P1 source issue from the current `REFACTOR_ROADMAP.md`. Prefer a reproducible source defect over checker-only churn. Do not re-audit the already closed slices above.
3. Commit any source/test fix as one complete atomic Git tree, then validate Actions for the resulting SHA. Update this handoff with the new exact checkpoint before context exhaustion.

## Verification boundary

- Only claim a focused host regression when its exact Actions job passed.
- Firmware L3 requires Build, TRX verification and artifact upload PASS on the same production-source SHA. A descendant docs/checker commit does not transfer L3 to a different product SHA.
- Physical-router L4 has not been performed in this workstream and remains NOT VERIFIED.
- Never claim a local test/build unless it was actually run in a local environment.
