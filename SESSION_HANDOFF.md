# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Parent main for this compatibility correction: `92df6125324f769f090ece66007bd7eed8329c1a`.
- Current production tree includes static IPTV checked gateway preflight, DHCP 6rd normalized provider-global-unicast validation, and USB modeswitch bounded embedded/file config parsing.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. PR #1 remains closed and unmerged. Develop on `main` only.
- The prior exact-head USB run #48006772207 failed at the new line-alignment assertion; the root cause was that the byte-counted reader stripped LF from normal short lines while the existing `ReadParseParam()` consumer expects `fgets()`-style newline retention. Other exact-head parent checks: AI docs #48006772331, 802.1x #48006772095, MiniUPnP UDP #48006772092, NFQUEUE #48006772001 and select #48006772023 PASS. XY-C1 #48006772332, NVRAM #48006772020, process #48006772067 and HTTPD #48006772032 were still in progress at last poll.

## Active task

The new byte-counted USB modeswitch file reader must reject embedded NUL without changing the legacy line representation. This correction preserves LF/CRLF bytes when they fit, and retains the old full-buffer special case for a terminal CRLF when the payload already fills the destination. It still:
- counts bytes explicitly instead of using `strlen()`;
- rejects embedded NUL with a distinct status and clears the destination;
- drains the entire physical line before returning an error;
- rejects oversized payloads without truncation or suffix re-parsing;
- preserves `fgets()` newline semantics for short lines.

The NUL fixture checks that the corrupt line is rejected, the rest of it is consumed, and the next valid setting is read as `z=1\\n`.

## Verification boundary

- Source SHA `92df6125324f769f090ece66007bd7eed8329c1a`: USB #48006772207 FAIL at the NUL-line alignment assertion. No later checker step ran. This is a real compatibility issue fixed in the current commit; do not mark the reader validated using this result.
- On the same parent SHA: AI docs #48006772331 PASS; 802.1x #48006772095 PASS; MiniUPnP UDP #48006772092, NFQUEUE #48006772001 and select #48006772023 PASS. XY-C1 #48006772332, NVRAM #48006772020, process #48006772067 and HTTPD #48006772032 were pending.
- The new commit changes production C header behavior and needs exact-head USB ASan/UBSan, source-checker, and XY-C1 Build/TRX/artifact validation. No local checkout/compiler; no local test/build claim. L3 pending; L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head push Actions. Prioritize USB modeswitch, XY-C1, AI docs, NVRAM, process lifecycle and HTTPD; verify each run's `head_sha`.
2. Confirm USB regression now returns the preserved newline for the next valid line while still rejecting/clearing the embedded-NUL line and consuming its suffix. If it fails, inspect the first failing step/log.
3. Require XY-C1 Build, TRX verification and artifact upload on the current production SHA before claiming L3. The XY-C1 workflow now includes `trunk/user/usb-modeswitch/**`.
4. Continue an independent unfinished source issue while Actions are pending. Do not repeat startup recovery or completed 6rd validation. L4 remains unverified.

## Verification boundary

- L1: static IPTV gateway initialization fixed; DHCP 6rd prefixes normalized and restricted to provider-global-unicast space before publication; USB modeswitch embedded/file lines are bounded and embedded NUL is rejected.
- L2: prior parent SHA passed AI docs, 802.1x and MiniUPnP UDP/NFQUEUE/select; USB failed due newline compatibility mismatch, corrected here; other parent Actions pending.
- L3: earlier e31 firmware source passed Build/TRX/artifact; current combined 6rd + USB source requires exact-head validation.
- L4: NOT VERIFIED; no physical router flashed/tested.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare live main, source baseline, exact-head Actions, verification boundary, blockers and first next action. Update only when a next-session-critical fact materially changes; otherwise leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

This repository is one continuous development effort across conversations. Recover once, then execute. Use one atomic main commit per logical source/test slice: create all blobs, one complete tree, one commit, then update main by non-forced compare-and-swap with the exact expected parent. A PENDING Action does not block independent work. Before context exhaustion, finish the safe current slice and leave an accurate checkpoint.
