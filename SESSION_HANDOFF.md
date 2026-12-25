# SESSION HANDOFF — 2026-12-26 (WAN VLAN SIT consumer checker repair)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; live main before this checker follow-up is `867d9b9caa7b745d91074277827bc349044a331f`. Meaningful production baselines remain WDS snapshot `49d1dcd7d0ec14871f089049c9a1bb98f1618c04` and WAN6 startup snapshot `b05d71105a31c4e39569565a98ef02a7ca268bc8`. Current work is checker/workflow-only; firmware C is unchanged. The native-static address/gateway snapshot regression is included in production baseline `3b277fbaab8ca63717039dbcacec90a0b6caa1da`; XY-C1 run `51831220389` for that exact production SHA was still IN_PROGRESS at the latest check, so L3 is not confirmed.
- Protected archival backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Startup recovery and project-document/branch inventory were completed once; do not repeat broad audit without drift evidence.
- Main-only complete-tree atomic commits, expected-SHA non-force updates.

## Active task

- WDS atomic startup selector snapshot: production SHA `49d1dcd7d0ec14871f089049c9a1bb98f1618c04`; dedicated marker regression `51825281738` PASS.
- Wireless radio-state checker correction: exact SHA `ce2cacc643d705efc5f9e2d68fae8d21f48c505c`, run `51826324483` PASS.
- SIT compatibility-wrapper checker correction: on pre-fix main SHA `fb9d90656895accbea6a7a17a9692b7ad9b9b395`, USB modem identity `51828380614`, Firewall Startup `51828380822`, Process lifecycle `51828380408`, and XY-C1 `51828380429` all failed at the same one-line function-signature assertion. The current commit replaces it with a whitespace-tolerant ABI check and validates the wrapper's snapshot/error/mode/delegation behavior; exact new-SHA reruns are required.
- Exact SHA `e31bf01f299545970331707337707f409fba94fd`: USB modem `51829584565`, Firewall Startup `51829584535`, WAN DHCP `51829584454`, and WAN route `51829584489` failed at checker issues subsequently repaired in `d165bf615c6dc8ee3ae55d104467a11fdf7b6147`. Process lifecycle `51829584518` and XY-C1 `51829584499` later completed with the same modem-checker regex compile error; neither reached firmware build.
- Exact SHA `d165bf615c6dc8ee3ae55d104467a11fdf7b6147`: USB modem `51830115724` and Firewall Startup `51830115787` PASS; WAN DHCP `51830115878` failed at inline `<stdin>:1490` on an old public SIT body extractor; WAN route `51830115769` failed at `check_wan_dns_read_status.py:1335` on the same removed implementation lookup. The current commit retargets both checks to the internal snapshot consumer and retains a separate public-wrapper contract.
- On `d165bf`, AI handoff `51830115766`, 802.1x `51830115868`, workflow-size guard `51830115801`, and completed MiniUPnP parser/NFQUEUE/UDP/select/M-SEARCH suites passed. Process lifecycle `51830115867`, XY-C1 `51830115791`, HTTPD `51830115838`, and MiniUPnP network/text `51830115877` were IN_PROGRESS at last inspection.
- On `b7c1c6e3dfe0512558edd189dc9d9c9f288fe1ac`, the YAML parser generated run `51830796415` with no jobs because the inserted second assertion in the inline WAN DHCP script lacked indentation. The current commit corrects this syntax; it does not claim the WAN DHCP or WAN route Python contracts ran on `b7c1c6e3`.
- On exact SHA `0c943bef3827890bd6826625bfb58c2627b7142c`, WAN DHCP callback run `51830921289` PASS after the indentation correction. The XY-C1 workflow was not triggered by that workflow-only follow-up; its previous exact-head run `51830115791` failed before Build at step 37 with `IndexError` in the stale public SIT function extractor. WAN route run `51830799428` on `b7c1c6e3` reached the new SIT checks and then failed at line 1416 on the removed `wan6_read_unit_address_snapshot()` helper. Both stale consumers are corrected in the current commit.
- On exact SHA `3b277fbaab8ca63717039dbcacec90a0b6caa1da`, WAN route run `51831220350`, job `160240269946`, passed prerequisites then failed at step 48 because `scripts/check_wan_vlan_setup.py:1194` still extracted the removed public SIT body. The current commit changes that extractor to `start_sit_tunnel_with_snapshot()` and preserves the existing route/LAN rollback assertions.
- On exact SHA `867d9b9caa7b745d91074277827bc349044a331f`, WAN route push run `51831535705` failed at step 70, `Verify route result propagation and cleanup ordering`: the duplicated inline contract in `.github/workflows/wan-route-status.yml` still extracted `int start_sit_tunnel(`, although the implementation moved to `start_sit_tunnel_with_snapshot()`. Steps 1–69 (including the route/VLAN prerequisite regressions) passed. This follow-up retargets that remaining inline consumer; the failure is a stale source matcher, not a C compile/runtime failure. Exact-head AI handoff `51831535707` and 802.1x `51831535660` passed; XY-C1 was not triggered by this checker-only change.
- On exact SHA `3b277fba`, IPv6 service-type `51831220431`, AP/router mode `51831220283`, AI handoff `51831220321`, workflow-size `51831220509`, HTTPD `51831220305`, 802.1x `51831220276`, Process inventory `51831220303`, and completed MiniUPnP parser/NFQUEUE/network/select/UDP/M-SEARCH suites passed. XY-C1 `51831220389` remained IN_PROGRESS at last poll; do not infer Build/TRX/artifact completion.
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

1. Inspect the exact-head WAN route push run generated by this workflow-contract follow-up. The prior exact SHA `867d9b9` failed only at the duplicate inline `start_sit_tunnel()` extractor in step 70; confirm the updated snapshot-consumer contract runs through cleanup-order assertions.
2. Recheck XY-C1 run `51831220389` on production SHA `3b277fbaab8ca63717039dbcacec90a0b6caa1da`. Confirm Build, TRX verification and artifact upload all PASS on that same SHA before recording L3; it was IN_PROGRESS at the latest check.
3. Verify the transactional WAN6 startup-snapshot GNU89/ASan/UBSan regression, including the native-static address/gateway case, on an exact production SHA. Then continue with a distinct caller-backed P1 networking/lifecycle task.
4. Physical-router L4 remains NOT VERIFIED. Never modify the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
