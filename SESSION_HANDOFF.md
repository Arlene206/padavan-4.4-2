# Padavan 4.4 — SESSION HANDOFF

## Current repository state

- Parent main for the active USB parser fix: `78cff2158687c3a4a9984e2f464f878da466affd`; this slice will be committed atomically on `main`.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. PR #1 remains closed and unmerged. Never develop on backup or a side branch.
- Recent production sources include static IPTV gateway initialization validation, DHCP 6rd provider-global-prefix validation and USB modeswitch embedded/file line bounds.
- On parent `78cff2158687c3a4a9984e2f464f878da466affd`: USB modeswitch #48006230410 PASS, AI docs #48006230415 PASS, workflow size guard #48006230449 PASS and 802.1x #48006230441 PASS. XY-C1 #48006230424, NVRAM #48006230418 and process #48006230489/#48006230472 were still in progress at last poll.

## Active task

The complete-line parser in `usb_modeswitch_read_config_line()` still used `fgets()` followed by `strlen()`. Since `fgets` can read embedded NUL bytes while `strlen` stops at the first NUL, a binary config line could hide suffix bytes from length validation and permit the suffix to be parsed as a separate setting. Replacing it with an explicit byte-counted `fgetc()` loop:
- consumes the entire physical line even after detecting invalid input;
- rejects embedded NUL separately from overlong lines;
- enforces the 1023-byte payload limit without splitting or truncating;
- strips only CRLF terminators and preserves a lone CR as data;
- clears the destination before returning input errors.

The production wrapper explicitly aborts on embedded NUL. The added binary tmpfile regression verifies the suffix is consumed and the next valid setting is read intact. The source checker requires byte-counted NUL detection, wrapper handling and regression markers.

## Verification boundary

- The previous source SHA `78cff2158687c3a4a9984e2f464f878da466affd` passed USB modeswitch #48006230410, AI docs #48006230415, workflow size guard #48006230449 and 802.1x #48006230441. XY-C1 #48006230424 was still in progress at Build; NVRAM #48006230418 and process #48006230489/#48006230472 were in progress. Those results do not validate this NUL-safe reader.
- This production-source change requires its own exact-head USB C/ASan/UBSan regression and XY-C1 Build, TRX verification and artifact upload. Match every run's `head_sha`; inspect the first failing job log on any failure.
- No local checkout/compiler was available. No local C test or firmware build is claimed. L3 is pending for current source; L4 NOT VERIFIED (no physical router test).

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head `event=push` Actions. Prioritize USB modeswitch bounds, XY-C1 firmware, AI docs, NVRAM and process lifecycle; verify each run's `head_sha`.
2. Confirm the USB host regression rejects the embedded-NUL line, consumes suffix bytes through newline, clears the rejected buffer and reads the next valid line intact.
3. Require XY-C1 Build, TRX verification and artifact upload on the current production SHA before claiming L3. The workflow now watches `trunk/user/usb-modeswitch/**`; a missing run is a trigger-contract defect.
4. Continue an independent unfinished source task while Actions are pending. Do not repeat completed 6rd validation, USB line-bound checks or startup recovery. L4 remains unverified.

## Verification boundary

- L1: static IPTV uninitialized gateway read fixed; DHCP 6rd prefixes fail closed before publication and require normalized provider-global-unicast space; USB modeswitch embedded/file line sizes are bounded, and embedded NUL is explicitly rejected.
- L2: parent 78cff USB, AI-doc, workflow-size and 802.1x runs passed; current NUL-safe slice awaits exact-head host regression and related Actions.
- L3: earlier e31 firmware source passed Build/TRX/artifact; current combined 6rd + USB production source requires its own exact-head build.
- L4: NOT VERIFIED; no physical router was flashed or tested.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending, compare live main, source baseline, exact-head Actions, verification boundary, blockers and first next action. Update only when a next-session-critical fact materially changes; otherwise leave this file untouched and do not create a no-op commit.

# Cross-session execution mandate

This repository is one continuous development effort across conversations. Recover once, then execute. Use one atomic main commit per logical source/test slice: create all blobs, one complete tree, one commit, then update main by non-forced compare-and-swap with the exact expected parent. A PENDING Action does not block independent work. Before context exhaustion, finish the safe current slice and leave an accurate checkpoint.
