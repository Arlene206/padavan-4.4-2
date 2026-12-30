# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not restart completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree, and one commit, then update main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish a safe slice, validate its exact commit SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Immediately before this validator-driven heading correction, live `main` was `917dc3f2b95f964cc9d2cf48576a230d1a15972a` (a direct child of the prior handoff correction). This heading correction commit is its direct child. Fetch live `main` before every write and never assume a stale expected SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read-only; never update.
- Startup protocol, handoff/relay records and branch recovery were completed once in this development stream. Do not repeat broad startup recovery.
- PR #1 remains closed/unmerged and stale. Do not advance or delete legacy `work/*` refs.
- Preserve GNU89, MIPS/uClibc ABI, board compatibility, startup ordering, fail-closed process identity and rollback behavior.

## Active task

- First, complete the remaining exact-source firmware validation on `7164f862edaa9cbfed3ef10baca2f53a7c1a9df5`: XY-C1 run #52747938855 and Wireless DBDC run #52747938863.
- While those builds are PENDING, continue a focused behavior audit of `net_wan6.c` teardown and IPv6 route ownership/rollback. Do not make formatting-only edits; fix only a demonstrated defect with a regression test.

## Completed work in this development pass

### DNSMasq rollback checker

- `811a11b5c09e01ce505a32a7bf25e5c0c6c9a168` corrects whitespace expectations in `scripts/check_dnsmasq_start_rollback.py`. The checker was comparing compacted source against tokens with all spaces removed; the actual normalizer collapses whitespace to single spaces.
- Exact push run DNSMasq lifecycle #52747037292 on this checker commit: PASS.

### WAN hook and detector status contracts

- `1321dd88d700d6c7bdbad968f247406507d7fddb` extends `scripts/check_wan_detect_wan_status.py` to require an immediate `errno = 0` before each WAN up/down `script_postw` hook and `/usr/bin/detect.sh` eval, followed by `rc_service_eval_failure_errno()` before first-error aggregation.
- Live `net_wan.c` was inspected at the four call sites before commit; all four production boundaries already met the required contract, so this slice strengthened regression coverage rather than changing production C.
- Exact push runs: WAN route operation status #52747159887 PASS; HTTPD Authentication and Security #52747160041 PASS.

### Watchdog one-shot NTP stale-errno fix

- `7164f862edaa9cbfed3ef10baca2f53a7c1a9df5` changes `trunk/user/rc/src/watchdog.c::refresh_ntp()`: clear `errno` immediately before `eval("/usr/sbin/ntpd", ...)`, then capture that command's errno. Previously NVRAM snapshot/transaction cleanup or the preceding ntpd stop could leave stale errno, which the one-shot launch path then captured and restored as though it came from this eval.
- The same commit adds a source-contract assertion in `scripts/check_watchdog_ntp_lifecycle.py` for the reset immediately before eval and errno capture after it.
- The first watchdog run #52747938903 on `7164f862...` failed only because the new checker used Python `str.rfind(sub, launch)`; the second argument is a starting offset, so that search excluded the reset before launch. This was a checker bug, not a failed production assertion.
- `0a0c5ee703a0f26211a6048a208b7e736d2f56ca` fixes the checker call to `refresh.rfind("errno = 0;", 0, launch)`, searching the prefix before the launch as intended. The source fix itself is unchanged.
- Exact push runs on the checker-fix SHA `0a0c5ee...`: watchdog signal lifecycle #52748244072 PASS; HTTPD Authentication and Security #52748244006 PASS.

### Additional caller review

- Reviewed WAN IPv4 hook/detector call paths, PPPoE/MWAN launch status, detect_link launcher rollback, VPN server callbacks, and WAN IPv6 eval wrappers/teardown status aggregation.
- Confirmed WAN IPv6 eval operations route through `WAN6_EVAL_STATUS`, which clears errno and normalizes child wait status; detect_link clears errno before launch and maps a normal child failure to EIO before rollback.
- No further source change was justified by these reviews. In particular, do not change formatting-only oddities in `net_wan6.c` without a proven behavior defect and regression test.

## Verification boundary

- SHA `811a11b...`: DNSMasq lifecycle #52747037292 PASS.
- SHA `1321dd8...`: WAN route operation status #52747159887 PASS and HTTPD Authentication/Security #52747160041 PASS.
- Product/source SHA `7164f862...` completed these relevant push workflows successfully:
  - Process inventory and lifecycle fail-closed #52747938788 PASS (job completed all 158/158 steps).
  - NVRAM transaction boundary audit #52747938860 PASS.
  - DNSMasq lifecycle #52747938946 PASS.
  - Process lifecycle inventory #52747939095 PASS.
  - HTTPD Authentication and Security #52747938792 PASS.
  - HTTPD daemon lifecycle #52747938952 PASS.
  - RC timezone environment NVRAM failure #52747938895 PASS.
  - AP/router mode regression #52747938854 PASS.
  - Watchdog signal lifecycle #52747938903 initially FAIL due solely to the checker `rfind` offset bug described above; corrected checker was verified on exact child SHA `0a0c5ee...` by #52748244072 PASS.
- Two firmware validations on exact product/source SHA `7164f862...` remain IN_PROGRESS at this checkpoint:
  - XY-C1 Firmware Validation #52747938855: preceding 57 steps PASS; step 58 `Build XY-C1` still running, TRX verification step 59 pending.
  - Wireless DBDC production cross-build #52747938863: both JCG-836PRO (MT7615 DBDC) and JCG-Q10Pro (MT7915 DBDC) jobs still in step 9 `Cross-build firmware`; binary/TRX verification and artifact upload pending.
- Exact checker-fix SHA `0a0c5ee...`: Watchdog #52748244072 PASS and HTTPD Authentication/Security #52748244006 PASS. These checker-focused triggers do not replace firmware validation on source SHA `7164f862...`.
- The handoff validator failed on documentation SHAs `88bcfd8...` (#52748875767) and `7178eee...` (#52748991148), both at step 4 because `SESSION_HANDOFF.md` lacked the exact required heading `## Active task`. The required heading is restored in this checker-driven correction; the new exact-head AI handoff validation must be polled before claiming a pass.
- On exact SHA `7178eee...`, the seven non-handoff regression workflows triggered alongside the handoff validator all PASS: MiniUPnP NFQUEUE #52748991354, UDP datagram #52748991244, 802.1x event-loop/RADIUS #52748991376, MiniUPnP network/lease #52748991146, select bounds #52748991130, M-SEARCH bounds #52748991242, and options parser #52748991213.
- No local firmware build, MIPS/uClibc runtime test or physical-router test was performed. Target runtime and physical L4 remain NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main` first. Immediately before this exact-heading correction it was `917dc3f2b95f964cc9d2cf48576a230d1a15972a`; verify that this correction is its direct child. Poll the AI handoff documentation contract for the new exact head; the checker requires the literal heading `## Verification boundary`.
2. Poll XY-C1 #52747938855 and Wireless DBDC #52747938863 on product/source SHA `7164f862edaa9cbfed3ef10baca2f53a7c1a9df5`; inspect TRX validation and artifacts. The seven other source-independent workflows on SHA `7178eee...` already passed; the handoff validator was the only failure.
3. While firmware builds remain PENDING, continue independent focused review of `net_wan6.c` teardown and adjacent IPv6 route ownership/rollback callers. Change source only for a demonstrated defect, add a focused regression, commit one complete tree and inspect Actions for that exact SHA. The frozen backup remains read-only.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository and branch state, re-poll Actions for the latest source SHA, and reconcile relevant PENDING-to-PASS/FAIL transitions. Confirm that the handoff's current main SHA, verification boundary, and first next action are accurate. If all checkpoint facts and the first action already remain accurate, explicitly conclude the check with no file change and no no-op commit; otherwise update this handoff and `dev_log.md` with verified facts.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create every blob, one complete tree, one commit, then a non-forced expected-SHA main update.
- Never fabricate test, commit, build, firmware artifact or hardware results.
- A PENDING run is not a gate on independent work; continue a separate safe task while it proceeds.
- Do not create documentation-only churn unless the live state, verification boundary or first next action materially changed.
- Keep `dev_log.md` below its 120-record / 384-KiB rotation guard; do not rotate archives before reaching the guard.
