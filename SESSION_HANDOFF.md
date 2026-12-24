## Latest checkpoint — 2026-12-24 — Tighten the K95 global-lock dispatch fixture

- Main parent SHA: `eb45e1a35245c012c742da53cd99d239173c9808`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- Follow-up review of the pending `dec630` Process Actions fixture found two test-only defects before the full workflow reached the Optware step: the global-lock event stub used a double-escaped newline (would log a literal backslash-n), and the expected event sequence for per-daemon lock contention omitted the attempted daemon acquire plus global release. Corrected event formatting and expected lock-order cases; also covered a failed global-lock release result.
- Prior c75 Process regression exact failure remains accurately diagnosed as a sandbox fixture path omission. The updated harness now checks direct acquisition, inherited-lock reuse, global contention, per-daemon contention, detached `/opt`, operation errors, and both lock-release failure paths. The exact-SHA Process run on the resulting commit is the required validation.
- The storage source-contract correction remains in `eb45e1a35245c012c742da53cd99d239173c9808`; its exact run `51686898706` was in progress at last poll.
- MiniUPnP header visibility correction remains `1ca5eb21703d6b792aff22305c940c937180d303`; DBDC matrix `51686480174` and XY-C1 `51686479961` were compiling firmware, with no artifact/overall PASS claimed.
- No local shell/firmware execution or router hardware validation was performed. Next: poll exact-SHA Actions for the corrected K95 dispatch tests, storage workflow source contract, and both DBDC/XY-C1 firmware builds.

Updated: 2026-12-24

## Latest checkpoint — 2026-12-24 — Align storage source contract with explicit Optware hook lock handoff

- Main parent SHA: `dec6304384c610dda37910a4be89a03ffae6ad60`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- Exact c75dadab USB storage workflow `51686221895`, job `159773342798`, failed at heredoc line 1136. Isolated the exact assertion: it expected the old literal `"$_optware_service" start 9>&-` inside `optware_lifecycle_start_services()`. The global-lock integration intentionally replaced that direct invocation with `optware_lifecycle_run_service`, which passes fd 9 only to explicitly marked K95 hooks and closes it for ordinary hooks. The adjacent rollback-stop and teardown-stop assertions also required old direct calls.
- Updated the storage workflow's source contract to verify the shared fd-aware service adapter for startup, rollback and teardown. This is a checker correction: the exact c75 run's storage eject C policy/inventory regressions and all earlier storage tests had passed; the failing assertion was stale relative to the intentional lock handoff implementation. No storage production source was changed.
- Exact previous Process lifecycle failure on c75 was separately isolated to the test harness not mapping the new absolute global-lock helper path. Commit `dec6304384c610dda37910a4be89a03ffae6ad60` injects a temporary lock helper/mountpoint shim and adds direct-vs-inherited lock-order checks; its exact-SHA Actions must confirm it.
- MiniUPnP declaration fix remains `1ca5eb21703d6b792aff22305c940c937180d303`. Its DBDC matrix `51686480174` (both board builds) was in progress at last poll; XY-C1 `51686479961`, MiniUPnP lifecycle `51686480148` and related workflows still require exact-SHA completion checks.
- No local firmware build or physical-router test was performed. Next: inspect the exact `dec630` Process workflow and this commit's storage workflow, then re-poll DBDC/XY-C1. Do not treat historical c75 failures as green until their equivalent checks pass on the corrected source.

Updated: 2026-12-24

## Latest checkpoint — 2026-12-24 — Make K95 dispatch regression model the global Optware lock

- Main parent SHA: `1ca5eb21703d6b792aff22305c940c937180d303`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- Exact c75dadab Process lifecycle run `51686221943` failed only at the K95 dispatch harness: the extracted function tried to source the production absolute path `/sbin/optware_lifecycle_lock.sh`, which does not exist in the test sandbox. Earlier shell syntax, lock-helper regressions, the source-contract checker, and Optware lifecycle startup/teardown tests all passed. The harness now injects a temporary global-lock helper and mountpoint shim, validates global-before-daemon lock order, direct-lock release on action or mount failure, global-lock contention, and inherited-lock reuse without nested release.
- Exact c75dadab USB storage hotplug run `51686221895` reached the final full-caller-graph checker and failed at Python `<stdin>:1136`. Source review confirmed `services_stor.c` currently stages partition inventory before the second `if (!head && !has_ejected_swaps)`; that assertion alone is not yet identified as the failed assertion because the reported Python line is relative to the heredoc, not the YAML line number. Keep this run marked FAILURE; next isolate the exact assertion from the full job log rather than changing storage code or weakening its checker speculatively.
- MiniUPnP non-Samba include fix is already on main as `1ca5eb21703d6b792aff22305c940c937180d303`. Exact DBDC production matrix `51686480174` (JCG-Q10Pro + JCG-836PRO), XY-C1 `51686479961`, MiniUPnP daemon lifecycle `51686480148`, and Process lifecycle `51686480159` were queued/in progress at last poll. Do not declare cross-build PASS until both matrix jobs, TRX verification and artifacts succeed.
- No local build or physical-router validation was performed. Next: inspect the exact 1ca5 SHA Actions and triage the failing Python line from job `159773342798`; then fix any remaining proven failure with a small atomic commit.

Updated: 2026-12-24

## Latest checkpoint — 2026-12-24 — Fix MiniUPnP LAN policy header scope on non-Samba builds

- Main parent SHA for this atomic source/CI checkpoint: `c75dadab95ea489c99c9ce12d1574fab810fea84`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- Resumed the recorded DBDC production-build failure instead of treating it as runner noise. Historical exact push run `51681335547` on `a668d9e4e6462fb3522d76f75ef47e0a397eeeb1` passed the JCG-836PRO build/TRX/artifact job but failed the JCG-Q10Pro compile. The first causal compiler errors in `services_ex.c` were an incomplete `enum miniupnpd_lan_interface_status`, unknown readiness enum constants, and unknown storage size for enum locals.
- Root cause: `services_ex.c` calls MiniUPnP LAN-interface readiness helpers in unconditional RC code, but included `miniupnpd_lan_interface_policy.h` only inside `#if defined(APP_SMBD) || defined(APP_NMBD)`. Boards without Samba therefore compiled the callsites without the policy declaration.
- Fix in this checkpoint: move that policy include to the unconditional RC include list; add a source-contract assertion to `.github/workflows/miniupnpd-daemon-lifecycle.yml` so it must occur exactly once before the Samba-only guard; add both `services_ex.c` and the policy header to the push and pull-request filters of the Wireless DBDC production cross-build workflow.
- Validation boundary: root cause is established from the exact JCG-Q10Pro job log and the live source. Filter symmetry and patch anchors were checked before publishing. No local checkout, host compilation, MIPS cross-build, firmware artifact inspection, or physical-router test was available/performed here; exact-SHA Actions are required for L2/L3 validation.
- Outstanding exact push checks on prior main `c75dadab95ea489c99c9ce12d1574fab810fea84` at takeover: Process lifecycle regression `51686221943`, USB storage hotplug `51686221895`, XY-C1 firmware validation `51686221880`, and HTTPD security `51686222360` were in progress. Prior exact-head successes included Process lifecycle inventory `51686221843`, MiniUPnP select descriptor `51686221799`, MiniUPnP options parser `51686221924`, MiniUPnP SSDP `51686221885`, NFQUEUE SSDP `51686221888`, MiniUPnP UDP receive `51686221947`, MiniUPnP network/lease text safety `51686221849`, 802.1x `51686221914`, and handoff-doc contract `51686221946`. These statuses apply only to `c75dad`; inspect again rather than extrapolating to this checkpoint's commit.
- First next action: fetch live `main`, then inspect the exact `push` runs for this checkpoint's SHA—especially Wireless DBDC production cross-build (both JCG-836PRO and JCG-Q10Pro jobs), MiniUPnP daemon lifecycle, MiniUPnP config stability, XY-C1, and Process lifecycle. In parallel, finish triage of the still-pending exact-`c75dad` runs above; repair any first causal failure with a separate atomic main commit. Never call a build PASS unless both DBDC matrix jobs and the TRX/artifact verification steps pass.

Updated: 2026-12-24

## Latest checkpoint — 2026-12-24 — Serialize direct Optware daemon hooks with mount teardown

- Main parent SHA: `911a820ca3758e4f542c20c41c06b788d52a206f`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.
- Confirmed the cross-layer race from the real call graph: `opt-umount.sh` owns the global `/tmp/optware-lifecycle.lock` (fd 9), but `optware_lifecycle_stop_services()` deliberately closed fd 9 for every hook. `K95aria2` and `K95transmission` only took per-daemon fd 8 locks. A direct/manual K95 start could therefore acquire its daemon lock after teardown had stopped that service but before teardown detached `/opt`.
- Fix: the global lock helper now validates inherited fd 9 against the checked lock path/inode. K95 wrappers acquire the global lock nonblocking when invoked directly, or verify and reuse the inherited descriptor when invoked from Optware orchestration; global-before-per-daemon lock order is explicit. They refuse actions when `/opt` is no longer mounted. The service dispatcher passes fd 9 only to scripts declaring `# OPTWARE_LIFECYCLE_LOCK_FD=9`; arbitrary user hooks keep fd 9 closed. Both daemons close fd 9 as well as fd 8 at launch so long-lived processes cannot pin the mount lock.
- Regression: `optware_lifecycle_lock.sh` verifies unrelated fd rejection, exact inherited-inode acceptance, inherited descriptor delivery to marked hooks, and closed descriptor delivery to ordinary hooks for both start and stop. `check_optware_lifecycle_lock.py` checks the full source ordering and both daemon close-fd launch paths. Process lifecycle workflow already watches every changed code/test/checker path.
- Prior exact-SHA status rechecked: XY-C1 run `51682207812` on `6771844` completed SUCCESS. DBDC run `51681335547` on `a668d9e` completed FAILURE: JCG-836PRO build/TRX/artifact step PASS (artifact `17807559404`, 21,602,781 bytes); JCG-Q10Pro failed in `Cross-build firmware` before TRX verification or artifact upload. Do not mark DBDC overall PASS. Exact `911a820` push triggered eight targeted workflows, all completed SUCCESS; the commit has no combined status contexts.
- No local full firmware build or physical-router test was performed. This source commit's host regression and exact-SHA Process workflow remain pending until Actions complete.
- Next: inspect the exact-SHA Process lifecycle workflow for fd handoff regressions and source-checker results; fix a demonstrated failure. Then continue a distinct source-backed defect. Do not repeat the previous per-daemon-only audit or mutate the frozen backup.

Updated: 2026-12-24

## Latest checkpoint — 2026-12-24 — Optware service lock audit

- Current source main at audit start: `6771844dfb9cc99f0c780cc04c8a5e954cedf9b3`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807` and remains read-only.
- Reviewed `trunk/user/optware/K95aria2`, `K95transmission`, the shared `pl_lifecycle_lock_acquire` / `pl_lifecycle_lock_release` implementation, and the existing Optware/process-lifecycle regression coverage. Both service scripts use the per-daemon key `optware-$SVC_PROCESS`, so start/stop/reload/restart actions for the same daemon share one lock. Their daemon launch path closes fd 8 (`8>&-`) so a long-running process does not retain the service-operation lock. The shared lock regression exercises cross-process serialization; the separate Optware orchestration lock is fd 9 and is covered independently.
- No source change was made: the audited K95 scripts already use the intended per-service lock contract, and the inspection did not establish a concrete defect that would justify changing the scripts. In particular, do not blindly add another global lock acquisition to K95 hooks: nested acquisition can deadlock when orchestration already owns the global lock. A cross-layer race between direct manual K95 invocation and mount/unmount is still only a hypothesis; prove the exact call path and add a regression before changing the contract.
- CI state carried forward: XY-C1 exact-SHA run `51682207812` and historical DBDC production cross-build `51681335547` must be re-polled before claiming build/artifact PASS. Earlier DBDC job inspection showed one unsuccessful job and another job not yet complete; preserve the logs and diagnose the actual failure rather than assuming runner noise. No local firmware build or physical-router test was performed.
- Next: fetch live main and recheck both Actions runs; inspect the global Optware lock's callers and the direct `K95aria2` / `K95transmission` entry path for a provable unmount race. If none is demonstrated, leave the wrappers unchanged and move to another clear source defect. Do not repeat the completed per-daemon fd8 audit or the LAN-bound service startup gates.

## Latest checkpoint — 2026-12-24 — Gate Ralink 802.1X authenticators on confirmed br0 readiness

- Current main before this handoff update: `064b80bdc571f830fff18082d75ac4b98de57359` (`test(lan): track shared bridge service errno policy`). Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update it.
- Source fix `a668d9e4e6462fb3522d76f75ef47e0a397eeeb1` (`fix(wireless): gate 802.1X launch on LAN bridge readiness`): `ralink.c` configures both `EAPifname` and `PreAuthifname` as `br0`, while the 5 GHz `rt2860apd` and 2.4 GHz `rtinicapd` launch paths could run before the later boot-time LAN-bound service preflight. Both `start_8021x_wl()` and `start_8021x_rt()` now check confirmed LAN bridge readiness inside the `requires_8021x` branch immediately before launch; failure preserves a positive readiness errno or maps an invalid/non-positive value to `EIO`, logs, and returns instead of starting the authenticator. Non-802.1X modes do not perform the check.
- Added `rc_lan_interface_bound_service_start_error()` to `bridge_init_policy.h`, reused it in the shared `services.c` launcher guard, and expanded `bridge_init_policy.c` regression coverage for ready, positive failure, and negative/unknown statuses. Wireless source-contract step validates both band launch orderings.
- Exact-SHA wireless-radio-state run `51681335783` on `a668d9e` completed SUCCESS, including the new 802.1X br0 readiness source contract. The first LAN bridge run `51681335923` on `a668d9e` passed both GNU89/ASan/UBSan C regressions but failed only because `scripts/check_bridge_init_waits.py` still asserted the previous inline readiness expression. Checker was updated in `064b80b`; exact-SHA rerun `51681577000` on `064b80b` completed SUCCESS.
- Other exact-SHA `a668d9e` runs completed SUCCESS: HTTPD authentication `51681336045`, process lifecycle inventory `51681336024`, VPN lifecycle `51681335572`, MiniDLNA config `51681335634`, WAN route `51681335557`, handoff contract `51681336070`, and workflow-size guard `51681336103`. Descendant `064b80b` HTTPD run `51681577030` also SUCCESS.
- Still pending at last poll: DBDC production cross-build `51681335547` (both JCG-836PRO/MT7615 and JCG-Q10Pro/MT7915 jobs in `Cross-build firmware`) and XY-C1 validation `51681336028` (in progress in the SmartDNS procfs fallback check). Older XY-C1 run `51680854484` on `db281c7` was still in `Build XY-C1`; do not claim any of these builds or artifacts PASS until their exact-SHA workflows finish and verify TRX/artifact output.
- No local firmware build or physical router/L4 test was performed in this session. Continue from freshly fetched main, poll the pending DBDC/XY runs, and diagnose any real failure before further edits. Do not repeat the completed direct `IFNAME_BR` audit or redo the PPPoE, bcrelay, MiniDLNA, and 802.1X gates.

## Latest checkpoint — 2026-12-24 — Align detect_link lifecycle contract with checked LED retry guards

- Parent/main SHA: `f51ec4b4a8af546900ee7d759697822569e19013` (`test(vpn): normalize bcrelay readiness source check`), following concurrent VPN readiness source/test work.
- Exact-SHA detect_link workflow `51680222717` on `dfc80efcfe6d1336992af1dca1e9f1936807646a` passed every GNU89/Werror/ASan/UBSan C regression, then failed only at the workflow source-contract step. Its stale assertion searched for the old exact WAN condition `if (dl_status_wan_old != dl_status_wan)`; checked LED reads correctly retry when either WAN or LAN NVRAM selector failed, so the condition includes both error flags. This update validates the guarded predicate and confirms both retry flags.
- Exact-SHA RC LED workflow `51680222727` on `dfc80ef` completed SUCCESS, including LED selector checked-read contracts and regression tests. Exact-SHA XY-C1 `51680222722` was still IN_PROGRESS at last poll (`Verify Ralink IAPP daemon firewall lifecycle`); do not claim Build/TRX/artifact PASS until its final steps complete.
- Main advanced through concurrent commits `3fb46ef` (VPN bcrelay/br0 readiness) and `f51ec4b` (checker normalization); both are preserved. This follow-up changes only the detect_link workflow contract plus handoff/log.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update it. Next: inspect exact-SHA detect_link rerun and outstanding XY-C1 validation; continue independent source work while pending. No hardware L4 test claimed.

## Latest checkpoint — 2026-12-24 — Retry failed detect_link LAN LED selector reads

- Parent SHA: `511c16fb1001dbb10533ca590c62ed5ac4cd3aef` added checked WAN/LAN/USB LED selector reads and sanitizer tests. Review found the LAN link callback updated its cached old-link state before the read; on an NVRAM failure the next timer tick would therefore not retry the selector until another physical link transition.
- Added the LAN selector-error state to the callback's retry condition. This matches the already-present WAN/WISP retry behavior and the source-contract assertion, so a transient backend failure is retried on the next poll while the existing LED state is retained.
- Parent SHA's RC LED and detect_link Actions were queued/in progress at last poll (`51680126697` RC LED; `51680125958` detect_link). Exact descendant Actions pending after this follow-up. Frozen backup remains unchanged.
## Latest checkpoint — 2026-12-24 — Preserve detect_link LEDs when NVRAM selectors are unreadable

- Parent/main SHA: `d6ebc9b047fca49058fbceefb5fb516bcb0fcac2` (`test(pppoe): pin readiness gate to absent branch`); the LED source slice is independent of the PPPoE readiness work.
- Found unchecked `nvram_get_int()` front WAN/LAN/USB LED selector reads in `detect_link.c` link-change callbacks, WISP recovery, USB mode selection and full LED refresh. A transient NVRAM backend failure collapsed to selector 0, potentially forcing a previously-on LED off or changing the USB trigger mode.
- Added `rc_led_nvram_read_int_status()` preserving legacy missing-key zero and atoi-prefix behavior while surfacing backend, malformed-result and overflow errors without mutating the output. Detect_link now uses `nvram_get_checked()`, retains the previous per-LED state on error, rate-limits error/recovery logs, and retries a failed selector read on the next timer tick. Independent DHCP renewal/link notification work continues.
- Added GNU89/Werror/ASan/UBSan regressions for absent default, prefix parsing, backend errno, invalid API results and overflow. RC LED workflow now watches detect_link.c and asserts all WAN/LAN/USB selector consumers use the checked path.
- Exact-head Actions for the source/test commit are pending. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never alter. No physical-router L4 test claimed.
- Next: inspect exact-SHA RC LED, detect_link lifecycle and XY-C1 Actions; fix only real test failures and continue a separate source-backed task.
## Latest checkpoint — 2026-12-24 — Gate LAN-bound service launch paths

- Source checkpoint: `ae1d7b3151b5035b55ddb70fb2415656027eb4d8` (`fix(net): gate PPPoE relay on LAN readiness`). Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never write to it.
- `33549c2` gated boot-time `infosvr`, LLTD and `networkmap` on confirmed `br0` readiness. `36faf21` added the same fail-closed prerequisite inside each public launcher, covering firmware-update restoration and other callers that bypass `start_services_once()`. The shared gate maps an invalid/non-positive readiness error to `EIO` and does not block an already-running daemon.
- `ac0fc83` updated the networkmap source checker to recognize the guarded `networkmap_start_status = start_networkmap(1)` assignment. The initial `33549c2` networkmap job failed only because the checker still expected the old inline declaration; after correction, exact-SHA networkmap run `51679037060` completed SUCCESS, including the final source-contract step. LAN readiness workflow run `51678942565` completed SUCCESS on `36faf21`.
- `ae1d7b3` fixed a remaining bridge-bound WAN daemon path: `set_passthrough_pppoe(1)` could launch `pppoe-relay -C br0` from WAN startup or firmware-update restore without checking that `start_lan()` had confirmed the bridge. The new check runs only for a proven-ABSENT relay, before interface snapshot/launch; it preserves an already-running relay and the stop path. `scripts/check_pppoe_relay_interface.py` now asserts the readiness gate and ordering.
- Exact-SHA WAN route run `51679244433` on `ae1d7b3` completed SUCCESS. The PPPoE relay checked-interface C regression and its source-contract step passed, as did the remaining WAN route checks. No local cross-build or physical-router test was run in this session.
- Exact-SHA XY-C1 run `51679244456` was still IN_PROGRESS at `Build XY-C1`; TRX verification/artifact upload had not completed at the last poll. Exact-SHA process inventory/lifecycle run `51679244549` was still IN_PROGRESS at `Exercise Ralink IAPP daemon lifecycle postconditions`. Do not claim either as PASS; poll these after handoff and diagnose any FAIL.
- Main also contains rotator commit `11be0d4` preserving WAN LED state on checked NVRAM errors; retained unchanged. Next: poll `51679244456` and `51679244549`, then examine the `lanauth` start path only to establish whether its daemon actually binds to `br0` (current `auth.c` launch passes a gateway and credential path, not `IFNAME_BR`); do not add a readiness gate without evidence. Continue from the live main head, not this checkpoint SHA, and do not repeat the completed bridge/PPPoE audits.

## Latest checkpoint — 2026-12-24 — Preserve WAN LED state on NVRAM backend errors

- Parent/main SHA: `ac0fc831f3270c6f2510b8712f1ef0cf1ae27e2e` (`test(networkmap): accept LAN readiness gate`), following the checked `br0`-readiness gating changes in `33549c2`/`36faf21`. The networkmap contract correction now checks both the boot gate and the public launcher preflight.
- Found one remaining status-collapse in `net_wan.c`: `control_wan_led_isp_state()` used `nvram_get_int("front_led_wan")`, which maps a backend read error to the same zero value as a missing/disabled option. That silently skipped WAN LED updates without distinguishing a failed configuration read.
- Replaced it with the existing `get_nvram_int_checked_status()` (missing key still defaults to zero for compatibility). On backend/parse failure, it logs and returns before touching the LED. Extended `rc-led-nvram.yml` push/PR filters and its source contract to enforce this call path. The existing WAN route status workflow already runs `wan_nvram_status_policy.c` regressions for the checked integer read/error semantics.
- Exact `ac0fc` Networkmap run `51679037060` and HTTPD auth run `51679037073` were QUEUED at last poll; broader `36faf` runs were queued/in progress. This commit's Actions are pending; check exact-SHA runs after push.
- FIFO security SHA `4dec1e94082c8828638415a39bbb6c80a376d3ce` has exact XY-C1 PASS (`51677290555`): Build, TRX verification and artifact upload passed (artifact `17805617363`, 13,017,911 bytes). Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- Next: validate the WAN LED source contract and the current networkmap gate correction; continue a different source-backed task while any firmware or audit jobs remain pending. No physical-router L4 test claimed.
## Latest checkpoint — 2026-12-24 — Correct VPN source-check path assertion

- Parent SHA: 17e62929e20ab2909dc4df9c92c76a1468410056. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; untouched.
- The new xl2tpd control FIFO policy regression compiled and passed under GNU89, -Werror, ASan and UBSan in exact-head VPN run 51678136406. Existing bounded client FIFO, xl2tpd live LAC policy and detached pppd tests also passed.
- That VPN run failed only in the Python source checker: it searched for xl2tpd-control-fifo-policy.c, but the actual source path is xl2tpd_control_fifo_policy.c. No production build/test failure was observed. Corrected the assertion to check the exact source path and executable path separately.
- On parent 17e62929, Process lifecycle umbrella 51678136405, xl2tpd PID-file 51678136515, all six MiniUPnP tests, AI docs 51678136444, workflow-size guard 51678136449, and 802.1x 51678136579 passed. XY-C1 51678136464, Process inventory 51678136509, NVRAM audit 51678136446, and HTTPD 51678136486 were still IN_PROGRESS. Prior parent 4dec1e9 XY-C1 51677290555 was also still in Build at the last poll; no L3 claim.
- Next: inspect exact-head reruns after this checker-only correction, then continue the independent RC/service or network-state queue. Do not touch the backup or repeat completed audits.
## Latest checkpoint — 2026-12-24 — Extract and directly test xl2tpd control FIFO trust policy

- Parent/source SHA: `4dec1e94082c8828638415a39bbb6c80a376d3ce`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify.
- The parent security fix's exact-SHA VPN lifecycle run `51677290609`, process inventory/lifecycle run `51677290361`, process lifecycle umbrella `51677290616`, HTTPD `51677290364`, AP/router checked consumer `51677290422`, NVRAM audit `51677290426`, xl2tpd PID-file `51677290447`, MiniUPnP regressions (`51677290410`, `51677290411`, `51677290419`, `51677290430`, `51677290432`, `51677290620`), 802.1x `51677290427`, workflow-size guard `51677290867`, and AI handoff docs `51677290507` all completed SUCCESS on `4dec1e9`. The VPN sanitizer FIFO regression and source-contract step both passed.
- Parent XY-C1 firmware run `51677290555` remains IN_PROGRESS at `Build XY-C1`; all preceding targeted host regressions and the firmware-input detector passed. Do not claim Build/TRX/artifact L3 until its final steps pass.
- Follow-up: daemon FIFO owner/mode/type/link policy moved into `xl2tpd_control_fifo_policy.h`, called by production `open_controlfd()`, and directly covered by a new GNU89/Werror/ASan/UBSan regression (valid, NULL, non-FIFO, wrong owner, permissive/special modes, unexpected link counts). Makefile dependency and VPN push/pull filters include the header/test. No control path or protocol change.
- Follow-up exact-SHA VPN/AI/XY-C1 Actions were pending at commit creation. No physical-router L4 test has been performed.
- Next: inspect exact-head VPN and XY-C1 Actions, then continue a distinct caller-backed defect from the RC/service lifecycle or network-state queue. Do not reopen the xl2tpd retry-wait slice or frozen backup.

## Latest checkpoint — 2026-12-24 — xl2tpd control FIFO trust-boundary hardening

- Main before this atomic source/test commit: `9304f271e2d298b84a597a702723260e7126a8a6`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Security defect found in the privileged xl2tpd control reader: startup ignored `mkfifo()` errors and then opened a control path in world-writable, non-sticky `/var/run` without `O_NOFOLLOW` or validating the opened inode. An unprivileged path replacement could make root xl2tpd consume attacker-controlled control commands.
- The daemon now checks unlink/mkfifo results, opens with `O_NOFOLLOW`, and requires a single-link FIFO owned by its effective UID with exact mode 0600 before reading. The rc writer independently applies the same owner/mode/type/link policy after `fstat()`; no control protocol or path change.
- Added deterministic C regressions for foreign ownership, permissive modes, unexpected link count, non-FIFO objects, and the real writer open/fstat rejection path. Extended the Python source contract to assert both daemon and writer guards; the VPN workflow watches the daemon source in push and pull-request filters. The XY-C1 workflow already watches `trunk/user/xl2tpd/**` and `trunk/user/rc/src/**`.
- Source commit and exact-SHA Actions results: pending at this checkpoint. Do not claim the change validated until the VPN lifecycle sanitizer test/checker and XY-C1 build/TRX verification for the resulting SHA finish.
- Prior independent firmware evidence: XY-C1 run `51674732139` for `2194202fadcbe7dcd8f0acb96c387795a81ecfc6` later completed SUCCESS; TRX verification and artifact upload both passed (artifact `17805405415`, 13,017,398 bytes; archive SHA-256 `f39c497f84c0ecd55725a4e2814e80ef798894574f13f9918b563ade60cd3a71`). No hardware validation was performed.
- Next: inspect the exact-head VPN and XY-C1 Actions from this change, repair any actual failure, then move to one independent source-backed defect outside this already-audited FIFO/retry-wait slice. Preserve prior rotator commits and keep using complete trees, expected-SHA non-force ref updates, and no backup writes.

## Latest checkpoint — 2026-12-24 — xl2tpd retry-wait snapshot invalidation

- Live main before this handoff commit: `f174c52ae18a7ebc655ad436887f3423d841dbd2`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; confirmed unchanged. Never modify the backup branch.
- Production bug fix + regression: `2194202fadcbe7dcd8f0acb96c387795a81ecfc6` changes `xl2tpd_start_policy_wait_for_presence()`: when a post-ABSENT retry delay fails (for example EINTR), the prior process snapshot is no longer considered current. The policy now sets `last_presence_out=PROCESS_PRESENCE_UNKNOWN`, preventing callers from rolling back a just-published shared-owner marker while a detached xl2tpd launch could still finish. Added a deterministic ABSENT → retry-wait EINTR → UNKNOWN regression.
- Checker follow-up: `f174c52ae18a7ebc655ad436887f3423d841dbd2` fixes a syntax-only malformed slice in `scripts/check_vpn_server_lifecycle.py`. It does not change production code or test behavior. Preserve both commits.
- Exact-SHA Actions:
  - `f174c52`: VPN server lifecycle run `51674904879` COMPLETED SUCCESS; it includes the xl2tpd start-policy C test and `Verify VPN lifecycle serialization and caller integration`.
  - `f174c52`: HTTPD Authentication/Security run `51674904832` COMPLETED SUCCESS.
  - Parent `2194202`: Process lifecycle inventory `51674732113`, AP/router checked-consumer `51674732143`, NVRAM transaction audit `51674732161`, WAN route status `51674732155`, and HTTPD `51674732075` COMPLETED SUCCESS.
  - Parent `2194202`: XY-C1 Firmware Validation `51674732139` was still IN_PROGRESS at last poll (job `159735414805`, active step `Build XY-C1`). Because `f174c52` is checker-only atop `2194202`, that build exercises the same production tree, but do not claim L3/firmware PASS until the run completes successfully, TRX verification and artifact upload complete, and the artifact is verified.
  - The earlier `2194202` VPN lifecycle run `51674732156` FAILED only because the newly added checker had a Python SyntaxError; the test step compiling/running `xl2tpd_start_policy.c` had already passed. The syntax correction is in `f174c52`, whose exact-head VPN run passed. Do not describe the failed run as a production failure or hide it.
- Validation provenance: no local firmware build and no physical-router/hardware validation were performed. All PASS claims above are the named GitHub Actions results.
- First task next session: poll XY-C1 run `51674732139` to completion; inspect its build/verification/upload logs and artifact if it fails or passes. Then continue one independent, source-backed repair slice; do not repeat the xl2tpd retry-wait audit or undo preserved rotator commits.
- Continue using complete atomic Git trees/commits, re-read live main immediately before every write, update refs only with `force=false` and `expected_sha`, and never force-push or update the frozen backup.


## Latest checkpoint — 2026-12-24 — PID record publication and PPP callback regressions

- Live main at this checkpoint: `ae961836f216bc97f1c5a27e3317f845ddc8c806`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only. Do not reset, rewrite, or force-update either branch.
- This checkpoint supersedes the historical PPP rollback checkpoint immediately below. Preserve all rotator commits on main.
- Production defect fixed in `09a7e7c9fbcaa8895b7f723b85a58e774cc14eee`: `process_pidfile_write()` reused one `length` for both the PID record and the temporary pathname. The second `snprintf()` overwrote the record length, so the writer published the pathname length and appended NUL padding to the PID record. The writer now tracks `record_length` and `temp_path_length` separately and writes exactly `record_length` bytes.
- Regression coverage now writes two real PID records, parses their PID/start-time tuples, then exercises the multi-link identity-set reader with deterministic fake procfs ops: complete set => RUNNING; one missing link file while the process remains live => UNKNOWN/EAGAIN; malformed member => UNKNOWN/EINVAL. The test-only `PROCESS_PIDFILE_TESTING` entry point leaves the production reader API unchanged. Commits `b6effc9`, `fc024b9`, and `f6a43e0` plus follow-up checker commits establish this coverage.
- `d8a29d6` bounds consecutive EINTR retries in PPP callback generation-state read/write loops using the shared `process_io_retry_policy.h`; tests inject EINTR exhaustion and recovery. `25f796b` fixes the process-lifecycle workflow's PPP callback state test include path so the regression compiles with the shared policy header.
- The multi-WAN callback generation contract is wired end-to-end by `a29c3bd`: RC passes the active generation to `mwan.sh`; the helper validates it and writes `ipparam` to every generated PPP options file. Regression checks reject missing/noncanonical generations before side effects and verify per-link options. The PPP rollback/session fencing invariants from the historical section remain in force.
- Latest main also contains rotator changes `c31a577` (serialize every WAN PPP launch with teardown) and `ae96183` (require the lifecycle lock for every WAN launch). Retain them; do not re-audit or revert without a concrete failure.

## Exact-SHA Actions evidence at this checkpoint

- Main `ae961836`: HTTPD Authentication and Security Regression `51662571912` COMPLETED SUCCESS; WAN route operation status regression `51662571910` COMPLETED SUCCESS.
- Ancestor `25f796b`: Process inventory and lifecycle fail-closed regression `51662466933` is still IN_PROGRESS at last poll (job `159694944072`). 116 steps had completed successfully; the active step was `Exercise AliDDNS keeper status and lifecycle regression`. The process PID-file identity record regression, PPPD PID-file identity policy regression, PPP stable callback state/lock regression (including bounded EINTR cases), and numerous daemon lifecycle checks had all completed successfully. Continue polling this run; do not report it as PASS until the run itself completes.
- Ancestor `25f796b`: AI handoff documentation contract `51662466861` SUCCESS; workflow file-size guard `51662466779` SUCCESS. HTTPD run `51662466818` was CANCELLED after a newer commit superseded it.
- Ancestor `c31a577`: process lifecycle inventory `51662379753` SUCCESS; IPv6 service-type checked-read `51662379760` SUCCESS; NVRAM transaction audit `51662379670` SUCCESS; AP/router checked-consumer regression `51662379669` SUCCESS; PPP options stability `51662379655` SUCCESS; VPN server lifecycle stability `51662379640` SUCCESS; WAN DHCP callback-state stability `51662379621` SUCCESS; XY-C1 firmware validation `51662379820` was IN_PROGRESS at last poll. WAN route status run `51662379647` had failed on this earlier SHA, but the descendant `ae961` run `51662571910` passed.
- No local firmware build or physical-router validation was performed in this turn. All claimed validations above are from the named Actions runs or source-level checks; do not infer hardware runtime success.

### Follow-up after this checkpoint — process lifecycle checker

- Main immediately before this handoff refresh: `c69013fcced95e0cc730101726d65424ab388a0d`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Regression run `51662466933` on ancestor `25f796b` passed the PID-file identity writer/reader tests and PPP stable callback state-file tests (including bounded EINTR cases), then failed only at `Verify shared-library and RC integration boundaries`: the static checker still extracted the public wrapper rather than the new injectable internal identity-set helper.
- Follow-up commit `c69013fcced95e0cc730101726d65424ab388a0d` updates `scripts/check_process_lifecycle_integration.py` to inspect `process_pidfile_read_identity_set_internal()`, require both production and injected inventory paths, and verify the snapshot helper uses injected identity validation. This is a checker-only correction; no production behavior changed.
- New exact-SHA process-lifecycle run `51663014062` status: `in_progress` / `pending`; job `159696617774` status: `IN_PROGRESS — Exercise AliDDNS keeper status and lifecycle regression`. Do not claim PASS until the full workflow completes.
- The previous `25f796b` process-lifecycle run stopped at the static integration checker after 128 successful steps; that failure is superseded by the checker fix above. Continue with the newer run, investigate any later failure from its own logs.

## Next session — first task

1. Poll process lifecycle run `51662466933` / job `159694944072` to completion. On failure, inspect that job's logs and fix the first genuine failing test; on success, record the final result. Its PID writer and PPP callback test milestones have already passed.
2. Check completion of XY-C1 firmware run `51662379820` and remaining exact-SHA checks. If a newer main SHA exists, treat it as the base and preserve all intervening commits.
3. Continue with one focused source/test slice; finish with an atomic commit, exact-SHA Actions check, and updated handoff. Never force-push.

## Historical checkpoint — 2026-12-24 — PPP rollback callback-generation fence

- Live main at this checkpoint: `f63fe28478e6c58e19cbc0048eebe5808eefd039` (this handoff/documentation commit); latest source/test/checker head: `64d4be5eef687cffe324196a49d85ae0ce2abcc3`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- This checkpoint supersedes the older 3bef177 checkpoint below. Rotator commits since that checkpoint are retained; do not reset or rewrite them.
- Relevant source commits: `3ee4db549a9015b178c420bbb0fbbadc4f9c52a5` (reject OpenVPN server mode when the feature is not compiled); `8c66c0b35a1ed1f65d79d0f4a3af3ae224f88fa0` (validate fallback PPP server hostname before publishing options); `2642e131701a1d466d99f8ea4db6f87bd44fcc12` (verify direct WAN pppd detached-child identity); `c08a9158d6efa8acf7e214bea7a97bb4bf5fc6ea` (require LAN readiness for storage-triggered Samba startup); `6241ecc285ea2d65af61f864a89b0ac4f2f28b4c` (fence WAN PPP callbacks during failed-child rollback); `ccb0c47f209b3b7e5ebfc3e69d6f2fa841f45ca4` (production fix: refuse to kill pppd when callback generation fencing fails, plus regression tests); `64d4be5eef687cffe324196a49d85ae0ce2abcc3` (static checker follows the split rollback stop callback).
- Contract-only follow-ups: `236eed79eea0e0cf90ab0911bfedd54acf714e00` aligns the link PID parser call with its actual signature; `b8ce80cc1d743dabe9aaa226603b8cea77b4527c` aligns the pppd link-PID writer assertion with the actual `write_link_pidfile_record(linkpidfile, (pid_t)pid, ifname)` call; `77130b9cb3ce6147e10dd4e2f772b161eb8e2d0c` fixes checker function-signature escaping. Do not revert these rotator commits.

## Current PPP rollback invariant

- PPP callbacks hold the shared generation-state lock across their state/route updates. A failed pppd readiness probe must advance the callback generation before terminating the detached child, so an ip-up/ip-down callback carrying the old token cannot publish routes after rollback.
- The previous implementation logged a generation-fence error but still killed pppd. That was unsafe: a callback might still hold the lock and complete after the child was terminated. `ccb0c47` extracts a two-stage policy: fence first; only on successful fence may the scoped link-PID stop run. Fence failure is returned as a cleanup failure, and pppd stop is skipped rather than racing a live callback.
- Added deterministic tests for negative/positive fence errors (stop callback must not run), successful fence followed by stop, and stop failure errno preservation. The workflow's GNU89 `-Wall -Wextra -Werror` + ASan/UBSan regression printed `VPN client detached pppd identity/readiness rollback regression: PASS`.
- OpenVPN server mode build gating and PPP server hostname validation commits remain part of main. The pppd linked PID record and process identity checks remain bound to the detached link instance.

## Exact-SHA Actions evidence

- Current main SHA `64d4be5`: VPN server lifecycle regression run `51654504174` COMPLETED SUCCESS; the log includes the new detached-pppd identity/readiness regression PASS and the direct WAN PPP source contract PASS. HTTPD Authentication and Security Regression run `51654504277` COMPLETED SUCCESS.
- Production tree at parent `ccb0c47`: process inventory/lifecycle umbrella `51654275126` SUCCESS; process lifecycle inventory `51654275139` SUCCESS; AP/router checked-consumer regression `51654275136` SUCCESS; WAN DHCP callback-state regression `51654275145` SUCCESS; WAN route status regression `51654275162` SUCCESS; NVRAM transaction boundary audit `51654275118` SUCCESS; IPv6 checked-read regression `51654275083` SUCCESS; PPP options-file stability `51654275241` SUCCESS.
- XY-C1 firmware validation `51654275174` on production SHA `ccb0c47` was still IN_PROGRESS at the last exact poll (Build active; TRX verification and artifact upload pending). Do not claim L3 host validation until this exact run completes successfully and a TRX artifact is present. No local full firmware build or physical-router/L4 test was performed.
- Historical checker-only failures were corrected: `51654275094` on ccb0 failed on the double-escaped function signature; `51654354822` on 77130 failed because an older assertion still looked for the stop call in the wrapper instead of the split stop callback. The corrected current-main run `51654504174` passes. These were checker mismatches; keep the failures in history, do not call them production regressions.
- Earlier exact-SHA results remain in the sections below. In particular, the old 2642 XY-C1 run `51653175609` passed, but it predates later production commits and does not validate the current ccb0 production tree.

## Current repository state and next first action

- Main is `64d4be5eef687cffe324196a49d85ae0ce2abcc3`; re-fetch it before every write because the rotator advances continuously. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- First next action: poll XY-C1 run `51654275174` on `ccb0c47`; inspect Build, TRX verification, upload and artifact metadata. This is the relevant firmware validation for the current production tree. If still pending, continue independent source review; do not wait.
- Then continue the remaining multi-WAN/L2TP PPP runtime startup integration review outside the already closed direct single-WAN detached-child slice. Keep changes source-backed and testable; do not re-audit the already closed OpenVPN feature gate, hostname token validation, pppd PID identity or callback-fence logic.
- No hardware router test has been executed. Do not claim L4 validation. Do not call host firmware validation L3 until the pending `ccb0c47` run passes with a verified artifact.

## Commit and verification discipline

For each logical task: create all changed blobs, one complete Git tree and one commit with the exact parent; re-read main; update only with `force=false` and `expected_sha`. Never force-push, create per-file partial commits, or modify the backup branch. Check Actions for the exact SHA. A checker-only descendant does not turn a parent-SHA run into an exact-head run; state that distinction explicitly.

## Cross-session execution mandate

Continue as the same autonomous developer across GPT conversations. Every logical task must land as one atomic main commit, with multi-file changes in one complete tree; never split a task into per-file commits. Spend context on source fixes, tests, atomic commits and exact-SHA CI checks rather than repeating completed audits. Before context exhaustion, finish a safe slice and leave the next concrete task and all unresolved statuses here.

---


Updated: 2026-12-24

## Latest checkpoint — bounded post-launch process-inventory retries

- Main code head before this handoff update: `fcd07be4d603aa08f77453077a2e6cb7b0e18832`. Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- This session's production slices:
  - `e51e7be8eb46e0dbc3ef630901c0fce43a1b8c2c`: networkmap startup now retries only transient `PROCESS_PRESENCE_UNKNOWN/EAGAIN` inside the existing bounded probe window; permanent UNKNOWN and invalid states remain fail-closed. Added decision-policy regressions and source checker coverage.
  - `93ee0f35683960e463c310db9d0a7515335c5aff`: infosvr and Crond received the same bounded transient-inventory retry decision, with policy regression coverage. Follow-up checker/source adjustments from the active rotator remain preserved on main.
  - `a78ff5ff895d028b7bfe781dc22d2a4dc5106e4f` plus compile follow-up `ae179af0684f0bccf52250c06e3575e31455f40b`: syslogd, klogd, telnetd, post-launch SSH and SkipDBv2 now retry UNKNOWN/EAGAIN inside existing bounded probes. The follow-up declares the SSH errno local used by its failure path.
  - `da045318157ab483c9218bf2d807972e7b40d176`: DNSMasq, Inadyn and MiniUPnP post-launch probes use the shared `process_presence_start_retryable_unknown()` helper; permanent errors still fail or roll back. Static source contracts were extended.
  - `71f23b9272fb21ae74103f3bc62b2ce4905080a2`: MiniUPnP preserves the final UNKNOWN scan errno after exhausting retries instead of converting it to ESRCH.
  - `6d0575aba0589694107868aab9c2736232cfe3fc`: removed Crond's now-unused local `status` (the retry decision superseded its last use) and added a checker guard so GNU89 `-Werror` builds do not regress.
- Policy rule is narrow: only UNKNOWN with errno EAGAIN is retryable; ABSENT continues through the pre-existing bounded wait; EACCES/EIO/zero-errno/invalid enum remain fail-closed. SSH's pre-launch inventory gate is unchanged. No unbounded wait or process-identity bypass was added.
- Exact-head Actions for this checkpoint SHA:
  - SSH detached daemon startup rollback regression: QUEUED — run 51630891095 (https://github.com/Arlene206/padavan-4.4-2/actions/runs/51630891095)
- At the last job poll for the preceding source SHA `71f23b9`, DNSMasq `51630555034`, Inadyn `51630555204`, and MiniUPnP daemon `51630555197` were IN_PROGRESS; Process inventory `51630555138` and process inventory audit `51630555090` were QUEUED; XY-C1 `51630555164` was IN_PROGRESS. These are older SHAs, not validation of the latest checkpoint.
- Local firmware build, router execution, and hardware L4 validation were not performed or claimed. GitHub Actions remains the validation authority for this hosted-only session.
- First next action: fetch live main and poll exact-head Actions for the current SHA, especially Process inventory / lifecycle, Crond, logger, telnetd, SSH, DNSMasq, Inadyn, MiniUPnP, infosvr, SkipDBv2, networkmap and XY-C1. Diagnose any FAIL from the first causal log line. PENDING must not block independent work. Then continue a distinct source-backed startup/lifecycle defect outside the callers fixed above; do not repeat closed Adbyby, wireless or DHCPv6 work.

---

## Latest checkpoint — startup identity retry coverage and storage readiness

Updated: 2026-12-24

- Main at handoff preparation: `238b5ca8edd09bf270e6f1ef8f820ef91eaa67be`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Backup was read only.
- This session extended the bounded `PROCESS_PRESENCE_UNKNOWN/EAGAIN` retry rule to further post-launch probes. Only EAGAIN is retryable; permanent UNKNOWN, permission errors, zero errno and invalid states remain fail-closed. No pre-launch identity gate was weakened.
- Production slices preserved on main:
  - `5621de062d46380dda3bfc6a98729669eb3ffd14` — PPTP server readiness retries transient process-inventory EAGAIN in the existing bounded probe.
  - `0d9a021ec51c9d0e81836c6fe5646be99c11134e` — Samba stability sampling retries transient EAGAIN without treating UNKNOWN as ABSENT.
  - `500b566e11424009a0d4642b1e2513cbd80d1c21` — PPPD client startup uses bounded EAGAIN-only identity retries.
  - `19056ecfd959359741754eb3e743eab6d7e79f58` — xl2tpd startup uses bounded EAGAIN-only identity retries.
  - `0477445234823d4213d03cf0329036d905371d33` — udhcpc post-launch child identity checks retry transient EAGAIN; the process lifecycle push/PR filter mismatch was corrected in `e90c94571e7da7db4c146bee6dfd1c6912751d9e`.
  - `064580c01e0f3ac961ade48785d27f1e0d628741` — restored Crond's required `status` local used by timezone preflight; checker now asserts it.
  - Samba delay-test follow-up commits were adjusted after observing the bounded loop's sleep behavior. The exhaustion case should account for one 100ms sleep per configured attempt; verify the latest test commit and exact workflow before marking it closed.
  - Transmission/Aria2 storage startup wrappers were given stable, bounded process-presence confirmation after successful launch, reusing the shared daemon wait policy. The adapter maps exhausted timeout to ABSENT and preserves non-timeout inventory failures as UNKNOWN. Their focused checkers require this call path.
- Earlier compile/check corrections remain important:
  - Crond's `status` local was mistakenly removed in `6d0575aba0589694107868aab9c2736232cfe3fc`; XY-C1 caught the real use in `crond_prepare_timezone_unlocked()`. The correction is `064580c01e0f3ac961ade48785d27f1e0d628741`.
  - SSH's checker-only string-matcher failure was fixed by rotator commit `fcd07be4d603aa08f77453077a2e6cb7b0e18832`; exact workflow later passed.
  - Samba test sleep accounting and DHCP workflow path symmetry had follow-up corrections. Do not treat earlier failed SHAs as validation of their corrections.
- Exact Actions snapshots gathered during this session:
- `5621de062d46380dda3bfc6a98729669eb3ffd14`:
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51631665536
  - VPN server lifecycle stability regression: COMPLETED (success) — run 51631665899
  - Process lifecycle inventory - 5621de062d46380dda3bfc6a98729669eb3ffd14: COMPLETED (success) — run 51631665592
  - Process inventory and lifecycle fail-closed regression: COMPLETED (cancelled) — run 51631665556
- `0d9a021ec51c9d0e81836c6fe5646be99c11134e`:
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51632072805
  - Samba share configuration stability regression: COMPLETED (failure) — run 51632072881
  - Process lifecycle inventory - 0d9a021ec51c9d0e81836c6fe5646be99c11134e: COMPLETED (success) — run 51632072863
- `500b566e11424009a0d4642b1e2513cbd80d1c21`:
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51632573766
  - VPN server lifecycle stability regression: COMPLETED (success) — run 51632573785
  - Process lifecycle inventory - 500b566e11424009a0d4642b1e2513cbd80d1c21: COMPLETED (cancelled) — run 51632573669
- `19056ecfd959359741754eb3e743eab6d7e79f58`:
  - Process lifecycle inventory - 19056ecfd959359741754eb3e743eab6d7e79f58: COMPLETED (success) — run 51632805332
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51632805265
  - VPN server lifecycle stability regression: COMPLETED (success) — run 51632805223
- `0477445234823d4213d03cf0329036d905371d33`:
  - Process lifecycle inventory - 0477445234823d4213d03cf0329036d905371d33: COMPLETED (cancelled) — run 51633282450
  - Process inventory and lifecycle fail-closed regression: COMPLETED (cancelled) — run 51633282427
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51633282463
- `064580c01e0f3ac961ade48785d27f1e0d628741`:
  - Telnetd lifecycle serialization regression: COMPLETED (success) — run 51633458359
  - SSH detached daemon startup rollback regression: COMPLETED (success) — run 51633458274
  - SkipDBv2 Regression: COMPLETED (success) — run 51633457871
  - DNSMasq lifecycle stability regression: COMPLETED (success) — run 51633458154
  - Crond daemon lifecycle stability regression: COMPLETED (success) — run 51633458340
  - infosvr packet and signal lifecycle stability regression: COMPLETED (success) — run 51633458238
  - Logger daemon lifecycle serialization regression: COMPLETED (success) — run 51633458170
  - XY-C1 Firmware Validation: IN_PROGRESS — run 51633457863
  - Process lifecycle inventory - 064580c01e0f3ac961ade48785d27f1e0d628741: COMPLETED (cancelled) — run 51633457936
  - networkmap signal lifecycle stability regression: COMPLETED (success) — run 51633458072
  - VPN server lifecycle stability regression: COMPLETED (success) — run 51633458281
  - Process inventory and lifecycle fail-closed regression: COMPLETED (cancelled) — run 51633458376
- `3c24df83dd09ecf3934b8f04ce3ea6814bf1c110`:
  - Process lifecycle inventory - 3c24df83dd09ecf3934b8f04ce3ea6814bf1c110: COMPLETED (success) — run 51635010002
  - Samba share configuration stability regression: COMPLETED (failure) — run 51635010047
  - XY-C1 Firmware Validation: IN_PROGRESS — run 51635009970
- No local full firmware build, router execution, or hardware L4 test was performed. Only GitHub Actions and source-level checks may be claimed.
- First next task: refresh main and the frozen backup, then poll exact-head/commit SHA Actions for the latest Samba test and Transmission/Aria2 changes. Fetch the failing job's actual job ID from the run before reading steps/logs; do not guess job IDs. Fix any FAIL causally, and treat PENDING as non-blocking. Then continue on other source-backed readiness gaps outside the callers listed above.

---

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — Adbyby full procfs inventory and memory-helper cleanup

- Active slice: Adbyby process lifecycle. Main daemon discovery treats `pidof` as a non-authoritative hint; pidof status 0 and 1 both require two complete procfs inventories. `adbyby_procfs_process_snapshot()` stages `adbyby_scan_records`; `adbyby_validate_process_candidates()` alone publishes fully revalidated PID/start_time pairs. Exact executable inode, task stat and per-signal generation checks remain mandatory.
- New source follow-up `452ea79cb37e4dac00cb9543935ca0d5617abe51` hardened optional memory-helper discovery too: `adbyby_mem_process_snapshot_once()` validates the stat record for every numeric task, including non-candidates; an empty first scan requires a second complete scan before treating the helper as ABSENT. Tests reject malformed non-helper metadata and an empty procfs root.
- Parent Adbyby run `51622605105` on `c816617` executed every shell regression successfully, including pidof omission, full scan generation revalidation, malformed/incomplete inventory, decoy identity, PID reuse, stop and cleanup. It failed only in `scripts/check_adbyby_hosts_config.py`: the checker retained the obsolete expectation that `adbyby_candidate_records` lived in `adbyby_process_snapshot()`. THIS COMMIT now checks that the procfs scanner assembles `adbyby_scan_records` and passes that complete list to the validation/publish helper, without relaxing the generation checks.
- Exact parent-SHA Process inventory `51622605094`, HTTPD `51622605189`, AI handoff `51622605130`, seven MiniUPnP suites and 802.1x `51622605109` passed. Process umbrella `51622605055` was pending at last poll. Recheck Adbyby, Process umbrella/inventory, AI handoff and XY-C1 for THIS COMMIT's exact SHA.
- Historical XY-C1 `51619818876` passed Build/TRX/artifact for production SHA `53b46c9`, artifact `17783360487` (13,012,488 bytes; uploaded digest `a28635357e1111169cefebf9436eb4def54270c411ee2082e4e3d31136a02e47`). It does not verify the later main-daemon or memory-helper changes. No local full checkout or physical-router L4 validation is claimed.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- First next action: fetch live main and inspect exact-head Adbyby, Process umbrella/inventory, AI handoff and XY-C1 Actions for THIS COMMIT. Fix any causal failure from the first failing log line. Then resume a distinct caller-backed P1 service-lifecycle or RC/PID 1 startup-result defect; do not repeat the closed Adbyby, wireless, or DHCPv6 PID-file work.

## Previous checkpoint — wireless manual radio OFF fail-safe

- Active slice: Adbyby process lifecycle. `pidof` is treated only as a hint; both successful and status-1 results require two complete procfs scans. Candidate identity uses strict procfs stat parsing, exact executable identity and start-time checks; incomplete metadata returns UNKNOWN and blocks signal/cleanup.
- Production source history: `223759b6e28816bf3e84fef0e1d9e6381975135c` introduced the pidof-miss scan; `53b46c9cdd660871fc07d111b93de09bc9ca729a` corrected procfs-root expansion; `b54eb44f7ecb79438a8fd7d370bcf59cc53b039e` extended complete scans to both pidof outcomes; `3156ff7` fixed the successful-pidof newline; `0483f18b96e235521855e32810e66afcfc65d276` made stat filtering consume a captured record so the PID/start-time race is handled by the identity reader itself.
- Exact-head Adbyby regression `51622291529` on `0483f18` passed the pidof-miss / successful-but-incomplete-pidof cases, incomplete inventory, full-scan PID-generation validation, same-name decoy rejection, malformed metadata, and PID-replacement-during-identity checks. It then failed because the test manually set fake pidof state to ABSENT while leaving the prior synthetic PID 123 in procfs. THIS COMMIT clears the old PIDs before ABSENT, then recreates PID 123 for each later RUNNING case; this is a fixture-only correction, not a production bypass.
- No local full checkout is available; no local test result is claimed. Exact-head push Actions for THIS COMMIT are the validation authority.
- Prior XY-C1 run `51619818876` passed Build, TRX verification and artifact upload for source SHA `53b46c9`, artifact `17783360487` (13,012,488 bytes; uploaded ZIP digest `a28635357e1111169cefebf9436eb4def54270c411ee2082e4e3d31136a02e47`). This does not validate the newer source SHA `0483f18` or THIS COMMIT; an exact-head build is required.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only. No physical-router L4 claim.
- First action next session: fetch live main and inspect Adbyby, Process lifecycle umbrella, Process inventory, HTTPD, AI handoff and XY-C1 Actions for THIS COMMIT's exact SHA. Diagnose any failure from its first causal log line; PENDING must not block independent work. Then continue the next distinct P1 service-lifecycle/rollback caller in the roadmap.

## Previous checkpoint — wireless manual radio OFF fail-safe

- `3a8b9456c2c2b8b6656c29cc0697b71b20c141e5` fixed the manual-radio control gap: an unreadable checked `radio_x` flag no longer blocks explicit OFF or toggle-from-ON, while ON remains fail-closed and normal readable enable/disable gating is preserved.
- Exact Wireless radio state `51617546363`, Process inventory `51617546284`, Process lifecycle `51617546336`, HTTPD `51617546282`, NVRAM audit `51617546304`, XY-C1 `51617546235` and DBDC `51617546326` subsequently completed successfully on the relevant exact SHA. These results do not validate the current Adbyby source.

## Previous checkpoint — synchronous _eval() child cancellation after repeated wait interruption

- Source/test/checker checkpoint: `019e87075f685c05f6b420f10b555e5d2166590c`. The bounded-cleanup behavior was added at `46ebc82ee0f9c4d75d8209b58b67bace2fda2b4b`; `019e870` corrects the policy comment to match the bounded fallback.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Defect: `shutils_sync_waitpid_with_retry()` deliberately bounds interrupted `waitpid()` retries. When that budget was exhausted, synchronous `_eval()` returned `EINTR` while its command child could continue executing; a caller could proceed as if that command had stopped.
- Fix: before restoring SIGCHLD, the `_eval()` EINTR path queries the child's process group. It sends SIGKILL to the group only when `getpgid(child_pid) == child_pid`; otherwise it targets only the exact child. It then tries to reap that exact child. Successful cleanup accepts `ECHILD` as already collected and preserves the prior errno.
- Follow-up: the cleanup wait itself now uses the shared bounded `PROCESS_IO_MAX_INTERRUPTS` retry budget. If another signal storm exhausts that budget after SIGKILL was sent, it returns `EINTR` rather than keeping PID 1 in an unbounded cleanup loop; `_eval()` restores SIGCHLD so the central reaper can finish collecting the child. This fallback is an error, not a claimed synchronous reap.
- Regression: injected tests cover private-group versus exact-child targeting, group lookup failure, ESRCH/ECHILD, kill failure, bounded EINTR during exact-child reaping, and invalid arguments. Two real fork tests exercise the actual getpgid/kill/waitpid callbacks with SIGCHLD blocked: one isolated session leader and one non-leader child.
- Focused workflow compiles both shared _eval regressions as GNU89 with `-Wall -Wextra -Werror`, ASan and UBSan, then runs the production source contract checker.
- Atomic commit chain:
  1. `5a3fae8f78464b4af18e28c74b64c6e18cd63b84` — production cancellation helper and _eval integration, callback-policy cases, workflow filters, static wiring checks.
  2. `02b5d68c019977bb2dd70d98ba6803f9f3f5101a` — scope the source-order checker to the EINTR cleanup branch, rather than the earlier fork-error mask restore.
  3. `5f351eaedbe18196ec38344efb575d537fefbe8a` — add real-process cancellation tests.
  4. `f9b9d7dd849b3ae46516703b95300879256be48c` — correct the test's escaped NUL readiness-byte initializer after strict GNU89 compilation caught an embedded NUL byte.
  5. `46ebc82ee0f9c4d75d8209b58b67bace2fda2b4b` — bound cleanup wait EINTR retries and add the exhaustion regression.
  6. `019e87075f685c05f6b420f10b555e5d2166590c` — clarify the fallback ownership contract in the policy comment.
- Verification corrections: the first `5a3fae8` focused run failed only at the source checker because its ordering assertion matched an earlier fork-error restore; the corrected checker passed on `02b5d68`. Run `51602831169` caught an embedded-NUL test initializer at strict compilation; it was corrected in `f9b9d7d`.
- On exact SHA `019e87075f685c05f6b420f10b555e5d2166590c`: Shared _eval regression `51604964191`, AP/router checked-consumer `51604964213`, process lifecycle inventory `51604964117`, process inventory/fail-closed `51604964190`, HTTPD security `51604964217`, and NVRAM transaction-boundary audit `51604964214` all **PASS**. The Shared _eval job's C compile/run and source-checker steps all passed.
- XY-C1 Firmware Validation `51604964199` is **PENDING** on the same SHA; its active step is `Build XY-C1`. Do not claim a firmware artifact until that run completes and the artifact is confirmed.
- No physical-router execution or hardware L4 test is claimed.

## Current repository state

- Checkpoint parent SHA: `0294eaafd9d8b39c9160771cac662800068200eb`.
- Frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Main includes executable-bound process checks, bounded transient inventory retry, the USB printer lifecycle transaction lock, and lock-protected printer group snapshot/restore.
- Re-read the live main SHA before every write. Rotator may advance the branch during this session.

## Active task

The next source review is Optware service lifecycle serialization in `K95aria2` and `K95transmission`. Confirm exact shared helper API and test coverage before changing scripts. In parallel, repair any concrete current-SHA CI failure and keep checking XY-C1 artifacts.

## Verification boundary

Host-side policy C tests and static caller checks are useful but do not replace a full firmware build. Mark L3 only after the exact current SHA passes Build, TRX generation, and artifact validation. Mark L4 only after supported physical hardware is tested.

## Exact first action for the next GPT

Fetch current `refs/heads/main` and list Actions for the exact head. First poll the pending DBDC run `51681335547` and XY-C1 run `51681336028` from `a668d9e4e6462fb3522d76f75ef47e0a397eeeb1`; also check whether older XY-C1 `51680854484` has finally completed. Inspect each failed job's steps/logs, fix only a demonstrated regression, and verify the new exact SHA. Preserve all completed readiness gates.

## Commit and verification discipline

For each logical fix, fetch all current source/test/workflow files, create all changed blobs, create one complete tree against the exact parent, create one atomic commit, re-read main, then update with `force=false` and `expected_sha`. Never force-push or publish partial per-file commits.

## Cross-session execution mandate

Restore this checkpoint once at session start. Preserve completed work and avoid repeating audits. Continue implementation, regression testing and exact-SHA CI verification. Refresh this handoff and the dated dev log before ending a substantial session.
