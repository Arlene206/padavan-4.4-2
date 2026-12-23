# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Recover once, then prioritize production-source fixes, focused regressions and exact-SHA validation.

- Work on `main` only. One logical task = one complete Git tree and one atomic main commit. Update main with non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or create branches/PRs. A PENDING independent workflow does not block other work.
- Do not claim a test, firmware build, artifact or hardware check without exact evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live `main`. Before context exhaustion, finish a safe implementation slice, record the exact production-source SHA and Actions state, and leave the next concrete task for the next GPT. Record the remaining verification boundary and first concrete action for the next session. If all facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no commit; do not create a no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main immediately before this checkpoint: `0b8669d156a309e3fcadbf77a2dae002fbc8b166`.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Current source slice: `661b8930a58af0d74b275ef485b1fb66387f4102` — fix(miniupnpd): reject embedded NUL in config lines.
- The latest source slice hardens MiniUPnP config line reads: byte-counted `fgetc()`, embedded-NUL rejection, and draining invalid lines before the next read.
- Main's latest commits at checkpoint time:
- `0b8669d156a309e3fcadbf77a2dae002fbc8b166` — test(miniupnpd): expect newline-stripped config line
- `661b8930a58af0d74b275ef485b1fb66387f4102` — fix(miniupnpd): reject embedded NUL in config lines
- `b2049ab8632bd170c2cbe8cf1902af1ac8378c87` — test(miniupnpd): fix newline escape in config source checker
- `bf21a47539ad1347ad671f98307f7c57b395b2e6` — test(miniupnpd): correct config line newline fixtures
- `f30ae338a579aee9342a44969eca0e631c7f739d` — fix(miniupnpd): reject truncated configuration lines
- Git writes in this workflow use a complete tree and one commit, then a non-force main ref update with `expected_sha`.

## Active task

MiniUPnP configuration input validation and CI closure.

Source commit: `661b8930a58af0d74b275ef485b1fb66387f4102`.

The reader now treats configuration input as bytes, rejects embedded NUL instead of allowing string functions to hide the remainder of a physical line, drains malformed lines to preserve stream alignment, keeps overlong-line handling, and distinguishes embedded-NUL diagnostics. Regression coverage includes a NUL-containing line followed by a valid line plus an unterminated NUL-containing final line.

Latest Actions status for the exact source SHA:
- MiniUPnP options parser whitespace and pointer safety: run 51443501538, completed/failure, SHA undefined.
- MiniUPnP select descriptor bounds regression: run 51443501142, completed/success, SHA undefined.
- MiniUPnP network and lease text input safety: run 51443501361, completed/success, SHA undefined.
- MiniUPnP NFQUEUE SSDP packet framing regression: run 51443501384, completed/success, SHA undefined.
- MiniUPnP SSDP M-SEARCH header bounds regression: run 51443501005, completed/success, SHA undefined.
- MiniUPnP UDP datagram receive framing regression: run 51443501153, completed/success, SHA undefined.
- 802.1x event-loop, descriptor and RADIUS safety: run 51443501007, completed/success, SHA undefined.
- AI handoff documentation contract: run 51443501147, completed/success, SHA undefined.
- Process lifecycle inventory - 661b8930a58af0d74b275ef485b1fb66387f4102: run 51443501036, completed/success, SHA undefined.
- HTTPD Authentication and Security Regression: run 51443501549, completed/success, SHA undefined.
- XY-C1 Firmware Validation: run 51443501085, in_progress/no conclusion, SHA undefined.
- NVRAM transaction boundary audit: run 51443501212, in_progress/no conclusion, SHA undefined.

Do not claim a router firmware build or hardware validation from these source-level regression workflows.

## Completed production slices

- MAN route teardown: `a8b361a` clears gateway/address/netmask/DNS outputs if the transactional NVRAM snapshot fails. A separately checked gateway can authorize idempotent default-route cleanup, but incomplete fields cannot authorize host-/32 or DNS route deletion; persisted metadata remains available for retry.
- Disabled IPv6 lifecycle: `ecb912f` makes `wan6_up()` delegate disabled mode to `wan6_down()`; `a5a7caf` routes the checked disabled sentinel through WAN callbacks, static MAN launch and normal WAN startup so cleanup runs even without a preceding stop.
- SIT endpoint route preservation: `e41bf05798564b6dcfa8a7daa3c64b6df70ba598` moves owned endpoint-route cleanup until after successful deletion of an existing SIT tunnel. If tunnel deletion fails, the existing tunnel and its route/ownership record remain intact for retry; if the tunnel is already absent, orphaned route cleanup still runs. The regression in `304643d` now verifies presence probe → old tunnel deletion → owned route cleanup → replacement tunnel creation.
- PCP MAP NAT response: `29989b6` removes the erroneous success-path overwrite of the selected external port with the internal port. After collision scanning, the PCP response retains the actual port passed to the NAT redirect backend. A GNU89 ASan/UBSan regression covers no-collision selection, collision increment, replacement, zero-port defaulting and PREFER_FAILURE behavior.

## Verification boundary

- Source-level regression CI is the evidence boundary for the MiniUPnP config-line slice. The exact workflow run IDs and SHA are listed under Active task.
- A failed earlier run on the preceding commit was caused by a Python source-checker escape assertion; the checker was corrected in commit `b2049ab8632bd170c2cbe8cf1902af1ac8378c87`. Do not attribute that failure to the production parser.
- No physical router test, image flash, or WAN/LAN runtime validation is asserted unless a matching artifact/test is explicitly recorded.
- Before merging any future changes, inspect the exact SHA's Actions rather than inferring status from a neighboring commit.

## Exact first action for the next GPT

1. Read this checkpoint once, fetch `main` and the backup ref, then poll the exact Actions run(s) above for source commit `661b8930a58af0d74b275ef485b1fb66387f4102`. If a job failed, inspect its logs and fix the concrete failure before touching unrelated code.
2. If CI is pending, continue with a separate, independently testable source defect; do not wait idle.
3. Preserve small atomic commits. For multi-file changes, create every blob, one complete tree, one commit, then update `main` with `force:false` and `expected_sha` equal to the fetched parent. Never force-push.
4. Before context renewal, update this handoff and `dev_log.md` in one atomic documentation commit when possible.
