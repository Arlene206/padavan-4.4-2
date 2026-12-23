# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on `main` only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live `main`. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent before this firewall checker correction: `0ff1c2dac150964308b0d5e468562e3c62618fbe`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; never use as a workspace.
- Other historical `work/*` refs may exist; execution is main-only.

## Active task

Fix URL-filter normalization so a nonempty scheme-only keyword cannot be silently discarded.

- Production URL filter validation already rejects control/quote/backslash values and over-capacity entries; however, `include_webstr_filter()` strips leading `http://` or `https://` before validation. A stored nonempty value consisting only of a scheme becomes an empty string, then the existing empty-row no-op path silently drops it from the reject list.
- Add a normalized-value policy that permits genuinely empty UI rows but returns `EINVAL` when a nonempty stored value normalizes to empty. Route the production builder through this policy and add GNU89 regressions for blank rows, valid scheme-prefixed domains and scheme-only entries.
- Update the Firewall Startup Stability and HTTPD workflow source contracts to require the new policy call and fail-closed ordering.
- Parent main: `124b33ffe92e4f4737b7860f74aa3d9766274749`. This is a production-source change; exact-head tests and XY-C1 validation are required.

## Completed recent production slices

- MiniUPnP config line reader `661b8930a58af0d74b275ef485b1fb66387f4102` rejects embedded NUL and overlong physical lines; `0b8669d156a309e3fcadbf77a2dae002fbc8b166` corrected the newline-stripped regression expectation.
- MiniUPnP UPnP permission policy uses bounded numeric ports/CIDR, full token validation, numeric/dotted IPv4 syntax and no-partial-publication. Its isolated GNU89 ASan/UBSan runtime passed, but the XY-C1 link caught missing sibling functions now restored.
- MiniUPnP options allocation/read/close failure handling discards partial state. LAN IPv4 parser rejects malformed CIDR/external-address tokens; NAT-PMP avoids success with unset external address.
- PCP MAP response preserves selected external port; absent MAP deletion is idempotent; PEER lifetime-zero cannot delete; unsupported protocol/wildcard requests fail closed; absent IPv6 pinhole cleanup does not mask backend errors.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots; disabled IPv6 cleanup runs through startup callers; SIT endpoint routes remain until old-tunnel deletion succeeds. PPPoE/MWAN rollback, firmware-update stop errors and service result propagation are hardened.
- Firewall schedule validation now rejects oversized date/time values with `E2BIG`; URL keyword validation fails closed on unsafe/oversized values and now also rejects nonempty scheme-only rows. See production commits `ccb92ace24b41da8f47a734e2a19d3047d34ecf4` and `0ff1c2dac150964308b0d5e468562e3c62618fbe` plus the current URL-normalization fix.

## Verification boundary

- Parent SHA for this HTTPD workflow checker corr## Verification boundary

- Parent main before this source change: `124b33ffe92e4f4737b7860f74aa3d9766274749`.
- Firewall Startup Stability run #51451612236 on `aff5...` PASS after bounding the Lightweight Filter source-checker range.
- HTTPD Authentication and Security run #51451612219 on `aff5...` FAILED at Python source checker line 945 because its expected URL validation branch was stale. Checker correction commit `124b33ffe92e4f4737b7860f74aa3d9766274749` updates that assertion; its exact-head HTTPD run #51452080980 was queued at the last poll.
- Other completed checks on `aff5...`: workflow file size guard, handoff documentation, 802.1x event loop, MiniUPnP options parser, network/lease text safety, NFQUEUE framing, UDP framing, SSDP M-SEARCH and select-FD regressions all PASS.
- XY-C1 run #51451464562 on `0ff1...` remained in progress at last poll; it is not an exact-head result for the current source change. Earlier XY-C1 #51447771024 on `32b9...` passed Build XY-C1, TRX verification and artifact upload, with host-only validation skipped.
- No physical-router test is asserted.

xact-head HTTPD Authentication and Security run. Confirm the URL filter checker now requires the validated status/error/abort sequence and passes.
2. Poll exact-head XY-C1 validation for the current production source; confirm Build XY-C1, TRX verification and artifact upload. State explicitly whether host-only validation ran or was skipped.
3. Poll all other exact-head Actions; repair any real failures rather than treating queued/running jobs as green.
4. Continue with a distinct caller-backed network/service defect. Do not repeat completed MiniUPnP, PID ctype, PCP, WAN IPv6, service lifecycle, NVRAM transaction, firewall schedule or URL filter audits without new evidence.
5. Each logical change must be one complete Git tree and one atomic main commit; use `force:false` and the fetched `expected_sha`. Never force-push.
## Exact first action for the next GPT

1. Fetch live `main` and poll exact-head Firewall Startup Stability and HTTPD security runs. Confirm both assert the normalized URL policy and the full firewall regression suite passes.
2. Poll exact-head XY-C1 validation and confirm Build XY-C1, TRX verification and artifact upload; state whether host-only validation was skipped.
3. Poll other exact-head Actions and repair any concrete failure.
4. Continue with a distinct caller-backed networking/service defect; do not repeat completed MiniUPnP, PID ctype, PCP, WAN IPv6, service lifecycle, NVRAM transaction, schedule or URL-filter audits without new evidence.
5. Use one full Git tree and atomic commit per logical task, then update main with `force:false` and fetched `expected_sha`. Never force-push.

