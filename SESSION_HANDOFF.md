# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on `main` only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live `main`. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Current main: `5b51795ae4aaf586521270910a73fa7317a62277`.
- Previous parent before the scheme-only URL normalization fix: `124b33ffe92e4f4737b7860f74aa3d9766274749`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve permanently; never use as a workspace.
- Other historical `work/*` refs may exist; execution is main-only.

## Active task

Validate the firewall URL normalization fail-closed change on exact main SHA and repair any genuine failures.

- Production URL filter validation rejects control/quote/backslash values and over-capacity entries. A further edge case was found: a nonempty value consisting only of `http://` or `https://` was stripped to an empty string and silently treated like a blank UI row.
- Commit `5b51795ae4aaf586521270910a73fa7317a62277` adds `firewall_url_filter_normalized_value_status()`. Truly empty UI rows remain no-ops; scheme-only nonempty values return `EINVAL`; valid scheme-prefixed values are preserved. The production URL filter builder calls this helper before the empty-row path.
- Added GNU89 policy assertions for empty entries, valid http/https values, scheme-only inputs and invalid arguments/capacity.
- Updated both Firewall Startup Stability and HTTPD workflow source contracts to require the normalized helper and its failure ordering.
- The preceding HTTPD checker mismatch was fixed in `124b33ffe92e4f4737b7860f74aa3d9766274749`; its exact-head HTTPD run #51452080980 passed.

## Completed recent production slices

- MiniUPnP config line reader `661b8930a58af0d74b275ef485b1fb66387f4102` rejects embedded NUL and overlong physical lines; `0b8669d156a309e3fcadbf77a2dae002fbc8b166` corrected the newline-stripped regression expectation.
- MiniUPnP UPnP permission policy uses bounded numeric ports/CIDR, full token validation, numeric/dotted IPv4 syntax and no-partial-publication. The permission parser was restored without dropping matcher/enforcement/export entry points in `32b9e3ec17d9ae14d01ec732180c63c0bbb86ffb`.
- MiniUPnP options allocation/read/close failure handling discards partial state. LAN IPv4 parser rejects malformed CIDR/external-address tokens; NAT-PMP avoids success with unset external address.
- PCP MAP response preserves selected external port; absent MAP deletion is idempotent; PEER lifetime-zero cannot delete; unsupported protocol/wildcard requests fail closed; absent IPv6 pinhole cleanup does not mask backend errors.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots; disabled IPv6 cleanup runs through startup callers; SIT endpoint routes remain until old-tunnel deletion succeeds. PPPoE/MWAN rollback, firmware-update stop errors and service result propagation are hardened.
- Firewall schedule validation returns `E2BIG` for oversized date/time values and aborts staged firewall publication: `ccb92ace24b41da8f47a734e2a19d3047d34ecf4`.
- URL keyword validation now rejects malformed/unsafe values and capacity overflow instead of silently omitting configured REJECT entries: `0ff1c2dac150964308b0d5e468562e3c62618fbe`. The new scheme-only normalization guard is in `5b51795ae4aaf586521270910a73fa7317a62277`.

## Verification boundary

- Firewall Startup Stability run #51451612236 on `aff5b016ce1e6b6d29e23dfe23b9ac1b59d9697a` PASS: source contracts and all firewall C regression/build helper steps completed successfully, including `firewall_filter_policy.c`.
- HTTPD Authentication and Security run #51451612219 on `aff5...` FAILED at an obsolete source assertion expecting the pre-status URL check. Checker-only fix `124b33ffe92e4f4737b7860f74aa3d9766274749` was validated by exact-head HTTPD run #51452080980: SUCCESS.
- Other exact-head runs on `aff5...` that passed: workflow file-size guard, handoff documentation contract, 802.1x safety, MiniUPnP options parser, network/lease text safety, NFQUEUE framing, UDP framing, SSDP M-SEARCH and select-FD regressions.
- Current exact-main runs for `5b51795ae4aaf586521270910a73fa7317a62277` were observed in progress/queued: Firewall Startup Stability #51452320247; HTTPD #51452320308; XY-C1 #51452320264; MiniUPnP options parser #51452320180; network/lease #51452320365; NFQUEUE #51452320216; UDP framing #51452320328; SSDP M-SEARCH #51452322686; select-FD #51452320197; 802.1x #51452320144; WAN DHCP callback #51452320185; WAN route #51452320233; FULLCONENAT #51452320188; NVRAM transaction audit #51452320255; VPN lifecycle #51452320186; AP/router checked-consumer #51452320204; AI handoff #51452320415; IPv6 service-type #51452320422; process lifecycle #51452320324; workflow size guard #51452320395. Their results are not yet known.
- Older XY-C1 run #51451464562 on `0ff1...` was still in progress at last poll; it is superseded as an exact source-head check by current run #51452320264. Earlier XY-C1 run #51447771024 on `32b9...` passed Build XY-C1, TRX verification and artifact upload; host-only validation was skipped.
- No physical-router test is asserted.

## Exact first action for the next GPT

1. Fetch live `main` and poll exact-head Firewall Startup Stability #51452320247 and HTTPD #51452320308. Confirm the new normalized URL helper source contract passes and the firewall C helper regression is run.
2. Poll exact-head XY-C1 #51452320264; confirm Build XY-C1, TRX verification and artifact upload, and state whether host-only validation ran or was skipped.
3. Poll the other in-progress/queued checks listed above and repair any concrete failure. Do not treat queued or pending workflows as green.
4. Continue with a distinct caller-backed networking/service defect. Do not repeat completed MiniUPnP, PID ctype, PCP, WAN IPv6, service lifecycle, NVRAM transaction, firewall schedule or URL filter audits without new evidence.
5. Keep one complete Git tree and one atomic main commit per logical task. Update main with `force:false` and the fetched `expected_sha`; never force-push.
