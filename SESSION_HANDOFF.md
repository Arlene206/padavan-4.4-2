# SESSION HANDOFF — 2026-12-26 (WAN6 snapshot consumer contract repair)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; the meaningful production baselines remain WDS snapshot `49d1dcd7d0ec14871f089049c9a1bb98f1618c04` and WAN6 startup snapshot `b05d71105a31c4e39569565a98ef02a7ca268bc8`. The current follow-up repairs the modem checker's exported-SIT-wrapper regex and migrates two remaining consumer contracts to the already-implemented WAN6 startup snapshot; it changes validation only, not firmware C.
- Protected archival backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Startup recovery and project-document/branch inventory were completed once; do not repeat broad audit without drift evidence.
- Main-only complete-tree atomic commits, expected-SHA non-force updates.

## Active task

- WDS atomic startup selector snapshot: production SHA `49d1dcd7d0ec14871f089049c9a1bb98f1618c04`; dedicated marker regression `51825281738` PASS.
- Wireless radio-state checker correction: exact SHA `ce2cacc643d705efc5f9e2d68fae8d21f48c505c`, run `51826324483` PASS.
- SIT compatibility-wrapper checker correction: on pre-fix main SHA `fb9d90656895accbea6a7a17a9692b7ad9b9b395`, USB modem identity `51828380614`, Firewall Startup `51828380822`, Process lifecycle `51828380408`, and XY-C1 `51828380429` all failed at the same one-line function-signature assertion. The current commit replaces it with a whitespace-tolerant ABI check and validates the wrapper's snapshot/error/mode/delegation behavior; exact new-SHA reruns are required.
- On exact SHA `e31bf01f299545970331707337707f409fba94fd`: modem identity `51829584565` and Firewall Startup `51829584535` failed because the follow-up regex had an extra escape; WAN DHCP `51829584454` failed at `<stdin>:960` on the obsolete standalone IPv6 selector assertion; WAN route `51829584489` failed at `scripts/check_wan_dns_read_status.py:1289` on obsolete per-field native DHCP NVRAM reads. The current commit fixes all three contracts.
- The same exact SHA had AI handoff `51829584521`, 802.1x `51829584539`, HTTPD `51829584508`, and the MiniUPnP parser/descriptor/NFQUEUE/text/UDP/M-SEARCH suites `51829584567`, `51829584546`, `51829584476`, `51829584519`, `51829584503`, `51829584540` PASS. Process lifecycle `51829584518` and XY-C1 `51829584499` were IN_PROGRESS at last inspection; XY-C1 has no confirmed Build/TRX/artifact result.
- WAN6 complete transactional startup snapshot is committed in `b05d71105a31c4e39569565a98ef02a7ca268bc8`; its GNU89/Werror/ASan/UBSan regression passed in IPv6 runs `51827667879` and `51827816149`. On validation SHA `54678be07314b50f52b81153ad80a32c2f73709f`, IPv6 `51828103481`, native-route `51828103498`, 6rd `51828103426`, and HTTPD `51828103508` all PASS.
- XY-C1 run `51827667890` for production SHA `b05d71105a31c4e39569565a98ef02a7ca268bc8` FAILED before firmware make/build at host step 33. `scripts/check_modem_wan_start_status.py:1129` still searched for the former `int start_sit_tunnel(int ipv6_type` implementation; production now keeps that public ABI as a wrapper while tunnel operations are in `start_sit_tunnel_with_snapshot()`.
- This checker-only follow-up points the command/status assertions at the internal implementation, preserves an explicit public ABI assertion, and verifies `wan6_up()` passes its owned snapshot to the internal implementation. Firmware source is unchanged.
- No local checkout/compiler is available. Exact-head WAN DHCP and XY-C1 Actions must validate the repair; L3 remains NOT VERIFIED until one exact production SHA passes build, TRX and artifact upload.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- On exact validation SHA `54678be07314b50f52b81153ad80a32c2f73709f`: IPv6 service-type `51828103481` PASS; WAN native-route rollback `51828103498` PASS; WAN 6rd multiple-relay `51828103426` PASS; HTTPD `51828103508` PASS; and the other exact-head MiniUPnP, 802.1x and AI handoff host suites passed.
- On pre-fix main SHA `fb9d90656895accbea6a7a17a9692b7ad9b9b395`, the current modem source checker falsely rejected the line-broken public SIT wrapper signature in USB modem identity `51828380614`, Firewall Startup `51828380822`, Process lifecycle `51828380408`, and XY-C1 `51828380429`. The new commit corrects that contract; its exact-head reruns are pending. WAN DHCP `51828380839` and WAN route `51828380399` have separate source-check failures recorded above; no firmware build or L3 evidence exists.
- XY-C1 `51827667890` on production SHA `b05d71105a31c4e39569565a98ef02a7ca268bc8` FAILED at step 33, before cross-build, because `check_modem_wan_start_status.py` referenced the old SIT function signature. Prior host policy tests in its log passed; this is not evidence of a firmware compiler failure and no Build/TRX/artifact evidence exists for b05.
- Both XY-C1 and WAN DHCP callback workflows include `scripts/check_modem_wan_start_status.py` in their path filters; this checker-only commit should retrigger both. Inspect exact new SHA results.
- L3 remains NOT VERIFIED until Build XY-C1, TRX verification and artifact upload all PASS on one exact production SHA. Physical-router L4 remains NOT VERIFIED. Protected backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## Exact first action for the next GPT

1. Inspect exact-head push Actions for the current WAN6 checker-contract commit: USB modem identity, Firewall Startup, WAN DHCP callback, WAN route status, Process lifecycle, and XY-C1. Confirm the regex and transactional-snapshot consumer assertions pass; repair any later failure from its first causal log.
2. If the snapshot contracts pass, continue the active WAN6 validation queue: inspect any additional exact-head IPv6/6rd/native-route results and confirm the existing snapshot C regression really executed. Do not mark L2 closed on unrelated PASS suites.
3. XY-C1 L3 remains NOT VERIFIED: pre-fix XY-C1 run `51829584499` on `e31bf01f299545970331707337707f409fba94fd` was IN_PROGRESS at last inspection, and older `51828380429` failed before firmware make. Require Build, TRX verification and artifact upload on one exact production SHA before recording L3. Physical-router L4 remains NOT VERIFIED.
4. Continue a distinct P1 caller-backed network/lifecycle task while independent Actions are pending. Do not reopen completed PID1, DBDC, WDS or WAN6 snapshots without new evidence; never modify the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
