## 2026-12-11 — Match exact xTun policy route-table names during start

- net_start() selected stale policy rules with substring index($0, "lookup " table), so table xTun could also match and delete policy rules for xTun_backup or xTun2. Replaced it with token-by-token lookup-name equality and numeric priority validation.
- Added regression input with three similar table names; only the priority using exact table xTun may be deleted.
- The 51b xTun run #48767299844 passed syntax and failed-status checks but the success subprocess inherited XTUN_NVRAM_FAIL_KEY=xTun_iface/status 48 from the previous test. This test-only follow-up clears those two variables for that child.
- In parallel, source SHA 32f exposed a malformed CLI regression block in xTun run #48766982692. The corrected test-only 51b commit rebuilds the full block; its exact Actions were pending at last poll. XY-C1 #48766982691 for source 32f had reached Build XY-C1; TRX/artifact pending.
- THIS COMMIT.

---

## 2026-12-11 — Repair xTun CLI regression block after exact-head test failure

- Source SHA 32f763ec17a6d340ef4338267408d7ebbabba949 passed POSIX syntax and earlier network-start, ACL, network-stop and idempotence tests, but xTun lifecycle #48766982692 failed at the newly inserted NVRAM/CLI block. Job log showed a malformed grep line split the words "must not configure routes" into separate path arguments; this was a test fixture assembly error.
- Rebuilt the entire block from the clean 515dae3 parent fixture. It tests first-error status 48 vs later net_stop 62, the actual stop subprocess status 49, successful status 0 and unknown command status 1.
- AI handoff #48766982756 PASS. Process inventory #48766982721 and XY-C1 #48766982691 were still running. The latter is the exact production source SHA 32f and should be followed through Build/TRX/artifact.
- THIS COMMIT.

---

## 2026-12-11 — Preserve xTun teardown and command-dispatch exit status

- Caller-level review found xtun_teardown() overwrote an initial checked-NVRAM failure with a later net_stop error instead of preserving the first error. It now retains the NVRAM status while continuing firewall cleanup, ACL deletion and daemon signalling.
- The top-level dispatcher invoked stop/start/restart but its final conditional returned success for most non-127 failures. It now resolves commands before invocation, preserves argument boundaries, and exits with the lifecycle function's exact status.
- Regression extends the status-48 case with later net_stop status 62, tests the actual xTun.sh stop process with status 49, checks successful stop status zero, and rejects an unknown command.
- Parent main SHA: 515dae3dfaa13f1d59e4b381ff3ba6ea06d0d392. Exact-head xTun, Process inventory, AI handoff and XY-C1 Build/TRX/artifact checks required after this source change. No local test/build claim.
- THIS COMMIT.

---

## 2026-12-11 — Add xTun package to exact-source XY-C1 firmware validation

- xTun lifecycle #48766147149, Process lifecycle inventory #48766147093, AI handoff #48766147111 and the seven triggered MiniUPnP/802.1x regressions all PASS on exact source SHA 432cbe44b477e8185cb856996dc7d6269f574cef.
- XY-C1 did not run for that source because its push path filter omitted trunk/user/xTun/**. The package Makefile's romfs target installs xTun.sh into firmware; add the full package path to the XY-C1 trigger so later xTun source changes get Build, TRX verification and artifact validation.
- The next source slice is a CLI dispatcher status propagation defect found in xTun.sh. No firmware L3 or physical-router L4 is claimed for prior xTun changes.
- THIS COMMIT.

---

## 2026-12-11 — Guard xTun chain cleanup when firewall detach fails

- Exact xTun run #48765434777 on 0f88a7f first exposed a test stub that ignored the production -t filter -S table argument; 54a1b2e corrected the assertion, but the fixture still needed independent nat/filter/mangle state to test idempotent cleanup accurately.
- net_stop now skips flushing/removing a chain if its parent jump could not be detached, preventing cleanup from silently weakening the still-active firewall. Independent tables and routes are still attempted and the first status is returned.
- The regression models hook removal and per-table state, retains the status-63 failure case, and verifies repeated stop on absent resources. The roadmap entry is compressed after AI check #48765434761 reported 131168 bytes against the 131072-byte cap.
- Parent main SHA: 54a1b2e02602fcca949395d7e58b618152bfed2d. Exact-head xTun, Process inventory and AI handoff checks are required.
- THIS COMMIT.

---

## 2026-12-11 — Fix xTun filter-cleanup assertion exposed by lifecycle CI

- The xTun lifecycle run #48765747948 on a6bb599 failed in the pre-existing production net_stop regression before reaching the new checked-NVRAM cases. The filter helper passes the explicit iptables table argument (`iptables -t filter -D FORWARD -j xTun`), but its test searched for a command without `-t filter`; the assertion was stale relative to the function's interface.
- Corrected the expected command line to match the actual table-qualified invocation. Shell syntax passed on the failing run; the remaining xTun lifecycle coverage must rerun on the corrected SHA.
- The same SHA's Process lifecycle inventory #48765747970 and 802.1x safety #48765747921 passed. AI handoff #48765748027 failed solely because the roadmap was 131,168 bytes, 96 bytes over its 131,072-byte hard limit; retain this as a separate documentation repair.
- Parent main SHA: a6bb599d6c944cf046929bfcf0cccf9e2481a3a2. No local shell test result is claimed.
- THIS COMMIT.

---

## 2026-12-11 — Make xTun distinguish failed NVRAM reads from empty configuration

- A direct audit of the bundled NVRAM CLI confirmed that legacy `nvram get` deliberately returns success even when `nvram_get_checked()` fails: the `get` branch only prints a non-NULL value and never sets the CLI error status. The explicit `get_checked` command is required to distinguish backend failure from a successfully absent/empty key.
- xTun previously performed eight unchecked legacy reads at script load. A backend failure could leave IFACE, CIDR, server, port, key, DNS and blacklist empty while the command returned success; `start` could then launch a malformed tunnel and mutate routes/firewall with incomplete configuration.
- Removed eager reads and added an all-or-nothing checked snapshot. Startup returns the first read status before daemon or network mutation. Teardown remains available during an NVRAM outage: it still attempts static firewall cleanup and daemon signalling, reports the read error, and skips interface-specific route changes while the route configuration is UNKNOWN.
- Updated the NVRAM test double to the checked CLI, added status-47 startup and status-48 stop failure regressions, and directly asserted that production `net_stop` skips route commands when configuration is unknown while still removing independent firewall hooks.
- Parent main SHA: 0f88a7fbc5baacc796a5931103b918c9ebd4a060. Exact xTun lifecycle, Process inventory and AI handoff workflows must pass on the new commit. No local shell execution or firmware build is claimed.
- THIS COMMIT.

---

## 2026-12-11 — Preserve xTun network teardown failures and idempotent stop

- net_stop() ignored iptables, route and policy-rule deletion failures; the trailing route-cache flush could mask an earlier error and make teardown report success while firewall/routing state remained.
- Teardown now checks live iptables/routing snapshots before mutation, propagates inventory and deletion errors, treats confirmed absence as a no-op, removes duplicate hooks with a bound, attempts independent cleanup stages, and returns the first error.
- The lifecycle regression injects NAT hook removal status 63, requires filter/mangle and route-cache cleanup to continue, and verifies repeated stop with absent resources succeeds.
- Parent main SHA: 10c81f8ccdf8cc588ce84ed7e77f6ae9f45a0172. Exact-head xTun lifecycle and Process inventory Actions are required after this commit. No local checkout or shell test claim.
- THIS COMMIT.

---

## 2026-12-11 — Correct xTun ACL regression fixture newline escaping

- The first xTun ACL workflow run #48764694516 failed at the new test with “ACL add hid an earlier ipset failure”. The production ACL function correctly processed the fixture as a single item because its host test had emitted literal backslash-n sequences instead of two newline-separated entries; the ipset stub also logged a literal escape sequence.
- Corrected the two POSIX `printf` formats to emit actual newlines. The network-start propagation regression passed in the same run; this correction changes the ACL fixture only.
- Parent main SHA: 891fe9cd200a892f1d75488f290952dc7e49a28a. Re-run the xTun lifecycle regression and inspect exact-head Process / AI documentation checks. No local test result is claimed.
- THIS COMMIT.

---

## 2026-12-11 — Preserve the first xTun ACL entry error

- Follow-up caller review found that `acl()` had the same status-masking pattern as the previous `net_start()`: its `while read` loop returned only the last `ipset` operation's status. A failed first blacklist entry followed by a successful later entry could let startup report complete ACL installation.
- Reworked ACL parsing to use `IFS= read -r`, quote the list path and every ipset argument, validate add/delete action, and retain the first failed ipset status while still attempting later entries. A missing optional list remains a successful no-op.
- Added production-function regressions for both add and delete: the first entry returns status 61/62, the second succeeds, and the function must retain the first error while proving both entries were attempted.
- Parent main SHA: dd26c71e30db2347fd2d45bbc80d0e833b303248. The xTun network-start fix at dd26c71 is pending its exact-SHA workflow result; this commit triggers a fresh xTun lifecycle validation for the combined state.
- THIS COMMIT.

---

## 2026-12-11 — Make xTun network setup fail on its first incomplete operation

- A caller-backed P1 defect appeared in the new xTun lifecycle path: `start()` now checks `net_start`, but the production `net_start()` ignored the status of sysctl, rp_filter writes, iptables/ipset and route commands, then returned the status of its final `ip route flush cache`. A failed firewall installation could therefore be reported as successful and prevent the caller's rollback.
- Added immediate status propagation for the ordered network setup, checked procfs writes, quoted interface/rule arguments, and checked route/rule discovery before mutation. Existing-chain reset operations are checked instead of allowing a later success to hide a failed flush/zero.
- Extended the xTun lifecycle fixture to call the real production `net_start()` against a temporary procfs root and injected command stubs. An injected NAT rule failure (status 53) must be returned unchanged and must prevent later POSTROUTING/routing operations; the ordinary start orchestration still uses its separate injected `net_start` stub.
- Parent main SHA: 21ed8de70520dfbca17a8e2519aa1dada1fdacfa. Exact xTun lifecycle, Process inventory and XY-C1 validation are required on the new SHA. No local checkout or firmware build claim.
- THIS COMMIT.

---

## 2026-12-11 — Keep the Adbyby firewall fixture compatible with checked NVRAM

- Exact-SHA Adbyby run #48763035040 on 91d44f1 passed the newly added checked-selector regression and all earlier lifecycle, process-identity, download and DNS publication tests, then stopped in `firewall_snapshot.sh` after the firewall/ipset postcondition marker.
- Root cause: that host fixture's fake `nvram` executable accepted only legacy `get`. After `adbyby_refresh_nvram_state()` correctly switched to `get_checked`, the mock's permissive catch-all returned success with empty values. The later blockip fixture then ran with an invalid configuration snapshot. This is a stale test double, not a failure of production NVRAM code.
- The fixture now maps `get` and `get_checked` to identical deterministic values. The source checker requires the checked form so a future lifecycle snapshot API change cannot silently leave this fixture stale. The dedicated lifecycle test separately injects checked-read status 41 and verifies no NVRAM write or daemon teardown.
- Parent main SHA: cf7dc743ef3903acf230fe93590cd60c19848169; concurrent xTun startup/teardown commits c6cae77 and cf7dc74 are retained unchanged. Process inventory #48763035049 and AI handoff #48763035051 PASS on 91d44f1. XY-C1 #48763035075 was still in progress at last poll. Exact-SHA Adbyby rerun and current-head CI remain to be checked.
- THIS COMMIT.

---

## 2026-12-11 — Fail closed when Adbyby restart cannot read checked NVRAM state

- `adbyby_refresh_nvram_state` used legacy `nvram get` for the enable selector and the rest of the restart snapshot. A backend read failure that the legacy getter presents as an empty value could pass the existing empty-selector allowance; restart would then stop the running daemon and treat the service as disabled.
- Switched all eight lifecycle snapshot reads to `nvram get_checked`, preserving the backend status before transient-state writes or daemon teardown.
- Extended `tests/lifecycle_lock.sh` to make the legacy getter succeed with an enabled value while the checked selector read fails with status 41. The regression requires status 41 to propagate and verifies there are no NVRAM writes, stop calls or replacement starts. Existing stop cleanup on read failure remains covered.
- Updated the source checker to require checked reads for all eight values and the regression marker. The existing Adbyby workflow already includes this test and checker.
- Parent main SHA: bbef7e1de7b36e41cd5e46952e19f3f8f40bca30. Exact-SHA Adbyby configuration/lifecycle, Process inventory and XY-C1 Actions are pending for the new commit. No local checkout/runtime test is claimed.
- THIS COMMIT.

---

## 2026-12-11 — Restore exact cross-session handoff contract headings

- AI handoff run #48759882266 on 37c044f failed because the handoff used a second-level cross-session heading, omitted the literal phrase “one atomic main commit”, and labelled the verification section “Verification state”. The validator requires the exact heading and wording, in addition to the end-of-session checkpoint that was restored in R15.
- Normalized the handoff headings and atomic-commit wording without changing production source or regression code.
- Latest product-source SHA 0320b7d: SQM regression #48760112187 PASS; Process inventory #48760112000 PASS; XY-C1 #48760112027 IN_PROGRESS at last check. L3 remains pending on exact Build/TRX/artifact completion.
- THIS COMMIT.

---

## 2026-12-11 — Repair SQM rollback regression splice and restore handoff checkpoint contract

- The R14 source guard commit was correct, but its start_status.sh insertion had split the existing successful-empty IFB fallback assertion, causing SQM #48759641764 to fail at shell syntax. Rebuilt the test from the complete parent fixture, kept the empty-result fallback assertion intact, and added the failed-query/no-cleanup/recovery-marker regression.
- AI handoff check #48759641933 also caught that the R14 checkpoint had omitted the mandatory end-of-session accuracy checkpoint. Restored the required section and retained the exact-SHA validation boundary.
- Both failures were identified from their actual Actions job logs. This correction changes the test harness and handoff only; the start-sqm production guard remains in the preceding main commit. New exact-head SQM, AI handoff, Process and XY-C1 runs must be checked after this commit.
- THIS COMMIT.

---

## 2026-12-11 — Fail closed when SQM startup rollback cannot verify IFB association

- start-sqm previously ignored a nonzero get_ifb_associated_with_if() status when sqm_start failed before populating DEV. An unreadable or unrecognized tc filter snapshot was then treated like an empty result, and rollback could delete the interface-derived IFB despite lacking evidence that it belonged to this shaper.
- The rollback path now distinguishes successful-empty discovery from a failed/UNKNOWN observation. On query failure it logs the tc status, skips destructive cleanup, retains the pre-published state marker for a later retry, and returns the original shaper-start status. An explicitly selected DEV and a successful-empty legacy fallback retain their existing behavior.
- Extended start_status.sh with tc-discovery status 46; the regression asserts no IFB-name fallback, no shaper cleanup, recovery-marker retention and preservation of the primary start status 17. Existing successful discovery/fallback cases remain covered.
- Parent main SHA: 3f35f1bcd511257278d9145a7e90fa4a159943b0. The exact-SHA SQM, Process inventory and XY-C1 runs on the new commit must be checked after push. Parent SQM #48759383040, Process inventory #48759383167 and XY-C1 #48759383078 were still IN_PROGRESS at last observation. No local checkout/test or new L3 claim.
- Historical SQM run #48758099039 failed because the test harness sourced defaults with nounset enabled while SCRIPT was unset; 9a881f4 and bdabda74 corrected the harness. The later SQM regression #48758965465 on 58d43cb passed.
- THIS COMMIT.

---

## 2026-12-11 — Validate complete mount-source paths before hotplug classification

- `services_stor.c::is_valid_storage_device()` previously accepted any `/dev/sd` prefix. A lookalike such as `/dev/sda-backup` cannot match a `/proc/partitions` row and could be mistaken for an ejected disk while the real backing device remained mounted.
- Added `storage_hotplug_device_path_is_valid()` to validate full `/dev/` sources against canonical SCSI/MMC names. The central mount filter and swap-mount lookup now share it. GNU89 policy cases cover valid SCSI/MMC paths, feature gating, malformed suffixes, prefix aliases, UUID/mapper aliases and unsupported NVMe names; the workflow contract binds both callers to the regression.
- Source/test/workflow commit: `fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405`.
- Exact-SHA Actions: storage hotplug #48749314895 PASS; NVRAM #48749315152 PASS; Process inventory #48749314906 PASS; storage workflow syntax #48749315357 PASS; workflow-size guard #48749315095 PASS. XY-C1 #48749314912 was IN_PROGRESS: host/source steps PASS, Build running, TRX/artifact pending. No local checkout/compiler; L3 NOT VERIFIED for fa22a4c; L4 NOT VERIFIED.

---

## 2026-12-11 — Match swap files to the deepest mounted filesystem

- Storage eject previously associated a swap-file path with any matching ejected ancestor mount, even when a deeper active mount shadowed that directory. The classifier now selects the deepest matching mountpoint before checking its backing device, preventing an unaffected nested disk's swap file from being passed to `swapoff()`.
- Source sequence: `ae297144967aab43d151378ebe26cb9e9570866c` (initial deepest-mount slice), `16ffa1b2b9c4869565eb64ce2cf6c6ee1bcf622e` (empty-string guard correction), `6aff16d6f77022129c63d1725c1d0e217e19df47` (device-aware lookup), `1c6be7b7fba0dde4eda95e402f22080db45c64ed` (source-contract sync), `0e7ab62616dadb78578ca805bdc5b0d68a28c9c5` (canonical swap-mount names), and `fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405` (shared full-path validation).
- Final exact-head storage hotplug regression #48749314895 PASS; XY-C1 #48749314912 still requires Build, TRX and artifact upload before L3 can be assigned. Physical-router L4 NOT VERIFIED.

---

## 2026-12-11 — Classify swap files by their deepest mounted filesystem

- `storage_ejected_swap_file_is_on_ejected_mount()` previously returned true when a swap-file path was below any ejected mount ancestor, even if a deeper mount on an attached disk shadowed that ancestor. This could unnecessarily `swapoff()` a swap file backed by an unaffected nested disk.
- The caller now selects the deepest matching mountpoint before testing whether that mount's device is absent. Added `storage_ejected_mountpoint_is_more_specific()`, cases for nested/parent/root depth, and a workflow source contract binding the production selection to the policy test.
- Source/test/workflow commit: `ae297144967aab43d151378ebe26cb9e9570866c`; follow-up `16ffa1b2b9c4869565eb64ce2cf6c6ee1bcf622e` corrected the helper's empty-string guard before validation.
- Exact final-SHA Actions last observed: storage hotplug #48747114267 IN_PROGRESS (eject regression pending); XY-C1 #48747114159 IN_PROGRESS (Build/TRX/artifact pending); process inventory #48747114265, NVRAM #48747114133 and HTTPD #48747114220 IN_PROGRESS; AP/router #48747114127 PASS. The previous ae297 run #48747037369 was cancelled after the follow-up push. No local host compile; no L3 claim for 16ffa1b. L4 NOT VERIFIED.

---

## 2026-12-11 — Close BCrelay daemon handshake and verify exact-source XY-C1 L3

- Production/test SHA `1a264be6348dd8881caca20840970dcfadacb0e6` corrects the vfork+exec EOF-success reader versus fork explicit-ack reader mapping in BCrelay. The fork fallback now cannot report ready when the child exits without a complete acknowledgement.
- Exact-source host checks on 1a264be: PoPToP #48744619426, PID-file #48744619353, Process inventory #48744619305 and NVRAM #48744619334 all PASS. XY-C1 #48744619292 completed Build + TRX verification + artifact upload PASS: artifact #16499734682, 13,001,337 bytes, SHA-256 `a726d2bf0f31e783b7862310dcd9d5ca5238f7acb6e1520c245781b2c782067a`. L3 VERIFIED for 1a264be only; physical-router L4 NOT VERIFIED.
- Forced-`HAVE_FORK` workflow syntax compile was repaired to pass the required autoconf definitions. On workflow-only validation SHA `f49c144b45f643eb43664af0647e533bdfd9ce1e`, PoPToP #48745904650 passed, including the fork fallback compile step; AI handoff #48745904661, HTTPD #48745904621 and workflow-size guard #48745904722 also PASS. The earlier compile attempt #48745357140 failed on missing defines and is superseded.
- The current main HEAD `f49c144b45f643eb43664af0647e533bdfd9ce1e` contains only workflow/docs changes after production/test SHA 1a264be; the frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Next P1 trace: select a distinct unclosed RC/PID 1 or service-lifecycle caller and trace its status through the final consumer. The preceding `start_services_once()` / `init_router()` aggregation review found no new defect; do not repeat it. No new source defect was committed in this checkpoint.

---

## 2026-12-11 — Repair required handoff section headings

- The AI handoff validator #48745577407 on `5916edffc4d4ed4df57167700b2967c6ebe8faa7` passed the atomic-main phrase check and then failed because the R11 section title did not contain the required literal `## Active task`. Renamed the active task heading and normalized the verification heading to the validator's required contract; exact-head validation must be checked again.

---

## 2026-12-11 — Correct BCrelay daemon readiness reader mapping

- CI-only commit `69aebd10503d992dc66b353d1577681f7270f42e` adds a GNU89 syntax-only compile of `bcrelay.c` with `HAVE_FORK` forced, independently compiling the fork fallback rather than relying on the target's selected daemon implementation. Exact-head PoPToP and XY-C1 runs were queued. The R11 AI handoff check #48745264148 failed on the missing literal `one atomic main commit`; the handoff wording was corrected in this checkpoint.

- The vfork/exec path has a close-on-exec status pipe: EOF means successful exec and must be accepted by bcrelay_daemon_read_child_status(). The fork fallback instead requires an explicit errno/zero record; EOF without that record is failure and must be rejected by bcrelay_daemon_read_fork_status().
- The prior production call sites were reversed, creating both a false daemon-start failure after successful uClinux exec and a false-success possibility when the fork child exited before acknowledging setup.
- 8a0d6fb7f0974b2e1d8fa172e445eb94d70d60cc separated the source-contract assertions by compile-time branch; 1a264be6348dd8881caca20840970dcfadacb0e6 corrected the production readers. Existing GNU89/ASan/UBSan regression cases cover EOF success, explicit fork acknowledgement, child errno, and unreported child exit.
- Exact-head Actions on 1a264be6348dd8881caca20840970dcfadacb0e6: PoPToP #48744619426 PASS; PID-file startup #48744619353 PASS; Process inventory #48744619305 PASS; NVRAM #48744619334 PASS. XY-C1 #48744619292 was still IN_PROGRESS at last observation: host/source-contract steps passed, Build was active, TRX/artifact pending. No L3 claim for this SHA yet; L4 NOT VERIFIED. Local checkout/harness unavailable in this environment.

---

## 2026-12-11 — LAN restart fail-closed hardening and exact XY-C1 L3 verification

- `9b1d69e` gates bridge teardown on successful DNSMasq stop plus a complete process scan proving ABSENT; `cfb0b0f` gates on MiniUPnP stop; `038102f` fails closed on logger (when remote syslog is stopped), LLTD, infosvr and networkmap stop errors and adds `lan_restart_policy.h` with GNU89/ASan/UBSan regression coverage.
- `6337774`, `0b495ed` and `9c75490` correct regression-checker ranges for the new early-abort paths. `a1fed90` restores through `restart_vpn_server()`; `647d114` removes a redundant direct MiniUPnP start so the existing firewall-success gate remains authoritative.
- Exact source SHA `647d114af7ef5a402d7c311f09250da8e13b20da`: DNSMasq #48738812030, Process inventory #48738812337, Process lifecycle #48738812281, NVRAM #48738812217, and the WAN DHCP/route, HTTPD, firewall, wireless, AP/router, IPv6, LAN, switch, watchdog and Samba workflows all PASS.
- XY-C1 #48738811886 on the same source SHA completed Build + TRX verification + artifact upload PASS. Artifact #16497519195, 13,001,446 bytes, SHA-256 `b7bbcfa1595075413cb04fadffc0c39b32ef48cf6a33c8955aed1a46b9de62cf`; TRX 13,048,107 bytes. L3 VERIFIED for this SHA only; physical-router L4 NOT VERIFIED.
- The docs-only `af8eb69` AI handoff check failed because the checkpoint clause was missing; `d8e0574` added the mandatory checkpoint and its exact-head AI handoff validation #48739548749 PASS. Current main is `d8e0574da6377cc4474b5da064ce88778e4dc89f`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Next: a new caller-backed PID 1/service-lifecycle status-loss defect only; avoid repeating already-completed startup and main/backup audits.

---

## 2026-12-11 — Make GPIO button transitions fail closed and report action failures

- `43bb70147e5424033cdab01247c44f8b5432c17b` captures and logs nonzero results from WAN disconnect/reconnect/toggle and shutdown actions.
- `91ba8e39deb59feb4f0f64198014464bff321c00` replaces the unchecked MAN `get_man_ifname()` read in WAN toggle with `get_wan_unit_value_copy_status()`. A valid empty optional `ifname` retains reconnect behavior; NVRAM read errors (including `ENODEV/ENXIO`) remain errors and cannot be misclassified as a missing interface. Added GNU89 policy coverage for the distinction.
- `0190607cac2d467ac1a1fa147a7127614b6f66b8` repairs the regression checker variable name. `c68a638d44943ee7c251d6adb8e94c6fdcbffd28` captures USB safe-removal and custom button-script statuses. `987a8d614a624485b82ff1306faeb8e6811ed273` moves the common status logger definition before its first caller, fixing the source checker’s function-body resolution.
- Exact-head GPIO #48734484820 PASS (GNU89 daemon, factory-reset, timing, WAN fail-closed policy, caller postconditions); Process inventory #48734484785 PASS; HTTPD #48734484960 PASS; wireless #48734484847 PASS; AP/router #48734484906 PASS; NVRAM audit #48734484796 PASS. XY-C1 #48734484822 on source SHA `987a8d614a624485b82ff1306faeb8e6811ed273` remains IN_PROGRESS: Build not yet complete, TRX verification and artifact upload pending. No current L3 claim; physical-router L4 NOT VERIFIED.

---

## 2026-12-11 — Repair Python syntax in optional-daemon checker anchors

- The prior checker edit wrote literal newlines inside two Python double-quoted search strings, producing a SyntaxError before the Process lifecycle test could run. The correct source must contain the two-character Python escape `\\n`, which evaluates to the function-definition newline at runtime.
- Restored valid escaped-newline literals for both function anchors. This is checker-only; production source and the new factory-reset recovery change are untouched. Exact-head Actions pending.

---

## 2026-12-11 — Keep factory-reset rstats recovery visible on NVRAM read failures

- Found that `btn_reset_restore_rstats()` first called legacy `nvram_match("rstats_enable", "1")`. That API collapses a failed NVRAM backend read to false, silently skipping recovery after `mtd_storage.sh erase` has stopped rstats. The existing `start_rstats()` already performs the checked tri-state configuration read and returns/logs a backend error.
- Removed the redundant unchecked pre-gate. The recovery path now always delegates to `start_rstats()`, which starts only when enabled, does nothing when the key is readable and disabled, and reports unknown configuration as an error. Updated the GPIO lifecycle source contract to forbid the legacy pre-gate. Exact-head Actions pending.

---

## 2026-12-11 — Correct the optional-daemon checker newline anchors

- Exact Process lifecycle run #48724569556 on `5af2f064ceb78385d0811c8a979320870a309de7` passed all optional-daemon policy compilation/runtime checks and earlier lifecycle regressions, then failed only because the checker still searched for a literal backslash-`n` in the two C function anchors. The prior correction accidentally retained the escaped sequence.
- Replaced both anchors with actual newline characters between the full function signature and opening brace. This avoids forward declarations and targets each implementation body. No production code changed; exact-head Process lifecycle rerun required.

---

## 2026-12-11 — Correct optional-daemon source checker function anchors

- Exact process lifecycle run #48724212763 on `afb7257814ed477d18e078ee5320b831add0b348` passed the new optional-daemon GNU89/ASan/UBSan policy test and related RC regressions, then failed in `check_optional_app_start_status.py`: function extraction searched for the literal two-character sequence `\\n` before the definition.
- Changed both function anchors to include the actual definition terminator `)\n{`, avoiding the forward declaration and selecting the implementation body unambiguously. No production code changed in this checker correction; exact-head rerun required.

---

## 2026-12-11 — Include the string declarations used by the optional-daemon regression

- A local source review immediately after the errno-preservation commit found the new test also calls `strcmp()`; added its required standard declaration so the workflow's GNU89/`-Werror` compile is self-contained.
- Exact-head Actions remain the authoritative compile/runtime result; no production source changed.

---

## 2026-12-11 — Preserve optional-daemon UNKNOWN-start errno across logging

- `optional_daemon_start_status()` correctly rejected an UNKNOWN process inventory but set `errno` before calling `logmessage()` and returned without restoring it. Logging I/O could therefore replace the authoritative scan error before lifecycle wrappers propagated it.
- Added a callback-based policy helper that preserves the scan error (or EIO fallback) across diagnostics; its GNU89 regression injects a logger that deliberately changes errno. Extended the process-lifecycle source contract to enforce the production helper/callback ordering.
- Exact-head Process lifecycle and firmware checks pending; no firmware L3 or physical-router L4 claim.

---

## 2026-12-11 — Normalize C whitespace in the runsvdir retry contract

- Exact BusyBox run #48723760224 on `85e2222df243edf5cb06856ba5ad11fef96ed141` passed all three GNU89/ASan/UBSan policy compile/runtime steps, then failed the source checker: the checker expected the multiline C call `runsvdir_keep_rescan_pending(...)` to occupy one line.
- The corrected contract whitespace-compacts both production source and each individual error branch before checking call count/order. This keeps the assertion tied to the two actual root-access failure branches without depending on C formatting. Exact-head rerun required.

---

## 2026-12-11 — Make runsvdir retry checker branch-scoped

- The first exact-head static checker draft encoded newline/tab escapes one level too deeply, so it searched for literal backslash characters instead of the source's actual line breaks. Replaced that formatting-sensitive assertion with branch-scoped checks that locate each root-access error diagnostic and verify the retry-latch update occurs in the same `else` branch before logging.
- Production code and GNU89 policy tests are unchanged from `85e2222`; exact-head Actions on the correction commit will re-run the static integration contract and all configured host regressions.

---

## 2026-12-11 — Retry runsvdir scans after service-root access failures

- Found a missed-change path in the runsvdir event loop: if `stat(svdir)` or the subsequent `chdir(svdir)` failed, `need_rescan` was left clear. When the same directory later became accessible with unchanged inode/mtime, the loop could skip `do_rescan()` and miss service additions/removals made while it was unavailable.
- Both root-access failures now retain the rescan latch; the one-second retry path remains active until a complete scan succeeds. Added a shared sticky-latch policy, GNU89/ASan/UBSan regression for success/failure and prior-pending cases, and source integration assertions for both failure branches.
- Exact-head BusyBox runsvdir Actions pending; no MIPS/uClibc or physical-router validation claimed.

---

## 2026-12-11 — Harden the extracted Shadowsocks CLI regression harness

- Corrected the test's case-selector quoting to use a fixed-string lookup and ensured the stub event logger uses a single shell printf newline escape. The test still executes the exact production CLI case block while rewriting only the cache-drop redirection to a host-side log marker.
- Exact-head runtime and syntax Actions are pending; no production script changes in this test-harness correction.

---

## 2026-12-11 — Exercise Shadowsocks stop/restart/reserver status at the CLI boundary

- Added a host regression that extracts and executes the real `case $1 in` CLI block with stubbed `ssp_close`, `ssp_start` and `ressp`. The three shutdown actions inject distinct statuses (61/62/63) and assert the exact status escapes while no cache drop or restart/reserver action runs.
- The only test-harness substitution replaces the privileged `/proc/sys/vm/drop_caches` redirection with a log marker; the actual shutdown gates and action order remain the production source text. GNU shell syntax and exact-head Actions pending.

---

## 2026-12-11 — Keep Shadowsocks CLI shutdown status through all actions

- Exact-head Shadowsocks run #48721847219 on `eab13964ef36a0e1ccda69e6c68434ce7215c24b` passed shell syntax, startup/shutdown runtime, DNSMasq directive cleanup, process lifecycle and adblock publication tests; only the source checker failed because its old CLI assertion still required `if ! ssp_close; then exit 1`.
- Updated the per-action source contract for `stop`, `restart` and `reserver` to require a non-negated `if ssp_close`, capture of the exact status in the `else` branch and `exit "$close_status"` before follow-up actions. The production CLI code already preserves that status; this is a validation-only correction. Exact-head rerun required.

---

## 2026-12-10 — Propagate Shadowsocks shutdown status through CLI commands

- The tri-state/first-status fix also needs to survive the final shell command boundary: `stop`, `restart` and `reserver` previously used `if ! ssp_close; then exit 1`, discarding the precise status before `eval()` returned it to the RC service wrapper.
- These branches now capture the failure in the `else` arm of a non-negated `if` and exit with the same status. The source checker verifies all three command paths and rejects the old flattening form.

---

## 2026-12-11 — Align Shadowsocks source checker with status-preserving shutdown gate

- Exact-head Shadowsocks lifecycle run #48721138284 on `e3badf1fa832b071f59627bd1947c350de253638` passed shell syntax, startup/shutdown runtime regression, DNSMasq cleanup, process lifecycle, and adblock publication tests, then failed only at the Python source checker: it still expected the superseded `if ! kill_process; then / return 1` sequence.
- Updated the ordering contract to the new production flow: `if kill_process; then`, capture `command_status=$?`, return that exact status, and only then proceed to `rm -rf /tmp/cdn` and cleanup. No production script change in this correction; exact-head rerun required.

---

## 2026-12-10 — Preserve Shadowsocks process-stop tri-state and first error

- `kill_process()` previously collapsed every monitor/daemon stop failure to status 1, even though the process inventory returns status 2 for UNKNOWN and may return a concrete signal/wait error. The second stop error could also overwrite the useful first failure if aggregation were extended incorrectly.
- It now attempts both process groups and preserves the first non-zero status exactly. `ssp_close()` logs that status and returns it unchanged while still preserving firewall, DNS and cgroup state on an incomplete shutdown.
- Expanded the startup/shutdown regression to exercise the production `kill_process()` implementation with monitor UNKNOWN + daemon error, daemon-only error, and the shutdown gate. Added source contracts for first-status preservation. Exact-head Shadowsocks lifecycle Actions pending.

---

## 2026-12-11 — Restore mandatory handoff checkpoint contract after R8 validation

- Exact R8 documentation workflow #48719835410 failed because the rewritten root handoff contained a checkpoint subsection but omitted the validator's required literal contract: `Mandatory handoff checkpoint` plus `The checkpoint is mandatory; a document edit is conditional.`. This was a documentation-contract failure, not a source/test regression.
- Restored the exact checkpoint marker and added the required cross-session atomic-commit/context-exhaustion wording. A contract cross-check also aligned the accuracy condition verbatim with the validator's `are already accurate` requirement before the next exact-head run. The new AI handoff run must confirm the final text; do not claim it passed until Actions confirms it.

---

## 2026-12-11 — Fix compacted USB printer exec-error token

- Exact USB storage run #48718964064 exposed the last checker typo: it removes all whitespace from the extracted C function, but the search token still contained a space (`return saved_exec_error;`). The source and all preceding USB printer compile/regression steps passed; the failure was only this static-check token mismatch.
- Corrected the token to `returnsaved_exec_error;`, matching the whitespace-compacted source. Exact USB storage run #48719398444 on HEAD `128bc6c` completed SUCCESS, including the USB printer exec-pipe bounded I/O regression; no checker failure remains. Exact-head AI handoff #48719398504 also PASS. Eleven triggered workflows on `128bc6c` all completed SUCCESS. Its XY-C1 run #48719398449 correctly skipped Build/TRX/artifact because this was a checker/log-only commit; firmware L3 remains attached to production SHA `0a20910`.
- Exact-source XY-C1 run #48717985965 on production SHA `0a20910c26c1a8679eb00ae68a16fc7b1d64652d` completed SUCCESS: Build, TRX verification and artifact upload all passed. Artifact #16489023892 contains `TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261211.trx` (13,047,623 bytes); artifact ZIP 13,000,824 bytes, SHA-256 `bd44c36332dbd96924793aa2a45343ac9b5382ff525791b35edda38216accf28`. L3 applies to production SHA 0a20910 only; L4 remains NOT VERIFIED.

---

## 2026-12-11 — Correct USB printer checker body boundary

- Follow-up exact run #48718660083 showed the source-check helper `body()` deliberately returns a C function body without its outer closing brace. The previous checker boundary incorrectly expected that brace after the full exec-error return. This was a test-source extraction assumption, not a production failure; all preceding storage and BusyBox steps had passed.
- The exec-error/partial-frame source checks now split at the in-body token `return saved_exec_error;` without expecting the outer brace. The partial branch is then bounded by its own final `errno=EIO;`. Exact-head USB storage rerun required.

---

## 2026-12-11 — Repair USB printer SIGCHLD contract boundary

- Exact USB storage run #48718156634 reached the updated source checker and failed because it searched for a whitespace-bearing comment phrase inside a whitespace-compacted C function. The production source and the child-reap regression steps had passed up to that checker.
- Replaced the comment-text boundary with stable executable C tokens: the full exec-error branch ends at `return saved_exec_error;`, and the partial-frame branch is checked through its final `errno=EIO;`. This preserves branch-specific mask-restore assertions without depending on comments or formatting. Exact-head rerun required.

---

## 2026-12-11 — Order USB printer SIGCHLD source contract after source extraction

- The first USB child-reaper source-contract draft referenced `usb_start` and `terminate_call` before their extraction/definition. Moved the SIGCHLD ordering assertions below the original USB read-error extraction so the checker validates production code rather than failing with a Python name-resolution error.
- No production code changed in this correction; exact-head storage and process lifecycle workflows must exercise the reordered checker.

---

## 2026-12-11 — Close SIGCHLD reaper race in USB printer child rollback

- Follow-up review found PID 1's SIGCHLD handler drains `waitpid(-1, WNOHANG)`. Without masking SIGCHLD across the USB launcher handshake, that handler could reap the direct child before the read-error cleanup calls `kill(child, SIGKILL)`; a rapidly reused PID could make the kill target an unrelated process.
- The launcher now saves the caller's exact signal mask and blocks only SIGCHLD before `fork()`. The child uses the existing `rc_child_signal_reset_status()` to restore its own empty mask before exec. The parent keeps SIGCHLD blocked until it has either reaped the exact failed child or confirmed exec success, then restores the original mask on every parent return path.
- Added GNU89 policy tests for exact caller-mask restoration (both originally blocked and unblocked states) and assertions that kill/wait callbacks execute only while SIGCHLD is blocked. The source contract enforces block-before-fork and reap-before-unblock ordering. Exact-head Actions pending.

---

## 2026-12-11 — Update PID 1 notification-queue contract for logged optional script failures

- Exact-head PID 1 notification queue run #48717422649 failed only because its inline checker still required `start_detached_script()` to return `rc_detached_exec_start()` directly. The helper now intentionally records the return status, reports nonzero launch failures, restores errno after logging, and returns the original status.
- Update the inline workflow contract to validate that exact ordering while retaining the two optional call-site checks. Production behavior remains optional/nonfatal; this is a checker-only repair. Rerun notification queue and all dependent lifecycle workflows on the new SHA.

---

## 2026-12-11 — Log failed optional detached startup-script launches

- `init_router()` launched `/etc/storage/started_script.sh` and `/usr/bin/autostart.sh` through `start_detached_script()` but intentionally ignored the helper's return value to keep these user-provided scripts optional. The helper returned precise launch failures, yet emitted no diagnostic, leaving missing executables, fork failures, session-setup errors and exec failures invisible during boot.
- Keep the optional/nonfatal boot behavior unchanged, but log every failed launch with its script path and status. Capture the authoritative errno (falling back to the returned status) before logging and restore it afterward so logging I/O cannot obscure the launch error.
- Extend the PID 1 boot source contract to check status → errno capture → diagnostic → errno restore ordering and both optional call sites. The existing process-lifecycle workflow compiles PID 1 policy regression tests and runs `check_dev_init_boot.py`; exact-head Actions pending. No firmware L3/L4 claim.

---

## 2026-12-11 — Reap USB printer launcher after exec-pipe read failure

- `start_usb_printer_daemon()` had a cleanup hole: a hard/bounded-EINTR failure reading its close-on-exec pipe entered process-name rollback without terminating or reaping the exact `fork()` child. The child may still be between fork and exec (invisible to daemon-name inventory), or may already have exec'd; a pre-exec child could survive and an exited direct child could remain a zombie.
- The read-error path now sends SIGKILL to the direct child, retries bounded signal/wait EINTR, reaps it, treats ESRCH/ECHILD as already gone, and then performs the existing process-name rollback for any daemonized descendant. Non-ESRCH kill failures do not enter a potentially blocking wait; the primary read error remains authoritative and cleanup failure is logged.
- Extended the existing GNU89 ASan/UBSan child-reap policy suite with injected kill/wait errors, bounded EINTR, ESRCH/ECHILD and a real running-child SIGKILL/reap test. Extended the storage source contract to enforce exact-child cleanup before daemon-name rollback. Exact-head Actions pending.

---

## 2026-12-11 — Assert successful detached workers own their session

- The new detached-exec contract fails closed when child `setsid()` fails, but its success-path test previously proved only that the worker stayed alive after the parent returned. It did not assert that the worker actually became a session and process-group leader.
- Extend the running-worker regression to require both `getsid(child) == child` and `getpgid(child) == child`; add a source contract so future changes cannot silently remove these checks. The existing process-lifecycle workflow compiles and executes this test under GNU89 sanitizers. Exact-head Actions pending.

---

## 2026-12-11 — Fail closed when detached worker session creation fails

- The detached exec child previously ignored `setsid()` failure and still executed the requested worker in the caller's inherited session/process group. That silently violated the helper's detached-session contract.
- Route session creation through the existing close-on-exec error handshake. A failure now reports the original errno to the parent and exits before exec; successful behavior and existing read/kill injection remain unchanged.
- Added a deterministic GNU89 regression with an injected `setsid()` EPERM, asserting the parent receives EPERM and the child exits before executing `/bin/true`. Exact-head process lifecycle Actions pending.

---

## 2026-12-11 — Align storage caller contract with explicit optional-daemon stop wrappers

- The exact-head USB storage hotplug workflow #48714944851 on `14db7177c95f0fbc826cf38748be0778434d683c` passed the C policy/sanitizer tests and the wider storage caller graph, then failed in `check_storage_safe_remove.py` because its source contract still expected vlmcsd/iperf3 to nest `eval()` directly inside `optional_daemon_stop_status()`.
- The updated wrappers intentionally clear stale errno, save the shell stop result in `command_status`, and then pass it to the identity-bound postcondition helper. Update the storage checker to assert that exact ordering while retaining the inline-expression contract for other daemons. No production behavior changed in this follow-up; rerun the exact-head storage workflow.

---

## 2026-12-11 — Preserve optional-daemon stop errno across diagnostic logging

- The stop postcondition helper now saved the authoritative command/postcondition error and assigned it to `errno` before calling `logmessage()`, but returned without restoring it. Logging implementations may perform I/O and can change the thread's errno, silently defeating the helper's explicit errno-preservation contract for its callers.
- Keep the failure code in `failure_errno`, expose it during logging, then restore it immediately after the diagnostic call. Extend the production source contract to require both the pre-log assignment and the post-log restoration, in that order.
- This is a narrow follow-up to the optional-daemon stop-error fix; the policy's precedence remains unchanged. Exact-head Process lifecycle Actions are pending for this commit.

---

## 2026-12-11 — Normalize whitespace in optional-daemon errno regression contract

- Exact-head Process inventory and lifecycle run #48714098430 on `e41752afadc7182f5b6844666bf9375e703169ab` compiled and ran the updated GNU89 ASan/UBSan optional-daemon policy test successfully, then failed only in the Python source checker because its test-case token comparison did not remove C formatting whitespace.
- Normalize the policy-test source before checking multi-line assertion tokens. The production logic is unchanged; the next exact-head process-lifecycle run must verify the corrected source contract.

---

## 2026-12-11 — Match the multiline optional-daemon stop definition in its source contract

- Corrected the checker signature literal to use the actual newline and indentation in the C function definition. The prototype is single-line, so the multiline signature deliberately skips it and prevents the body extractor from binding to an unrelated later function.
- This is a source-checker-only follow-up to `a51c569de4be02b1a99b6e3c3dd554be88fe54a3`; exact-head process-lifecycle workflow is still being checked. No production behavior changed and no firmware/device claim is made.

---

## 2026-12-11 — Preserve primary stop errno across optional-daemon postcondition scans

- `optional_daemon_stop_status()` verifies a daemon's absence after the stop command. When the command failed and the follow-up process inventory was UNKNOWN, `optional_daemon_presence()` overwrote the command's `errno` with the scan error even though the function continued returning the command failure status. The aggregate stop path therefore retained a mismatched primary errno.
- Capture the command errno before scanning and use a tested failure mapping: preserve the command errno (or EIO fallback) when the command failed; otherwise report the UNKNOWN inventory error, EBUSY for a still-running daemon, or EIO for an invalid state. Clear errno before the vlmcsd/iperf3 stop launchers so stale prior errors cannot masquerade as command errors.
- Added policy regression coverage for command-error precedence, errno-less command failure, inventory-only failure, RUNNING postcondition and invalid state. Wired the source-order assertion into the existing optional-app lifecycle checker; the existing process-lifecycle workflow already compiles the sanitizer test and runs the checker. Exact-head host CI pending; no firmware L3/L4 claim.

---

## 2026-12-11 — Keep runsvdir services alive when directory stat fails ambiguously

- `do_rescan()` marked every tracked service directory as gone before scanning. A `stat(d_name)` error then only logged and continued; after a partial scan the teardown loop treated that entry as removed and sent `SIGTERM` to its `runsv` process. A transient `EACCES`, `EIO`, or `EINTR` could therefore stop a live service even though the directory inventory was incomplete.
- Added a narrow policy that treats only `ENOENT` / `ENOTDIR` as evidence of disappearance. Other stat failures now close the directory and abort the scan before the stale-service termination loop; the caller retries promptly and leaves existing service state intact. Entries that actually vanished during the scan continue through the normal removal path.
- Added GNU89 ASan/UBSan boundary coverage for disappearance versus uncertain errors, and extended the runsvdir integration checker/workflow to enforce that incomplete scans return before service teardown. Exact-head validation is pending for the resulting commit; the previous runsvdir SIGCHLD/control-signal tests remain unchanged.

---

## 2026-12-10 — Reject malformed WAN NAT form values before NVRAM writes

- The authenticated HTTPD apply path stored the submitted `wan_nat_x` string unchanged but derived `sw_mode` with `atoi()`. Values such as `1junk` were silently coerced to enabled while remaining malformed in NVRAM; the checked router-mode update parser rejects that same value, so the subsequent netfilter refresh could fail after persisting a broken setting.
- Added a strict canonical boolean parser (`0` or `1`) and invoke it before current-value comparisons and before either the raw `wan_nat_x` or derived `sw_mode` write. Rejected requests now fail without mutating either key.
- Added a GNU89 ASan/UBSan regression for valid, malformed, out-of-range and NULL inputs, and extended the router-mode source checker/workflow to prove validation order and run the regression. Local host compile/run: PASS. Exact-head router-mode NVRAM update #48712765355 and Process lifecycle #48712765637 completed PASS. XY-C1 #48712765394 remained IN_PROGRESS at Build XY-C1 when checked; TRX/artifact steps were pending. AI handoff #48712765449 failed only because SESSION_HANDOFF.md exceeded 64 KiB; R7 compresses the active handoff. No current-SHA firmware L3 or physical-router L4 claim.

---

## 2026-12-11 — Retry networkmap refresh when the snapshotted daemon generation exits

- Exact-head Actions on source SHA `cd2fba1011466228747e4a3df15c39bff19b11a6`: Networkmap signal lifecycle #48711590364 PASS; Process inventory/lifecycle #48711590795 PASS; NVRAM transaction boundary #48711590857 PASS; AP/router mode #48711590408 PASS; AI handoff contract #48711590534 PASS. XY-C1 Firmware Validation #48711590743 remained IN_PROGRESS at Build XY-C1; TRX verification and artifact upload were not yet confirmed.

- The identity-bound refresh helper preflighted each PID/start-time correctly, but returned success when every revalidated process had disappeared or every targeted `kill(SIGUSR1)` lost the race with exit (ESRCH). In that window no daemon received the refresh and `restart_networkmap()` falsely reported success while the map worker could be absent.
- The helper now reports ESRCH when zero signals were delivered. The lifecycle-locked restart path performs a bounded three-attempt fresh inventory: a confirmed ABSENT state starts a replacement through the existing checked startup path; RUNNING receives a new identity-bound signal; UNKNOWN still aborts without signalling. A continuously churning generation fails with EAGAIN instead of claiming refresh success.
- Extended the GNU89 sanitizer policy regression for all-ABSENT revalidation, ESRCH on every signal, and mixed ESRCH plus a successful signal to another live process. The networkmap Actions workflow already watches these production, test, policy and checker paths; exact-head Actions results are pending.

---

## 2026-12-11 — Preserve atomic kernel callers in NVRAM compaction

- A compatibility review caught that `nvram_set()` is exported to kernel modules. Replacing its original `GFP_ATOMIC` compaction scratch allocation with unconditional `vmalloc` would introduce a sleep into an API whose existing implementation was deliberately non-sleeping.
- Split the caller contract explicitly: the userspace ioctl SET path runs in process context and opts into vmalloc-backed scratch storage; the exported kernel `nvram_set()` path retains `GFP_ATOMIC` storage. Both paths allocate outside `nvram_lock`, revalidate the arena before copying, and scrub then release scratch memory with the matching allocator.
- Added allocator-selection regression cases and source checks for both entrypoints so future changes cannot accidentally route the exported API through a sleeping allocation. Exact-SHA NVRAM transaction boundary audit #48710263454 completed PASS, including compaction policy and unlocked snapshot sizing/retry coverage. XY-C1 firmware validation #48710263480 was still IN_PROGRESS at the Build XY-C1 step when this log was updated; TRX verification and artifact upload remained pending.

---

## 2026-12-11 — Require NVRAM scratch allocation after the sampled-size unlock

- Tightened the compaction source contract so it identifies the unlock after reading `nvram_offset`, rather than accidentally matching the early-error branch's unlock. The assertion now proves the normal sampled-size path releases `nvram_lock` before calling `vmalloc`; this prevents a false-positive if a future edit leaves the lock held on the allocation path.
- Regression-only follow-up to `252cf49619c1fd55c1d19e8a8e746b6bf0545ba0`; exact-SHA NVRAM and firmware workflows on the source commit were still running when this assertion was strengthened.

---

## 2026-12-11 — Allocate NVRAM compaction snapshots outside the spinlock

- The kernel NVRAM SET path previously attempted a full copy of the append-only value arena with `kmalloc(old_used, GFP_ATOMIC)` while holding `nvram_lock`. Large or fragmented arenas can make this high-order atomic allocation fail even though the reclaimable live values fit comfortably in the arena.
- Compaction now samples the required size under the spinlock, allocates a sleepable `vmalloc` snapshot after releasing it, then reacquires the lock and revalidates the current arena size before reading or moving any tuple. If concurrent SET activity grows the arena beyond the allocated snapshot, the attempt scrubs/releases its scratch image and retries with the new size. The actual tuple validation and relocation still happen under the lock, preserving pointer and `val_tmp` consistency.
- `nvram_set_temp()` now releases `nvram_lock` before invoking compaction and reacquires it only for the retrying SET. Added snapshot-capacity boundary regression cases and source-order contracts for the allocation, revalidation, retry and sensitive-buffer cleanup paths.
- Host regression and exact-SHA Actions results are pending for the resulting commit; no firmware or device-level claim is made here.

---

## 2026-12-11 — Update the embedded mdev workflow's PID 1 alarm contract

- Exact `f6e25b5e3e56397cb33ed892c0cace7654c317e2` mdev-security run #48701488311 passed the standalone mdev staging/cleanup test and the PID 1 signal-policy compile/run before failing its inline Python source-contract step. That embedded contract still expected two direct `alarm(INIT_MDEV_RETRY_DELAY_SECONDS)` calls even though production now deliberately routes them through the checked `init_schedule_alarm_earliest()` wrapper.
- Updated the one inline copy in `.github/workflows/init-mdev-security.yml` to assert exactly two calls to the wrapper, keep SIGALRM handler-before-scheduling order, and verify the checked wrapper plus precise ITIMER_REAL policy and sub-second regression. This was the remaining mdev-specific duplicate missed by both edits to `scripts/check_dev_init_boot.py`.
- The checker, mdev workflow and `dev_log.md` are committed together. The exact f6e reruns for mdev #48701488311, AliyunDrive #48701488198 and Process lifecycle #48701488143 were still pending/failed as described in the corresponding exact-head run records; these must be checked again on the new SHA. Firmware status remains separate; no L3 or L4 claim is made here.

---

## 2026-12-11 — Match PID 1 mdev checks to the checked init alarm wrapper

- Exact `02c8d9d90fddbb2da9db57aedd072bf845a48ebd` Actions exposed a second stale assertion in the four duplicated blocks of `scripts/check_dev_init_boot.py`. The source commit `7784a0a9` correctly routes both mdev retry points through `init_schedule_alarm_earliest()`, which checks and logs the shared `getitimer/setitimer` helper status; the checker still counted calls to the lower-level helper with the now-removed `alarm` callback.
- PID 1 mdev security #48701367378 failed only at this obsolete call-count assertion after the new test-name assertion had been corrected. Updated all four duplicate copies to require exactly two calls to the checked init wrapper, verify its definition, and keep the precise shared-policy comparison and regression checks.
- The same `check_dev_init_boot.py` is watched by Process lifecycle, AliyunDrive WebDAV and mdev-security workflows. Exact-head reruns on this checker-only commit are required to close the remaining source-contract failures. At last poll, 02c8d9d Process lifecycle #48701367397, AliyunDrive #48701367349 and firmware XY-C1 status were pending; mdev #48701367378 was the only completed failure reported so far.
- No firmware L3 claim: XY-C1 #48701019774 was still in progress on production SHA `7784a0a`; this commit only changes checker and log files. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-11 — Preserve sub-second PID 1 deadlines and synchronize duplicate boot contracts

- Production commit `7784a0a9d1234a1f4d69eabca1202b1a3d226ce0` corrected a real timing defect in the earlier `alarm()`-return scheduler: remaining ITIMER_REAL time is rounded to whole seconds by `alarm()`, so a deadline at 4.999999 seconds could be reported as 5 and then be postponed by a new five-second request. PID 1 now compares the exact `getitimer(ITIMER_REAL)` value and only replaces the timer when the requested deadline is strictly earlier; `setitimer` and all callback errors are checked.
- The GNU89 PID 1 signal regression now exercises exact sub-second boundaries (4s+999999us, 5s, 5s+1us, 1.5s), replacement and preservation, zero delay, invalid callbacks, get/set failures and errno-less failures. The source commit also converts both init retry paths and RC hotplug/queue retries to the common checked scheduler.
- Exact-head Actions on `7784a0a9` exposed another checker-only mismatch: three PID 1 boot-contract workflows still expected the previous test name `test_pid1_alarm_schedule_preserves_earliest_deadline`. The actual test was renamed to `test_pid1_alarm_schedule_uses_precise_deadlines`; each of the four duplicated blocks in `scripts/check_dev_init_boot.py` now pins the new test and the precise helper/comparison implementation. PID 1 mdev #48701019433, AliyunDrive #48701019712 and Process lifecycle #48701019511 all failed at this stale assertion, not at the alarm policy regression. This follow-up is expected to rerun those workflows on one exact SHA.
- XY-C1 firmware validation #48701019774 on production SHA `7784a0a` was still in progress at the last poll. Firmware Build/TRX/artifact status is therefore PENDING; no L3 claim is made. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-11 — Align PID 1 retry checker with shared earliest-alarm scheduler

- Exact production source SHA `e15b391878f205ac30e60d10dc8118feaa5635bf` extracted shared timer ownership into `pid1_signal_alarm_schedule_earliest()` and converted both mdev retry scheduling sites. The GNU89 PID 1 signal policy already has an injected alarm regression covering an existing earlier deadline, equal/later deadlines, earlier new deadlines, zero delay and NULL setter.
- Exact e15 Actions exposed stale source contracts in `scripts/check_dev_init_boot.py`: its duplicated PID 1 boot checks still required two direct `alarm(INIT_MDEV_RETRY_DELAY_SECONDS)` calls and compared the raw-call position. This was a checker mismatch, not a C regression; the PID 1 signal-policy executable and mdev runtime/source tests passed before the assertion.
- Updated every duplicated checker copy to require the two shared-helper calls, verify the helper implementation and alarm regression, and retain the existing signal-installation-before-scheduling and deferred-state-before-hotplug ordering assertions. Process lifecycle, AliyunDrive WebDAV and mdev-security workflows all watch this checker on push and pull_request, so the single atomic checker commit will rerun all three exact-head suites.
- e15 WAN checker was separately corrected on descendant `c446ddf1bc889132a8438368167e9ad52a725e11`; WAN gateway ARP socket stability #48700383152, AI handoff #48700383227, HTTPD security #48700383203 and workflow-size guard #48700383191 PASS on c446. e15 still had four source-check failures at last poll (WAN raw-format assertion fixed on c446; three failures share this stale PID 1 assertion) and XY-C1 #48700254057 remained in progress. No firmware L3 claim is made.

---

## 2026-12-10 — PID 1 notification lost-enqueue race fixed and XY-C1 L3 verified

- Production commit `4a76ac4ced37e667e73154d4a958b7e11c374e58` fixed a real race: PID 1 formerly validated/unlinked notification markers without the producer flock, permitting a concurrent enqueue to be coalesced and lost. The consumer now locks around validation/removal and releases before dispatch.
- Test commit `95c3467f4baa491ac524aa4bcec8c10491865859` added forked consumer/producer contention coverage and a source-order contract. Queue #48692938427 PASS; HTTPD #48692938375, Process lifecycle #48692938319, process-inventory fail-closed #48692938228, NVRAM #48692938234, AI handoff #48692938298 and workflow-size guard #48692938278 PASS.
- Exact production source SHA `4a76ac4`: queue #48692477971, HTTPD #48692477991, Process lifecycle #48692478096, NVRAM #48692478005, wireless radio #48692478112, AI handoff #48692478130 and workflow-size guard #48692477518 PASS.
- Exact XY-C1 run #48692477634 on `4a76ac4` COMPLETED/SUCCESS. Build XY-C1, TRX verification and artifact upload all PASS. TRX `TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261211.trx`, 13,045,423 bytes. Artifact #16477182677, 12,998,452 bytes, SHA-256 `00c6ec005a9ef75a12c93e476fae9491a9d0f54c7174af9766297f9d269993b2`, expires 2026-12-18. L3 VERIFIED for source SHA `4a76ac4`; physical hardware L4 NOT VERIFIED.
- Test-only SHA `95c3467` XY-C1 #48692938456 passed host checks but skipped Build/TRX/artifact. Docs checkpoints `1be7c0d` and `3f03ff2` each passed AI handoff, 802.1x and all six triggered MiniUPnP regression workflows; exact run IDs and statuses are in the active SESSION_HANDOFF.
- WDS/APCLI/DBDC startup and rollback inspection closed without another reproducible defect. Next: verify the exact-head actions for the current documentation commit, then continue with a distinct caller-backed lifecycle/network issue.

---

## 2026-12-10 — Process lifecycle descriptor fix and firmware L3 checkpoint

- Fixed the detached worker FD leak: PID 1 previously closed only descriptors 3–255, so higher non-CLOEXEC handles could survive into scripts. New code enumerates `/proc/self/fd`, preserves standard streams plus the status writer and directory FD, and aborts before exec if enumeration or close cannot be confirmed. Regression duplicates `/dev/null` at FD >=256 and checks the child cannot see it.
- Source/test commit `415891763468c9e40ca5cd5927cefedffebd46ea`; first workflow caught unused `fd` under `-Werror`; follow-up `83e340b4926b316ed769564d2e754e3583015b01` removed it.
- Exact `83e340b...`: Process lifecycle #48675840589 PASS (including detached worker exec-handshake regression); PID 1 notification #48675840663 PASS; AP/router, HTTPD, NVRAM transaction and process inventory all PASS. 6/7 Actions success, no failures. Only XY-C1 #48675840605 was pending, Build XY-C1 in progress, TRX/artifact pending.
- Prior source SHA `b1e8f73ef3ff11434ef79b23cc8765b22982f474` subsequently achieved XY-C1 L3: run #48674532603 Build/TRX/artifact all PASS; artifact `16468892888` (12,997,032 bytes). TRX in archive: `TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261211.trx`, 13,044,255 bytes, SHA-256 `87523941a695802452ad372a55606f4395befc52f5468cdd5cb88887979a71c9`. This L3 result is only for b1e8 and does not validate the later detached-FD fix.
- Physical hardware/router L4 remains unverified. Current SHA 83e340b L3 was still pending at handoff.

---

## 2026-12-10 — Close inherited file descriptors in detached workers

- Fixed the high-FD leak in `rc_detached_exec_start_with_ops()`: the old child path closed only descriptors 3–255, allowing an inherited non-CLOEXEC descriptor at 256 or higher to survive into update/autostart workers. New code enumerates `/proc/self/fd`, preserves only the exec-status writer and enumeration directory FD (plus stdio), and aborts before exec on any enumeration/cleanup error.
- Added a regression that duplicates `/dev/null` to an FD >=256, execs a shell worker, and asserts that the descriptor is absent from the worker's `/proc/self/fd`. Atomic source/test commit `415891763468c9e40ca5cd5927cefedffebd46ea`.
- First exact-head compiler attempt identified an obsolete `int fd` local with `-Werror=unused-variable`; removed it in follow-up `83e340b4926b316ed769564d2e754e3583015b01`.
- Exact `83e340b...` PID 1 notification workflow #48675840663 PASS, including detached-worker exec-status regression. HTTPD #48675840502, AP/router #48675840560, NVRAM audit #48675840519 and process inventory #48675840562 PASS. Process lifecycle #48675840589 and XY-C1 #48675840605 were still running at last poll; XY had reached Build XY-C1 after the firmware-input detector passed. TRX and artifact upload were pending.
- 802.1X rollback slice remains committed. Physical-router L4 remains unverified; do not claim firmware L3 before Build, TRX and artifact all pass on the same exact SHA.

---

## 2026-12-10 — Validate 802.1X rollback contract and queue production firmware build

- Production SHA `4d7bf37d0c2c59d83f569461787778523c06ec9a` adds a separate fatal rollback output from `start_services_once()`. PID 1 blocks router readiness if either band's authenticator and radio cleanup cannot be confirmed; the service function skips subsequent boot-service launches in that state.
- Checker synchronization SHA `76116b8cd733291a7489f835d6aea8b7a1324fa1` updates 17 stale script/workflow consumers of the changed signature. The initial embedded firewall Python block had an indentation error; `2f208da9ce1a135e9e5b44dd9d9a4f73af82a40d` corrected it. Firewall Startup on `2f208da` and again on current source baseline `b1e8f73` PASS.
- On exact `76116b8`, Process lifecycle #48673947916 and HTTPD #48673948364 (attempt 2) PASS. XY-C1 #48673947987 was host-only: Build, TRX and artifact steps were skipped because the checker-only diff had no firmware inputs.
- Exact `b1e8f73ef3ff11434ef79b23cc8765b22982f474` changes `services.c` only to document the fatal output contract, ensuring the firmware-input detector sees a production-source diff. At last poll, 37/38 Actions PASS, no failures; XY-C1 #48674532603 was building, with TRX and artifact steps pending. Do not claim L3 until all three firmware steps pass on this SHA.
- Physical-router L4 remains unverified.

---

## 2026-12-10 — Synchronize boot-source contracts with 802.1X rollback status API

- The production rollback fix changed `start_services_once(int is_ap_mode)` to accept an output status pointer so PID 1 can distinguish a fully rolled-back authenticator failure from an unconfirmed radio/authenticator state. Exact-SHA workflows on `4d7bf37d0c2c59d83f569461787778523c06ec9a` exposed stale source contracts in LLTD, DNS Forwarder, crond, networkmap, PID 1 notification, HTTPD, SQM, watchdog, Shadowsocks, firewall, WireGuard, GPIO, AdGuardHome, AliyunDrive, VPN server, process lifecycle and XY-C1 validation.
- The new GNU89/ASan/UBSan 802.1X policy regression and `check_wireless_auth_rollback.py` completed successfully in Process Lifecycle. The failures occurred later in source-check steps that still expected the old one-argument signature; XY-C1 stopped at `Verify boot hardware module result propagation`, so Build XY-C1, TRX verification and artifact upload were skipped. This is a checker-contract failure, not evidence of a firmware compile failure.
- Updated the affected Python and embedded workflow contracts to extract the new function signature/call and to assert PID 1 stops before subsequent startup hooks if rollback is incomplete. The exact-head Actions for the checker synchronization commit must pass before closing this slice. Physical-router L4 remains unverified.

---

## 2026-12-10 — Block router readiness after incomplete 802.1X boot rollback

- `start_services_once()` previously logged a failed 5 GHz or 2.4 GHz authenticator launch and attempted to stop the authenticator plus all band interfaces, but discarded both cleanup statuses. The aggregate error became `INIT_ROUTER_RESULT_DEGRADED`, and PID 1 treats DEGRADED as ready. A radio/authenticator state that could not be confirmed stopped could therefore be published as router-ready.
- Added a shared rollback policy that preserves the first cleanup failure. A failed authenticator start is degradable only when both authenticator stop and band-wide radio shutdown succeed. Incomplete rollback now prevents later service startup and makes `init_router()` return `INIT_ROUTER_RESULT_FATAL` before Optware, trust-copy or persistent user startup hooks.
- Added GNU89/ASan/UBSan regression cases and an exact-source integration checker. Process lifecycle workflow runs the regression/checker; XY-C1 watches the production helper header. Exact-SHA Actions and firmware validation are pending.

---

## 2026-12-10 — Exact-SHA checkpoint for PID 1 session identity refinement

- Current main is `ea15e4e6fa623fbacb73a9a61fef96ddfd9ace7d`, which extracts the PID/process-group/session identity comparison into the testable `init_router_session_identity_matches()` helper and adds independent mismatch coverage.
- Exact-SHA mdev #48670551486 PASS, including sanitizer-backed GNU89 policy tests; NVRAM #48670551647 PASS; HTTPD #48670551861 PASS; process inventory/lifecycle #48670551446 and #48670551545 PASS; related DNSMasq, DNS forwarder, router mode, firewall, watchdog, AliyunDrive, USB storage, MiniUPnP, 802.1x and documentation workflows all PASS.
- Exact-SHA XY-C1 #48670551586 passed its host regression/setup steps; the actual `Build XY-C1` step was IN_PROGRESS at the last poll, with TRX verification and artifact upload pending. L3 firmware validation is NOT yet established.
- The adjacent WAN/IPv4 DHCP callback and route-transition review found no additional confirmed production defect; no speculative changes were made. Next action is to check the exact XY-C1 result, then continue with a separately evidenced source defect.

---

## 2026-12-10 — Test PID 1 session and process-group identity independently

- The production setsid fix already checked both `getpgrp() == getpid()` and `getsid(0) == getpid()`, but the policy test only passed a precomputed boolean. Extracted the three-ID equality check into `init_router_session_identity_matches()` so the kernel identity contract is independently executable under GNU89.
- Added positive, nonpositive-PID, process-group mismatch and session mismatch cases; EPERM is accepted only for the exact matching triple. `init_main_loop()` now routes its observed PID, process-group ID and session ID through the tested helper. The existing mdev/HTTPD source contracts and XY-C1 path filter cover this header and production caller.
- Predecessor `8d795564...`: mdev #48669606004 PASS and HTTPD #48669606116 PASS. `1bf12b2...`: NVRAM #48669279331, process inventory #48669279215, AliyunDrive #48669279205 and USB storage #48669279314 PASS. XY-C1 #48669606029 on 8d passed host checks only; Build/TRX/artifact steps were skipped because no firmware input changed. This source change requires its own full XY-C1 build.

---

## 2026-12-10 — Align remaining inline PID 1 source contracts

- The standalone boot checker correction in `1bf12b2a88969b9a4ae77fb5267808298057fcb0` removed the `ROOT` NameError.
- Exact-SHA mdev run #48669279327 then reached the separate inline publication-contract step and failed on two more stale expectations that omitted the new `session_status == 0` prerequisite.
- Exact-SHA HTTPD security run #48669279294 independently failed its embedded NVRAM-default durability checker for the same two obsolete PID 1 gate expectations.
- Updated both embedded contracts to require session verification for router initialization and readiness. This is test/workflow synchronization, not another production change.

---

## 2026-12-10 — Fix two remaining PID 1 checker integration failures

- Exact-SHA mdev run #48668900611 for `901f025ea76a4165db72fe4a39f24560b91b7819`: all GNU89/ASan/UBSan C regressions passed and all previous boot-gate source assertions passed, but the appended session contract raised `NameError: ROOT is not defined`. The script already defines lowercase `root` and reads `init`; the check now reuses that existing source variable.
- Exact-SHA NVRAM audit #48668361647 for source `001a10decba57d84ba3ac8f4cee36b7ee1cfa2ab`: all NVRAM unit/concurrency/security regressions passed; its integration checker still expected the old router-init and router-ready expressions and rejected the newly required `session_status == 0`. Updated those two source-contract expressions to match the production gates.
- Both fixes are checker-only compatibility updates; exact-head Actions on the resulting main commit are still required.

---

## 2026-12-10 — Complete PID 1 session-gate source-checker update

- The first repair commit `0c52831aa0324e93862d9161fc7365c1f3ce2edc` updated the three normalized `router_ready` assertions but left five repeated prerequisite-gate assertions in the checker’s older sections unchanged.
- Updated all five remaining expectations to include `session_status == 0`, matching both production gates. The failed `001a10d` mdev run showed that its GNU89/ASan/UBSan PID 1 policy test passed before the stale checker stopped the job; the corrected checker still needs exact-head validation.

---

## 2026-12-10 — Align PID 1 source checker with required session gate

- Exact commit `001a10decba57d84ba3ac8f4cee36b7ee1cfa2ab` added `session_status == 0` to both router-init gating and the final `router_ready` predicate after hardening `setsid()` handling. The source checker still expected the previous predicate at three duplicated contract locations, causing PID 1 mdev-security workflow #48668361692 and AliyunDrive lifecycle workflow #48668361655 to fail at the checker step; their earlier sanitizer/shell/lifecycle regressions passed.
- Updated all three checker expectations to require the new session prerequisite. No production code behavior was changed by this follow-up. Exact-SHA checker workflows must be rerun before marking the PID 1 source slice fully validated.

---
## 2026-12-10 — Fail closed when PID 1 session creation fails

- `init_main_loop()` ignored the return from `setsid()`, so an unexpected session-creation failure could pass the host-prerequisite gate without proving PID 1 had established its own session.
- PID 1 now captures errno immediately. The only tolerated `EPERM` case is verified with both `getpgrp() == getpid()` and `getsid(0) == getpid()`; an unverifiable or unrelated failure prevents router initialization and remains visible in the startup log.
- Added GNU89 policy regression cases for successful `setsid()`, an already-established session, an unrelated process-group leader, non-EPERM failures and errno-less failure. The existing PID 1 workflow compiles/runs the ASan/UBSan test and checks source integration; exact-head Actions pending.

---

## 2026-12-10 — Serialize Aria2 package preparation under parallel make

- The Aria2 package declared `download_test`, `extract_test` and `config_test` as independent prerequisites of `all`. The firmware build exports GNU make jobserver settings into recursive package builds, so a parallel build could run download, archive extraction/patching and configure concurrently. That creates a nondeterministic race: extraction may read an incomplete/missing archive, and configure may inspect source before patching completes.
- Changed the dependency graph to `all -> config_test -> extract_test -> download_test`, and marked the setup targets phony. Added a regression that asserts the exact prerequisite chain and wired it into the existing Aria2 path-confinement CI workflow. Exact-SHA Actions validation is pending; no firmware build result is inferred from this source change.

---
## 2026-12-10 — Repair USB signal-safety source-check regex after exact-SHA CI failure

- Exact commit `5d8271250ebcbbf6062221193a4a1acb5faacd9a` passed USB modeswitch GNU89 production syntax compilation, the complete ASan/UBSan `argument_bounds.c` regression (including the new fork/wait SIGTERM test), and POSIX wrapper syntax. The final source checker step failed before assertions because its newly added over-escaped Python regex was syntactically invalid (`re.PatternError: missing ), unterminated subpattern`).
- Replaced that pattern with a direct check that removes the permitted `_exit` token then rejects any remaining `exit` call in the signal-handler body. The failure was in the checker only; the production code and C regression had already passed. Re-running the full workflow is required to claim PASS.

---

## 2026-12-10 — Make USB modeswitch SIGTERM termination async-signal-safe

- The SIGTERM callback previously called stdio through SHOW_PROGRESS, issued a libusb interface-release request, ran full close_all() cleanup and called exit(0). These operations are not async-signal-safe; interruption during libusb or stdio activity could deadlock or corrupt process state, and the zero exit status could report an interrupted mode switch as successful.
- Replaced the callback with a dedicated handler that only calls POSIX async-signal-safe _exit(128 + signal). Process termination closes usbfs descriptors so the kernel releases claimed interfaces; cleanup is no longer attempted from signal context. Added a fork/wait regression that verifies SIGTERM exits with a nonzero signal-derived status, plus source/Makefile/workflow contracts.
- Exact-head GNU89/ASan/UBSan Actions and firmware build status are recorded in the session handoff. Physical-router USB modem behavior remains unverified.

---

## 2026-12-10 — Correct AP-client association timeout polling bound

- `wait_apcli_connected(..., 3)` used `i <= wait_sec * 2`, performing seven 500 ms sleeps (3.5 seconds) instead of the requested six (3 seconds). The timeout-to-poll conversion is now shared and saturates above `INT_MAX / 2`, avoiding signed multiplication overflow if the helper is reused with a large value.
- Added GNU89 policy cases for negative/zero, 1-second, 3-second, half-range and saturated inputs; the APCLI source checker now requires the bounded poll count and strict `<` loop condition. The existing workflow already path-filters these source, test and checker files.
- Exact-SHA APCLI Actions pending; XY-C1 firmware validation for the preceding BCrelay head was still running when this slice began. Physical-router L4 remains unperformed.

---

## 2026-12-10 — Centralize the existing BCrelay unbound-socket guard

- A follow-up source review found that the previous bind-race slice already skipped `sock_nr < 0` in the outgoing fan-out; the previous entry overstated this as a missing guard. The extra condition added in that slice was redundant rather than a newly discovered runtime defect.
- Kept the explicit skip, consolidated it through the tested `bcrelay_packet_socket_is_active()` predicate, and removed the duplicate condition from the destination-index check. The policy regression covers negative sentinels and confirms that descriptor zero is valid. No additional runtime defect is claimed by this refactor.
- Exact-head PoPToP and XY-C1 Actions pending.

---

## 2026-12-10 — Skip BCrelay egress interfaces whose bind raced with removal

- Recoverable packet-socket bind handling intentionally leaves an unavailable interface slot with socket `-1` until the next discovery refresh. The transmit fan-out still attempted `sendto(-1, ...)`; `EBADF` is not a transient network error and could terminate the entire BCrelay daemon when a broadcast arrived during this window.
- Skip unbound destination slots before packet mutation or `sendto()`. The PoPToP discovery checker now asserts that this guard is inside the egress fan-out and precedes the send call.
- Exact-SHA PoPToP and XY-C1 validation pending; this is a bounded follow-up to the bind-race recovery slice.

---

## 2026-12-10 — Fail closed on truncated BCrelay interface inventories and complete bind recovery

- `SIOCGIFCONF` used a buffer sized exactly to the 255-entry application limit. Linux can silently truncate an oversized interface inventory; a full-length result therefore did not prove that the returned list was complete.
- Centralized the 255-interface limit, reserve one extra `ifreq` guard entry and reject any reported count above the supported limit with `EOVERFLOW` before publishing the list. Added GNU89/ASan/UBSan boundary coverage for empty, exact-limit, over-limit, partial, negative and invalid-entry-size results.
- Fixed the third rediscovery path, which still called the fatal `bind_to_iface()` helper directly instead of the recoverable adapter. All initial and rediscovery paths now close/discard a vanished interface socket, retry at the next refresh, and keep unexpected errors fatal. Repaired the source checker indentation regression that caused the previous exact-head PoPToP job to stop before exercising this policy.
- Exact-source PoPToP and XY-C1 results will be recorded after Actions complete; physical-router L4 remains unperformed.

---

## 2026-12-10 — Release OpenSSL X9.42 KDF state on encode failures

- XY-C1 cross-build diagnostics identified an uninitialized `ctr` output pointer in OpenSSL 3.0.21's `x942kdf_derive()`. The function only consumes the pointer after `x942_encode_otherinfo()` reports success, but initializing it makes the output contract explicit and removes the compiler's maybe-uninitialized warning.
- The same encoder allocated `der_buf` before its second DER encoding and validation steps, but its shared error label only called `WPACKET_cleanup()`; every failure after allocation leaked the OpenSSL buffer. It also left caller output parameters unchanged on failure.
- Added package patch 131 to clear all output values before encoding and free `der_buf` on every unsuccessful exit. A host regression verifies the exact patch hunks apply at their pinned upstream 3.0.21 offsets and checks the resulting cleanup/pointer contract. XY-C1 runs this checker and builds the patched OpenSSL package.

---

## 2026-12-10 — Keep BCrelay running when a discovered interface vanishes before packet-socket bind
- Packet-socket binding also retries EINTR within the same eight-attempt budget before classifying interface-churn errors, so signal delivery during `bind()` cannot unexpectedly terminate the daemon.

- A device could disappear after `discoverActiveInterfaces()` completed but before the per-interface `AF_PACKET` socket was bound. `bind_to_iface()` treated every bind error as fatal and exited the entire relay daemon, bypassing the new per-interface discovery-race handling.
- Converted the bind helper to return success, recoverable interface-churn, or fatal-error status. `ENODEV`, `ENXIO`, `ENETDOWN` and `EADDRNOTAVAIL` now close and discard only that interface's socket; all three initial/rediscovery call sites retry it on a later refresh, while unexpected bind errors still fail closed. Unbound interfaces are excluded from active-interface logs and packet processing.
- Extended the discovery source-contract checks to cover all bind call sites, socket cleanup and log filtering. Exact-head PoPToP and XY-C1 validation pending.

---

## 2026-12-10 — Bound retries for interrupted BCrelay interface ioctls

- Interface discovery treated every `EINTR` from `SIOCGIFCONF` or a per-interface ioctl as a fatal error (or, after the prior churn handling, skipped the affected interface). Signal delivery can interrupt these ioctls without indicating that the interface disappeared.
- Added a shared eight-retry EINTR policy and routed all six discovery ioctl call sites through one bounded wrapper. Real interface-churn errors still skip the incomplete interface; unexpected failures remain fail-closed, and repeated interruption cannot spin forever.
- Extended the GNU89 ASan/UBSan discovery policy regression to test the first/last permitted retry, exhausted budget and non-EINTR rejection; source contracts ensure every discovery ioctl uses the wrapper. Exact-head PoPToP and XY-C1 validation pending.
- The first exact-head PoPToP run caught two source-contract strings that still expected direct `ioctl()` calls for `SIOCGIFCONF` and `SIOCGIFINDEX`. Updated them to require the shared retry wrapper instead; parser and control regressions passed before the checker stopped.

---

## 2026-12-10 — Keep BCrelay alive across transient interface-discovery races

- Interface enumeration can become stale between `SIOCGIFCONF` and per-device ioctls. A disappearing PPP/Ethernet/IPsec interface or one whose IPv4 address is not ready could make `SIOCGIFFLAGS`, `SIOCGIFINDEX`, `SIOCGIFADDR` or `SIOCGIFDSTADDR` fail and terminate the entire relay daemon.
- Added a narrow retryable-error policy for `ENODEV`, `ENXIO`, `ENETDOWN` and `EADDRNOTAVAIL`; these skip the current incomplete interface entry and let the next discovery cycle retry. Unexpected ioctl failures still fail closed. Invalid zero/negative interface indices are treated as temporarily unavailable instead of publishing partial entries.
- Added sanitizer-backed cases for transient and fatal errno classes, and source contracts require this policy on each discovery ioctl path. Exact-head PoPToP and XY-C1 checks pending.

---

## 2026-12-10 — Give the explicit BCrelay IPsec endpoint precedence over interface regexes

- Discovery previously entered the normal-interface path whenever the outgoing regex matched an interface, and only considered the explicit `-s ipsecN:a.b.c.255` path when the regex did not match. A caller whose outgoing pattern included the IPsec device therefore silently lost the configured broadcast address and used `255.255.255.255` instead.
- Explicit IPsec identity now takes precedence over the general interface filter, regardless of whether that regex also matches. The discovered list also stores the IPsec interface name, so destination/interface diagnostics no longer contain an empty name.
- Added GNU89 sanitizer-backed cases for explicit, unrelated, unconfigured and NULL interface matches, plus source-order contracts for precedence and name publication. Exact-head PoPToP and XY-C1 checks pending.
- The first exact-head PoPToP run failed only because an older source assertion still required the comparison to be inline; the comparison is now in the tested discovery-policy helper. Replaced that stale assertion with a helper-integration check; the underlying source syntax and daemon/parser regressions had passed.

---

## 2026-12-10 — Report uClinux BCrelay daemon exec failures to the parent

- The re-exec fix prevented recursion and argv overreads, but the parent still exited successfully whenever `vfork()` returned a child PID—even if the child's `setsid()`, `chdir()`, or `execve()` failed and it exited with an error status.
- Added a close-on-exec status pipe. The child reports its saved errno on setup/exec failure; successful `execve()` closes the pipe automatically. The parent now exits zero only after observing EOF, and fails closed on a reported errno, partial status record, or read error.
- Expanded the GNU89 ASan/UBSan regression with pipe-based success, child-error, truncated-record, and invalid-argument cases. Exact-head PoPToP and XY-C1 checks pending.

---

## 2026-12-10 — Stop uClinux BCrelay daemon re-exec loops

- The no-`fork()` fallback only stripped the literal `-d` token. It left `--daemon` and grouped short options such as `-nd` intact, then re-executed without a NULL-terminated argv when the daemon flag was not exactly `-d`. On the uClinux build (which deliberately omits `HAVE_FORK` and `HAVE_DAEMON`), this could recursively re-exec and read beyond the allocated argv array.
- Added a shared argv builder that copies all original options, appends an internal `--bcrelay-daemon-child` marker, allocates space for both the marker and final NULL, and validates arguments. The child parser recognizes the marker and skips daemonization. The vfork child now uses `_exit(127)` if `execve` fails, rather than calling the parent's exit handlers.
- Added GNU89 ASan/UBSan tests for `-d`, `--daemon`, grouped `-nd`, exact argument preservation, NULL termination and invalid inputs; wired the helper into Automake/uClinux dependencies and PoPToP CI. Exact-head validation pending.

---

## 2026-12-10 — Prevent empty BCrelay interface patterns from matching every interface

- When `-s` supplied the required IPsec egress but `-o` was omitted, the interface-filter helper still formatted `<incoming>|`. POSIX extended regular expressions treat the trailing empty alternative as a match for every interface name, so the IPsec device could be incorrectly treated as a normal interface (ignoring its configured broadcast address), and unrelated adapters could be included in the relay set.
- The CLI now rejects explicitly empty required incoming patterns and treats an empty optional outgoing pattern as absent. Filter construction joins only two nonempty patterns, copies a single nonempty pattern unchanged, and rejects a completely empty filter.
- Extended the GNU89 ASan/UBSan discovery regression with real `regcomp/regexec` cases for incoming-only, outgoing-only, combined, and empty filters, including proof that an IPsec interface remains outside the regular filter. Exact-head PoPToP and XY-C1 checks pending.
- The first exact-head run exposed a second, older PID-file workflow source contract that still required the former fixed `incoming_len + outgoing_len + 2` allocation. Updated it to assert the separator-aware capacity, nonempty-filter guard and single-pattern formatting contract; exact rerun pending.

---

## 2026-12-10 — Treat nonblocking BCrelay send backpressure as transient

- BCrelay sends with `MSG_DONTWAIT` but treated `EAGAIN/EWOULDBLOCK` and `EINTR` as fatal, exiting the relay daemon on temporary queue backpressure or an interrupted datagram send. The existing code already treated `ENOBUFS`, `ENETDOWN` and `ENXIO` as recoverable destination failures.
- Added a small error policy that classifies interrupted, would-block, buffer-pressure and interface-down errors as transient; each failed datagram is dropped for that destination and relay processing continues. Unexpected errors still fail closed. The original errno is snapshotted before syslog diagnostics.
- Extended the GNU89 ASan/UBSan BCrelay host harness to exercise every transient error and fatal classification, and tied the real send loop to the tested helper. Exact-head PoPToP and XY-C1 verification pending.

---

## 2026-12-10 — Do not report failed BCrelay sends as successful relays

- The BCrelay send loop ignored transient `ENETDOWN`, `ENXIO` and `ENOBUFS` failures as intended, but then unconditionally printed “Successfully relayed” and appended the failed interface to the `relayed to` syslog message. A positive short send was also treated as complete.
- Added an exact-length send-result predicate. Failed and short sends now skip success diagnostics and destination accounting; the relay summary is emitted only when at least one complete datagram was transmitted.
- Extended the ASan/UBSan host harness with complete, failed, zero-length, short and oversized send-result cases, and added source-order assertions tying successful accounting to the checked result.
- Exact-SHA PoPToP CI then caught a second harness-only quoting error: the Python signature constant contained two literal backslashes and could not match the helper's source newline. It now uses a single `\n` escape and extracts the full `static int` declaration; this exact-head regression still needs to pass before the send-result slice is marked complete.

---

## 2026-12-10 — Fail closed on BCrelay interface-discovery errors

- Interface discovery previously dereferenced `ifs.ifc_req` after unchecked allocation and `SIOCGIFCONF`, iterated the reported byte count without validating it against the allocated capacity or `struct ifreq` boundaries, and ignored `SIOCGIFINDEX` failures before publishing interface indexes.
- The `-s/--ipsec` validator used unescaped regex dots and then passed the endpoint to `gethostbyname()`; a syntactically accepted but unresolvable value returned a NULL hostent that was dereferenced. Replaced it with strict `ipsecN:a.b.c.255` parsing via `inet_pton()`, checked all option-string allocations, and store the validated endpoint in network byte order.
- Discovery now checks the packet socket, regex compilation, `SIOCGIFCONF` allocation/result, every interface-index ioctl, and the existing address ioctls. A discovery failure logs and exits after releasing the regex and request buffer rather than continuing with partial or uninitialized interface state.
- Added a GNU89 ASan/UBSan regression for strict IPsec parsing and `SIOCGIFCONF` result bounds, plus source-contract checks. Both PoPToP host validation and the XY-C1 production workflow run it.

- The first exact-SHA CI run caught a malformed forward declaration introduced while inserting the cleanup helper: the generated source contained literal `\\n` characters instead of line breaks. Corrected the declaration before relying on any discovery-test or firmware result.
---

## 2026-12-10 — Validate BCrelay IPv4 UDP packets before parsing

- BCrelay reads arbitrary traffic from `PF_PACKET/SOCK_DGRAM` sockets but previously cast every read buffer to a fixed `struct packet`, dereferenced IPv4/UDP fields without checking captured length or IPv4 version, used a fixed UDP offset that ignored IP options, and indexed the UDP checksum using untrusted IHL. Short, non-IPv4, malformed, or fragmented frames could therefore cause out-of-bounds reads/writes or invalid relay decisions.
- Added a bounds-checked IPv4/UDP parser: it validates version, protocol, IHL, captured and declared IP lengths, UDP length, and rejects fragments. The UDP pointer now follows actual IHL; only the declared IPv4 datagram length is relayed, so link-layer padding is not sent.
- Added an ASan/UBSan host regression that extracts and compiles the actual parser and covers valid packets, IP options, padding, short/oversized lengths, invalid version/IHL, fragments, and malformed UDP lengths. Both the dedicated PoPToP workflow and XY-C1 validation run it.

- Follow-up source review scopes packet pointers to the read block (avoiding unused function-scope locals) and keeps a real newline in the malformed-packet debug message.
- The receive storage is explicitly aligned for both IPv4 and UDP header access, and the source-contract regression now guards the aligned read path and validated-length send path.
- The first CI run exposed a checker-indentation regression in the added main-loop source assertions (the C parser itself had not run yet). The assertions are now correctly scoped inside `main()`; no test pass is claimed until the rerun completes.
- The next CI run found the source-contract signature needle over-escaped (`\\n` searched for two literal backslashes instead of the definition's newline). It now locates the actual definition with `rfind()` and leaves the source parser tests to the same exact-SHA rerun.
---

## 2026-12-10 — Correct the Poly1305 MAC buffer size annotation

- The MIPS XY-C1 build reported `-Wstringop-overflow` at `poly1305_final()`: its 16-byte MAC output was passed through an inline `poly1305_emit()` wrapper that incorrectly advertised a `POLY1305_KEY_SIZE` (32-byte) output parameter. The arch and generic emitters both write only the 16-byte MAC.
- Corrected the wrapper contract to `POLY1305_MAC_SIZE`; this aligns it with the public finalizer and the two actual emitter implementations.
- Added a host regression that extracts the actual inline wrapper, compiles it with the 16-byte caller fixture under GNU89/GCC `-Werror=stringop-overflow`, and verifies the source annotation. XY-C1 watches both production and checker paths.

---

## 2026-12-10 — Return meaningful GRO-cell receive status

- The MIPS XY-C1 build warned that `gro_cells_receive()` returns `int` but falls off the end. More importantly, its fallback discarded `netif_rx()`'s status and both packet-drop paths failed to return `NET_RX_DROP`, so callers inspecting the receive result could observe an indeterminate value.
- The helper now propagates `netif_rx()`, returns `NET_RX_DROP` after accounting/freeing a dropped packet, and returns `NET_RX_SUCCESS` after queueing and scheduling NAPI.
- Added a host regression that compiles the actual helper extracted from the header with GNU89, warnings-as-errors and ASan/UBSan, then exercises fallback-status propagation, interface-down drop, backlog drop, queue success, and RCU lock balance. The XY-C1 firmware workflow runs it and watches both changed paths.

---

## 2026-12-10 — Repair Samba null share-name patch context and regression fixture

- A second exact review of patch 508 found the first hunk had accidentally retained the old diagnostic as context as well as a deletion, and the generated checker over-escaped tabs and newlines. The patch would not have applied cleanly to the vendor files.
- Rebuilt the two 5-line hunks with the old `printf` present exactly once as a deletion. Simplified the checker to construct C source bytes with `chr(9)` and `chr(92)`, then apply both hunks to line-numbered fixtures. This prevents Python and JavaScript escaping layers from changing the source text.

---

## 2026-12-10 — Correct Samba null share-name patch escaping

- Review of patch 508 found the first generated diff contained a doubled backslash in C string newline escapes, so its context did not exactly match Samba 3.6.25 and the host checker fixture would not represent the source bytes. Corrected both hunks to preserve the single C \\n escape and rebuilt the Python fixture literals using explicit backslash character counts.
- Re-ran the patch application fixture after this correction; it must match both source branches and verify each replacement.

---

## 2026-12-10 — Avoid passing a NULL share pointer to Samba CLI printf

- The Samba 3.6.25 build emitted `-Wformat-overflow=` for both `smbcacls.c:1309` and `smbcquotas.c:703`. In each malformed-UNC branch, `strchr_m(server, '\\\\')` had returned NULL, but the error message still passed that pointer to `printf("%s", share)`. The C standard does not define `%s` handling for a null pointer.
- Patch 508 replaces both diagnostics with a fixed message identifying the missing share name. Error return/exit behavior is unchanged.
- Added a host checker that applies both hunks to line-numbered Samba 3.6.25 fixtures and verifies the null pointer is no longer formatted. The Samba stability workflow runs it for push and pull-request changes.

---

## 2026-12-10 — Compute Samba rename hash independently of local FSPs

- Review of Samba 3.6.25's `rename_share_filename()` showed that it assigns `se->name_hash = new_name_hash` to matching remote share entries unconditionally. Initializing the hash to zero would corrupt remote name hashes whenever the local smbd has no matching open FSP.
- Patch 507 computes the destination hash with `file_name_hash(conn, smb_fname_str_dbg(smb_fname_dst), ...)` before iterating local FSPs. This is the same hash path used by `fsp_set_smb_fname()`, so the correct destination hash is available even when the local loop is empty; hash allocation failure aborts propagation.
- The regression patch now includes the real declaration-to-loop trailing context, and the host checker verifies dry-run and actual application plus ordering before the remote share-mode propagation call.
---

## 2026-12-10 — Avoid stale BSS pointers after wpa_supplicant realloc

- The XY-C1 build log exposed `bss.c:686 -Wuse-after-free`: `wpa_bss_update()` called `os_realloc(bss, ...)` and then compared the old pointer against `last_scan_res[]`, `current_bss`, and the pending connect work context. The old pointer is invalidated by a successful realloc, so those comparisons are undefined behavior and can prevent reference repair when the allocation moves.
- Added `bss_realloc_policy.h` to snapshot the first scan-result slot and whether the current-BSS and pending-connect references match while the original pointer is still valid. After successful realloc, the code updates references using only the snapshot and the returned pointer; the old BSS pointer is not inspected again. The pending radio-work context is captured before realloc as well.
- Kept the existing allocation-failure behavior: when realloc returns NULL, the old object remains valid and its list link is restored.
- Added a GNU89 ASan/UBSan regression for first-match, current-BSS, pending-connect, absent-reference and null-array cases, plus a source-order checker. The WPA host workflow runs both checks; the XY-C1 firmware workflow now rebuilds on wpa_supplicant source changes.

---

## 2026-12-10 — Count the newline in LLTD debug output regression

- Executed the format fixture locally and corrected its expected `snprintf` length to include the terminating newline byte in the rendered output. The format-warning compile and output comparison both pass.

---

## 2026-12-10 — Correct LLTD time-format fixture newline escaping

- Tightened the new host checker fixture so its C program tests the actual newline escape emitted by the LLTD diagnostic instead of a literal backslash-plus-`n`. The asserted output length is consequently the exact rendered timestamp length.

---

## 2026-12-10 — Match LLTD timeval debug format to argument types

- The XY-C1 MIPS musl build reported two `-Wformat` diagnostics in `band_ChooseHelloTime()`: `%ld` was passed `time_t` and `suseconds_t` values both typedefed as `long long`. This is a variadic format/type mismatch in the LLTD trace path and has undefined behavior when tracing is enabled.
- Changed the diagnostic to `%lld.%06lld` and explicitly cast both fields to `long long`, so the call uses matching argument types whether a target defines timeval fields as `long` or `long long`.
- Added a host regression that checks the production call text and compiles/runs the same format pattern with `-Wformat=2 -Werror=format`. The LLTD lifecycle workflow runs this check; XY-C1 firmware validation now includes LLTD source changes in its path filters.

---

## 2026-12-10 — Replace fixed-width LDAP escape strncpy with memcpy

- The XY-C1 Samba compile log reported `source3/lib/ldap_escape.c:79` triggering `-Wstringop-truncation`: `strncpy(p, sub, 3)` copies the three-byte escape token without its terminator. That is intentional because the routine concatenates output bytes and writes one final NUL only after the loop, but GCC diagnoses this truncating `strncpy` idiom.
- Verified the Samba 3.6 branch source still has that exact line. Upstream Samba change `aff126166a1539504e0d471b890f28d21f649648` made the same replacement with `memcpy` for the same reason.
- Added patch 506 as a context-free one-line replacement, a GNU89/ASan/UBSan regression for concatenating all four three-byte LDAP filter escapes, and a host patch-application checker. The Samba host workflow runs both the behavior test and patch contract.

---

## 2026-12-10 — Preserve Samba patch-loop variables through GNU Make

- Reproduced a critical defect in the per-file patch loop: GNU Make expands single-character references such as `$patch_file` and `$found_patch` before the shell sees them. The actual recipe therefore tested and redirected to `atch_file`, and the non-empty-series check compared `ound_patch`. The patch stub was never invoked; the previous checker missed this because it ran the extracted command directly under `/bin/sh`.
- Escaped the loop references as `$$patch_file` and `$$found_patch`. Reworked the host regression to extract the real loop into a temporary Makefile and execute it through GNU Make. The test now covers successful patch invocation, a failing patch stub that must stop before configuration, and an empty patch series that must fail closed.
- The GNU Make fixture logic was validated locally. Exact-SHA host and XY-C1 validation are pending.

---

## 2026-12-10 — Preserve Samba patch-loop variables through GNU Make

- Reproduced a critical defect in the per-file patch loop: GNU Make expands single-character references such as `$patch_file` and `$found_patch` before the shell sees them. The actual recipe therefore tested and redirected to `atch_file`, and the non-empty-series check compared `ound_patch`. The patch stub was never invoked; the previous checker missed this because it ran the extracted command directly under `/bin/sh`.
- Escaped the loop references as `$$patch_file` and `$$found_patch`. Reworked the host regression to extract the real loop into a temporary Makefile and execute it through GNU Make. The test now covers successful patch invocation, a failing patch stub that must stop before configuration, and an empty patch series that must fail closed.
- Local GNU Make fixture simulation passes all three cases. Exact-SHA host and XY-C1 validation are pending.

---

## 2026-12-10 — Invalidate Samba source cache if the patch directory disappears

- Follow-up review found that deleting the final patch also removes the untracked `patches/` directory. A directory-mtime test then evaluates false for the missing path, and the `find patches ... | grep` pipeline can mask the missing-directory error. A cached source tree could therefore remain eligible for reuse.
- `config_test` now explicitly invalidates the configuration marker and extracted source when `patches/` is absent. The configure patch loop remains fail-closed if no patch files exist.
- Extended the regression to remove the remaining patch files and the entire directory while a valid cache exists; the recipe must invalidate and re-enter configure rather than reuse the old tree.

---

## 2026-12-10 — Verify the Samba patch stub is actually executed

- The first follow-up review caught an escaped-dollar mistake in the new host checker: its extracted Make recipe command still contained Make's doubled dollar, so the shell could fail during input redirection before invoking the fake `patch` binary and produce a false-positive test result.
- The checker now translates the Make escape using character codes and requires the stub to create a call marker before returning status 23. The regression can no longer pass unless it exercises the intended patch-command failure path.

---

## 2026-12-10 — Propagate individual Samba patch-file read failures

- Source review found a second fail-open case in `cat patches/*.patch | patch`: POSIX `/bin/sh` reports the last pipeline command's status. If `cat` fails to read one patch but `patch` successfully applies the remaining stream, the pipeline succeeds and the missing fix is silently omitted.
- Replaced the aggregate pipeline with a lexically ordered per-file patch loop. Each patch command is checked independently, and an empty patch series fails rather than proceeding with an unpatched vendor tree.
- Updated the host contract to execute the exact per-file command with a failing `patch` stub and assert that the old unchecked `cat | patch` pipeline is absent.

---

## 2026-12-10 — Invalidate Samba source cache when a patch is deleted

- Found a stale-cache gap in the timestamp-based patch check: modifying or adding a patch is detected by the per-file `find -newer` scan, but deleting or renaming a patch leaves no file to scan. The old extracted source can therefore retain code from a patch no longer present in the package series.
- The Samba `config_test` recipe now also compares the `patches/` directory timestamp with `config_done`, which changes on top-level patch additions, deletions and renames. Existing per-file checks continue to catch content modifications.
- Extended the host fixture to prove that a deleted patch invalidates the unpacked source even while a remaining patch is older than the configuration marker; unchanged caches and marker-removal rebuilds remain covered.

---

## 2026-12-10 — Rebuild Samba from source when patch inputs change

- The Samba package previously skipped extraction/patching whenever `samba-3.6.25` already existed. Removing `config_done` via clean/distclean re-ran configure but still reused the old unpacked source; adding or updating a patch could therefore leave the compiled tree stale.
- `config_test` now invalidates both the configuration marker and unpacked source when the marker is missing, the source directory is absent, or the package Makefile, source archive or any `.patch` input is newer than the marker. The configure path then extracts a clean vendor tree and applies the full patch series.
- Expanded the host test to run the actual extracted `config_test` shell recipe with a stub configure command, checking stale-patch invalidation, cache reuse when unchanged, and clean-triggered source refresh.

---

## 2026-12-10 — Use literal nonzero exits for Samba Makefile failure gates

- Replaced the shell-status escape with literal `exit 1` in the Samba package recipe. This avoids GNU Make interpreting an unescaped `$?` automatic variable and gives an unambiguous nonzero result for extraction, patch, configure and bin-directory failures.
- Updated the host regression to assert the literal fail-fast guards and verify the extracted patch pipeline stops on a simulated status-23 patch failure.

---

## 2026-12-10 — Preserve Make's shell-dollar escaping in Samba recipe

- Corrected the recipe to store doubled dollar signs for the shell's `$?` status expansion; GNU Make consumes one dollar before invoking the shell. The host contract now constructs that spelling from character codes and normalizes it before simulating the recipe, avoiding interpolation ambiguity.

---

## 2026-12-10 — Normalize Makefile dollars in the patch-failure test

- The fail-closed checker now expands Make's `$$` shell-variable escape before executing the extracted recipe fragment, so the simulated pipeline tests the same `exit $?` semantics that GNU Make passes to the shell.

---

## 2026-12-10 — Harden Samba patch-failure regression fixture

- Tightened the patch-failure regression so its fake `patch` executable is written with real line breaks and returns a deterministic nonzero status. This confirms the exact Makefile pipeline exits before the simulated follow-on configure command.

---

