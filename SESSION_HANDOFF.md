# Padavan 4.4 — Session Handoff

## Latest verified checkpoint — 2026-12-24

- Active repository: `Arlene206/padavan-4.4-2`; current main source/test checkpoint: `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7`. The two production fixes from this session are `5b097371745b7640ca83ee35d7bd43b4903ad72a` (MiniUPnP reload signal accounting) and `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7` (Inadyn reload signal accounting), each a single atomic main commit.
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
- Inadyn all-target-disappeared reload race: `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7` applies the same success-count contract to `SIGHUP`/`SIGUSR1`. Exact-SHA Inadyn workflow `51535856508` and inventory `51535856548` passed. DNSMasq `51535856606`, HTTPD `51535856539`, AP/router mode `51535856615`, and WAN route `51535856514` companion workflows passed. XY-C1 run `51535856572` was IN_PROGRESS and NVRAM transaction audit `51535856590` was PENDING at the last check.
- Older verified baseline: MiniUPnP typed libnftnl string setters on `3ba69f608cd84a6755e4bae5bdf148f48d05c4eb` had passing config and both iptables/nftables daemon builds. BusyBox PID1 deferred-reap/signal-mask work on production-equivalent `3d7d83d95fc2ba1c5f502354ab43db8171e7bcb9` and helper correction `650f906e4d865e980a96c0d1243032c7b9387221` passed their exact-SHA regression. XY-C1 run `51525920587` established host firmware L3 for that older production input SHA only. No physical-router L4 result is claimed.
- `dev_log.md` has 30 root-level `##` headings after this handoff entry; stay within the 20–119 heading rule and archive before adding heading 120.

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

The PID-file missing-authority issue, three production ESRCH callback fixes, and the MiniUPnP/Inadyn reload success-count fixes are implemented. This session also checked the Networkmap, DNSMasq, and Samba snapshot adapters (already count successful delivery or perform explicit post-ESRCH revalidation), plus Watchdog rollback and OpenVPN PID-file stop call chains; no additional actionable defect was confirmed there. Continue with unreviewed caller-backed process-control paths outside those checks. Do not repeat PID-file authority, Shadowsocks, SCUT, the three callbacks, MiniUPnP or Inadyn. Require a concrete caller/postcondition failure and a focused regression before changing production code.

## Verification boundary

- The `a7f18fd` process/lifecycle regression and completed companion workflows passed; its XY-C1 run `51533654241` subsequently completed PASS, but only validates that earlier production input.
- MiniUPnP change `5b097371745b7640ca83ee35d7bd43b4903ad72a`: focused signal regression `51535677328` PASS, configuration publication `51535677394` PASS, inventory `51535677314` PASS, workflow-size guard `51535677297` PASS, AI handoff `51535677408` PASS.
- Inadyn change `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7`: Inadyn `51535856508`, inventory `51535856548`, DNSMasq `51535856606`, HTTPD `51535856539`, AP/router `51535856615`, WAN route `51535856514` all PASS. Current-SHA XY-C1 `51535856572` was IN_PROGRESS and NVRAM audit `51535856590` PENDING at last inspection.
- No physical-router L4 validation is claimed.

## Exact first action for the next GPT

Fetch live `main` and frozen-backup refs and verify the current exact-SHA Actions results, especially XY-C1 `51535856572` and NVRAM audit `51535856590`. Startup recovery has already been completed for this development thread. Then continue with unreviewed process-control call sites; do not repeat the completed PID-file, Shadowsocks, SCUT, three-callback, MiniUPnP, Inadyn, Networkmap, DNSMasq, Samba, Watchdog rollback, or OpenVPN stop checks.

## Commit discipline

- Startup recovery has already been completed for this development thread; read `AI_DEVELOPMENT_PROTOCOL.md` only if a protocol detail is unclear.
- Fetch current main and its tree, create all changed blobs, create one complete tree, create one commit with main as its sole parent, then update main with `force:false` and `expected_sha=<observed parent>`.
- If the expected-SHA lease fails, inspect the new main and reconcile; never force-push. Backup remains read-only.
- Keep `dev_log.md` newest-first with 20–119 root headings; archive before adding heading 120.
- Before context exhaustion, check live refs and exact-head Actions. Leave this handoff untouched when it remains accurate.
