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

Align the HTTPD security workflow's firewall URL-pattern checker with the fail-closed production policy.

- Production change `0ff1c2dac150964308b0d5e468562e3c62618fbe` made malformed/control-character and oversized URL keywords abort staged firewall publication through `firewall_url_filter_value_status()` and `firewall_url_filter_read_failure()`.
- The new exact-head Firewall Startup Stability run #51451612236 on `aff5b016ce1e6b6d29e23dfe23b9ac1b59d9697a` passed all steps, including the corrected Lightweight Filter boundary and the full firewall helper regression group.
- Exact-head HTTPD security run #51451612219 on `aff5...` failed its shared static checker at Python line 945: the HTTPD workflow still expected the old `firewall_url_filter_value_is_safe()` branch, although production now uses status/error propagation. This checker-only correction updates the expected ordering and verifies fail-closed handling; no production C code is changed here.
- XY-C1 validation #51451464562 on production source parent `0ff1...` was still in progress at last poll; its result is required before claiming the latest production firmware build complete.

## Completed recent production slices

- MiniUPnP config line reader `661b8930a58af0d74b275ef485b1fb66387f4102` rejects embedded NUL and overlong physical lines; `0b8669d156a309e3fcadbf77a2dae002fbc8b166` corrected the newline-stripped regression expectation.
- MiniUPnP UPnP permission policy uses bounded numeric ports/CIDR, full token validation, numeric/dotted IPv4 syntax and no-partial-publication. Its isolated GNU89 ASan/UBSan runtime passed, but the XY-C1 link caught missing sibling functions now restored.
- MiniUPnP options allocation/read/close failure handling discards partial state. LAN IPv4 parser rejects malformed CIDR/external-address tokens; NAT-PMP avoids success with unset external address.
- PCP MAP response preserves selected external port; absent MAP deletion is idempotent; PEER lifetime-zero cannot delete; unsupported protocol/wildcard requests fail closed; absent IPv6 pinhole cleanup does not mask backend errors.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots; disabled IPv6 cleanup runs through startup callers; SIT endpoint routes remain until old-tunnel deletion succeeds. PPPoE/MWAN rollback, firmware-update stop errors and service result propagation are hardened.
- Firewall schedule validation now rejects oversized date/time values with `E2BIG`; URL keyword validation now fails closed on malformed or oversized reject-list entries. See production commits `ccb92ace24b41da8f47a734e2a19d3047d34ecf4` and `0ff1c2dac150964308b0d5e468562e3c62618fbe`.

## Verification boundary

- Parent SHA for this HTTPD workflow checker correction: `aff5b016ce1e6b6d29e23dfe23b9ac1b59d9697a`.
- Firewall Startup Stability run #51451612236 on `aff5...` PASS: all source contracts and all C regression/build helper steps completed successfully, including `firewall_filter_policy.c`.
- HTTPD Authentication and Security run #51451612219 on `aff5...` FAILED in its combined Python source checker at line 945. The failing assertion still expected the previous direct `firewall_url_filter_value_is_safe(filterstr)` conditional; actual source correctly uses `firewall_url_filter_value_status()`, errno propagation and staged-publication abort. Earlier HTTPD runtime/policy tests and unrelated source checks in that job passed.
- Workflow file-size guard #51451612204, AI handoff documentation contract #51451612246, 802.1x safety #51451612228, MiniUPnP options parser #51451612267, MiniUPnP network/lease #51451612251, NFQUEUE framing #51451612220, UDP framing #51451612233, SSDP M-SEARCH #51451612271 and select-FD #51451612284 all PASS on `aff5...`.
- XY-C1 validation #51451464562 on `0ff1...` was IN_PROGRESS at last poll. Earlier XY-C1 run #51447771024 on `32b9...` passed Build XY-C1, TRX verification and artifact upload; host-only validation was skipped. Do not transfer those results to later production source.
- No physical-router test is asserted.

## Exact first action for the next GPT

1. Fetch live `main` and poll the exact-head HTTPD Authentication and Security run. Confirm the URL filter checker now requires the validated status/error/abort sequence and passes.
2. Poll exact-head XY-C1 validation for the current production source; confirm Build XY-C1, TRX verification and artifact upload. State explicitly whether host-only validation ran or was skipped.
3. Poll all other exact-head Actions; repair any real failures rather than treating queued/running jobs as green.
4. Continue with a distinct caller-backed network/service defect. Do not repeat completed MiniUPnP, PID ctype, PCP, WAN IPv6, service lifecycle, NVRAM transaction, firewall schedule or URL filter audits without new evidence.
5. Each logical change must be one complete Git tree and one atomic main commit; use `force:false` and the fetched `expected_sha`. Never force-push.

