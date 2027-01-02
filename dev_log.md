## 2027-01-02 — Run MiniDLNA with readable config and a hardened nobody identity

- Production/security commits: `46eedf6a6623be08a6f3dc6ceca04143ab9d2259` sets MiniDLNA `user=nobody` and `wide_links=no`; `aa14cd9625d7bcba4184da011dd776b43e2aaec1` pins and validates the selected `.dms` directory and launches through `start-stop-daemon -c nobody`; `bded8e0c46c51d635ca760913f845246ea6e0bd9` makes database dirs/files 0700/0600; `3e0527465ee1d016fc9d23b8c90d8974068ff80a`, `1329521d59ae13a5de5791ab0e123fc5020712d8`, and `6b3440a7ecd8cc7a2a0b9709d11b2a3b19c72676` ensure supplementary groups are reset only for changed identities and NSS group state is closed before exec.
- Found and fixed a critical second-order issue: with start-stop-daemon dropping to `nobody` before process startup, the root-owned config file's old mode 0600 blocked MiniDLNA from opening it. `944b79f6293f5e5e306582ff76f5d8a96414a2fc` changes publication to 0644 and strengthens the exact mode regression and static contracts.
- Checker/workflow follow-ups: `7372d82521fb354bd6e17f6340b42566c5f01cdc`, `40b9a5398e90d24905458cf909144d67b4190af1`, `3a57a289c173815c376d98ecb326bf83d0151155`, `294b38f554621c2a65ac6ec2679c211fed44e92b`, `a374f1518e002a400d9cb65eb743b42f1fdcdc30`, and `95c000ba80f33e777472fa3c78b273a06ee29352` kept exact source checks aligned with the DMS target-FD publisher, BusyBox credential transition, and workflow's whitespace-compacted source.
- Exact `944b79f` Actions: MiniDLNA config+INI regression #53332379427 PASS; AI handoff #53332379444 PASS before this documentation refresh; file-size guard #53332379410 PASS; process inventory #53332379448 PASS; HTTPD #53332379468 PASS; AP/router mode #53332379481 PASS. USB hotplug #53332379564, XY-C1 Build/TRX/artifact #53332379661, process lifecycle #53332379459, DBDC build #53332379519, and NVRAM audit #53332379532 were IN_PROGRESS at the last check. No local test/build is claimed; hardware L4 NOT VERIFIED.
- Parent of this log/handoff update: `944b79f6293f5e5e306582ff76f5d8a96414a2fc`. Root log had 83 dated records; this entry brings it to 84, so no archive rotation or INDEX change is required.


## 2027-01-02 — Remove redundant over-escaped NFS checker clause

- Parent main: `eed880f4b59059318e68dd912c55933201f7eadc`. The USB checker update #53328058751 was queued against the source-contract fix and exposed a redundant extra check with over-escaped quote characters in the Python literal. The older adjacent assertion already rejects the original spaced `strncmp(fsmode, "ro", 2)` shortcut; the additional compacted assertion added no coverage and would compare against literal backslashes.
- Removed that redundant condition. The substantive compacted contract still requires the exact mount-access helper call, fail-closed `parse_error`, mountpoint formatter before its formatted write, records mountpoint error preservation, and forbids raw `mpname` emission. No production C changes.
- The USB Actions job for the parent commit was still pending when inspected; this follow-up will trigger a fresh exact-head run. Hardware L4 NOT VERIFIED.


## 2027-01-02 — Align USB storage source contract with escaped NFS exports

- Parent main: `ee2b5a803e6ab613318bbf104136b0432cc0989a`. USB storage hotplug run #53327379895 failed only in `Verify checked storage eject and firmware persistence gates`; every preceding executable regression, including BusyBox ash, Optware, NFS lifecycle and storage hotplug tests, passed.
- The failing `scripts/check_storage_safe_remove.py` still required `write_nfsd_exports()` to emit raw `mpname` into `/etc/exports`. That contract was obsolete after the NFS fix: production now calls `storage_nfs_export_format_mountpoint()` and writes `exports_mountpoint`, encoding exports(5) syntax characters as octal escapes.
- Updated the checker to compact whitespace, require mount-access validation before mountpoint formatting, require the formatted-path write after formatting, and explicitly forbid raw `mpname` output. The existing USB workflow already watches this checker on push and pull_request, so no trigger change is required. Exact-child USB, XY-C1 and DBDC Actions are pending; hardware L4 NOT VERIFIED.


## 2027-01-02 — Validate Samba private-share mountpoints before directory scans

- Parent main: `7bc3b7fbe0bc1ccde3c7690792389fa2b6dfaddc`. In `write_smb_conf_unlocked()`, the authenticated/private-share path called `get_folder_list_in_mount_path(follow_partition->mount_point, ...)` before applying `samba_mount_path_is_safe()`. The later per-share check prevented unsafe share publication, but came after the privileged process had already traversed the supplied mountpoint.
- Added the same mount-path gate before folder enumeration; unsafe storage metadata now skips that partition without scanning it. Kept the existing per-share guard as defense in depth. Extended `samba-share-stability.yml` with a source-order regression that requires the gate before the folder scan; the workflow already filters `services_stor.c` and itself for push and pull_request.
- This is a focused source-order / path-use correction. No local full checkout/compiler run is claimed; exact-child Samba and XY-C1 validation are pending. Hardware L4 NOT VERIFIED.


## 2027-01-02 — Make NFS mountpoint source contract whitespace-tolerant

- Parent main: `ec4877d1deff13b23ed8971680a269a9f4ee46e4`. Exact-SHA NFS workflow #53327073176 compiled and executed the NFS export-policy test successfully, and its shell syntax, lifecycle failure/rollback, EINTR wait and module-unload steps passed. The source-contract step still failed at inline Python assertion 463: it searched for the mountpoint formatter call as one exact line although production C intentionally wraps the arguments across lines. The restored legacy PASS banner had already satisfied its assertion.
- Changed the workflow check to compare the formatter invocation against the existing whitespace-compacted `export_compact` function body; it still requires the same function and arguments, but no longer depends on line wrapping. Production code and test behavior remain unchanged.
- Exact-child Actions are pending. Parent AI handoff #53327073166, AP/router mode #53327073150 and XY-C1 #53327073143 had not completed at last observation; do not carry their status to this child. Hardware L4 NOT VERIFIED.


## 2027-01-02 — Keep the NFS regression banner aligned with its workflow contract

- Parent main: `04e035f399915ef1648baffe3b2fe18650e8491d`. On exact SHA `04e035f399915ef1648baffe3b2fe18650e8491d`, NFS workflow #53326905366 passed shell syntax, NFS lifecycle failure/rollback, GNU89 NFS export-policy compilation and execution, EINTR wait policy, and module-unload postconditions. The last source-contract step failed at inline Python assertion 463 because the test's success banner had been renamed while the existing workflow still checks its established text.
- Restored the existing regression success banner; test behavior and production NFS formatter/writer are unchanged. This corrects a checker-contract mismatch rather than weakening or deleting the assertion.
- Exact-child NFS workflow, XY-C1 Build/TRX/artifact, and other relevant Actions are pending after push. Parent AI handoff #53326905350 and AP/router mode checked-consumer #53326905425 passed; parent Process, NVRAM, USB storage and 802.1x workflows were still running at last observation. Hardware L4 NOT VERIFIED.


## 2027-01-02 — Fix NFS export regression NUL character constants

- Parent main: `ccb67bc4e1a7ff5c01175e5c4936295697815eaa`. Exact-SHA NFS workflow #53326583010 failed in GNU89 compilation of `storage_nfs_export_policy.c`: seven new assertions used the C multi-character literal `'\\0'` (two source backslashes) rather than the NUL character literal `'\0'`. Corrected those seven test literals; production formatter and writer are unchanged.
- The same workflow's shell-syntax and NFS start/reload lifecycle steps passed. The policy test executable did not run because compilation stopped at the malformed character constants. Firefly configuration credential/INI regression #53326583012 passed on the parent; other independent parent workflows were still running at last observation.
- Exact-child Actions for this test correction are pending after push. No firmware build result is inferred from the parent. Hardware L4 NOT VERIFIED.


## 2027-01-02 — Escape removable-media mountpoints before writing NFS exports

- Parent main: `cec864816bd76cb585ad1d857d4c164726c9f861`. `write_nfsd_exports()` copied the `/proc/mounts` token directly into `/etc/exports`. Procfs escapes whitespace and backslashes, but leaves exports-file syntax characters such as `#`, parentheses and quotes untouched; Linux `exports(5)` specifies backslash plus three octal digits for spaces and unusual pathname characters.
- Added `storage_nfs_export_format_mountpoint()`: decode the four supported procfs escapes, require a normalized non-dot path below `/media/`, and re-encode every non-path-safe byte using three octal digits. Invalid escapes, dot/empty components, non-media paths and undersized outputs fail closed.
- `write_nfsd_exports()` now stages the formatted path and aborts the complete export publication on invalid mountpoint input; no partial/ambiguous exports file is published. Added GNU89 policy regression for #, parentheses, semicolon, quote, backslash, whitespace/control escapes, malformed octal, path-boundary/dot segments and output truncation, plus an exact source contract rejecting raw `mpname` output.
- Exact-parent Actions on `cec864816bd76cb585ad1d857d4c164726c9f861`: GFWList regression #53325053800 PASS; AI handoff #53325054387 PASS; Process inventory #53325053848 PASS; Process fail-closed #53325053875 PASS; XY-C1 #53325053852 PASS including Build, TRX validation and artifact upload. This is parent evidence only. Exact-head Actions for this source change are pending. Hardware L4 NOT VERIFIED.


## 2027-01-02 — Remove the unavailable BusyBox mktemp dependency from GFWList downloads

- Parent main: `189f12ce472bc2a1bda49f78fd17cf7075bf5e5b`. The target BusyBox configuration at `trunk/configs/boards/busybox.config` explicitly disables `CONFIG_MKTEMP`, but the GFWList downloader invoked `mktemp`; the host-only regression had missed this target-runtime incompatibility.
- Replaced temporary-file creation with a private same-directory staging directory allocated by atomic `mkdir` retries under `umask 077`. Curl writes inside it; only a nonempty successful HTTPS response is renamed over the destination. Exit/signal traps remove staging state, failed/empty transfers retain the last-good file, and a destination symlink is replaced rather than followed.
- Extended the regression to assert the disabled target applet, put a failing `mktemp` stub in PATH during helper execution, cover interrupted/partial transfer and empty response, verify staging cleanup, and protect a symlink target. The GFWList workflow now watches the BusyBox config because its regression reads it.
- Isolated scratch mirror validation PASS: `sh -n` for updater/helper/test and `sh trunk/user/shadowsocks/tests/gfwlist_download.sh`; not a full repository checkout or firmware build. Exact-head Actions for THIS COMMIT are pending. Hardware L4 NOT VERIFIED.


## 2027-01-02 — Harden Shadowsocks DLink subscription fetch and DBus update path

- Parent main: `a8e81c9ab6e9e5a8efad59da5e31455ce32a00dd`. The subscription URL was interpolated into an `io.popen("curl ...")` command; quote/command-substitution metacharacters could execute shell code. Curl HTTP errors and process failures were ignored, and a failed feed could be absent from the DBus diff, deleting existing nodes.
- Added a Lua downloader with HTTP(S)-only URL validation, POSIX shell quoting, curl transfer/redirect protocol restrictions and HTTP failure handling. The parser now checks curl's close status, quotes subscription-derived logger/DBus values, aborts all DBus diff/update on any feed failure, and fixes stale-node removal to use the actual DBus key.
- Added a Lua 5.1 mock-curl regression and dedicated Actions workflow for injection payloads, legacy HTTP compatibility, invalid URL rejection, curl failure and failure-before-diff behavior.
- Local environment has no Lua interpreter; only local `sh -n` and static source checks can be claimed. Exact-SHA Actions pending. No firmware C changes; L3 not applicable; hardware L4 NOT VERIFIED.


## 2027-01-02 — Harden Shadowsocks GFWList download transport and publication

- Parent main: `c1f4e569928a8847475a99ce3d42d3f76479140c`. Audit found the GFWList updater passed its NVRAM URL unquoted to curl, without HTTPS-only enforcement or HTTP failure handling; redirects were not restricted and the fixed /tmp output was written directly.
- Added a shared HTTPS downloader that rejects HTTP/FTP/whitespace URLs, pins both curl transfer and redirect protocols to HTTPS, uses `-f`, downloads to a private same-directory temporary file, and atomically publishes only nonempty results. Failed transfers retain the previous output and clean the temporary file.
- Updated the GFWList updater to quote its URL, use the helper, and stop before Lua on download failure. Added a focused shell regression and GitHub Actions workflow.
- Isolated scratch regression PASS: `sh -n` on helper/updater/test and `sh tests/gfwlist_download.sh`; this is not a full firmware build. Exact-SHA Actions pending. No firmware C change; L3 not applicable; hardware L4 NOT VERIFIED.


## 2027-01-02 — Enforce HTTPS for CHNRoute updates

- Parent main: `c3ebd66747e0740a45eda186e839901a8efe0c64`. Audit found the APNIC feed downloaded over HTTP in both the CHNRoute package Makefile and runtime updater; custom NVRAM URLs were passed to curl without scheme validation or HTTPS protocol pinning.
- Updated the build and runtime defaults to APNIC's published HTTPS path. The shared runtime helper now rejects non-HTTPS/whitespace URLs and constrains curl to HTTPS; build-time wget refuses insecure redirect protocols. Regression coverage verifies policy on both branches and rejects HTTP/FTP/custom whitespace.
- Isolated mock-curl CHNRoute regression PASS; `sh -n` for helper/updater and `bash -n` for the regression PASS. Exact-SHA Actions pending. No firmware C change; L3 not applicable; hardware L4 NOT VERIFIED.



## 2027-01-02 — Require an end-of-session accuracy checkpoint in the handoff

- Parent main: `1786494b53bfc8c5c5e6e07dcf68f25ea5be4b4f`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`. The log rotation is already complete in `docs/dev-log/2027/01/part-103.md` (100 complete chronological records; index at `docs/dev-log/INDEX.md`), leaving 21 dated records in the root before this entry.
- Exact-SHA AI handoff run #53321963597 failed because `SESSION_HANDOFF.md` did not require an explicit end-of-session accuracy checkpoint. Added a mandatory live-state checklist covering main/backup refs, reachable commit SHA, exact-SHA Actions, host-vs-L3 evidence, hardware L4 status, and final handoff/roadmap consistency.
- Relevant workflow state at parent SHA: AI handoff documentation contract #53322178742: SUCCESS
- Documentation-only correction; no firmware source, local test run, L3 build, or hardware L4 claim.


## 2027-01-02 — Invoke Transmission archive helper through sh and serialize build prerequisites

- Parent main: `eb791f030914524add740ca5c94b20aa99f64854`. Exact Transmission run #53321108507 exposed a mode mismatch: Git stored `download_source.sh` as 100644, while Makefile and its mock regression attempted direct execution and failed with `Permission denied`. The subsequent `eb791f0` commit changes the helper to mode 100755; this slice also invokes it explicitly through POSIX `sh` to remove mode dependence.
- Make prerequisites are chained download → extraction → configuration, preventing parallel `make -j` from extracting before the archive is ready; TLS and Python source contracts pin the dependency edges.
- Isolated mock-wget source-download regression PASS; isolated `make -n -j8 all` confirms download/extract/configure/build order. Exact-SHA Actions pending. The oldest 100 of 120 root-log records are rotated verbatim to `docs/dev-log/2027/01/part-103.md`; newest 20 retained before this entry.
- Firmware L3 is not applicable to this build-script fix; hardware L4 NOT VERIFIED. Result: THIS COMMIT.


# 2027-01-02 — Enforce TLS verification for package source downloads

- A top-level `trunk/user` Makefile audit found 17 packages disabling HTTPS certificate validation with `wget --no-check-certificate`. Removed only that bypass flag; retained each source URL and existing wget retry/timeout behavior.
- Added a standard-library checker, unit tests, and a focused GitHub Actions workflow. The checker audits every direct package Makefile for wget `--no-check-certificate`, `--insecure`, and curl `-k`.
- Exact-SHA checks pending. No firmware C source changed; no local repository checkout/build is claimed; physical-router L4 is NOT VERIFIED.

# 2027-01-02 — Pin non-empty Transmission tar validation in tests

- Parent main `8233fa85ca7a5920e5454f9bed3df8740f9a9596` added a full tar member-list temporary file and rejects zero-byte listings. The exact Transmission run #53320854703 then failed only because `tls_verification.sh` still expected the prior `tar -tJf "$temporary_archive"` command.
- Updated the TLS source contract to require a checked full listing and nonempty listing file. Extended `source_download.sh` with a structurally valid zero-member tar.xz fixture, expected rejection/preservation of the previous destination, and cleanup assertions for both `.download.*` and `.listing.*` files.
- The preceding AI handoff run #53320599675 failed because `REFACTOR_ROADMAP.md` was 131800 UTF-8 bytes against a 131072-byte cap. Condensed three already-closed entries while retaining product SHAs and firmware artifact IDs.
- Exact-SHA Actions are the validation gate; no local repo checkout or test execution is claimed. L3 is not applicable to this script/test-only change; hardware L4 remains NOT VERIFIED.


# 2027-01-02 — Make Transmission source downloads atomic and archive-validated

- Parent main: `c62c3844ae635654261ec7146d3cc44763f52a43`. The new Makefile change that restored certificate-verified HTTPS wget still wrote directly to the final `.tar.xz` and skipped any existing file. A partial or non-tar cache could therefore poison later builds.
- Added `download_source.sh`: HTTPS-only, rejects symlink/non-regular targets, reuses only archives passing `xz -t` and `tar -tJf`, downloads to a same-directory `mktemp` path, validates before atomic rename, and cleans every failed staging file.
- Added mock-wget regression for valid cache reuse, partial failure, valid-xz/non-tar response, prior-target preservation, verified retry, symlink victim protection, cleanup, and HTTP rejection. Updated the existing TLS source contract and workflow push/PR filters, syntax checks, and test steps.
- Static review completed. No local repo checkout was available, so the shell tests are not claimed locally; exact-SHA Actions must provide L2. Firmware L3 and hardware L4 are not claimed by this build-helper change.


## 2027-01-02 — Reconcile exact-SHA validation and session handoff

- Handoff base main: `1981ea83c2276a47f248936375a384f3eed22085`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- SoftEther atomic downloader: initial CI found a test harness bug (`mktemp` made a regular file); `0161fdc0f66aaaab4e68fba956b3a8d9e83d3574` switched to `mktemp -d`. Exact SoftEther #53318840043 and Process inventory #53318840045 passed.
- DHCPv6 callback ABA fence: GNU89 ASan/UBSan regression passed; exact product SHA `cbc2fd59dbef15b3595f1231e04467f88b2e82e8` had XY-C1 #53237712187 and both DBDC builds #53237712150 complete Build/TRX/artifact success. Integrated WAN DHCP callback #53309154093 passed on descendant `46bdee05e6b64f65b42005471664fee36ae48bea`.
- PPP IPv6 stale-down owner guard: product SHA `f9da8042885201c7ac0f9e165aefd1c2538a3312`; WAN DHCP callback #53309154093 and route status #53309572790 passed on descendants; f9da DBDC #53307893686 passed both board builds/TRX/artifacts. Its XY #53307893597 failed before Build due to a stale checker; aa20c3 XY #53309572845 was host-only. Latest main XY #53319607738 was pending at last poll.
- RT3352 scheduled wake fallback `ef08f6f27d1afdf682ac4d87405fdb0491072e71`: XY #53302076143 and DBDC #53302075994 completed Build/TRX/artifact; roadmap L3 closed. Guest dual-port disable cleanup L3 is also closed on `3805c1c801693a80c51aedcbac8ee31b2857108f`.
- APCLI selector migration and FRP snapshot audit remain complete. Physical hardware L4 remains NOT VERIFIED.


# 2027-01-02 会话记录

## 2027-01-02 — Repair stale WISP / STA-auto selector source contracts

- The production selectors in `bcb2f4a1949befa25e19a50be511e5bff764a517` now use `wireless_apcli_snapshot_binary_flag()` under their existing NVRAM transaction. Exact push runs exposed stale consumers in `check_guest_lan_isolation_status.py`, `check_modem_wan_start_status.py`, and `check_wireless_wisp_identity.py`; the C/policy regressions preceding those assertions passed.
- Updated each source contract to require the strict binary helper for WISP and STA-auto, and explicitly pin the active WISP reader to the same strict helper. Product C source is unchanged in this checker-only follow-up; exact Actions for its new SHA are the validation gate.
- On `bcb2f4a1949befa25e19a50be511e5bff764a517`, DBDC #53314560783 passed both board builds, RC/TRX verification and artifact upload. XY-C1 #53314560932 stopped at the stale source assertion before firmware build/TRX/artifact; XY-C1 L3 is not established. Physical L4 remains NOT VERIFIED.
- Next: verify all exact-head push checks for the checker repair, then continue AP-client/WISP consumer audit without redoing the completed FRP snapshot audit.


# 2027-01-02 — Make SoftEther source downloads atomic and self-validating

- Parent main: `db392c9b41a3b8e0c41df5449aab1cf4741b9c90`. The old Makefile downloader wrote wget output directly to final `SRC_NAME.tar.gz` and skipped downloads whenever any file existed. An interrupted transfer could leave a truncated cache entry that all later builds skipped.
- Added `download_source.sh`: require HTTPS, reject symlink/non-regular destinations, reuse only files passing `gzip -t` and `tar -tzf`, download to a same-directory private mktemp path, validate before atomic rename, and remove temporary data on failure.
- Added mock-wget regression for valid cache reuse, partial-transfer failure, malformed successful response, prior-target preservation, verified retry, symlink victim protection, cleanup, and HTTP URL rejection. Updated Makefile, staging source contract, workflow path filters/commands.
- No local checkout/build environment was available. Host regression and exact-source CI must establish L2; no firmware L3 or hardware L4 claim.



- main 起点/接力点：`8f2fbe11d5654a16a37a1510ee045fcbd08fe0e5`；备份分支：`72f4f157a084f8184b9597ca5bf334b8080e5807`。
- FRP：`a3891aabbde6ff109cb306c1af8a4e4cc7c6f301` 调整 watchdog cron 只读预检先于 config prepare 发布；回归测试覆盖 cron 失败不发布配置、prepare 失败不 teardown、成功路径顺序。
- Wireless: `5a93b2b9ef6858b78637e79cd9271a3c1066b29b` 修正 checker 的 compact 字符串匹配（空白压缩会作用于字符串字面量）；更早提交包括 schedule 读取错误分类和 guest schedule 七字段快照读取。
- WAN6：修复/迁移多个 callback-aware teardown source contract，避免旧的 public down helper 边界造成误报。
- 当前精确 main SHA 的关联 Actions：
  - Wireless radio state regression: completed/success (53313107301, undefined)
  - XY-C1 Firmware Validation: completed/success (53313107332, undefined)
- 后续第一项：审计 FRP 配置读路径的跨字段快照原子性，补可复现回归测试后再改代码。

---

## 2027-01-02 — Repair embedded AP-client selector workflow assertions

- Parent main: `2d735b4655385a1bd59e9e792c48e86874d74d1b`. The three standalone checkers had been aligned, but the large `wireless-radio-state.yml` still carried two older inline contracts expecting generic integer reads for WISP/STA-auto.
- Exact parent-SHA Wireless radio run #53316845767 completed the C/policy, EEPROM/LED, Ralink config, bridge and guest-LAN checks successfully, then failed in the embedded AP-client snapshot source contract. Updated startup and reconnect assertions to require the transaction-scoped binary reader and reject the old integer calls. Production C and standalone checker files are unchanged.
- Exact #53316845778 AI handoff passed; several MiniUPnP runs passed. Process lifecycle #53316845840, USB modem #53316845726, XY-C1 #53316845895 and Wireless restart marker #53316845748 were still running at last check. New exact-SHA Actions remain required.
- L1 static source-contract review is performed before this commit. No local checkout/toolchain was available, so no local workflow script execution or target build is claimed. Hardware L4 remains NOT VERIFIED.

# 2027-01-02 — Enforce binary parsing for AP-client WISP and auto-connect selectors

- Audited FRPC/FRPS configuration loading: `frp.sh` reads `frpc_enable`, `frps_enable`, and `http_username` via one `nvram get_snapshot_checked`; standalone `frp_script.sh` reads its role flags via one snapshot. The NVRAM CLI snapshot holds one transaction/lock generation, and existing FRP tests/checker cover the no-per-field-read contract. No FRP source defect was found; FRP lifecycle run `#53311021772` passed on `a3891aabbde6ff109cb306c1af8a4e4cc7c6f301`.
- Continued the strict-selector audit: WebUI fields `wl_sta_wisp`/`rt_sta_wisp` are 0/1 LAN-bridge/WAN-WISP dropdowns; `wl_sta_auto`/`rt_sta_auto` are 0/1 checkboxes. Five AP-client snapshot consumers still parsed these as arbitrary integers. They now use the existing transaction-scoped `wireless_apcli_snapshot_binary_flag()`: reconnect STA-auto, restart-start WISP/STA-auto, AP-client startup WISP/STA-auto, WISP configured identity, and active WISP identity. Mode selectors remain on the generic multi-valued parser.
- Added standalone and workflow source contracts requiring strict reads and forbidding generic integer reads at all five call sites. The existing binary-parser regression already covers absent/empty defaults, valid 0/1, and corrupt `-1`, `2`, `256`, and integer extremes. Pre-commit source matrix: PASS; compiler/Actions are pending for the new SHA.


- Exact Wireless run #53312960158 on a5e2c06d22ac40e8041f10207f8b5de78ec4032f progressed through the compiled radio-policy, EEPROM/LED, Ralink config, bridge, and guest isolation checks (all PASS), then failed at embedded source-checker line 645. A second, older assertion still required wireless_apcli_snapshot_int() inside wireless_radio_schedule_state_status_internal(); changed it to require the strict binary helper. Other integer snapshot assertions in the same block are for mode/apply/count, not radio selectors, and remain untouched.
- The earlier helper-shadowing TypeError is resolved: function_body() ran and all source checks up to line 645 passed. The exact new wireless run must be checked after this update.
- XY-C1 #53312960216 is still active at checkout, Build/TRX/artifact pending.


- Exact wireless run `#53312755298` on `5c9a1f11f0f9f050fe3bdcb7025d55ede22fd49c` passed its earlier radio/guest schedule snapshot step and all preceding policy regressions, then failed in step 8 at the newly added strict-snapshot source assertion with `TypeError: 'str' object is not callable`. The embedded checker had previously assigned a local string named `body`, shadowing its convenience function `body()`.
- Changed only the new strict-snapshot assertions to call the unshadowed `function_body()` helper, including the four-consumer loop. The watchdog exact run `#53312755231` passed after its stale parser assertion was corrected. XY-C1 `#53312755299` remains in progress; Build/TRX/artifact are still pending.


- Exact wireless workflow `#53312544713` on `5288528795821aefecded5755f615690acdff28f` failed at step 5, embedded assertion line 95: the combined `wireless_watchdog_schedule_snapshot_status()` contract still expected generic `wireless_apcli_snapshot_int()` for its `radio_key`. The separate radio-schedule assertion already expected the strict reader. Updated the combined watchdog assertion too.
- Exact watchdog workflow `#53312544671` failed at step 14 after all preceding scheduler/NTP tests printed PASS. `scripts/check_watchdog_ntp_lifecycle.py` also had a stale assertion at line 564 requiring the generic parser. It now expects `wireless_apcli_snapshot_binary_flag()`.
- These are checker-only mismatches from the f1 strict-reader production change; no runtime test failure was observed in these steps. XY-C1 `#53312544513` remained in progress at dependency installation; Build/TRX/artifact still pending.


- Exact wireless run `#53312289174` on `f1c70d74bafc0099c7d52a8fe34c02da18b1e558` failed at step 5 because the schedule source assertion still searched for `wireless_apcli_snapshot_int()` on `radio_key`. Exact watchdog run `#53312289021` failed at step 13 on the same stale marker. The production readers now deliberately use `wireless_apcli_snapshot_binary_flag()`; both workflow contracts are updated to require it.
- These are source-checker mismatches caused by the new strict consumer; no runtime regression was reported by these steps. The standalone wireless checker and the inline strict-radio contract already pin all four transactional consumers.
- XY-C1 run `#53312289062` was still at the ccache setup stage; DBDC run `#53312289326` was building both boards. Exact TRX and artifact verification are pending.


- A continued scan found four remaining `rt_radio_x`/`wl_radio_x` consumers still passing those keys through the general `wireless_apcli_snapshot_int()` parser: restart-start radio target, active WISP band resolution, radio schedule status, and the combined watchdog radio/guest snapshot. This bypassed the strict helper already added for direct MLME/manual reads.
- Added `wireless_apcli_snapshot_binary_flag()`, retaining the existing transaction and checked-value copy while using the strict binary parser. Migrated all four radio-key reads; mode, WISP, STA-auto and guest schedule integers retain their existing parsing semantics.
- Extended both the standalone source checker and the workflow's inline contract to require the strict snapshot helper and reject the old generic radio-key call pattern. Existing binary-parser unit tests cover corrupt values and preserve the generic guest/schedule compatibility test. Pre-commit source matrix PASS; exact-SHA wireless and firmware checks pending.
- iNIC checker follow-up `77dbdfd019d2c384344160c8692eb191909c30fb` passed run `#53311862939`. The wireless source-checker repair `d70df9c00ede979967e1bc4a85c4c301d4c62dc1` had its workflow queued at last check.


- Wireless radio run `#53311728519` on `1ed7ac123921a338afc3da3ba72c87a4fa4cefe9` failed in step 8, `Compile and verify radio state publication gates`. The GNU89 wireless policy regression itself printed PASS; the later embedded source checker raised `ValueError: substring not found` because it still searched for `wireless_radio_nvram_flag_status()` in the now-strict `manual_change_radio_status()` path.
- Updated the embedded contracts for manual preflight, manual failed-write readback, MLME state reader, radio-enable reader, and iNIC MII reader to expect the strict binary helper. The generic guest-schedule and notification-policy compatibility assertions remain on the legacy helper.
- The prior `04b45ca` wireless run failed on the same stale source matcher. This workflow-only repair triggers a fresh exact-SHA wireless run; production code is unchanged.


- Exact iNIC signal workflow `#53311639326` on `04b45ca6c84e1ab8244791856f94e524daaab2e2` failed its final source-contract step. Inspection found the stale assertion in `scripts/check_inicd_signals.py` still required `check_inic_mii_rebooted()` to call the legacy truthiness parser. That consumer now intentionally uses the strict binary parser; the checker is updated accordingly. The separate guest-schedule assertion continues to require the legacy parser, preserving its compatibility contract.
- No production source change in this follow-up. The exact wireless-radio, DBDC and XY-C1 builds for `04b45ca` were still pending/in progress when last queried; this new head must be checked for the iNIC and wireless reruns.


- Reviewed the newly queued wireless Actions for `04b45ca6c84e1ab8244791856f94e524daaab2e2` before relying on them and found a mistake in the added Python contract: it rejected the exact generic `"2" => enabled` assertion that must remain for guest/schedule compatibility. Replaced that contradictory negative check with an explicit compacted assertion of the existing legacy test, while keeping strict 0/1 behavior confined to the new binary helper and internal radio-state call sites.
- No production source changed in this follow-up. The `04b45ca` wireless-radio, DBDC and XY-C1 runs were queued/in progress when this was corrected; the new SHA's exact Actions must be checked.


- The shared `wireless_radio_nvram_flag_status()` intentionally retains historical truthiness for guest/schedule flags (its existing regression explicitly accepts `"2"` as enabled). However, `rt_radio_x`, `wl_radio_x`, and the internally-published `mlme_radio_rt`/band state are WebUI/internal binary selectors. These call sites previously interpreted any nonzero integer as radio-on, allowing corrupt persisted state to suppress a required transition or trigger iNIC recovery.
- Added `wireless_radio_nvram_binary_flag_status()` on top of the same checked parser, preserving missing/empty defaults and backend/malformed errors while rejecting values outside 0/1. Applied it only to MLME state reads, iNIC MII health checking, manual radio-state reads, and failed-write readback. Guest/schedule consumers remain on the legacy parser.
- Added boundary regressions for `-1`, `2`, `256`, `INT_MIN`, and `INT_MAX`, including missing/empty, valid 0/1, malformed input, and backend error behavior; the source checker pins all four production consumers and both manual-read paths. Pre-commit structural assertions: pending Actions.
- Previous exact results: LAN bridge `#53310958918`, WAN route `#53310958803`, WAN DHCP `#53310958687`, wireless radio `#53310958659`, and the LAN follow-up `#53310766985` passed on their recorded SHAs. XY-C1 `#53310959138` and DBDC `#53310958949` were still in progress when last checked; do not claim TRX/artifact completion from them.


- `full_restart_lan()` read `lan_stp` using the generic integer parser and later treated every nonzero value as enabled when restoring bridge STP. The WebUI selector exposes only `0`/`1`; corrupt values such as `2` or `-1` were silently accepted. The restart now validates the parsed value with the shared strict boolean policy and aborts preflight on an invalid selector, just as it does on a read failure. Missing values still retain the existing zero default.
- Extended `check_lan_restart_dhcp_stop_recovery.py` to pin read → parse → strict validation → failure gate, using the existing GNU89 boundary regression for the shared boolean policy. Exact-SHA LAN bridge and XY-C1 Actions remain to be inspected.


- Exact LAN bridge run `#53310531530` on `41f7f13af73f4fd34933e037853ab18875e40a65`: the GNU89 bridge/VLAN policy binary compiled with ASan/UBSan and printed PASS, but the source checker then failed with `NameError: compact is not defined`. The checker used a helper that does not exist in this script; replaced it with explicit whitespace normalization. The C policy regression itself passed.
- Follow-up review found another unsafe consumer of persisted radio state: `rc_bridge_init_inic_isolation_reset_required()` treated any nonzero `mlme_radio_rt` as radio-on and could clear iNIC switch isolation. It now requires strict `0`/`1` after a successful checked read; absent/down iNIC still bypasses the read, and read failures retain precedence. Added invalid `-1`, `2`, `256`, `INT_MIN`, and `INT_MAX` regressions.
- Pre-commit source-order assertions PASS. The previous `41f7f13` LAN run is FAIL due solely to the checker NameError; its compiled C policy regression PASS. Exact-SHA Actions and XY-C1 build/TRX for this production follow-up remain pending.


- Production fix: `rc_bridge_wireless_state_read()` consumed `rt_radio_x` and `wl_radio_x` through a full-integer parser but treated every nonzero value as enabled. The WebUI exposes only literal `0`/`1`; corrupt values such as `-1`, `2` or integer extremes could otherwise enter radio startup as enabled. Both bands now pass the shared strict boolean validator before their `mode_x` reads. Invalid state returns `EINVAL`, still closes the NVRAM transaction, and clears the whole snapshot before any bridge/switch side effects. Missing/empty values retain the existing disabled default.
- Added GNU89 policy regressions for both bands and the single-band MII path, including early-stop read counts, transaction close, cleared outputs and first-error precedence over a close error. `check_bridge_init_waits.py` pins the selector-validation order. Pre-commit source assertions: PASS; runtime/ASan/UBSan and exact-SHA Actions are pending.
- This production policy header is included in both LAN bridge regression and XY-C1 firmware input filters. Inspect the new commit's LAN bridge run and XY-C1 Build/TRX/artifact; do not reuse the workflow-only host pass on `aa20c3d` as a production build. Physical router L4 remains NOT VERIFIED.


- Exact run `#53309349578` for commit `e7ade2ba1ee87f049d977ea9a6efaa19e63af4c7` failed in the WAN route-operation source-contract job at the legacy extractor `body(wan6, "int wan6_down(...)")`. Its earlier route/bridge policy and compiled regressions passed; the failure is a stale source boundary introduced by the callback-aware core refactor.
- Updated this workflow to inspect `wan6_down_internal()`, assert PPP callback saved-owner read/match/stale return precede the global DHCPv6 stop, and assert the separate generic administrative snapshot follows that stop. The existing identity/read-failure and teardown ordering checks continue against the captured admin snapshot.
- This is workflow-only. Verify the exact head's route-status and XY-C1 runs; do not count the failed prior SHA as validation.

# 2027-01-02 — Separate callback-owner and administrative teardown contracts

- Parallel main commits `ca6969bc1231a93476a8fa4ff2a503bbdf5bab7c` and `69f8952ae4ff81e9502f916ae7654a007aefc6fe` independently advanced the WAN-DHCP/HTTPD workflow checks. Completed remaining stale assertions: WAN-DHCP now distinguishes the callback preflight snapshot from the generic administrative post-stop snapshot, parses the internal teardown in its second check, and retains the public wrapper presence check; HTTPD's second embedded PPP-down tuple now expects `wan6_down_for_ppp_callback()`.
- The contract asserts saved-owner comparison and stale return before the one global DHCPv6 stop; only matching callbacks proceed. Generic administrative shutdown still stops the client before reading teardown configuration.
- These are workflow-only changes. Exact-SHA Actions on the new head must still be inspected; previous failures were stale source contracts, not production C unit-test failures.

# 2027-01-02 — Update PPP IPv6-down caller contract for owner-aware teardown

- The exact-SHA IPv6 checked-read run `#53308053208` on `32457b6dd0648dfc11d2375428587d4fc0d14e31` passed all ten compiled sanitizer regressions and the PPPoE-MWAN integration tests; its final Python source contract failed only on the legacy assertion that `ipv6down_main()` call `wan6_down(ppp_ifname, unit)`. The production callback now correctly calls `wan6_down_for_ppp_callback()`; updated the assertion to pin that owner-aware wrapper.
- On the subsequent head, DHCPv6 IA and WAN DHCP runs also exposed stale source-boundary checks from the internal refactor. Those were independently aligned to `wan6_down_internal()` in checker follow-up commits `003adb7e3afaf74c3165dda7315b3f9f4e210295` and `bc3765a910c59dfcce995b6a716183217dfc4e4d`; recheck their new exact-SHA runs.
- HTTPD security workflow's DNSMasq inline source contract failed later in its step (all prior steps passed); it is an independent checker failure and is not being attributed to the WAN teardown fix. Root-cause it separately.
- No production source changed in this commit. Exact-SHA Actions are pending on the next main SHA.

# 2027-01-02 — Keep IPv6 teardown source checks aligned with callback-aware core

- Corrected the legacy teardown checker to inspect `wan6_down_internal()` after the refactor and to anchor the administrative stop-before-snapshot assertion to the generic path after `stop_dhcp6c()`. This preserves the old generic teardown contract while separately checking the callback-specific pre-stop owner gate.
- No production source changed in this follow-up. Exact-source IPv6 workflow #53307898010 was queued when this checker adjustment was prepared; check the replacement commit's own run rather than infer a result from the prior SHA.

# 2027-01-02 — Fence PPP IPv6-down callbacks by saved DHCPv6 owner

- Caller audit ruled out a separate logical WAN-unit mismatch: `ppp_wan_unit()` deliberately maps PPPoE-MWAN link names `wan0..wan254` to logical WAN unit 0. It did uncover a link-owner mismatch: each PPP callback carries its own `IFNAME`, while all links share one global DHCPv6 client and one saved `wan0_ifname6`. `ipv6up_main()` may move the shared client to a newer PPP link; a later peer-link `ipv6down_main()` previously stopped that global client and tore down the saved newer owner without checking callback identity.
- Added `wan6_down_for_ppp_callback()`: it reads the coherent saved-owner/service snapshot first, ignores a stale callback whose PPP interface does not match the saved owner, and only then stops DHCPv6 and performs teardown. Generic WAN administrative teardown keeps its prior stop-before-snapshot behavior. Added GNU89 owner-match regressions and exact source-order/caller assertions. Exact-SHA CI pending; do not count earlier SHA workflows.
- Production source parent: `09603a0792ec019f25f007b0f2d211cd60173e57`.

# 2027-01-02 — Correct watchdog scheduler source contract after guest-cache fix

- Exact SHA `07a402b03c13fe79eab1c5b406df7a0cd591b21e`: watchdog policy C regression passed, but `watchdog-signal-stability` failed in the source-contract step because an older assertion still required the pre-fix `if (!enabled) return;` implementation. The failure was isolated to this stale workflow assertion; earlier compile and policy-test steps passed.
- Updated the contract to require the new disabled-band branch and its guest-cache reset policy call. No production source changes in this checkpoint. Exact SHA Actions must be rechecked; the failed run belongs to the prior SHA and does not validate this correction.

# 2027-01-02 — Invalidate stale guest cache when a wireless band is disabled

- Production fix (THIS COMMIT): `watchdog_wireless_band_timecheck()` previously returned on `!enabled` before clearing the guest cache. When a radio-off request had been accepted while guest-ON was cached, disabling the band left stale guest state behind and could suppress the next guest-ON transition after re-enable. Disabled/off bands now invalidate the guest cache and its previous error state.
- Added a focused policy regression and an integration source contract requiring the disabled-band cache reset before the scheduler returns. Local GNU89 `-Wall -Wextra -Werror` ASan/UBSan policy harness: PASS. Full watchdog policy suite and source contract must be checked on the exact push SHA.
- Parent main before this change: `ab36312cfc3a72bd330966936e05254ea08b4c25`; this complete tree/commit is the source milestone (resolve THIS COMMIT to main HEAD on recovery).

# 2027-01-02 — Fix RT3352 scheduled radio wake when all VIFs are down

- Production commit `ef08f6f27d1afdf682ac4d87405fdb0491072e71`: `mlme_radio_rt_apply()` now uses `find_wlan_if_for_radio_control(0)` rather than the UP-only selector in the RT3352 MII build. This preserves the first registered DOWN VIF as a valid control endpoint after scheduled-off restart, while still preferring an UP VIF and failing closed if all candidates are absent.
- Added a semantic source assertion to `scripts/check_wireless_radio_control_error.py`. Existing GNU89 `wlan_ifname_lookup_policy.c` tests cover the registered-DOWN fallback and fail-closed no-interface cases; the caller contract connects that policy to the RT production path.
- Initial exact Wireless radio-state #53302076113 failed only because its embedded assertion still expected the old RT3352 preprocessor branch. Follow-up `f47168b2fb8b001ecad9e977aadfc8ebb8f9f25b` updates the assertion to require the shared radio-control selector; exact Wireless radio-state #53302184331 PASS.
- Exact product-source SHA `ef08f6f27d1afdf682ac4d87405fdb0491072e71`: NVRAM audit #53302076026, Process lifecycle #53302076081 and the associated AP/router, iNIC, 802.1X, process inventory, USB modem, wireless marker, HTTPD and watchdog regressions PASS. XY-C1 #53302076143 and DBDC #53302075994 were still IN_PROGRESS at the last poll (XY-C1 Build and both DBDC cross-builds active; TRX/artifacts pending). Firmware L3 is not yet claimed; router hardware L4 NOT VERIFIED. AI handoff run #53302844233 initially failed because REFACTOR_ROADMAP.md was 175 bytes above its 131072-byte cap; the new top entry has been compacted in this follow-up. Exact documentation validation is pending.

# 2027-01-02 — Close BusyBox killall firmware L3 validation

- Production SHA 3805c1c801693a80c51aedcbac8ee31b2857108f fixes killall procfs completeness: the scanner's own name match no longer substitutes for an independent non-init inventory witness. Exact BusyBox procps regression #53298854351 PASS.
- XY-C1 #53298854452 PASS on that exact SHA: Build, TRX verification and artifact upload; artifact #18466900939 (13,105,221 bytes).
- Wireless DBDC #53298854264 PASS on the same SHA: JCG-836PRO and JCG-Q10Pro each passed cross-build, DBDC RC/TRX verification and artifact upload. Artifacts #18466203733 (21,694,404 bytes) and #18465869124 (18,560,872 bytes).
- This closes the combined firmware L3 gate for the BusyBox change and the production source tree. Router hardware L4 remains NOT VERIFIED.

# 2027-01-02 — Keep FRP crontab preflight failure diagnostics in its regression

- Parent `b22d20a700f20eb6d440f1d2c950fa09fe77ea69`; commit `e058f754aa038a63266d466ab553a9d54e6e8962`.
- The FRP crontab test now captures logger output and prints it with the failing status if a valid watchdog preflight regresses. This does not change production behavior.
- Exact FRP asynchronous startup regression #53300065533 PASS on this SHA; process lifecycle inventory upload #53300065554 PASS.

# 2027-01-02 — Cover FRP server-only and fully disabled selector snapshots

- Parent `b0364b083710d6f2910611e5de99abfea1e95b85`; commit `b22d20a700f20eb6d440f1d2c950fa09fe77ea69`.
- Added boot tests for `frpc_enable=0, frps_enable=1` (FRP must still dispatch) and `0:0` (FRP must not dispatch). DDNSTO remains independently launchable in both cases.
- Exact process inventory/lifecycle regression #53299824874 PASS; process inventory artifact #53299824843 PASS.

# 2027-01-02 — Fix FRP crontab same-filesystem device validation

- Parent `f3d32340d68dd7facd0b5b8680b4f49dc790c171`; commit `72faac6add9ce216736444cdf26b891d8608e6a1`.
- The joined device comparison used a shell pattern containing `*:* `, which matched every colon-separated pair and rejected valid atomic crontab updates. Validate each device string as a non-empty decimal integer independently, then compare the two values for same-filesystem placement. The source checker now enforces both validations.
- The pre-fix exact FRP run #53298693335 failed at the valid-crontab preflight. Post-fix exact run #53298730579 PASS; process inventory #53298730737 PASS. The later exact e058 FRP run #53300065533 also PASS.

# 2027-01-02 — Make the FRP autostart fixture honor atomic enable snapshots

- Parent `3805c1c801693a80c51aedcbac8ee31b2857108f`; commit `9bbabcd582a36f7e1567d1f0e9792ea6316d5a5e`.
- Process-lifecycle run #53298854592 had failed because the shell NVRAM stub only supported `get_checked`, while the production launcher correctly uses `get_snapshot_checked -- frpc_enable frps_enable`. Updated the stub to return the same Base64 framing for all four selector combinations and to fail atomically when either selector read fails. Added an explicit `frps_enable`-read failure assertion.
- Exact run #53299248493 then reached the fixture test and exposed a second stale expectation for the old single-key log wording; corrected in the subsequent commit `49a5620d2c5542d9ea2e5a783ef86dc0395d56dc`.

# 2027-01-02 — Match the FRP test to the atomic-snapshot failure diagnostic

- Parent `9bbabcd582a36f7e1567d1f0e9792ea6316d5a5e`; commit `49a5620d2c5542d9ea2e5a783ef86dc0395d56dc`.
- Updated the FRP error test to expect the actual `FRP enable snapshot read failed (status=9)` diagnostic rather than the obsolete individual-key `nvram get_checked` diagnostic. The generic optional-launcher status assertion remains in place.
- Exact process-lifecycle #53299482661 completed PASS on this SHA; HTTPD #53299482697 and process inventory artifact #53299482600 PASS.

# 2027-01-02 — Require an independent procfs witness for BusyBox killall

- Parent main: `72faac6add9ce216736444cdf26b891d8608e6a1`; resulting commit: THIS COMMIT.
- `killall_by_name()` previously allowed its own matched BusyBox task to substitute for an independent non-init PID in the procfs completeness gate. An incomplete procfs mount showing only PID 1 and killall itself could therefore pass the gate and miss other daemons. Inventory completeness now requires a distinct non-init task, excluding the scanner; self-match remains only in the final result policy.
- Added a focused GNU89 policy regression proving that self-match does not establish inventory completeness while preserving the historical self-match success result after a complete scan. Updated the semantic source checker. Added XY-C1 and both-board DBDC production-build path triggers for `kill.c` and its policy header, plus trigger-contract tests.
- Focused local GNU89/`-Werror`/ASan/UBSan policy harness: PASS. Full checked-in host regression and exact-head Actions are required after publication.
- Exact-head BusyBox procps, Process inventory, XY-C1, and both DBDC target build/TRX/artifact runs: PENDING at commit creation. No L3/L4 claim for this SHA until those target gates pass; router hardware L4 NOT VERIFIED.

# 2027-01-02 — Persist failed IAPP restart retry in NVRAM fallback

- Parent: `5f0b4056baa347f4e1e2e67f8efdd3d966c8cd32`; commit: `6c0e6146f0b37f54d00e0fc76a2d5b2b2bf1d952`.
- The IAPP restart retry used only a private queue marker. If the marker could not be written, a later unchanged DHCP renewal could miss the failed ancillary restart. Added a temporary NVRAM fallback key; the retry reader now checks both records and treats errors/malformed values as pending. Both stores are updated independently, preserving the first failure status/errno.
- Added GNU89 policy coverage for fallback read/value semantics, update failures, both stores being attempted, clear behavior and first-error retention; static source contract updated.
- Exact SHA `6c0e...` WAN workflow exposed a stale caller-order assertion; the LAN DHCP policy compile/runtime regression passed before the checker failed. The checker was corrected in the following two commits.

# 2027-01-02 — Persist networkmap refresh retry and share dual-marker policy

- Parent: `6c0e6146f0b37f54d00e0fc76a2d5b2b2bf1d952`; commit: `40653ac05f70d6d32e776fec94e7c3250fe03ace`.
- Networkmap refresh also relied only on private/event markers. Added temporary NVRAM fallback key `lan_networkmap_retry`; the reader checks both marker names and fallback, fails closed on read/parse errors, and the writer attempts private marker plus NVRAM update independently.
- Generalized the dual-store callback and pending-state helpers for both networkmap and IAPP; updated GNU89 policy regressions and semantic source checker.
- Exact #53290827709 failed only because the checker referenced `networkmap_retry_pending` before its function-body assignment. The C regression step passed. Exact-SHA NVRAM audit #53290827649 passed 25/25, process lifecycle #53290827656 passed 162/162, and wireless radio #53290827678 passed 28/28. XY #53290827701 and DBDC #53290827732 remained in progress at last poll with no reported failures.

# 2027-01-02 — Correct LAN DHCP retry checker scope; exact host checks pass

- Parent: `40653ac05f70d6d32e776fec94e7c3250fe03ace`; commit: `3aa335667ff28d73193d2884dfdbd9d13a288812`.
- Removed the premature reference to `networkmap_retry_pending`; retained the equivalent source assertion after the checker assigns that variable from `c_function_body()`. No production C changes.
- Exact-SHA WAN DHCP callback #53290913666 PASS (40/40) and HTTPD #53290913711 PASS (52/52).
- XY-C1 #53290913674 completed SUCCESS in host-only mode, but Build/TRX/artifact were SKIPPED and no artifact was generated. Firmware L3 for the production C SHA `40653ac...` is still pending exact runs #53290827701 (XY-C1) and #53290827732 (DBDC).

# 2027-01-02 — Add legacy p910nd to USB printer group-stop rollback snapshot

- Parent: `57d8d9038304c46b84b92dd17206779db4a05ea4`; commit: `acc7e057134f2878e1f35c69533fc5c1ae688536`.
- `stop_p910nd()` owns legacy argv[0] `p910nd` and current per-port `p9100d`…`p9109d`, but the group-stop rollback snapshot captured only per-port names. A partial group stop could therefore remove the legacy default port-9100 daemon without recording it for compensation.
- Snapshot now checks executable-bound `p910nd` and maps it to the same port-zero rollback bit as `p9100d`. Added GNU89 rollback policy coverage, semantic source assertions and a dedicated Actions workflow.
- Exact run #53289007486 passed source contract and rollback policy test; process inventory #53289007435 passed. Later exact build gate belongs to the subsequent combined product source SHA.

# 2027-01-02 — Include legacy p910nd in port-zero startup preflight

- Parent: `acc7e057134f2878e1f35c69533fc5c1ae688536`; commit: `4750a5cc12a6869896bcd4ee3fa034ea7ca16d6f`.
- The port-zero launcher previously preflighted only current argv[0] `p9100d`, although the group stop path also owns legacy `p910nd`. A legacy daemon could be classified as absent and a duplicate TCP/9100 launch attempted.
- Added an alias-aware process-presence callback: current RUNNING wins; only current ABSENT permits scanning legacy `p910nd`; UNKNOWN/invalid observations fail closed with the original scan errno. Added GNU89 tests for RUNNING/ABSENT/UNKNOWN precedence, invalid states and errno retention, plus semantic source checks and Actions wiring.
- Pre-commit semantic review passed. First exact run #53289260413 failed only because its standalone test compile lacked the shared-header include path; dedicated repair is recorded in `ea1118a...` below. USB modem run #53289260343 exposed the same missing include path, repaired separately.
- Process lifecycle umbrella #53289260359 and inventory #53289260493 passed on this exact product source. XY-C1 #53289260420 (59/66) and DBDC #53289260342 (8/14 per board) were IN_PROGRESS at last poll; no firmware L3 claim.

# 2027-01-02 — Repair shared-header include path in USB printer regression workflow

- Parent: `4750a5cc12a6869896bcd4ee3fa034ea7ca16d6f`; commit: `ea1118a9f7edb27aaf7d25504f23293e10de9c0d`.
- Exact printer run #53289260413 showed the p910nd policy test could not find `process_inventory.h`; it resides in `trunk/user/shared/src`. Added that directory to the new dedicated USB printer test compile command.
- Exact run #53289326159 passed all steps: source contract, GNU89 ASan/UBSan group-stop policy test and p910nd alias identity/merge test. AI handoff #53289326154, workflow-size guard #53289326193 and HTTPD #53289326259 passed.

# 2027-01-02 — Repair shared-header include path in USB modem identity workflow

- Parent: `ea1118a9f7edb27aaf7d25504f23293e10de9c0d`; commit: `d52ab27d81c717ec875109494c5a1618df45d55b`.
- USB modem identity run #53289260343 failed at its p910nd policy test for the same missing `process_inventory.h` include path. Added `-I trunk/user/shared/src` to that workflow's existing p910nd test compile command.
- Exact run #53289402077 passed 41/41 with p910nd identity, USB printer executable identity, startup preflight and lifecycle tests passing. AI handoff #53289402061, workflow-size #53289402108 and HTTPD #53289402078 (52/52) passed.
- This commit changes only workflow configuration; the production C source is `4750a5c...`, whose exact XY-C1/DBDC builds remain the current L3 gate.

# 2027-01-02 — Confirm XY-C1 and dual-board DBDC firmware L3

- Parent main: bb1c54446f47bf6f7edbf031bfb1a3b49ac22e3d; result: THIS COMMIT (handoff/status checkpoint only).
- XY-C1 run #53287267988 on firmware source SHA 9f125cf6618fd326438a12532a5dbeb24d0b6090 completed SUCCESS: 67/67 job steps, Build XY-C1, TRX output verification and artifact upload all passed. Uploaded artifact: XY-C1-firmware-9f125cf6618fd326438a12532a5dbeb24d0b6090 (13,104,962 bytes).
- Wireless DBDC run #53287267905 on the same source SHA completed SUCCESS on both JCG-836PRO (BOARD_MT7615_DBDC) and JCG-Q10Pro (BOARD_MT7915_DBDC); both cross-builds, DBDC RC binary/TRX verification and artifact uploads passed. Uploaded artifacts were 21,693,886 and 18,560,208 bytes.
- Process lifecycle inventory #53287267874 passed; its source contract includes USB printer daemon startup/readiness and firmware-update rollback paths.
- Latest checker/host regression descendant #09e3072435ff8b61a911c7b25fac587497e36e82 has all 10 push-triggered Actions PASS. Wireless radio #53288097550 passed all 28 steps without skips, including GNU89 ASan/UBSan radio-policy regression and APCLI/WDS errno assertions.
- Historical exact 9f Wireless check #53287267799 failed because embedded Python checker source had an unterminated string (not firmware build); 1f/522 failures were stale WDS expectations. These were repaired and exact 09e run passed. Compare 9f to current main shows no production C source changes since the built product input; only workflow, checker, test and documentation updates. Firmware L3 is confirmed for XY-C1 + both DBDC boards; physical hardware L4 remains unverified.
- Next work: continue from a distinct caller-backed P1 RC/PID1 or service-lifecycle defect; don't repeat the already-finished startup recovery.

# 2027-01-02 — Wireless errno checker repair verified on exact SHA

- Parent main: 09e3072435ff8b61a911c7b25fac587497e36e82; result: THIS COMMIT (handoff/status checkpoint only).
- Exact SHA 09e3072435ff8b61a911c7b25fac587497e36e82: all 10 push-triggered Actions completed SUCCESS. Wireless radio #53288097550 passed all 28 steps with no skipped steps, including the GNU89/ASan/UBSan radio-policy regression and APCLI/WDS error-source assertions. AI handoff #53288097652, three other MiniUPnP framing/input checks, two remaining MiniUPnP parser/descriptor checks, 802.1X event-loop and HTTPD auth/security checks also passed on the exact same SHA.
- The two stale-checker failures were repaired in descendants: APCLI checker at 1f371391, WDS safe-conversion contract at 52218036, and missing compacted-token parenthesis at 09e307. Product C source was not changed by these checker repairs.
- Product firmware gate remains independent: XY-C1 #53287267988 and Wireless DBDC #53287267905 are still running on product source 9f125cf at the last poll; NVRAM #53287267947 was cancelled. NVRAM #53287501208 passed on checker-only descendant 820aaef. XY-C1 #53287501252 completed in host-only mode with Build/TRX/artifact skipped, so it is not L3.
- Next: inspect exact product-source XY-C1/DBDC workflow outcomes and continue only with a distinct, caller-backed P1 RC/PID 1 startup-result defect. No firmware L3 or physical hardware L4 is claimed.

# 2027-01-02 19:00 UTC+8 — Correct WDS checker compacted INT_MIN token

- Parent main: `52218036a3cc532e6da5aaf5f091cfdab31bffa7`; result: THIS COMMIT.
- Exact Wireless run #53287875133 on `52218036a3cc532e6da5aaf5f091cfdab31bffa7` failed at `scripts/check_wireless_radio_control_error.py:918`: the new WDS checker token was written as `ifsnapshot_status...`, but `compact()` preserves the opening parenthesis and the actual policy is `if(snapshot_status==INT_MIN)returnEIO;`. This is a checker typo, not a policy or regression failure.
- Corrected the expected token. The existing policy returns EIO for an INT_MIN snapshot, delegates negative result normalization to `wireless_radio_error_errno()`, and the regression already covers INT_MIN in both arguments.
- Pre-commit semantic assertions against the fetched production policy and regression sources passed. No C source or runtime behavior changed; exact-SHA Actions must validate the canonical checker.
- On product-source SHA `9f125cf...`, XY-C1 #53287267988 and Wireless DBDC #53287267905 remained IN_PROGRESS; NVRAM #53287267947 was CANCELLED. On `820aaef...`, XY-C1 #53287501252 completed host-only with Build/TRX/artifact skipped, and NVRAM #53287501208 completed SUCCESS. No L3/L4 claim.

# 2027-01-02 — Align WDS startup errno checker with safe normalization

- Parent main: `1f3713916da3498cfaf62dcfc175c0db643a6d1e`; result: THIS COMMIT.
- Exact SHA `1f3713916da3498cfaf62dcfc175c0db643a6d1e` passed the APCLI errno assertions, then failed at the WDS startup errno source contract. The checker still demanded `return -result_status;`, while the implementation correctly uses `wireless_radio_error_errno(result_status)` and separately maps a snapshot INT_MIN to EIO.
- Updated the checker to enforce the safe result converter and snapshot INT_MIN guard, and added explicit markers for both WDS INT_MIN regression cases already exercised in the GNU89 ASan/UBSan test.
- Pre-commit source/checker assertions passed; exact-SHA Actions required.
- Parent `1f371391...`: Wireless radio run #53287702863 failed at WDS source-contract drift after passing the preceding APCLI check. The test binary and earlier source contracts passed before that failing checker assertion.

# 2027-01-02 — Align AP-client errno checker with INT_MIN-safe conversion

- Parent main: `820aaef5afe214b1630b7f1bca4c3f15fd75b8ab`; result: THIS COMMIT.
- Exact SHA `820aaef5afe214b1630b7f1bca4c3f15fd75b8ab` passed the GNU89 + ASan/UBSan wireless radio policy binary and earlier source contracts, then failed in `scripts/check_wireless_radio_control_error.py:853`. The checker still required direct `return -primary_status;` and did not recognize the new `wireless_radio_error_errno()` converter used by the primary/cleanup error paths.
- Updated the checker to require the safe converter for both primary and cleanup negative statuses, preserving the raw -1 captured-errno and positive-errno checks. Added an explicit marker for the INT_MIN primary-status regression already present in `wireless_radio_policy.c`.
- Pre-commit source/checker string assertions passed. Exact-SHA Actions required.
- On parent `820aaef...`: AI handoff #53287501203 PASS; 802.1X #53287501190 PASS; AP/router #53287501395 PASS. Wireless radio #53287501248 failed at the stale checker. XY-C1 #53287501252 and NVRAM audit #53287501208 were IN_PROGRESS at last poll.

# 2027-01-02 — Repair wireless radio CI source assertion after exact-SHA failure

- Parent main: `9f125cf6618fd326438a12532a5dbeb24d0b6090`; result: THIS COMMIT.
- Exact SHA `9f125cf6618fd326438a12532a5dbeb24d0b6090` ran the new wireless radio policy C test successfully with GNU89, AddressSanitizer and UndefinedBehaviorSanitizer. The later HW-NAT source audit did not run to completion: an updated embedded Python assertion at the duplicate module-probe contract was missing the closing quote before `in "".join(...)`, yielding invalid Python syntax.
- Repaired the assertion string and added the missing direct regression that `wireless_radio_restart_status(INT_MIN, 0)` returns -EIO.
- The full Wireless radio Actions on this new commit must verify the embedded Python source audit, followed by all later source contracts.
- Other exact `9f125cf...` checks: AI handoff #53287267775 PASS; workflow size #53287267865 PASS; AP/router #53287267824 PASS; 802.1X #53287268073 PASS. XY-C1 #53287267988, Wireless DBDC #53287267905 and NVRAM audit #53287267947 remained IN_PROGRESS; no L3 conclusion.

# 2027-01-02 — Harden wireless radio errno/status normalization against INT_MIN

- Parent main: `fb6bffe7a97a578bb1de301f5dadb57e0baf1c40`; result: THIS COMMIT.
- NVRAM flag target/change readers and APCLI/WDS startup errno extractors could negate an arbitrary negative status; INT_MIN caused signed-overflow undefined behavior. Other negative-status helpers could propagate INT_MIN as an invalid RC error for later negation.
- Added convention-specific `wireless_radio_error_status()` and `wireless_radio_error_errno()`. INT_MIN maps to -EIO or EIO, while normal positive/negative errno conventions remain unchanged. Applied to VIF aggregation, checked NVRAM flags, module presence, rollback and sticky status merges, APCLI/WDS/iNIC startup, manual toggles and notifications. Raw -1 keeps the captured-errno path.
- Added focused INT_MIN regression assertions across the affected boundaries. Upgraded the radio-policy test to GNU89 + ASan/UBSan with halt-on-error and adjusted the embedded module-probe/manual-toggle source contracts.
- Pre-commit source/test/CI-contract assertions passed. The exact-SHA Actions run must provide the actual compiler/runtime verification.
- Parent `fb6bffe7...`: Wireless radio #53286113320 PASS; restart NVRAM #53286113374 PASS; 802.1X rollback #53286113377 PASS; NVRAM audit #53286113390 PASS; Process #53286113402 PASS; MiniUPnP UDP #53286113341 PASS. XY-C1 #53286113333 and Wireless DBDC #53286113460 were IN_PROGRESS at last poll.

# 2027-01-02 — Prevent INT_MIN overflow in wireless restart error normalization

- Parent main SHA: `e255c498e94d1a004f0d47aa9fb6289d66555c46`; resulting commit: THIS COMMIT.
- `wireless_restart_apcli_snapshot_operation_status()` and `wireless_restart_failure_errno()` negated negative callback statuses below -1. For INT_MIN that operation is undefined behavior. `wireless_restart_failure_status()` also propagated INT_MIN as an invalid negative-errno code; the status channel now normalizes it to -EIO.
- Added explicit INT_MIN guards with `<limits.h>` and a GNU89 regression covering snapshot normalization, negative failure-status normalization, errno extraction and first-failure errno propagation.
- Existing `.github/workflows/wireless-radio-state.yml` already tracks both policy and test in push/pull_request filters and compiles `tests/wireless_restart_policy.c` with GNU89, `-Werror`, ASan and UBSan. Exact resulting-SHA workflow verification is required.
- Parent `e255c498...`: USB modem WDM/NDIS run #53285800084 PASS, including modem module regression and source contract; AI handoff #53285800078 PASS. XY-C1 #53285800061, DBDC #53285800174 and NVRAM #53285800215 remained in progress at last inspection.

# 2027-01-02 — Guard USB modem module probe normalization against INT_MIN

- Parent main SHA: `30563f09fd7aa38034f488d019e66bad9eae1f7a`; resulting commit: THIS COMMIT.
- `rc_modem_module_unload_attempt_status()` and `rc_modem_module_load_group_verified()` normalize negative sysfs probe statuses by negating them. An INT_MIN callback result is outside the valid negative errno range and cannot be safely negated; the old behavior invoked signed-overflow undefined behavior on load, initial unload and post-unload probe paths.
- Added `<limits.h>` and explicit INT_MIN-to-EIO handling at all three sites. Added direct and batch regressions for the three paths, preserving normal -errno behavior and fail-closed group semantics.
- Existing `.github/workflows/usb-modem-identity-stability.yml` already runs `tests/modem_module_reload_policy.c` with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan; it already tracks both changed source and test paths. Exact resulting-SHA Actions verification is required after publication.
- Parent `30563f09...`: WAN route #53285241399 PASS; NVRAM #53285241382 PASS; process inventory/lifecycle #53285241393 and #53285241422 PASS. XY-C1 #53285241463 and DBDC #53285241348 remained in progress; no target-build result inferred.

# 2027-01-02 — Preserve first errno in the boot TCP tweak batch

- Parent main SHA: `7981e76f7a856899873c8420feabe25f8836f821`; resulting commit: THIS COMMIT.
- `write_tcp_tweak()` returns the positive errno from `fput_int()` on ordinary sysctl failures, but `rc_tcp_tweaks_apply()` restored `errno` only when its first callback returned raw `-1`. Later successful writes clear errno and later failures replace it, so the caller received the first status with a missing or mismatched errno.
- The policy now captures the first failure's matching errno for positive status, raw `-1` (captured errno or EIO), and encoded negative errno. `INT_MIN` safely maps to EIO. It still attempts all independent TCP sysctl writes and returns the original first status.
- Added regressions for a positive first failure followed by later failures and by later successful writes, raw `-1`, encoded negative errno, and `INT_MIN`. Updated `scripts/check_network_sysctl_status.py` to enforce the production policy and test cases. The existing WAN route workflow compiles/runs this test with GNU89, Werror, ASan and UBSan.
- On parent `7981e76f...`, WAN route #53284887050 passed the pre-existing network/TCP policy suite and source checker; this new coverage requires a new exact-SHA WAN route run. No local MIPS build or hardware test.

# 2027-01-02 — Preserve first errno for every network sysctl callback status

- Parent SHA: 179dbf25fb1a5754d972b742bbe14fe04a01e0ab; resulting commit: THIS COMMIT.
- Reviewed rc_network_sysctl_apply(): it retained errno only when the first callback returned raw -1. If a callback returned positive EIO and a later callback set errno=EPERM, the helper returned the first status but leaked the later errno. Encoded negative errno results such as -ENOSPC and INT_MIN were also not converted safely into a matching errno.
- The helper now retains the legacy first return status while setting errno from that same first failure: positive statuses map directly, raw -1 uses captured errno or EIO, negative errno statuses decode as -status, and INT_MIN maps to EIO without overflow.
- Extended network sysctl regression coverage for positive-status errno precedence, encoded negative errno and INT_MIN; updated the source contract. Existing WAN-route workflow compiles and executes this test under GNU89/Werror/ASan/UBSan.
- On parent 179dbf..., WAN DHCP callback #53284739697 was in progress; AI handoff docs #53284739665 passed; HTTPD #53284739747 and workflow-size #53284739789 were running. Exact-SHA WAN-route CI for THIS commit remains pending; no local MIPS or hardware L4 claim.

# 2027-01-02 — Align WAN DHCP DAD contract with shared IPv6 executor

- Beijing time: 2027-01-02 18:25 UTC+8. Parent main SHA: 7045f489c02c7c6b170778a0210cd8c255b79af1; resulting commit: THIS COMMIT.
- WAN DHCP callback run #53284196528 on source SHA `7239bf38c1e374d3f13297290f8c90aa8f42afc4` failed at the embedded source-contract assertion requiring `return status;` in `control_if_ipv6_dad()`. The production function now correctly returns `rc_ipv6_conf_apply()`; this was stale CI contract drift, not a failed DAD regression.
- Updated `.github/workflows/wan-dhcp-callback-stability.yml` to load and verify `ipv6_global_conf_policy.h` and its test, require the production shared-executor call plus the two-failure first-errno regression, and add both files to the exact dependency tuple and symmetric push/pull_request filters.
- Pre-commit JavaScript source-contract checks passed: both filter events contain each dependency exactly once, the checker dependency tuple contains each exactly once, and the obsolete assertion is absent. No local firmware or host C build was run for this workflow-only correction.
- Exact-head WAN DHCP callback Actions for THIS COMMIT must be inspected after publication. On preceding main SHA `7045f489c02c7c6b170778a0210cd8c255b79af1`, IPv6 service-type #53284363390 and AI handoff docs #53284363443 passed; XY-C1 #53284363460 was pending.
- MIPS/uClibc L3 and router hardware L4 remain NOT VERIFIED.

# 2027-01-02 — Add IPv6 global configuration test paths to workflow contract

- Parent SHA: 7239bf38c1e374d3f13297290f8c90aa8f42afc4; resulting commit: THIS COMMIT.
- On the parent SHA, the IPv6 service-type job compiled and ran the newly added GNU89/Werror/ASan/UBSan IPv6 global configuration errno regression successfully, including the DAD two-failure first-errno case. All earlier C regressions and the main checked IPv6 service-type source checker passed.
- It then failed at the checker's final exact workflow dependency set: the workflow push/pull path filters now include `ipv6_global_conf_policy.h` and `tests/ipv6_global_conf_policy.c`, but `required_ipv6_workflow_paths` did not yet expect those two entries.
- Added the two exact paths to the checker’s required set; no production code or workflow changes in this follow-up. New exact-SHA IPv6 Actions are required to validate the correction.

# 2027-01-02 — Preserve first IPv6 DAD sysctl failure

- Parent SHA: f2086cfdf0631b41d38a73c0454f790a3cc4b985; resulting commit: THIS COMMIT.
- Found that `control_if_ipv6_dad()` attempts `accept_dad` and `dad_transmits` but only retains the first raw status. When both sysctl writes fail, errno can be overwritten by the second call, so WAN6 startup logs/restores a mismatched failure cause.
- Reworked DAD configuration to submit the requested writes to `rc_ipv6_conf_apply()`, which snapshots errno after each operation, normalizes `-1`/errno and `-errno`, tries every requested write, and returns the first failure with matching errno. Added invalid/empty interface validation.
- Extended `ipv6_global_conf_policy.c` with a DAD-specific regression where both writes fail with distinct errno values and the first cause must win. The IPv6 service-type workflow now compiles/runs this test with GNU89, Werror, ASan and UBSan; the source checker verifies production uses the shared executor and both expected sysctls.
- On parent `45740ae...`, Firewall Startup #53283907342, HTTPD #53283907349, AI handoff docs #53283907301 and workflow-size #53283907310 passed. New exact-SHA IPv6 workflow validation remains pending after this commit. No local MIPS/uClibc build or hardware test.

# 2027-01-02 — Fix Firewall Startup heredoc indentation

- Parent SHA: 45740aea745dbe9c95f3fde8009efb0a363c9c2f; resulting commit: THIS COMMIT.
- The Firewall Startup event on 45740 appeared as a failed workflow named ".github/workflows/firewall-startup-stability.yml" and GitHub exposed zero jobs. Inspection found the added router_init_compact assertion's continuation line had no indentation, unlike all surrounding Python in the YAML heredoc.
- Restored the required ten-space heredoc indentation on the assertion. No C source changes.
- On 45740, HTTPD Authentication #53283722743, AI handoff docs #53283722547 and workflow-size guard #53283722557 passed. Firewall validation must be checked again on THIS exact SHA. f4cabda XY-C1 #53283234469 and DBDC #53283234362 were still active at last inspection.

# 2027-01-02 — Point forwarding source assertions at init_router

- Parent SHA: bc5d38a980d733bdb1b52fb5d9263216f90456c7; resulting commit: THIS COMMIT.
- Firewall Startup #53283405790 on 72de1 failed at embedded Python line 286. The assertion used startup_compact, but that variable had been reassigned earlier to compact a different source function. Added a dedicated router_init_compact derived directly from the init_router body and made the forwarding-disable assertion inspect that value.
- HTTPD Authentication #53283234348 on f4cabda failed for the same semantic reason: it searched the boot service-start slice, but the IPv6 forwarding-disable branch is in init_router. Updated the assertion to inspect router_boot, the already extracted compacted init_router body.
- The first HTTPD correction in bc5d used boot_compact, which remained the wrong source range; this commit corrects the target to router_boot.
- bc5d exact-SHA HTTPD #53283531881 queued, AI handoff docs #53283531886 queued, workflow-size #53283531839 running at last observation. This commit must pass exact-SHA Firewall Startup and HTTPD runs before claiming source-contract success. Existing GNU89/Werror/ASan/UBSan IPv4 policy test remains passed; no MIPS/hardware L4 claim.

# 2027-01-02 — Fix multiline IPv6 setter assertion in HTTPD Authentication CI

- Parent SHA: 72de1cb9ec98097a5f0060e24ee76fb9e21af0bd; resulting commit: THIS COMMIT.
- Exact f4cabda HTTPD Authentication run #53283234348 failed in "Check firewall command status reporting": an embedded source check required the IPv6 forwarding setter to be formatted on one source line, while the errno fix intentionally split the arguments across lines.
- Updated the HTTPD embedded assertion to check whitespace-compacted boot source, matching the same correction made for Firewall Startup in 72de1cb9ec98097a5f0060e24ee76fb9e21af0bd.
- 72de1 exact-SHA AI handoff docs #53283405740 PASS; HTTPD #53283405802 was running; Firewall Startup #53283405790 queued; workflow-size #53283405825 in progress at last observation. This fix requires new exact-SHA HTTPD and workflow-size checks. No local MIPS build/hardware L4 claim.

# 2027-01-02 — Fix multiline IPv6 forwarding assertion in Firewall Startup CI

- Parent SHA: f4cabda8e145e1f3baeeadaf94631c28143b4682; resulting commit: THIS COMMIT.
- Exact-SHA Firewall Startup run #53283089520 on 486b8dc failed at embedded workflow Python line 286, not production compilation: its assertion required the IPv6 forwarding sysctl setter to appear on one source line.
- The source deliberately split the set_interface_conf_int IPv6 forwarding call across lines when adding errno capture. Replaced that stale assertion with an exact check against the already whitespace-compacted startup_compact source, consistent with other workflow assertions.
- No unrelated source changed. Exact-SHA run #53283234697 on parent f4cabda was queued at last inspection; this correction needs its own Firewall Startup run. Other f4cabda workflows were also largely queued; no new CI/L3/L4 claims.

# 2027-01-02 — Preserve forwarding-disable errno during firewall rollback

- Parent main SHA: `486b8dc51d5d414eb95da679170301bedc751238`; resulting commit: THIS COMMIT.
- The PID 1 firewall-rejection path already captures and normalizes IPv4/IPv6 forwarding-disable errno, but follow-up review found the shared runtime firewall rollback/recovery helper still aggregated the raw IPv6 sysctl result. A `-1` write failure could therefore be reported/restored as generic EIO.
- `firewall_disable_forwarding()` now clears stale errno, captures the operation errno and normalizes both IPv4 and IPv6 forwarding-disable results through `rc_service_start_status_with_errno()` before logging and first-error aggregation. The existing IPv4 policy also returns positive errno for raw `-1`.
- Extended `check_forwarding_control_status.py` to enforce this order for both rollback writes. The existing service-start errno regression covers the shared normalizer; the checker runs in Firewall Startup Stability CI.
- Exact SHA `486b8dc...`: Firewall Startup #53283089520 was running; IPv6 service-type #53283089498, WAN route #53283089858, XY-C1 #53283089534, DBDC #53283089441, HTTPD #53283089846 and handoff docs #53283089547 were queued. The IPv4 policy regression passed locally under GNU89/Werror/ASan/UBSan. Exact-SHA CI for THIS COMMIT must be checked; no local MIPS or hardware L4 claim.

# 2027-01-02 — Preserve forwarding-disable errno after firewall startup rejection

- Parent main SHA: `6ec24bf92a228bb97b590c6661679b6d490854b1`; resulting commit: THIS COMMIT.
- Found an errno-loss path in the fatal firewall containment guard. The IPv4 wrapper converted a raw `-1` writer result to generic `EIO` even when the writer had set a real syscall errno. The IPv6 disable branch passed a raw `-1` directly into status aggregation, then the final guard restored `EIO` instead of the underlying errno.
- `rc_ipv4_forward_apply()` now clears stale errno before the writer call, preserves positive status returns, maps raw `-1` to the captured errno (or EIO if absent), decodes negative errno statuses and handles `INT_MIN` without overflow. Added regressions for these cases and for positive-status precedence.
- On firewall rejection, PID 1 now captures errno immediately after both IPv4 and IPv6 forwarding-disable operations and normalizes each result through `rc_service_start_status_with_errno()` before diagnostics/first-error aggregation. The final fatal guard therefore restores a positive, meaningful errno.
- Exact `6ec24bf...` CI: IPv6 service-type #53282557732, Firewall Startup #53282557636, WAN route #53282557491, HTTPD #53282557641, AI handoff docs #53282557720 and workflow-size #53282557188 PASS; XY-C1 #53282557761 and DBDC #53282557181 were in progress at last inspection. The IPv4 policy test passed GNU89/Werror/ASan/UBSan locally; the source-contract and exact-SHA Actions for THIS COMMIT remain to be checked. No local MIPS build or hardware L4 claim.

# 2027-01-02 — Require forwarding containment before bridge setup for every unauthorized mode

- Parent main SHA: `62e21af37ac8371d97d202974709c9276fc72fb0`; resulting commit: THIS COMMIT.
- Follow-up review of the AP preflight exposed the same window for router mode with IPv6 configured disabled: the router-only WAN gate correctly blocks WAN after IPv6 init failure, but the initial global forwarding-disable write was still delayed until after `init_bridge()`.
- Moved the IPv6 service-type and forwarding decision to immediately after the checked AP/router-mode snapshot and before loopback/bridge setup. Whenever that decision does not authorize forwarding (AP mode, IPv6 disabled, or invalid/unknown policy state), `ipv6/all/forwarding=0` must be confirmed before bridge creation. The write captures/normalizes errno and returns fatal if containment cannot be verified.
- IPv6 host-stack initialization remains after bridge creation and reuses the precomputed snapshot/policy; no second NVRAM read or divergent policy was introduced. Router mode with IPv6 enabled keeps the normal forwarding path.
- Expanded the GNU89 policy regression and source-order/error-propagation checks in the IPv6 service-type and Firewall Startup contracts. The prior 62e21 exact-SHA Firewall Startup, WAN route, handoff docs and workflow-size runs passed; its IPv6 and HTTPD runs were queued while XY-C1 was in progress and DBDC queued. Exact-SHA Actions for THIS COMMIT must be checked separately. No new firmware L3 claim; hardware L4 NOT VERIFIED.

# 2027-01-02 — AP-mode IPv6 forwarding is contained before bridge setup

- Parent main SHA: `eeb83a089cd24e439932fe1edb651335c842f2b1`; resulting commit: THIS COMMIT.
- Found a fail-open startup gap after router-mode IPv6 WAN gating was added: AP mode and the AP-safe fallback after a failed mode read skip the router-only firewall path. The initial IPv6 setup can fail to write global forwarding=0, yet boot previously continued into loopback/bridge setup with only a degraded result.
- Added an AP-mode preflight immediately after the checked mode decision and before loopback/bridge setup. It explicitly writes `ipv6/all/forwarding=0`, captures and normalizes errno, restores the failure errno and returns fatal before bridge creation when containment cannot be confirmed. Router-mode startup keeps its existing WAN/firewall gate.
- Added a policy regression for AP/router/unknown mode, a standalone source-order/error-propagation contract, and the embedded Firewall Startup contract.
- The 6ae4 parent IPv6, Firewall Startup and WAN route regressions passed; the HTTPD workflow's stale diagnostic assertion was fixed on eeb83a and exact child run #53281753591 passed. Its XY-C1/DBDC builds were pending at last inspection. Exact-SHA Actions for THIS COMMIT must be checked separately. No new firmware L3 claim; hardware L4 NOT VERIFIED.

# 2027-01-02 — FRP cached extraction integrity and SSH firewall selector validation

Main at this checkpoint: `ed81aaee4d3fc5cb6c74df60ed3ff5f0d90eefbc`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

Implemented:
- `9e3bb2550fe922e30e77d3eecb5d874eae2f8b54`: extraction-time FRP archive SHA-256 verification, one private verified archive snapshot for both tar passes, and binary-by-binary verification before reusing an existing package. Added forged-package, missing-digest, reuse and race regressions.
- `ed81aaee4d3fc5cb6c74df60ed3ff5f0d90eefbc`: strict parsing of the SSH mode selector in the firewall listener snapshot. Mode 0 disables the listener, modes 1/2 enable it, empty input disables it, missing input preserves the legacy firewall default, and malformed/out-of-range values abort the snapshot. Added GNU89 regressions and source contract coverage.
- Reviewed the VTS per-entry snapshot: enable/count and all indexed rows are read/revalidated in one transaction; no separate source change was justified.

Exact-SHA Actions:
- FRP run #53275251675 PASS and Process inventory #53275251678 PASS on `9e3bb2550fe922e30e77d3eecb5d874eae2f8b54`.
- Firewall Startup Stability #53275688527 PASS, Process inventory #53275688623 PASS and AP/router checked-consumer #53275688580 PASS on `ed81aaee4d3fc5cb6c74df60ed3ff5f0d90eefbc`.
- Still IN PROGRESS at this checkpoint on that exact SHA: XY-C1 #53275688615, NVRAM transaction audit #53275688596, HTTPD security #53275688554 and Wireless DBDC #53275688631. Reconcile before any release claim.

No local target firmware toolchain or physical router was available. XY-C1 L3 is not claimed while the same-SHA Build/TRX/artifact workflow is in progress; physical L4 remains NOT VERIFIED.

Next: reconcile the exact-SHA runs above, then continue RC/PID1 startup-result propagation from `init_router_result_policy.h` and its production consumers. Implement a concrete defect and regression rather than ending at an audit summary. Preserve GNU89 and the immutable backup.

---

## 2027-01-02 — Align FRP publication checker with the injected mv wrapper

- Parent main SHA: 5d6af476ec46e25562d7b5ac01d9b4bb2162b1a8; resulting commit: THIS COMMIT.
- Exact FRP lifecycle run #53271903464 passed all shell syntax and runtime tests, including archive digest mismatch, cache-path replacement during extraction, and the final symlink publish race. The last source-contract step failed because it searched for the literal token `mv -nT` inside the test file, while the regression intentionally dispatches the mock wrapper by checking its first argument equals `-nT`.
- Corrected the contract to require that exact wrapper argument; the production helper contract already requires `mv -nT "$frp_staged_package" "$frp_target"` and verifies the staged source disappeared.
- No source behavior changed. Exact-SHA FRP lifecycle Actions must pass after this checker correction.

## 2027-01-02 — Make FRP package publication no-clobber and directory-safe

- Parent main SHA: 8ee9d44e6ad70566df3e35ab207ec8c14761117c; resulting commit: THIS COMMIT.
- A second publication-boundary race remained after the verified archive snapshot fix: the extractor checked that `./$FRP_NAME` was absent, then used plain `mv source target`. If another process created a symlink to a directory in that interval, normal `mv` could treat the symlink as a destination directory and move the package into its referent.
- Changed publication to `mv -nT` and require the staged source directory to disappear. `-T` forbids directory-container semantics; `-n` avoids replacing a destination that appeared after preflight. A failed/no-op move leaves the private stage for the cleanup trap.
- Added a fault-injected race that creates a symlink to an outside directory immediately before the publish syscall and asserts the symlink/referent remain untouched and the private stage is removed. Updated FRP source contracts.
- Exact-SHA FRP lifecycle Actions are required; the previous snapshot-integrity commit's run is still pending. No local checkout/toolchain or router is available; hardware L4 is NOT VERIFIED.

## 2027-01-02 — Revalidate and snapshot the FRP archive at extraction time

- Parent main SHA: 34eecccd3aab520403627a2d2a7e5829fbe75293; resulting commit: THIS COMMIT.
- Found an integrity gap between the pinned-download and extraction helpers: `frp_download.sh` verified the cached archive, but Make invoked `frp_extract.sh` later using the mutable archive pathname. Replacing that file after download validation could bypass the release SHA check; the extractor only checked tar member names and expected binary presence.
- Pass the pinned `FRP_SHA256` into the extraction helper, copy the archive to a mode-0600 file inside the private extraction stage, verify that snapshot's digest, then use that same snapshot for both tar listing and extraction. The mutable cache pathname is never read again after the snapshot.
- Added regressions for a valid-but-wrong archive digest and for atomically replacing the cache pathname during the tar listing pass; extraction must still publish the bytes from the verified snapshot, with no leaked stage. Updated source contracts.
- Exact-SHA FRP lifecycle Actions are required to validate the helper and fault-injected race. No local checkout/toolchain or physical router is available; hardware L4 is NOT VERIFIED.

## 2027-01-02 — Align VPN lifecycle checker with trusted OpenSSL path

- Parent main SHA: d2d2ba85102326a47fe22b1a4dede572c898d4ac; resulting commit: THIS COMMIT.
- The VPN server lifecycle workflow #53271225704 failed its source contract after the OpenVPN hardening: the checker still required the old bare command `openssl x509 -req`, so the now-quoted trusted invocation `"$OPENSSL" x509 -req` was rejected even though the production change is intentional.
- Updated the source contract to require the trusted variable invocation and both fixed-path choices, while explicitly disallowing the old bare invocation. The PATH-injection runtime regression and fixture assertion are in the current tree from `d2d2ba85`.
- Exact-SHA VPN server lifecycle and OpenVPN certificate Actions must pass on this follow-up.

## 2027-01-02 — Correct OpenVPN test fixture's indented OpenSSL path rewrite

- Parent main SHA: 21c23cb7e3d6d259cf9097d2280e1307c59a7036; resulting commit: THIS COMMIT.
- OpenVPN certificate run #53271225656 passed `bash -n` but failed the new PATH-substitution regression. Production OpenSSL selection is indented inside its conditional, while the test fixture's sed patterns only matched column-one assignments; the system binary ran and the mock argument log stayed empty.
- Updated both trusted-path substitutions to match the actual indentation and made fixture construction assert that the temporary script points to the mock executable before injecting hostile PATH.
- Test-only correction; production pinning remains in `7263efd0`. Exact-SHA OpenVPN Actions must pass on this follow-up.

## 2027-01-02 — Pin OpenVPN crypto operations to the trusted executable

- Parent main SHA: dcbfc203fe288e43f9662416244826b476cd4943; resulting commit: THIS COMMIT.
- The script checked for `/usr/bin/openssl` or `/opt/bin/openssl`, then invoked bare `openssl` at 13 call sites. A privileged run could pass the fixed-path check but execute an attacker-controlled binary earlier in inherited `PATH`.
- Resolve `OPENSSL` once from those trusted absolute paths and use it for digest discovery, key generation/inspection, signing, DH validation and certificate display. The path is assigned internally and cannot be overridden by the caller.
- Extended the host regression to relocate the trusted path only in its disposable fixture, prepend a marker-writing malicious `openssl` to `PATH`, and require the configured mock binary—not the attacker path—to handle digest discovery. Added a source contract rejecting remaining bare crypto commands.
- Exact-SHA OpenVPN certificate Actions are required; no local checkout is available. Hardware L4 is NOT VERIFIED.

## 2027-01-02 — Restore handoff documentation size headroom

- Parent main SHA: 51c30690a4b238c5de259e3ec742b790b484cc9c; resulting commit: THIS COMMIT.
- Exact AI handoff workflow #53270855160 failed because `REFACTOR_ROADMAP.md` measured 131,262 bytes, 190 bytes above the 131,072-byte guard. Removed a superseded maintenance note and compressed two historical checkpoints without changing the module matrix, priority queue, working rules or verification matrix.
- Roadmap is now 129873 bytes (1199 bytes below the hard limit); the exact-SHA documentation workflow is the required confirmation.

## 2027-01-02 — Include shared IPv6 policy dependency in NFS export regression

- Parent main SHA: 4f313f5a1d019e9dd051f6ee49ce808f69d893a4; resulting commit: THIS COMMIT.
- Exact-head USB storage hotplug run #53270393516 failed at the NFS export policy test compile: `storage_nfs_export_policy.h` includes `ipv6_service_type_policy.h` from `trunk/user/shared/src`, but the workflow supplied only `-I trunk/user/rc/src`. The C source and policy are valid; the test harness omitted the production shared include directory.
- Added the shared include directory to that compile and added the shared header to both push and pull-request path filters, so future edits to the header re-run the dependent regression.
- The fix is workflow-only; rerun the exact new SHA before treating the storage workflow as green. The failing run was #53270393516 on ancestor `3c6e631c...`.
## 2027-01-02 — RT3352 guest disable removes stale AP/router bridge membership

- Parent source SHA: `246b7d0dbb4da639a8c7fa4600a3bde9519cbd61`; production commit: `fe45baf44234c9f387767909f08d5e9b2570a645`; workflow-contract synchronization: `f92cfc458be253770e0b6a4ec80d15b087f46da1`.
- Found that `control_guest_rt(0)` detached only the bridge port selected by the current `wan_route_x` state. RT3352 MII can move the guest VIF between `IFNAME_2G_GUEST` and `IFNAME_INIC_GUEST_VLAN`; after an AP/router mode transition, current mode is not evidence of which port still carries stale membership.
- Normal disable now derives a fail-closed cleanup mask and independently attempts both candidate detach operations. The RT rollback path also always covers both candidates. AP/router selector read errors remain recorded as failures; a failed detach does not prevent attempting the other candidate.
- Updated GNU89 policy regression coverage, standalone checker, and both embedded wireless workflow contracts. Exact descendant Wireless regression #53270213170 PASS; AP/router checked-consumer regression #53270393561 PASS on current main. XY-C1 #53270393551 and DBDC #53270393539 were still in progress on current main `3c6e631c30085d1fe66651cee7d88934fa1b3fbd`; no current-head L3 claim. Physical L4 NOT VERIFIED.
- Current main later advanced to `3c6e631c30085d1fe66651cee7d88934fa1b3fbd` with the independent USB printer/modem retry fix. Its exact-head AI handoff, workflow size guard, Process inventory, HTTPD, USB modem identity, MiniUPnP and 802.1x checks passed; XY-C1, both-board DBDC, USB storage and NVRAM audit remained pending at handoff update. See `SESSION_HANDOFF.md` for run IDs and first actions.

## 2027-01-02 — Retry failed USB printer/modem event notifications before mdev drops them

- Parent main SHA: f92cfc458be253770e0b6a4ec80d15b087f46da1; resulting commit: THIS COMMIT.
- The USB printer and modem mdev paths called `notify_rc_status()` only once. A failed queue write/signal was returned to mdev, but mdev does not propagate helper exit status; unlike mass-storage hotplug, no alarm-backed/deferred queue retry was attempted, so the physical event could disappear before PID 1 handled it.
- Reused the existing `storage_hotplug_notify_with_retry()` policy for all four printer/modem add/remove notifications. A failed first queue attempt now invokes `rc_notify_schedule_deferred_hotplug_retry()`; PID 1 persists the retry bit and schedules an alarm, while short-lived mdev callers get the existing bounded second queue attempt.
- Added GNU89 policy regression coverage for all four USB printer/modem event names and exact workflow source-contract checks proving the production notifier invokes the retry policy rather than discarding its initial error.
- No local checkout/compiler or physical router is available. Exact-SHA USB modem workflow must pass before this slice is considered validated; hardware L4 remains NOT VERIFIED.

## 2027-01-02 — Atomically consume ZeroTier planet uploads without a final-check unlink race

- Parent main SHA: aac8ea2542965ac3678970ec8298691de16aaefa; resulting commit: THIS COMMIT.
- Found a final pathname TOCTOU in `zerotier_import_planet_file()`: after the post-commit identity/checksum check, a separate `rm -f "$zt_planet_source"` could delete a newer upload atomically replacing that path in the intervening window.
- Replaced check-then-unlink with a same-filesystem private quarantine rename. The exact moved leaf is rechecked by device/inode/link-count/owner and checksum before deletion; if it is a newer upload, it is restored with atomic no-clobber `mv -nT`, or retained in the private quarantine if a later upload already occupies the source name.
- Added an injected replacement exactly between the final source check and quarantine rename. The regression requires the current import to retain the original file/NVRAM snapshot, restore the replacement upload, and remove the empty quarantine directory. Updated the ZeroTier source contract to forbid direct source unlink.
- Exact-SHA ZeroTier lifecycle Actions will validate shell syntax, the bounded regression and source contracts on this commit. No local firmware toolchain or physical router is available; L3/L4 are not claimed.

## 2027-01-02 — Read NFS IPv6 service mode from the ACL transaction snapshot

- Parent main SHA: 9879e738ff368f2be06ee5a66cbcdf876552dc70; resulting commit: THIS COMMIT.
- Found a configuration-generation race in `write_nfsd_exports()`: it read `ip6_service` with `get_ipv6_type_status()` before opening the NVRAM transaction used to snapshot `ip6_lan_addr` and `ip6_lan_size`. A concurrent IPv6 enable/disable or service-mode change could publish an IPv6 NFS ACL with service mode and address/prefix from different configuration generations.
- Added `ip6_service` to the same 13-key transaction snapshot and parse the captured selector using the shared `ipv6_service_type_parse_status()` policy. Missing/unknown legacy values retain the existing IPv6-disabled default; snapshot read/transaction-end errors still fail closed.
- Added tests for static/DHCPv6 selectors, unknown/empty/missing legacy values, NULL arguments and failure clearing at the new field. Updated the NFS and IPv6 source-contract checks, NFS policy compile include path, and NFS/XY workflow path filters.
- Parent validation: XY-C1 #53266972374 on 9879e738ff368f2be06ee5a66cbcdf876552dc70 PASS (Build, TRX verification and artifact upload #18452254446); process inventory #53266972391 PASS; NFS integrity #53266972385 PASS; MiniUPnP #53266972420 PASS; 802.1x #53266972422 PASS. Both DBDC targets #53266571172 on `811a9bf6160586a8ddb191992a8100f668828121` PASS. These runs do not verify this new source change.
- Next: verify the resulting SHA's NFS, IPv6 service-type, XY-C1 and DBDC Actions. Hardware L4 remains NOT VERIFIED.

## 2027-01-02 — Preserve executable mode for the NFS source verifier

- Parent main SHA: cf816c334701469f27798260ee958214aae98b9b; resulting commit: THIS COMMIT.
- Exact-SHA NFS integrity run #53266853272 failed in its download regression before executing the new rename-failure case: `verify_nfs_source_download.sh` invokes `verify_source.sh` directly, but the helper was committed as mode 100644. This also conflicted with the package Makefile, which invokes the verifier directly.
- Corrected the Git tree mode of `trunk/user/nfs-utils/verify_source.sh` to 100755, matching its shebang and both direct callers. No content or runtime behavior changed.
- Re-ran the regression logic in a local temporary POSIX-shell fixture after the atomic-rename change: cache hit, corrupt cache replacement, digest mismatch preserving old contents, injected `mv` failure preserving old archive and cleaning the temporary file, symlink replacement without touching the target, and directory rejection all PASS. The first GitHub CI attempt failed only because of the missing executable bit; revalidate the full NFS/XY workflows on this mode-fix SHA.
- XY-C1 and DBDC Actions on earlier production SHA `811a9bf6160586a8ddb191992a8100f668828121` were still running at last poll; physical-router L4 remains NOT VERIFIED.

## 2027-01-02 — Preserve the previous NFS source archive on replacement failure

- Parent main SHA: 811a9bf6160586a8ddb191992a8100f668828121; resulting commit: THIS COMMIT.
- Found a concrete source-publication flaw in `trunk/user/nfs-utils/verify_source.sh`: after downloading and SHA-256 verifying a replacement archive, it ran `rm -f "$archive"` before `mv "$tmp" "$archive"`. The comment promised atomic replacement, but the unlink created a visibility gap and, if rename failed (permissions, filesystem or injected error), destroyed the previous archive even though a verified staged replacement was available.
- Removed the pre-unlink and now use `mv -fT` directly from the same-directory temporary file. This uses the rename-over-destination path already used by the repository's BusyBox `nfsd.sh` publication code, atomically replaces a file or symlink itself, and leaves the previous destination intact when the rename fails.
- Extended `verify_nfs_source_download.sh` with a failing-`mv` injection: the helper must return failure, preserve the old archive byte-for-byte, and remove its staged temporary file. Updated the source-integrity checker to prohibit pre-unlink and require the atomic move.
- Exact-SHA NFS source integrity workflow will run on this commit. XY-C1 Build/TRX/artifact and both DBDC builds on parent 811a9bf6160586a8ddb191992a8100f668828121 are still pending at last poll; the USB modem workflow on 811a9bf6160586a8ddb191992a8100f668828121's ancestor 811a9bf6160586a8ddb191992a8100f668828121 was PASS. Current physical-router L4 remains NOT VERIFIED.

## 2027-01-02 — Fail hotplug when USB modem identity metadata cannot be resolved

- Parent main SHA: 93f5e16e21504406d84477c920eab14ea2be7872; resulting commit: THIS COMMIT.
- Reviewed NDIS and control-TTY hotplug ADD handlers after the NDIS fail-closed change. Five identity-discovery failure branches (NDIS USB-parent lookup, NDIS devnum/port validation, TTY interface lookup, TTY USB-parent lookup and TTY devnum/port validation) removed stale metadata but only set `metadata_status = 1` if that cleanup itself failed. When cleanup succeeded, each handler returned zero even though it had deliberately refused to publish the new physical identity and skipped the modem hotplug notification.
- Set the failure result before the best-effort stale-metadata removal in all five branches. Cleanup failure continues to preserve the nonzero result. This matches WDM hotplug's fail-closed behavior and the existing TTY endpoint-inventory rejection path.
- Extended the exact USB modem workflow source-contract regression to check that the nonzero status is set before stale-file cleanup in each NDIS/TTY identity-rejection branch.
- Exact parent XY-C1 firmware run #53265967511 remains in progress; exact parent USB WDM/NDIS workflow #53265967657 PASS. Revalidate all firmware and hotplug checks on this commit. Physical router L4 remains NOT VERIFIED.

## 2027-01-02 — Preserve the USB sysfs lookup pointer type

- Parent main SHA: 2883326e378bd89dfcf00b8548066f7e37edc88f; resulting commit: THIS COMMIT.
- Follow-up review of the new checked USB-parent lookup found that `get_usb_port_by_device()` returns `char *`, but the first implementation stored it in an `int`. That pointer-to-integer assignment is invalid C API usage, can truncate on wider-pointer builds, and can trigger compiler diagnostics even on the 32-bit target.
- Keep the result as `char *` and explicitly pass `port_lookup_result != NULL` to the pure status policy. Updated both the Python integration checker and the workflow's inline assertion to enforce the pointer/bool contract. No change to fail-closed runtime semantics.
- The parent exact-SHA USB modem workflow #53265914435 had just started when reviewed; exact-SHA XY-C1 build for the parent is pending. Re-run both on this commit before claiming validation.

## 2027-01-02 — Update USB modem workflow contract for checked topology lookup

- Parent main SHA: 23b638ccb1d25e75ff5bdcb01bf8556a56f472c9; resulting commit: THIS COMMIT.
- Exact-SHA USB modem workflow run #53265769718 failed in step 19, `Verify WDM discovery, hotplug identity publication and NDIS matching`, at its legacy string assertion requiring the one-line call `get_usb_port_by_device(ndis_ifname`. The production fix intentionally captures result and errno across a multi-line call, then routes failed topology lookup into both WDM and TTY status paths; the failure was a stale workflow contract, not a compiler or unit-test failure.
- Reworked the workflow assertion to normalize source whitespace and verify the new lookup-result → status-normalization → physical WDM/TTY identity ordering, both fail-closed status assignments, QMI error propagation, and the new regression invocation. No production behavior changed.
- Exact-SHA XY-C1 firmware run #53265769886 on parent 23b638ccb1d25e75ff5bdcb01bf8556a56f472c9 was still building when polled; its final Build/TRX/artifact result remains pending. Hardware L4 is not verified. Previous XY-C1 L3 PASS #53264042349 applies only to unchanged production source SHA c7a6bad2de77c07c4ea3125d6442dec7fbee7139.

