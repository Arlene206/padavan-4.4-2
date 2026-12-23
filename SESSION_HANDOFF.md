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

Repair the Firewall Startup Stability source checker after the fail-closed schedule and URL-filter changes.

- Production schedule fix: `ccb92ace24b41da8f47a734e2a19d3047d34ecf4`. Oversized URL, Lightweight Filter and indexed MAC schedule fields return `E2BIG` and abort staged firewall rule publication instead of silently making configured filters inactive.
- Production URL-filter fix: `0ff1c2dac150964308b0d5e468562e3c62618fbe`. Malformed/control-character or over-capacity URL keywords now fail with `EINVAL`/`E2BIG` and abort ruleset publication instead of being silently skipped.
- Firewall Startup Stability run #51451112578 on `6625e0f653e2c57707dded8e4062aad7e5f0610a` failed at source-checker line 847. The checker range for `timematch_lw_filter_conv()` extended through the adjacent MAC reader and counted four checked-copy calls instead of two.
- The current workflow still uses that stale end marker. This correction bounds the Lightweight Filter slice immediately before `firewall_read_mac_filter_schedule()`. It changes the workflow checker only, not production C.
- A fresh Firewall Startup Stability run #51451464134 is in progress on `0ff1c2dac150964308b0d5e468562e3c62618fbe`; its result may still reflect the stale assertion. Exact-head CI after this correction is required.

## Completed recent production slices

- MiniUPnP config line reader `661b8930a58af0d74b275ef485b1fb66387f4102` rejects embedded NUL and overlong physical lines; `0b8669d156a309e3fcadbf77a2dae002fbc8b166` corrected the newline-stripped regression expectation.
- MiniUPnP UPnP permission policy uses bounded numeric ports/CIDR, full token validation, numeric/dotted IPv4 syntax and no-partial-publication. Its isolated GNU89 ASan/UBSan runtime passed, but the XY-C1 link caught missing sibling functions now restored.
- MiniUPnP options allocation/read/close failure handling discards partial state. LAN IPv4 parser rejects malformed CIDR/external-address tokens; NAT-PMP avoids success with unset external address.
- PCP MAP response preserves selected external port; absent MAP deletion is idempotent; PEER lifetime-zero cannot delete; unsupported protocol/wildcard requests fail closed; absent IPv6 pinhole cleanup does not mask backend errors.
- WAN/IPv6: MAN teardown clears partial NVRAM snapshots; disabled IPv6 cleanup runs through startup callers; SIT endpoint routes remain until old-tunnel deletion succeeds. PPPoE/MWAN rollback, firmware-update stop errors and service result propagation are hardened.
- Firewall schedule validation now rejects oversized date/time values with `E2BIG`; URL keyword validation now fails closed on malformed or oversized reject-list entries. See production commits `ccb92ace24b41da8f47a734e2a19d3047d34ecf4` and `0ff1c2dac150964308b0d5e468562e3c62618fbe`.

## Verification boundary

- Parent SHA for this checker-only correction: `0ff1c2dac150964308b0d5e468562e3c62618fbe`.
- Firewall Startup Stability run #51451112578 on `6625e0f653e2c57707dded8e4062aad7e5f0610a` FAILED at source-checker line 847 because the Lightweight Filter extraction also included the MAC reader. Earlier C test steps passed; downstream firewall helper tests were skipped.
- Firewall Startup Stability run #51451464134 on `0ff1c2dac150964308b0d5e468562e3c62618fbe` was IN_PROGRESS at last poll, and the workflow still contained the same stale extraction boundary.
- Exact-head MiniUPnP options parser run #51451464081, UDP framing #51451464092, NFQUEUE SSDP framing #51451464113, select-FD #51451464102 and SSDP M-SEARCH header #51451464574 were in progress at last poll; other runs on that SHA were queued/pending or in progress.
- XY-C1 validation #51451464562 on `0ff1...` was IN_PROGRESS at last poll. The earlier XY-C1 run #51447771024 on production source SHA `32b9e3ec17d9ae14d01ec732180c63c0bbb86ffb` passed Build XY-C1, TRX verification and artifact upload; host-only validation was skipped.
- No physical-router test is asserted.

## Exact first action for the next GPT

1. Fetch live `main` and poll its exact-head Firewall Startup Stability run. Confirm the Lightweight Filter source slice stops before the MAC reader, then confirm the full firewall regression job—including `firewall_filter_policy.c`—runs and passes.
2. Poll exact-head XY-C1 validation; confirm Build XY-C1, TRX verification and artifact upload, and state whether host-only validation was skipped.
3. Poll the other exact-head in-progress Actions. Inspect and repair any real failure before treating the current head as green.
4. Continue with a distinct caller-backed networking/service defect. Do not repeat the completed MiniUPnP parser, PID ctype, PCP, WAN IPv6, service lifecycle, NVRAM transaction or firewall schedule audits without new evidence.
5. Keep each logical change in one complete Git tree and one atomic main commit; update main with `force:false` and fetched `expected_sha`. Never force-push.

