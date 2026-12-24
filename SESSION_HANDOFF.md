# SESSION HANDOFF — Padavan 4.4 maintenance

Updated: 2026-12-24

## Branch checkpoint

- Repository: `Arlene206/padavan-4.4-2`
- Current `main`: `a66663c1821ff5d4f77a1523edb0a9c8e623d539`
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (do not move or rewrite).
- All writes must be atomic Git tree + commit updates using `expected_sha`; never force-push. This handoff-only commit is based on the exact main SHA above.

## Latest completed source task

### PoPToP / pptpd BCrelay stale-PID reuse

Commit: `a66663c1821ff5d4f77a1523edb0a9c8e623d539` — `fix(pptpd): clear reaped BCrelay child PID`

`pptpmanager.c` reaps all children through `waitpid(-1, ..., WNOHANG)`. BCrelay is not a connection slot, so its successful reap previously left `pptpd.c:bcrelayfork` stale. On later manager exit, `pptpd.c` unconditionally sent SIGTERM to that value, which could have been reused by an unrelated process. The manager now notifies the owning daemon immediately after each successful waitpid; the exact-match policy helper clears only the tracked companion PID. The regression covers matching, unrelated, zero/negative, and null-target cases; the source checker verifies callback declaration, ownership, and ordering.

Exact-SHA workflow: run `51563511114` (`PoPToP PID-file/startup stability`) completed successfully for commit `a66663c1821ff5d4f77a1523edb0a9c8e623d539`. No target firmware build or physical router validation was performed.

## Recent source commits and verification

The following changes were made in this development run. A workflow result is only listed as PASS where the exact SHA run was queried and completed successfully.

- `2b86b0f5b09a4f861a04492b0084131821487b14` — Redsocks rejects malformed `/proc/PID/stat` field-22 tokens; malformed-generation regression.
- `0d73d707e0369bb48bd6c4cf217b0f381908204f` — Dropbear rejects zero process generations; exact Dropbear lifecycle run `51556524251` PASS.
- `873fad16e2e4f0ee304012eacdbb0a14379b5ac1` — restore complete Shadowsocks lifecycle regression and use child-unique test staging.
- `d9774d1e0bc906297258357f038a79a4befd5fe6` — reapply unique ChinaDNS test staging paths; exact Shadowsocks run `51557903774` and inventory run `51557903752` PASS.
- `c68e5de29a8a62da20404bd7b04e29d2e6e90a94` — ZeroTier rejects zero process generations; exact ZeroTier run `51557803006` PASS.
- `053bef3b329c14fa6c6a7c95e223561678bf9087` — XUPnP pidfile process-generation hardening; exact XUPnP run `51557521142` and inventory `51557521294` PASS.
- `3c3c0e945990dbf6d85a47eb7a26d1a8eb63985a` — RStats zero-generation restore regression exercises the real restore caller; exact MTD restore run `51559210359` and inventory `51559210467` PASS.
- `aeba934d6fe0c47b0f02dace2f234fb9c8c85c2a` — SCUT watchdog rejects zero generations and preserves the existing PID file; exact SCUT run `51558658738` and inventory `51558658727` PASS.
- `7d1146cc0424c5ab9784ae0c6352c47c2989dd84` — OpenSSH rejects zero-generation reload identities; exact SSH startup/rollback run `51558958106` PASS; inventory `51558958010` PASS.
- `e3721a96c83c13876cf92a957e79a0acc888c9a6` — NFS zero-generation source assertion corrected; exact NFS daemon start/reload run `51559158910` PASS.
- `63b4a1b3efc6ee52c160035eaf25b2d5af7e8089` — AliyunDrive WebDAV rejects zero process generations.
- `512b71db294d6a4405f86847886a1273d5a088a3` — align AliyunDrive static checker with the dedicated zero-generation fixture; exact AliyunDrive lifecycle run `51561069108` and AI handoff docs run `51561069126` PASS.
- `184696d867e50b8e619e486ccded69350dcb05b0` — BusyBox keeps generic procfs parsing compatible while rejecting zero in signal-authorizing PID-generation APIs and pkill identity parsing.
- `0c2681f8118e897ab71fbf0bb771d5163a41a266` — isolate the zero-generation pkill assertion after valid-record assertions; exact BusyBox procps regression run `51560803122` and inventory run `51560803275` PASS.
- `a66663c1821ff5d4f77a1523edb0a9c8e623d539` — clear a reaped BCrelay child PID before pptpd shutdown; exact PoPToP run `51563511114` PASS.

Some early attempts exposed test-harness/checker defects and were corrected in subsequent commits: Shadowsocks test duplication/shell syntax and literal-dollar staging paths; the RStats test initially called a helper not sourced into that test shell; the NFS checker quoted a shell glob incorrectly; the AliyunDrive checker expected zero in the wrong test-mode loop; and the BusyBox pkill unit test initially overwrote the valid sample output before its final assertion. Do not treat those initial failed attempts as production regressions or as passing runs.

## Validation boundaries

- CI status is based on exact commit-SHA Actions queries, not branch-latest inference.
- No local full firmware build was completed in this run.
- No physical router/hardware behavior was validated. Keep these caveats explicit.
- The generic BusyBox procfs stat parser intentionally still parses syntactically valid zero; stricter signal-authorizing readers and pkill's identity parser reject it. Do not collapse those two semantics.

## First task for the next session

Continue the process-lifecycle audit from the latest `main`. First inspect legacy callers of `kill_pidfile_s()` in `trunk/user/shared/src/shutils.c` and determine whether any caller has enough executable/comm or recorded-generation context to migrate safely away from PID-only signaling. Do not change the shared legacy interface without a compatible producer/consumer migration and regression coverage. Then inspect remaining direct daemon spawn/reap paths for a successfully reaped child ID retained for later signal delivery, using the PoPToP/BCrelay fix as the regression pattern.

For every new confirmed defect: patch production source, add a focused behavioral regression and static wiring assertion, run the exact-SHA workflow, inspect failing job logs rather than guessing, and make one atomic commit. If a workflow remains pending, continue an independent code task; never wait for a future background result.

---

## 2026-12-23 — Current continuation point

- Repository: `Arlene206/padavan-4.4-2`
- Live `main` before this handoff update: `e925e0d4d1450c380c498463c8e56630a73bc4f8`
- Backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (reference only; do not move).
- CI SHA checked: `e925e0d4d1450c380c498463c8e56630a73bc4f8`
- MiniUPnP options parser whitespace and pointer safety: completed / success (run 51549091191)
- MiniUPnP NFQUEUE SSDP packet framing regression: completed / success (run 51549091255)
- AI handoff documentation contract: completed / success (run 51549091303)
- 802.1x event-loop, descriptor and RADIUS safety: completed / success (run 51549091279)
- MiniUPnP UDP datagram receive framing regression: completed / success (run 51549091227)
- MiniUPnP network and lease text input safety: completed / success (run 51549091094)
- MiniUPnP select descriptor bounds regression: completed / success (run 51549091153)
- MiniUPnP SSDP M-SEARCH header bounds regression: completed / success (run 51549091189)

### Completed implementation slices
- Firefly RC presence is tied to the installed `/usr/bin/mt-daapd` executable inode. Stop delegates to mt-daapd's PID-file/start-time-authorized `-k` path, then uses a bounded graceful wait without SIGKILL escalation.
- Optware aria2 and Transmission reload hooks use the shared PID/start-time-bound HUP snapshot helper. They return ABSENT/UNKNOWN errors instead of claiming success based on stale `pidof` output; regression coverage includes vanished/reused PIDs, denied delivery and multi-instance partial delivery.
- XUPnP retires a reaped child's Lua `childs[pid]` entry before invoking the callback, preventing a newly spawned child that reuses that PID from having its mapping deleted by the old reap path.
- Shadowsocks test fixtures publish the ChinaDNS proc record atomically and clear its `chinadns-ng` and `.pids` state before the aggregate ABSENT assertion.

### Next session — first task
1. Re-read this handoff once, confirm live refs, and inspect Actions for the exact live main SHA.
2. Continue a focused source review of LPRng child-reaping in `trunk/user/LPRng/src/src/common/child.c`. Verify whether the registry entry is removed before any callback can spawn/register another child. This is a review target, not a confirmed bug; implement only after proving the ordering defect and add a deterministic regression.
3. Do not repeat the completed Firefly, Optware HUP, XUPnP, or Shadowsocks work unless a new CI failure gives concrete evidence.

For each logical fix, create all blobs and one complete Git tree, create a commit parented on the observed main, then update main only with `force=false` and `expected_sha`. Never force-push.
## 2026-12-23 session continuation

- Current main before handoff update: `9e3c90a9a64bf509a1e5e6943fb81f8096d84b59` (`docs(ai): record Optware lifecycle hardening and CI state`). Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not move it.
- Earlier completed fixes: MiniUPnP reload acceptance accounting `5b097371745b7640ca83ee35d7bd43b4903ad72a`; Inadyn reload accounting `6e1d2265c5528c25c8e9010d49c53f0e7aadafe7`; OpenVPN role-aware missing PID recovery through `f57f1ee8c445001171e8e78290cd786976e9401a`; Optware unmount fail-closed `c7326e671dc0e367f864bd34cf4813d5b8345ba9`; Optware stop/long `comm` identity fix `b5d750ac98f65dba923ed09750d13f8720a651b5`.
- Optware HUP source commit: `not located in last 10 commits`; hook-test fixture commit: `not located in last 10 commits`. Verify history if either SHA is not located. HUP is routed through captured PID/start-time identities; only successful delivery counts as reload success, and absent/UNKNOWN status propagates.
- Exact-SHA current main Actions: AI handoff documentation contract #51542537645: SUCCESS; MiniUPnP UDP datagram receive framing regression #51542537454: SUCCESS; MiniUPnP select descriptor bounds regression #51542537707: SUCCESS; MiniUPnP NFQUEUE SSDP packet framing regression #51542537635: SUCCESS; MiniUPnP SSDP M-SEARCH header bounds regression #51542537779: SUCCESS; 802.1x event-loop, descriptor and RADIUS safety #51542537520: SUCCESS; MiniUPnP network and lease text input safety #51542537619: SUCCESS; MiniUPnP options parser whitespace and pointer safety #51542537678: SUCCESS.
- Exact-SHA HUP source Actions: no push runs returned.
- Exact-SHA stop/reload hook fixture Actions: no push runs returned.
- No physical-router L4 validation is claimed.
- Next: fix failed exact-SHA jobs, or continue with unreviewed service/process-control callers after CI is green. Do not repeat MiniUPnP, Inadyn, OpenVPN PID-file, Optware unmount/stop/reload, Networkmap, DNSMasq, Samba, Watchdog rollback, or VPN lifecycle audits.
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
