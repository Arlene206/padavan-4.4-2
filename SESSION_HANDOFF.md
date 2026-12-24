# Padavan 4.4 — Session Handoff

## 2026-12-23 session continuation

- Current main before this handoff update: `51af74c65e9f85752f6487aff233b4109d100260` (`fix(ci): repair storage hotplug workflow indentation`). Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not move it.
- Atomic source commits completed earlier in this thread: MiniUPnP reload signal accounting `5b097371745b7640ca83ee35d7bd43b4903ad72a`; Inadyn reload signal accounting `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7`; OpenVPN role-aware missing-writepid recovery `5f5924e72fa2d92ad87a38706ea22fa23ad12e7e`, refined through `f57f1ee8c445001171e8e78290cd786976e9401a); Optware unmount fail-closed guard `c7326e671dc0e367f864bd34cf4813d5b8345ba9`; Optware service stop hooks and long-name process identity `b5d750ac98f65dba923ed09750d13f8720a651b5`.
- The remaining concrete issue is K95aria2/K95transmission reload: their name-wide HUP path does not prove that any captured daemon accepted the signal. First task is to finish the identity-bound HUP helper, hook regression, and exact-SHA Actions validation; do not repeat the already completed stop-hook work.
- Exact-SHA workflow results on current main: AI handoff documentation contract #51542321002: SUCCESS; USB storage hotplug stability regression #51542321078: IN_PROGRESS; Validate storage hotplug workflow syntax #51542320989: SUCCESS; GitHub Actions Workflow File Size Guard #51542320960: SUCCESS; HTTPD Authentication and Security Regression #51542321035: SUCCESS.
- Earlier Optware stop commit `b5d750ac98f65dba923ed09750d13f8720a651b5` Actions run `51540491808`: SUCCESS (Process inventory and lifecycle fail-closed regression, head `b5d750ac98f65dba923ed09750d13f8720a651b5`). Optware unmount commit `c7326e671dc0e367f864bd34cf4813d5b8345ba9`: XY-C1 Firmware Validation #51539222851: SUCCESS; Process lifecycle inventory - c7326e671dc0e367f864bd34cf4813d5b8345ba9 #51539222950: SUCCESS; HTTPD Authentication and Security Regression #51539222986: SUCCESS; USB storage hotplug stability regression #51539222936: SUCCESS; Process inventory and lifecycle fail-closed regression #51539223017: SUCCESS.
- OpenVPN XY-C1 run `51537754026`: SUCCESS (head `f57f1ee8c445001171e8e78290cd786976e9401a`; validates the earlier OpenVPN source checkpoint only). No physical-router L4 validation is claimed.
- Next action: inspect any failed exact-SHA jobs from the current main workflows and fix their source/test contracts. If all are passing, continue auditing unreviewed process-control callers; do not repeat MiniUPnP, Inadyn, OpenVPN role-aware PID-file, Optware unmount/stop, Networkmap, DNSMasq, Samba, Watchdog rollback, or VPN lifecycle audits.


## Latest verified checkpoint — 2026-12-24

- Active repository: `Arlene206/padavan-4.4-2`; current main: `2b1347f5a0a9d308587c4c027b7ba0755ae76d56` (workflow-contract follow-up); current OpenVPN production/test checkpoint: `f57f1ee8c445001171e8e78290cd786976e9401a`. This session added MiniUPnP `5b097371745b7640ca83ee35d7bd43b4903ad72a`, Inadyn `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7`, and OpenVPN role-aware PID-file authority fixes through `f57f1ee8c445001171e8e78290cd786976e9401a`.
- Earlier main lineage: production lifecycle fix `a7f18fd2ab7d6c803a4e583e60c437ebb89906fa` (direct parent `ad2669019c606d7936f38fbfc6658d6cb2f60452`), followed by focused ESRCH workflow/test-contract commits `8b63cc94c6f205c94b4cb006227f0504a382b3b6` and `657417a5728fa54bb2433d1bf7932e5d95e2e0bf`. The latter two are test/workflow-only follow-ups.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update it.
- PID-file missing-authority recovery: `5cb94c66b49f2b506125db6b20ff2a7976affffe` makes ENOENT inconclusive until a complete procfs scan confirms there is no matching process. Same-name process without PID-file authority returns UNKNOWN/EAGAIN. Exact-SHA workflow validation passed.
- Follow-up PID-file publication retry: `435b973d429c76ddbfa64505e1184ebf266d4b96` is in main.
- Shadowsocks process identity: `d7a874c84ce45ac2791a35778273e482d0b504e9` binds ss-monitor presence to the expected script; `c01fe187685c8f93cbe115260cd7c454b79f4f98` aligns aggregate fixtures. Their exact-SHA process/lifecycle checks passed.
- SCUT watchdog identity: `4e521aa31f79069b804439ded2ee5d555791e611` introduced interpreter-executable matching but its first SCUT run failed because the procfs self path was malformed. `ad2669019c606d7936f38fbfc6658d6cb2f60452` corrected it to `/proc/self/exe`; exact-SHA SCUT run `51533555298` and AI handoff run `51533555397` both PASS. BusyBox ash has the test builtin enabled and BusyBox test.c supports `-ef`.
- Service lifecycle ESRCH race: `a7f18fd2ab7d6c803a4e583e60c437ebb89906fa` fixes three production signal callbacks in `common_ex.c`, Inadyn in `services_ex.c`, and USB printer in `services_usb.c`. They previously converted `kill(2)` ESRCH into success, bypassing the policy's generation-aware post-ESRCH revalidation. The callbacks now return the raw `kill()` result; added integration assertions bind all three callbacks to the existing confirmed-absence, live-process, replacement-generation and UNKNOWN recheck tests.
- Exact-SHA process/lifecycle workflow for `a7f18fd`: run `51533654319` PASS; inventory `51533654515` PASS; Inadyn `51533654574` PASS; USB storage hotplug `51533654642` PASS; watchdog signal `51533654314` PASS; all other completed companions observed PASS. XY-C1 run `51533654241` later completed PASS for that older production input SHA only; it is not firmware validation of the newer MiniUPnP/Inadyn changes.
- Focused production callback ESRCH workflow `51534243982` and AI handoff contract `51534243894` passed on `657417a`; the follow-up handoff-only commit's AI contract run `51534701264` also passed.
- MiniUPnP all-target-disappeared reload race: `5b097371745b7640ca83ee35d7bd43b4903ad72a` counts successful PID-bound `SIGUSR1` deliveries and returns `ESRCH` when no captured daemon accepted the reload. Its GNU89/ASan/UBSan plus caller-contract workflow `51535677328` passed on the exact SHA; miniupnpd atomic-config run `51535677394`, workflow-size guard `51535677297`, inventory `51535677314`, and AI handoff `51535677408` also passed.
- Inadyn all-target-disappeared reload race: `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7` applies the same success-count contract to `SIGHUP`/`SIGUSR1`. Exact-SHA Inadyn workflow `51535856508`, inventory `51535856548`, DNSMasq `51535856606`, HTTPD `51535856539`, AP/router mode `51535856615`, WAN route `51535856514`, XY-C1 `51535856572`, and NVRAM audit `51535856590` all completed PASS.
- Older verified baseline: MiniUPnP typed libnftnl string setters on `3ba69f608cd84a6755e4bae5bdf148f48d05c4eb` had passing config and both iptables/nftables daemon builds. BusyBox PID1 deferred-reap/signal-mask work on production-equivalent `3d7d83d95fc2ba1c5f502354ab43db8171e7bcb9` and helper correction `650f906e4d865e980a96c0d1243032c7b9387221` passed their exact-SHA regression. XY-C1 run `51525920587` established host firmware L3 for that older production input SHA only. No physical-router L4 result is claimed.
- `dev_log.md` has 31 root-level `##` headings after this handoff entry; stay within the 20–119 heading rule and archive before adding heading 120.

# Cross-session execution mandate

Continue the same repository development work across GPT conversations. Complete every production slice as one atomic main commit, with regression tests and exact-SHA Actions checks. Use one atomic main commit per logical task; no half-written multi-file commits, no force-push, no PR detours. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. Preserve an accurate handoff without no-op commits. Review exact-head Actions; update this file only when facts or the next task materially change.

## Current repository state

- Development branch: `main`; do not create feature branches for routine maintenance.
- Frozen backup remains read-only.
- MAP cleanup owns DNAT/filter only; PCP PEER teardown owns exact seven-field SNAT tuples and metadata.
- PR #1 remains closed and is not a development path. CA trust-store bootstrap and HMAC regression paths are on main.

## Active task

The generic PID-file authority recovery, three raw-ESRCH callback fixes, MiniUPnP/Inadyn reload success-count fixes, and OpenVPN role-aware PID-file handling are implemented. OpenVPN ENOENT now triggers a complete `openvpn` inventory; it reports the selected role absent only when inventory is empty or the sole process exactly matches the opposite role's independently verified identity. Multiple/unclassified instances remain UNKNOWN/EAGAIN. The opposite-role check disables recursive recovery. Networkmap, DNSMasq, Samba, Watchdog rollback, and VPN lifecycle callers were also checked without finding a further actionable defect. Continue with unreviewed process-control paths only when caller/postcondition evidence proves a concrete failure; do not repeat these audits.

## Verification boundary

- The `a7f18fd` process/lifecycle regression and completed companion workflows passed; its XY-C1 run `51533654241` subsequently completed PASS, but only validates that earlier production input.
- MiniUPnP `5b097371745b7640ca83ee35d7bd43b4903ad72a`: focused signal regression `51535677328`, config publication `51535677394`, inventory `51535677314`, workflow-size `51535677297`, and AI handoff `51535677408` PASS.
- Inadyn `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7`: Inadyn `51535856508`, inventory `51535856548`, DNSMasq `51535856606`, HTTPD `51535856539`, AP/router `51535856615`, WAN route `51535856514`, XY-C1 `51535856572`, and NVRAM audit `51535856590` PASS.
- OpenVPN production/test checkpoint `f57f1ee8c445001171e8e78290cd786976e9401a`: VPN lifecycle `51537754000`, inventory `51537753957`, NVRAM `51537753966`, credential staging `51537753968`, HTTPD `51537753971`, AP/router `51537754003`, and IPv6 service-type `51537754035` PASS. XY-C1 `51537754026` was still IN_PROGRESS at the latest check.
- Latest exact-head follow-up `2b1347f5a0a9d308587c4c027b7ba0755ae76d56`: OpenVPN PID-file authority `51537947677`, HTTPD `51537947644`, workflow-size guard `51537947635`, and AI handoff `51537947763` PASS. The first focused OpenVPN run on `f57f1ee` failed only because a workflow assertion expected the old `if (errno != ENOENT)` text; its policy compile/test step passed. The assertion now matches the role-aware `!recover_missing_pidfile` guard and the latest exact-SHA run passed.
- No physical-router L4 validation is claimed.

## Exact first action for the next GPT

Fetch live `main` and frozen-backup refs. Recheck XY-C1 run `51537754026` for source checkpoint `f57f1ee`; all other listed OpenVPN and lifecycle companion checks are recorded above. Then continue with unreviewed process-control paths only. Startup recovery has already been completed; do not repeat the generic or OpenVPN role-aware PID-file, Shadowsocks, SCUT, three-callback, MiniUPnP, Inadyn, Networkmap, DNSMasq, Samba, Watchdog rollback, or VPN lifecycle audits.

## Commit discipline

- Startup recovery has already been completed for this development thread; read `AI_DEVELOPMENT_PROTOCOL.md` only if a protocol detail is unclear.
- Fetch current main and its tree, create all changed blobs, create one complete tree, create one commit with main as its sole parent, then update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new main and reconcile; never force-push. Backup remains read-only.
- Keep `dev_log.md` newest-first with 20–119 root headings; archive before adding heading 120.
- Before context exhaustion, check live refs and exact-head Actions. Leave this handoff untouched when it remains accurate.
