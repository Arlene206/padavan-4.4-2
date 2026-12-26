## 2026-12-26 — Restore required current-handoff checkpoint contract

- AI handoff documentation run #51958093415 on exact SHA `1dd3654a64d47c513218b776bd9c5ee34ec16e61` failed in `scripts/check_ai_handoff_docs.py`: `current handoff does not require an end-of-session accuracy checkpoint`.
- The handoff described the checkpoint under a different heading and omitted the validator's exact mandatory checkpoint statement. Restored the canonical section name, explicit conditional-edit statement, and required canonical headings for current repository state, active task, verification boundary, and exact first action. The source baseline and active Optware task remain unchanged.
- Base `main` SHA: `1dd3654a64d47c513218b776bd9c5ee34ec16e61`. This documentation-only repair addresses a concrete exact-head CI failure; no firmware or router result is implied. Re-run AI handoff validation on the new exact SHA.

---

## 2026-12-26 — Align Optware source contract with resolved hook execution

- Exact Process fail-closed run #51957692217 on `685e6c83239d5fcaa431a1911aeed846901f86b7` reached and passed the Optware shell regressions, including the new in-tree/external hook-symlink case, then failed in `scripts/check_optware_lifecycle_lock.py` with `missing explicit service fd-handoff rule: sed -n '2p' "$1"`.
- The checker still expected the pre-resolver runner to inspect/execute the original `$1`. The corrected runner first canonicalizes an in-tree symlink into `$_optware_service_exec`, then inspects the second-line lock marker on that resolved executable and closes fd 9 for ordinary hooks. Updated the contract to assert this ordering and resolved-path use instead of the obsolete argument spelling.
- Exact-head Storage Hotplug #51957692264 was still running its firmware BusyBox ash lifecycle suite at the last poll; its earlier shell syntax, startup, teardown and symlink-hook tests passed. XY-C1 #51957297681 on production source SHA `1d6284b4ec49b6f6e4baca50ff827d53884c995e` was still building; no L3 result is claimed.
- Base `main` SHA: `685e6c83239d5fcaa431a1911aeed846901f86b7`. This is a checker/test-contract correction only. New Process and Storage Actions must validate the corrected tree. No local test execution, firmware L3, or router L4 is claimed.

---

## 2026-12-26 — Remove duplicate terminator in Optware startup fixture

- Follow-up inspection after reordering the hook-symlink test found the original missing-directory guard's closing `fi` was retained twice. Removed the duplicate terminator; the complete missing-directory guard now precedes the symlink test as a balanced block.
- Base `main` SHA: `1d897f873f98b6876a7561a66537b5ce69fc967b`. The previous exact-head Storage Hotplug / Process lifecycle runs failed on earlier fixture structure. New Actions must be validated on this commit's own SHA.

---

## 2026-12-26 — Repair Optware hook-symlink regression placement

- Exact-head Storage Hotplug #51957297678 failed at shell parsing: the new in-tree/external symlink regression had been inserted immediately after the missing-directory `then`, concatenating the first comment to the `if` line and placing its diagnostic body after the regression. This was a test-harness placement defect, not a firmware result.
- Moved the regression after the complete missing-directory assertion, restored valid `if/then/fi` structure, and normalized hook event format strings to produce actual newline-delimited records.
- Base `main` SHA: `ea36d2c4f2ed08a2ff4bd37a57f4f8f1fa8f4b43`. Previous source commit `1d6284b4ec49b6f6e4baca50ff827d53884c995e` is superseded for CI purposes. New exact-head Storage Hotplug and Process lifecycle Actions are required.

---

## 2026-12-26 — Fix exact function-signature assertion in Optware source contract

- The helper is now a standalone resolver, but inspection of the Process static checker found its signature assertion encoded a literal backslash-n rather than a newline. Replaced that fragile escape with Python `chr(10)`, so the contract counts the actual function definitions and verifies their order.
- Base `main` SHA: `1d6284b4ec49b6f6e4baca50ff827d53884c995e`. Storage Hotplug, Process lifecycle and XY-C1 Actions on the preceding helper correction remain pending at last poll; this checker-only correction supersedes the prior Process run. No local test execution or firmware result is claimed.

---

## 2026-12-26 — Correct Optware hook resolver function placement

- Follow-up to `91a95fedef18601f0785d6d48154a62622b60d5e`: source inspection caught a malformed insertion where the resolver text was placed inside the runner body and the previous runner tail remained at top level. The new root-aware path therefore had no standalone resolver; that SHA is not considered verified.
- Rebuilt the helper section with a standalone `optware_lifecycle_resolve_service_hook()` before `optware_lifecycle_run_service()`, removed the duplicate stale body, and tightened the Process source contract to require exactly one standalone resolver and runner in the correct order.
- Base `main` SHA: `91a95fedef18601f0785d6d48154a62622b60d5e`. Exact-head Storage Hotplug and Process Actions for the preceding SHA were still running at inspection; this correction supersedes them. New exact-SHA Actions are required. No local shell or firmware result is claimed.

---

## 2026-12-26 — Keep Optware service-hook symlinks inside the mounted tree

- Found a distinct privileged execution gap after parent-directory validation: the hook loop followed executable leaf symlinks without constraining their target. A link such as `/opt/etc/init.d/S02-foo -> /etc/rc.local` could execute a host-root script.
- Preserve intentional package links (including `S10iptables -> /opt/bin/update_iptables.sh`) while resolving each hook with BusyBox `readlink -f -n`, requiring the canonical executable to remain below the mounted `/opt` root, and executing that resolved target. The root is passed through start, stop and partial-start rollback.
- Added a BusyBox lifecycle regression: an in-tree symlink target containing spaces must start/stop; an external target must never execute. Startup rollback must stop the internal hook after rejecting the external hook. Added source-contract assertions.
- Base `main` SHA: `61e486b1078b8fa3c7b3d6da7d1b6f9ae4ef7fc7`. No local shell execution is claimed; exact-head Storage Hotplug and Process lifecycle Actions are authoritative. Firmware L3/L4 not claimed.

---

## 2026-12-26 — Revalidate Optware service-hook path ancestry before execution

- Found a privileged path-redirection gap: the firewall-revoke path checked only whether the final `/opt/etc/init.d` component was a symlink, and safe-removal relied on mount-time validation. Replacing an ancestor such as `/opt/etc` after mount could redirect root-run stop hooks outside the mounted Optware tree.
- Added `optware_lifecycle_run_services_checked()` to validate every existing path component below the verified `/opt` root and require a readable/searchable real directory immediately before dispatch. Applied it to removable startup, MTD startup, safe removal and firewall-revoke stop.
- Added a functional shell regression that plants an executable hook behind a symlinked `etc` ancestor and proves both start and stop dispatch fail before the outside hook executes. Updated the Storage Hotplug source contract for all four callsites.
- Base `main` SHA: `bbcb2ce0439eee05f87eb8007a6da9c78b325f93`. No local shell/BusyBox execution is claimed; exact-head Storage Hotplug Actions provide runtime evidence. Firmware L3 and physical-router L4 are not claimed.

---

## 2026-12-26 21:07 CST (UTC+8) — Scope WireGuard connmark restore to its routing mark

- Base main SHA: `f191082e506b88de4b5911af5691c123e22ae6f3`.
- Reviewed packet-mark setup, teardown and rollback. The PREROUTING `CONNMARK --restore-mark` rule was global to every UDP conntrack, but WireGuard removed it whenever it found the rule, even when it predated WireGuard and belonged to another routing consumer.
- Scoped WireGuard's restore rule to the reserved `WG_ROUTE_MARK` conntrack mark in setup, cleanup and rollback. This preserves any pre-existing unscoped restore rule and limits the WireGuard operation to its own marked UDP flows.
- Extended the lifecycle fixture with a pre-existing generic restore rule. It distinguishes generic from mark-scoped rules and asserts successful teardown deletes only the WireGuard-scoped rule. Exact-SHA Actions are authoritative; no local shell run is claimed.
- Parent exact-SHA WireGuard lifecycle #51951957046 passed; parent XY-C1 #51951957066 was still in progress at the last check. No target firmware L3 or hardware L4 claim.
- Exact new commit SHA `639a211686258dcda136f854ac3f604c687ef10a`: WireGuard lifecycle #51953453807, private configuration #51953453788, Process inventory #51953453868, Process fail-closed #51953453846, AI handoff docs #51953453881, six MiniUPnP regressions and 802.1x #51953453763 all SUCCESS. XY-C1 #51953453818 remains IN_PROGRESS (Build running; TRX/artifact pending). No firmware L3 or hardware L4 claim.

---

## 2026-12-26 21:43 CST (UTC+8) — Preserve original packet-rule teardown errno across rollback

- Base main SHA: `e8122b30e0b4d957481673059c3abdfb2b145138`; current exact-head WireGuard lifecycle run #51951773328 failed after POSIX shell syntax passed.
- Inspected failing job #160625062644 logs. The SAVE-rule deletion stub correctly returned status 61; rollback then called `wg_packet_mark_up()`, which reused the same global `wg_packet_mark_status` variable and overwrote the saved 61 with status 1 while checking/re-adding the missing restore rule. The source consequently returned 1 and the test observed the unrelated policy-cleanup status.
- Fixed the shared-global collision by using `wg_packet_mark_up_status` throughout setup/rollback and `wg_packet_mark_down_status` throughout teardown, so a nested rollback cannot overwrite the initiating failure. The lifecycle test retains its isolated event log and verifies the foreign-rule fixture is absent before packet teardown injections; temporary per-delete debug printing was removed.
- This is the first confirmed source logic bug in the packet-mark teardown path. Current exact-SHA regression must prove both injected deletion statuses (61, 62) are preserved and later cleanup succeeds. Previous SHA status is not validation of this fix.
- XY-C1 run #51951773371 and AI docs #51951773257 on parent `e8122b30e0b4d957481673059c3abdfb2b145138` were pending at inspection. No local host test or target firmware/TRX L3/L4 claim.

---

## 2026-12-26 21:36 CST (UTC+8) — Isolate WireGuard packet-rule deletion fault injections

- Base main SHA: `f1dfdcc71eb77585e3c615bcf2a1534c9e93beb9`; test-path rewrite fix `f1dfdcc71eb77585e3c615bcf2a1534c9e93beb9`.
- Exact-head WireGuard run #51951404213 passed POSIX syntax and the successful-start checks, confirming the temporary src_valid_mark path was redirected and set to 1. It then failed at packet-rule deletion fault injection (expected 61, got 1).
- The event log shows a foreign policy-rule collision during route teardown; prior foreign-rule test records may be mixed into later diagnostics. This test-only update explicitly asserts the foreign fixture file has been removed, clears the event file before each injected failure, and logs selected iptables delete-injection environment values to verify SAVE/RAW statuses reach the stub.
- Check the next exact-head log for the iptables delete injection diagnostics and either fix the actual rule-kind/environment issue or, if the foreign-fixture assertion fails, repair test-state sequencing. No production source change is justified until the test pinpoints the cause.
- AI docs on parent f1dfdcc71eb77585e3c615bcf2a1534c9e93beb9 and XY-C1 on parent e2a9321f2ebfaffcb5ab5628b4c65afd53d3a43f were pending at last observation. No local tests or firmware L3/L4 claimed.

---

## 2026-12-26 21:31 CST (UTC+8) — Make WireGuard src_valid_mark test redirection explicit

- Base main SHA: `e2a9321f2ebfaffcb5ab5628b4c65afd53d3a43f`; workflow self-path duplicate was removed in `e2a9321f2ebfaffcb5ab5628b4c65afd53d3a43f`.
- WireGuard diagnostic run #51951113643 on `82355d240990cc04630e7ebb2691baf6ae9d68bb` failed after syntax passed: start installed raw/CONNMARK rules then rolled them back, while the fixture's `src-valid-mark` file remained at its initial value. This commit changes the test's sed expression to replace any `WG_SRC_VALID_MARK_PATH` assignment, asserts the temporary path appears exactly in the generated script before execution, fixes the fixture's printf newline escaping, and prints the generated assignment on later status failures.
- The source file itself is unchanged in this diagnostic/fix slice; verify the new lifecycle Actions before assuming the root cause is resolved.
- The XY-C1 self-filter duplicate was exactly the second entry for its own workflow; its removal is committed but the resulting build is pending. Check exact-head XY-C1 for staged-header PASS, target build, TRX validation and artifact upload.
- AI handoff docs #51951113624 on parent `82355d240990cc04630e7ebb2691baf6ae9d68bb` PASS. No local shell tests, firmware L3 or physical-router L4 claimed.

---

## 2026-12-26 21:25 CST (UTC+8) — Remove duplicate XY-C1 workflow self-trigger

- Base main SHA: `82355d240990cc04630e7ebb2691baf6ae9d68bb`.
- Inspected XY-C1 run #51950874160 (head `6636f14284e05a7d62846fd8b58cf89ecfdecd40`): `scripts/check_samba_shared_header.py` failed because `.github/workflows/xy-c1-firmware-validation.yml` appeared twice in its own `push.paths` list (lines 29 and 183). The checker requires exactly one copy. Removed the second duplicate; no Samba code or staged-header contract was changed.
- WireGuard diagnostic run #51951113643 (head `82355d240990cc04630e7ebb2691baf6ae9d68bb`) FAILED at successful startup (expected status 0, got 1). Its new event/state output shows packet rules were installed, then rolled back, and the temporary `src_valid_mark` file stayed at its initial value. The next source/test task is to correct the test fixture's path substitution and add an explicit substitution assertion.
- AI docs run #51951113624 on `82355d240990cc04630e7ebb2691baf6ae9d68bb` PASS. Exact-head XY-C1 after this workflow edit must pass the self-check and continue to Build/TRX/artifact.
- No local checkout or host test. No firmware L3 or router L4 claim.

---

## 2026-12-26 21:20 CST (UTC+8) — Improve WireGuard lifecycle failure diagnostics

- Base main SHA: `6636f14284e05a7d62846fd8b58cf89ecfdecd40`; packet-marking source/test commit `6636f14284e05a7d62846fd8b58cf89ecfdecd40`.
- Exact-head WireGuard workflow #51950874124 FAILED: shell syntax checks passed, but `wireguard_lifecycle.sh` reported `expected status 0, got 1`; downstream private-key/boot steps were skipped. The failure output did not identify which assertion or command caused it.
- Added failure-only diagnostic output to the lifecycle test's shared `assert_status()`: on mismatch it prints the accumulated command event log and relevant interface, firewall, route, mark, rule, raw/mangle and sysctl fixture states. This is a test-only diagnostic improvement; no source behavior changed.
- XY-C1 #51950874160, handoff docs #51950874199, Process inventory #51950874121, fail-closed suite #51950874211 and several unrelated regression suites were still IN_PROGRESS at last observation. No L3 build/TRX evidence yet.
- No local checkout or host regression run; exact new-head Actions required.

---

## 2026-12-26 21:10 CST (UTC+8) — Add missing packet-mark lifecycle to the custom WireGuard launcher

- Base main SHA: `9c55f86e8edf3e9b1f28de1e6080cb6d804e6955`; preceding transactional route teardown commit: `9c55f86e8edf3e9b1f28de1e6080cb6d804e6955`.
- Confirmed XY-C1 Linux 4.4.198 enables conntrack marks, `NETFILTER_XT_CONNMARK=y`, `NETFILTER_XT_TARGET_CONNMARK=y`, `NETFILTER_XT_MATCH_ADDRTYPE=y`, raw/mangle tables as modules and proc sysctl. DIR-878, EA7500 and JCG-AC860M sampled configurations contain the same relevant options.
- Added raw PREROUTING anti-spoof guard, UDP CONNMARK save/restore for the chosen fwmark, and procfs enablement of `net.ipv4.conf.all.src_valid_mark=1` to the custom `wireguard.sh` startup path. Rules use `iptables -C` before append; repeated start will not duplicate them. The global sysctl intentionally remains enabled on stop.
- Added transactional rollback for partial packet-rule setup and teardown; stop removes packet-mark rules before policy routes and reinstalls them if later route cleanup fails. Lifecycle coverage injects raw/save/restore setup failures and save/raw teardown failures.
- Correction to the older dev-log claim: the sibling `trunk/user/wg-quick/src/wg-quick.sh` already implements CONNMARK/sysctl/raw-source-guard behavior; the custom `trunk/user/wireguard/wireguard.sh` launcher audited here did not.
- Parent exact-head #51949973489 WireGuard lifecycle PASS; #51949973476 AI docs PASS; #51949973465 Process inventory PASS; #51949973466 private config staging PASS. XY-C1 run #51949973495 FAILED before build at unrelated `Verify Samba shared-header staging contract`; TRX/artifact steps skipped. Current-slice Actions need exact-SHA verification.
- No local checkout or local shell test. No target MIPS firmware/TRX L3 or physical-router L4 validation claimed.

---

## 2026-12-26 20:48 CST (UTC+8) — Make WireGuard policy-route teardown transactional

- Base main SHA: `004f1a70648e64bbaa88b4133c26cf0fe3e0b231`; previous product-source/test baseline: `45544a0471877082d2048a13b6227945fedfad24`.
- Changed `wg_route_cleanup_mark()` to delete the managed default route before removing policy rules. A route-delete failure returns immediately with rules and fwmark untouched. If primary/suppress rule deletion or fwmark reset fails after earlier steps succeeded, rollback restores the route and all rules removed by this attempt while preserving the original error status and logging restoration failures.
- Extended `trunk/user/wireguard/tests/wireguard_lifecycle.sh` with independent route-delete (45), primary-rule-delete (46), suppress-rule-delete (47) and fwmark-reset (48) fault injections. Each verifies retained/restored interface, NAT, fwmark, route and both policy rules; final retry verifies complete cleanup.
- Repaired `SESSION_HANDOFF.md` after AI handoff validator failures #51949155302 and #51949468608; inspected logs showed the explicit end-of-session accuracy-checkpoint statement was missing. The handoff now restores the cross-session continuation contract and accurately records the missing CONNMARK/ `src_valid_mark` work as future tasks.
- Main also includes XY-C1 filter expansion commit `004f1a70648e64bbaa88b4133c26cf0fe3e0b231`, adding complete `trunk/user/wireguard/**` and `trunk/user/wg-quick/**` production filters. Exact-head XY-C1 and AI-doc Actions on that parent were in progress; inspect the resulting commit's own runs.
- Exact earlier parent Actions on `45544a0471877082d2048a13b6227945fedfad24`: WireGuard lifecycle #51948601167 PASS; Process inventory #51948601108 PASS; Process fail-closed #51948601164 PASS.
- No local checkout was available; local syntax and host execution NOT RUN. MIPS firmware/TRX L3 and physical-router L4 NOT VERIFIED.

---

## 2026-12-26 — WireGuard IPv4 full-tunnel policy routing

- Main before handoff-doc update: `10943722b7059b6e0b689f8b0aea2ec11960ecff`; source SHA `49fa30ecd068708ed1282d938e6aaf48c1e97418`; lifecycle test SHA `45544a0471877082d2048a13b6227945fedfad24`; exact code verification SHA `45544a0471877082d2048a13b6227945fedfad24`.
- Installed managed fwmark/table policy routing for unmarked IPv4 traffic, with marked WireGuard UDP endpoint traffic bypassing the tunnel default route.
- Added rule-ownership validation so teardown does not delete unrelated rules reusing a managed priority.
- Added CONNMARK save/restore for UDP endpoint connections and enabled `net.ipv4.conf.all.src_valid_mark=1`.
- Lifecycle coverage includes route install/idempotence, table collisions, foreign rule conflicts, route cleanup retry, conntrack cleanup retry, and rollback.
- Exact-SHA Actions: 51948601167 WireGuard lifecycle and key staging regression=completed/success; 51948601108 Process lifecycle inventory - 45544a0471877082d2048a13b6227945fedfad24=completed/success; 51948601164 Process inventory and lifecycle fail-closed regression=completed/success.
- XY-C1 artifact status: no successful artifact found for this code SHA.
- No physical router or target-kernel runtime test was performed.

## 2026-12-26 — WireGuard IPv4 full-tunnel and policy-rule ownership

- Current `main` HEAD: `45544a0471877082d2048a13b6227945fedfad24`.
- Added managed IPv4 full-tunnel policy routing for the custom WireGuard launcher: choose a free fwmark/table and rule-priority pair; route unmarked IPv4 traffic through `wg0`; allow marked endpoint UDP traffic to keep using the physical default route.
- Added conservative teardown: refuse to delete rules whose priority has been reused by unrelated policy; preserve the interface and NAT state when route cleanup fails.
- Added stateful lifecycle regressions for route installation, idempotent start, table collision, foreign rule conflict, teardown retry, and rollback.
- Follow-up work includes validating the exact-head WireGuard/Process Actions and XY-C1 TRX build. No router hardware validation was performed.
- Exact-head Actions: 51948601167 WireGuard lifecycle and key staging regression=completed/success; 51948601108 Process lifecycle inventory - 45544a0471877082d2048a13b6227945fedfad24=completed/success; 51948601164 Process inventory and lifecycle fail-closed regression=completed/success.

## 2026-12-26 — Propagate and normalize RC syslog timezone startup status

- Production change `02eaed6dca187bf120e79d861e40718a8efb8d1f`: `start_syslogd_unlocked()` now captures `setenv_tz()`, preserves the first remote-destination/timezone configuration error, still launches local syslog, and returns the configuration status after its RUNNING postcondition. Added a policy regression and source contract.
- Commit `4e9400d72e5690662fb77bf0ee88dfcc417a08d8` removed two stale source-check assertions that still expected the pre-fix return path.
- Follow-up `fab29067e6d123b69e7057e1817d895d9e60eac0` fixed a second edge case: negative legacy `setenv_tz()` / configuration status must not be assigned directly to `errno`. Negative results now normalize to positive `EIO`; positive errno-style first failures are preserved. Regression covers negative timezone and negative remote status.
- Exact Actions: Logger daemon lifecycle `51941635896` PASS and Process inventory `51941635686` PASS on `02eaed6`; descendant Process fail-closed `51941821087` and service ESRCH `51941821008` PASS on `4e9400d`; handoff docs `51942192367` PASS on `6e4baeb`. On current SHA `fab29067e6d123b69e7057e1817d895d9e60eac0`, Logger regression `51942410429` PASS (policy C regression and source contract), Process inventory `51942410473` PASS; Process fail-closed `51942410417`, XY-C1 `51942410408` and WAN DHCP callback `51942410422` remain IN_PROGRESS at checkpoint.
- XY-C1 `51941635594` on `02eaed6` was still IN_PROGRESS at last observation (Build step 56 active; TRX/artifact pending). No L3 result is claimed for either source SHA. The cancelled Process fail-closed run `51941635893` was superseded by a later push, not a test failure.
- No local checkout/MIPS toolchain or physical router was available; no local build/test or L4 validation is claimed.

---

## 2026-12-26 19:35 CST (UTC+8) — Propagate OpenVPN TAP bridge membership failures

- Parent main SHA: `4e9400d72e5690662fb77bf0ee88dfcc417a08d8`. The OpenVPN TAP helpers ignored the integer result of `br_add_del_if()`: startup could continue to ifconfig/OpenVPN after a failed bridge attach, and stop could attempt `--rmtun` after a failed bridge detach.
- `br_add_del_if()` is an idempotent state-transition helper: `netutils.c` returns success when the requested membership is already satisfied, and rechecks an idempotent race after ioctl. Propagating errors therefore does not make repeated attach/detach calls fail merely because the desired membership already exists.
- Updated `openvpn_tapif_start()` to return a failed bridge attach before interface configuration, and `openvpn_tapif_stop()` to return a failed detach before device removal. Existing callers already treat nonzero helper status as incomplete startup/stop and retain fail-closed rollback behavior.
- Added `scripts/check_openvpn_tap_bridge_status.py` and wired it into both push and pull_request paths of `.github/workflows/openvpn-pidfile-authority.yml`. It checks attach/detach error ordering and the bridge helper's idempotent short-circuit.
- Previous exact-SHA L3 reference: XY-C1 run `51940154829` on `80c328daf45499f257dc8e5f0dcad681e83920db` SUCCESS; Build, TRX verification and artifact upload SUCCESS; artifact `17908603560` (13,039,698 bytes). This result predates this OpenVPN source change. Current descendant Actions remain pending until observed.
- Concurrent syslog configuration result propagation and checker alignment: `02eaed6dca187bf120e79d861e40718a8efb8d1f`, `4e9400d72e5690662fb77bf0ee88dfcc417a08d8`; preserved as this task's parent history.
- Exact descendant CI on `77d89723da1093be28bacec0ed30633e88a20be8`: OpenVPN PID-file-authority `51941971507` PASS, including the new TAP error-propagation checker; workflow-size guard `51941971424` PASS; XY-C1 `51941971423` IN_PROGRESS (Build/TRX/artifact pending); AI handoff docs `51941971457` FAIL because the handoff omitted the mandatory end-of-session checkpoint section. This docs correction adds the required exact heading/sentence; its descendant validator result is pending.
- No local checkout/toolchain or physical router was available; no local build or L4 validation is claimed.

---

## 2026-12-26 — Make RWFS integration checker trigger the target firmware build

- Parent main SHA: `6632d369d7281c429e766045a750f903d0aa48c4`. Exact-parent AI handoff documentation run `51939600786` failed because the current handoff lacked the validator-required `## Active task` section; this checkpoint adds that and the required `## Verification boundary` section and refreshes the stale main/Actions facts.
- The latest preceding XY-C1 workflow `51939247606` on `01c1867520395dc12300a87196f06d11d794f37e` completed PASS, as did Process `51939247709` and HTTPD `51939247701`. However, the XY-C1 Build, TRX and artifact steps were skipped: the commit only changed checker/docs paths and `scripts/check_rwfs_mount_integration.py` was not in `FIRMWARE_VALIDATION_CHECKERS`.
- Confirmed cause: the RWFS source-contract checker already exists in `.github/workflows/xy-c1-firmware-validation.yml`'s push path filter, but `is_non_firmware_input()` classifies generic `scripts/check_*` paths as host-only unless explicitly allowlisted. Added `scripts/check_rwfs_mount_integration.py` to `FIRMWARE_VALIDATION_CHECKERS` with a comment explaining it gates production MTD/RWFS code. Added a unit test requiring exactly one path-filter entry and a firmware-build classification.
- Completed the requested MTD/RWFS worker audit: child-result reads and direct-child wait checks use bounded EINTR retry; UNKNOWN states retain descriptors/PID/PGID; private control-pipe ownership anchors the group; teardown only signals a group while the direct worker is confirmed live and requires worker plus group absence before clearing identity. No confirmed new production defect was found.
- This commit changes the build detector and its test, both already included in XY-C1 workflow path filters. Expected result: the descendant exact-SHA workflow must execute Build XY-C1, TRX validation and artifact upload instead of marking them skipped. Results remain pending until observed; no L3/L4 claim is made.
- No local checkout or MIPS toolchain is available.

---

## 2026-12-26 — Final checkpoint before context handoff

- Audited live `main` at `01c1867520395dc12300a87196f06d11d794f37e`; latest commit: `test(storage): fix RWFS retry declaration regex`. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Removable Optware revoke worker retains consumed result status across interrupted `waitpid(WNOHANG)`, fails closed on missing result pipe, resets cache on fresh launch, and retains bounded backoff when worker launch fails.
- Four-argument resume policy blocks the pending startup marker until stop completion, reauthorization, and inactive worker are all confirmed.
- Deferred poller is `USE_STORAGE`-guarded; lifecycle wrapper propagates lock-release failure; GNU89, BusyBox ash, mount-state and prototype-aware source tests are wired into CI.
- Exact-SHA Actions on `01c1867520395dc12300a87196f06d11d794f37e`: `0` PASS, `0` FAIL, `3` pending/in progress. Failed-step evidence and cancelled-job rerun requests are recorded in `SESSION_HANDOFF.md`; rerun requests are not treated as PASS.
- Next implementation item: inspect MTD/RWFS revoke worker for result-consumption and `waitpid(EINTR)` state-retention equivalence, then add a targeted regression for any confirmed defect.
- No full firmware build, TRX verification or physical-router L4 validation is claimed.

---

## 2026-12-26 19:07 CST (UTC+8) — Repair duplicate return type in MTD Optware retry worker

- Parent main SHA: `b20885d0e43b91f64b555eac4f9e009ef15b8d47`. While correcting the Optware policy-header collision, a source scan found a second compile-blocking defect in `trunk/user/rc/src/common_ex.c`: `retry_rwfs_optware(void)` was preceded by two consecutive `int` tokens. This is invalid C and had been masked because the earlier XY-C1 run stopped at a source-check assertion before compiling the firmware.
- Removed the duplicated return-type token. Extended `scripts/check_rwfs_mount_integration.py` with a focused declaration contract that requires one valid `int retry_rwfs_optware(void)` declaration and rejects the duplicate-token form.
- Parent SHA `2b47cace218b269e06a08c34d58855ae8bd10165`: Process inventory/fail-closed `51938476977` failed compiling the removable revoke policy C test due to the header collision now fixed in `b20885d0e43b91f64b555eac4f9e009ef15b8d47`; XY-C1 `51938476913` completed PASS at checker steps but skipped Build/TRX/artifact because the parent was checker/test/documentation-only. The current repair commit triggers production-source Actions; results must be checked against its exact SHA.
- No local checkout/compiler is mounted. No L3/L4 claim is made until exact-current-SHA Build, TRX and artifact verification completes.
- Next: inspect current exact-SHA Process, USB hotplug, XY-C1 and handoff Actions; fix any new concrete failure before resuming P1 PID 1 startup-result propagation.

---

## 2026-12-26 19:06 CST (UTC+8) — Fix conflicting Optware revoke policy APIs

- Parent main SHA: `2b47cace218b269e06a08c34d58855ae8bd10165`. Process fail-closed run `51938476977` failed at `Compile and run removable Optware runtime-revocation policy regression`; USB storage hotplug run `51938347701` also failed compiling the same test at its previous SHA.
- Exact compiler cause: `storage_optware_revoke_policy.h` defines removable policy `storage_optware_revoke_resume_allowed(int,int,int,int)`, while `storage_optware_start_policy.h` reused the same C identifier for the MTD two-argument gate. The revoke regression includes both headers, causing conflicting types and calls to resolve against the wrong arity. The start-policy decoder also emitted `-Wunused-function` under `-Werror` in this translation unit because it is not used there.
- Renamed only the MTD-specific helper to `storage_optware_mtd_revoke_resume_allowed()` and updated its production caller, GNU89 policy assertions and source checker. Kept the removable four-argument API unchanged. Changed the decoder to `static inline` so it is harmless when an includer only needs other shared policy helpers.
- The existing start-policy C regression still covers success, disabled restart, positive stop error and negative/unknown stop status for the MTD helper; the removable revoke regression continues exercising its own four-argument helper. No local checkout/compiler is available; exact-SHA CI is the required compile/test.
- Exact-head Process/USB/XY Actions for this correction are pending. XY-C1 `51938476913` on parent SHA `2b47cace218b269e06a08c34d58855ae8bd10165` was IN_PROGRESS at last observation; no L3/L4 claim.
- Next: inspect descendant exact-SHA Process/USB/XY results and any new failure logs; verify GNU89 `-Werror` policy compilation passes before pursuing another source defect.

---

## 2026-12-26 19:03 CST (UTC+8) — Align RWFS readiness checker with revoke-mode worker API

- Parent main SHA: `89d84df8696fc78621c1f08e8cdbc2d4290e4b68`. XY-C1 run `51938137058` failed at `Verify RWFS mount and Optware readiness integration`; `scripts/check_rwfs_mount_integration.py:46` still expected `start_status = rwfs_optware_start_worker();`.
- Production `common_ex.c` now declares `rwfs_optware_start_worker(int revoke_mode)`. The ordinary startup path deliberately calls `rwfs_optware_start_worker(0)`; the separate revoke-hook worker uses `(1)`. Updated the source checker to assert the parameterized declaration, require the normal-mode `(0)` call and use the matching marker in ordering checks. No production source changed.
- The failing XY-C1 run stopped before target build and TRX validation because the checker asserted an obsolete call signature. It is a validation-contract failure, not evidence of a firmware build failure or pass. Exact XY-C1 Actions for this checker fix are pending.
- Latest preceding main's USB hotplug workflow run `51938347701` was IN_PROGRESS at last observation after the brace-less function-locator correction. Its completion is not inferred.
- Next: inspect exact-head XY-C1 and USB hotplug results, then resume P1 RC/PID 1 startup-result propagation only after the two source-contract slices are green. No L3/L4 claim.

---

## 2026-12-26 19:02 CST (UTC+8) — Remove brace from USB hotplug function locator

- Parent main SHA: `86d4f988705b5cd4ebc916cf9bc6d7e340cc9062`. The exact-parent hotplug run `51938159233` was IN_PROGRESS at the last poll. The earlier exact-head run `51937482169` proved that the same final source-contract assertion fails with `function definition not found: storage_optware_start_result_read(void)`.
- The workflow embeds the locator as `storage_optware_start_result_read(void)\\n{`. The shared Python `function_body()` helper searches for the opening brace after the supplied signature; including the brace makes the real definition unresolvable. Removed the escaped newline/opening brace from this one lookup. The production definition follows its prototype and contains the bounded `rc_io_retry_on_eintr(errno, &interruptions)` read loop. No firmware source was changed.
- Direct extracted-source parser reproduction PASS: the runtime brace-bearing signature fails, while the brace-less signature selects the 987-byte function body and confirms the EINTR retry. Full local workflow execution was unavailable (no local checkout).
- Concurrent main progress preserved: `05d4d0ce69d3f8739328b2b8cedaca0a592085a7` adds the MTD/RWFS deferred revoke worker and exact-source XY-C1 run `51938137058` remains IN_PROGRESS at last observation; `86d4f988705b5cd4ebc916cf9bc6d7e340cc9062` adds lock-release failure regression coverage.
- The new correction commit's exact-head Actions are pending. This is a workflow/checker-only fix; no firmware L3 or hardware L4 result is claimed.
- Next: inspect exact-head hotplug, YAML validator, AI handoff and file-size Actions; recheck XY-C1 only against its own production source SHA; then resume the P1 RC/PID 1 startup-result propagation queue.

---

## 2026-12-26 — Harden removable Optware revoke completion and build guards

- Added an explicit stop-complete input to the removable Optware resume policy and negative regression coverage; reauthorization cannot resume the deferred start request after an unsuccessful or incomplete stop.
- Added a bounded `waitpid(WNOHANG)` EINTR retry path that restores the signal mask, retains the worker PID/process-group anchor and descriptors, and schedules another ownership check rather than forgetting a potentially live worker.
- Guarded the deferred removable revoke poller call with `#if defined (USE_STORAGE)` and added a source contract, preventing storage-disabled targets from referencing a helper compiled only for removable storage.
- The `opt-revoke.sh` lifecycle-lock release wrapper fails closed if the underlying release call fails. Mount inventory UNKNOWN/unreadable remains a failure, not an assumed absent mount.
- Current source checkpoint: `0e1b7bc4e5f6697c7a665b87214b1a09a52e08de`. Exact-head Actions at this checkpoint: `19` success, `1` pending/in progress, `1` failure (see `SESSION_HANDOFF.md` for run IDs). Latest policy-test revision is not claimed PASS until its exact-SHA Actions step completes.
- No full target firmware build, TRX validation or hardware L4 validation is claimed.

---

## 2026-12-26 — Complete removable Optware runtime revocation and repair lifecycle test locators

- Extended the earlier MTD/RWFS revoke queue to removable-storage Optware. Protected-listener callbacks queue work; deferred hotplug processing waits for any start worker, then runs reverse-order Optware stop hooks in a separately supervised process group under the shared lifecycle lock. The worker has a 30-second deadline and bounded retries; runtime revocation does not unmount /opt.
- Reauthorization republishes the pending removable Optware start request only after revoke completion. A failed or timed-out stop remains fail-closed; authorization polling and retry state are covered by the pure C policy helper and regression test.
- Added and installed `opt-revoke.sh`, wired its syntax/policy checks into the relevant workflows, and hardened mount-state inventory so unreadable, empty, malformed or duplicate /proc/mounts snapshots are UNKNOWN rather than treated as absent. Removed an invalid awk `next` from the BEGIN scanner.
- Fixed two source-contract locator defects exposed by Actions: the Process checker now selects the protected-listener function definition rather than its prototype; the USB hotplug workflow does the same for `storage_optware_start_result_read()`. Both failures arose because the old text extractor selected the first matching forward declaration.
- Local C policy regression compiled with GNU89, `-Wall -Wextra -Werror`, and executed PASS. ASan execution was unavailable in the Python tool process because its runtime was not first in the library list. No full firmware build or hardware test is claimed.
- Exact source checkpoint `28cd6292b07abe3023829dd7cbead3478bb8c605`: Process inventory `51935933945`, Transmission `51935933940`, Aria2 `51935933986`, and HTTPD `51935933966` PASS. USB hotplug `51935934005`, Process fail-closed `51935934045`, and XY-C1 validation `51935933976` were IN_PROGRESS at the last poll; recheck exact-SHA outcomes.
- Next: inspect those three runs and fix any exact failure, then continue production source/test work. No L3 or L4 result is asserted.

---

## 2026-12-26 — Queue MTD Optware teardown on runtime firewall revocation

- Parent main: `9fb44ea12fb6eafa1039ae53863b8dabb599be62`; the previous Optware-start authorization commit had 38/39 push Actions completed successfully at last poll. Process inventory/lifecycle `51932523994`, AI handoff docs `51932523919`, and USB hotplug `51932523641` passed. XY-C1 validation `51932523678` was still building; no artifact/L3 result was available.
- Closed the MTD/RWFS runtime-revocation gap: protected-listener revocation now calls `request_rwfs_optware_firewall_revoke()`, which only captures pending restart intent and schedules deferred work. It never runs arbitrary Optware service stop hooks or the blocking stop routine from the firewall callback.
- PID 1's deferred `retry_rwfs_optware()` gives revoke state priority over normal result/start handling, invokes the existing private-process-group stop routine, and keeps the request fail closed on any unconfirmed stop. Only a confirmed stop can restore a pending startup; the normal MTD launch path rechecks firewall authorization.
- Added `storage_optware_revoke_resume_allowed()` policy and regression cases for success, no restart intent, positive errors and negative/unknown errors. Extended Process source contracts and push/PR path filters for the policy header and C test.
- L1 source ordering and callback-boundary review PASS in the edited content. Local C/Python execution NOT RUN (no checkout/toolchain). Exact-head Actions for THIS COMMIT PENDING; no L3/L4 claim.
- Remaining: removable-storage Optware is startup-gated but lacks retained worker process-group ownership for runtime revoke. Next design bounded deferred ownership/cleanup; do not call arbitrary stop scripts synchronously.

---
## 2026-12-26 — Gate Optware startup on protected-listener authorization

- Parent main: `5d120d004b8b93ee0b3ad898d3fe2821e6ed6c95`. Its 8 exact-head push Actions all completed successfully: MiniUPnP options `51930740067`, UDP framing `51930740144`, AI handoff docs `51930740171`, 802.1x `51930740111`, NFQUEUE `51930740101`, select bounds `51930740129`, SSDP header bounds `51930740123`, and network/lease text safety `51930740169`.
- Found two startup entrypoints for arbitrary Optware init.d hooks that bypassed `services_protected_listener_start_status()`: MTD/RWFS startup/retry in `common_ex.c`, and removable-storage launch in `services_stor.c`.
- Added firewall/mode authorization checks before each worker launch. MTD denial preserves pending state and schedules the existing deferred retry/result poll; each MTD retry checks again before relaunch. Removable-storage denial returns before creating the result pipe or forking; `try_start_stor_apps()` already retains the request marker when its async start fails.
- Extended `check_optware_lifecycle_lock.py` to assert both authorization orderings and MTD/removable retry behavior. The Process workflow already has path filters for both C sources and the checker.
- L1 source-contract/ordering review PASS. Local Python/C tests NOT RUN (no local checkout/toolchain). Exact-head Actions for THIS COMMIT PENDING.
- Important remaining boundary: this commit blocks new Optware hook startups while authorization is false. It does not terminate already-running hooks after runtime revocation; next task is a bounded asynchronous stop design that never blocks PID 1 on arbitrary user scripts.

---
## 2026-12-26 — Exact SHA handoff checkpoint

- Tested source SHA: d3752a09898809df369374ac2dae5b869233b256.
- Relevant exact-head push workflows: 0 PASS, 8 PENDING, 0 FAILED, total 8.
- Pending: MiniUPnP options parser whitespace and pointer safety (51930686737); MiniUPnP select descriptor bounds regression (51930686664); MiniUPnP NFQUEUE SSDP packet framing regression (51930686711); MiniUPnP UDP datagram receive framing regression (51930686670); MiniUPnP SSDP M-SEARCH header bounds regression (51930686701); MiniUPnP network and lease text input safety (51930686691); 802.1x event-loop, descriptor and RADIUS safety (51930686677); HTTPD Authentication and Security Regression (51930686650).
- Failed: none.
- XY-C1 production gates: [].
- Frozen backup ref: 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Next action: Continue the next independent P1 source audit while the listed exact-SHA workflows are pending; return to any failures as soon as they complete.

---

## 2026-12-26 — Correct bridge-wait index contract and handoff checkpoint

- Follow-up to d0cab64825c6890738d5d82a8964092a700cf517: the bridge wait checker now calculates every source position from bridge_compact, avoiding raw-source/compacted-source offset mixing while enforcing the new wait/radio/guest-isolation/rollback/br0 order.
- Exact production SHA a133f2f688fd393cb6b9ceff60dd382f7442bbe4 had one additional CI failure: AI handoff run 51930270623 rejected the handoff because it lacked the exact required Active task heading and mandatory end-of-session checkpoint sentence. Restored those contract elements and retained the current task/validation boundary.
- This is checker/documentation-only. No production firmware source changed. Local Python execution NOT RUN; exact-head Actions for THIS COMMIT PENDING.
- Next: inspect exact-head bridge wait and AI handoff workflows, plus Process check results on the production SHA; then continue P1 PID 1 status propagation.

---
## 2026-12-26 — Align bridge-wait contract with deferred fail-closed br0 activation

- Production commit a133f2f688fd393cb6b9ceff60dd382f7442bbe4 implemented the guest-isolation-before-br0 gate. On that exact SHA, dedicated bridge-wait workflow 51930270705 failed only at scripts/check_bridge_init_waits.py:97, whose source contract still required the previous rc_bridge_init_bridge_up_block_status(bridge_setup_status, operation_status) assignment.
- The C regression steps before the failed source-contract step all passed on the exact SHA: GNU89 bridge initialization policy, EINTR-safe service wait, LAN restart stop-stage policy and AP-DHCP rollback ordering.
- Updated the bridge wait checker to assert the three-input guest-rollback block policy, saved wireless wait status, and revised ordering: wait -> radio settle/config restoration -> guest isolation -> rollback verification -> bridge gate -> br0 IFUP. The previous assertion that bridge IFUP preceded radio settle is removed.
- This is validation-only; no firmware source changes. Local Python execution NOT RUN. Exact-head Actions for the checker follow-up are PENDING.
- Next: inspect exact-head Process, LAN bridge wait, guest isolation and related Actions; then continue the P1 PID 1 startup-result task.

---
## 2026-12-26 — Keep LAN bridge down until guest isolation rollback is verified

- Parent main: `221245753605fce530cea23c3bf608fdbe2f5e34`. Exact-head validation-only checker repair `221245753605fce530cea23c3bf608fdbe2f5e34` is green: Process inventory/lifecycle `51929477242`, AI handoff docs `51929477295`, HTTPD `51929477232`, service lifecycle ESRCH `51929477238`, LLTD `51929477246`, 802.1x `51929477278`, and six MiniUPnP suites `51929477209`, `51929477245`, `51929477252`, `51929477262`, `51929477265`, `51929477267` all completed success on that exact SHA.
- Found a LAN exposure ordering defect in `init_bridge()`: br0 was enabled before guest isolation and guest-AP fail-closed rollback completed. A rollback/verification failure was merely aggregated as DEGRADED, while `lan_bridge_start_allowed` remained true, permitting `start_lan()` to activate br0 anyway.
- Moved br0 activation after radio settle/restoration, guest isolation, and guest-AP containment. Added `rc_bridge_init_bridge_up_block_status_after_guest_rollback()`; it preserves required setup/wait first-error priority and makes failed guest rollback a hard bridge-up blocker. The failure branch leaves `lan_bridge_start_allowed=0`, so `start_lan()` cannot retry into an unsafe bridge state.
- Added C policy regression coverage for successful rollback, positive/negative rollback errors, and first-error precedence. Extended Process inventory source-contract checks to enforce guest isolation/rollback -> gate -> br0 UP ordering and the `start_lan()` preflight.
- L1 source-order verification PASS. Local C/Python execution NOT RUN (no local checkout/toolchain). Exact-head Actions for THIS COMMIT PENDING; no L3/L4 claim.
- Next: inspect exact-head Process inventory/lifecycle and guest LAN isolation Actions, then continue P1 PID 1 startup-result propagation.

---

## 2026-12-26 17:37 CST (UTC+8) — Align Process lifecycle checker with detached-helper argv contract

- Parent main: `248b4969b2ba24ab0ebdc04e313aca724d3283ed`. Exact-head Process inventory run `51928368865` failed on this SHA at `scripts/check_process_lifecycle_integration.py:4582`; the production detached helper had already changed to the two-argument form, but this final source-contract locator still searched for the old one-argument signature.
- Corrected the locator to match `start_detached_script(const char *script_path, const char *script_argument)` and added an explicit assertion that `(char *)script_argument` is present in the helper body. Live `rc.c` confirms argv forwarding as `{ script_path, script_argument, NULL }`. No production firmware source changed.
- Exact-head CI on the parent SHA: Process inventory/lifecycle `51928368865` FAIL (source-contract locator only); the other 12 triggered push workflows PASS, including AI handoff docs `51928369113`, USB storage `51928368880`, HTTPD `51928368920`, AliyunDrive `51928369003`, PID 1 mdev `51928368999`, 802.1x `51928368871` and six MiniUPnP checks.
- Local checker execution: NOT RUN (no local checkout). L1 live-source/contract comparison PASS. Exact-head Actions for THIS COMMIT: PENDING. No L3/L4 claim; earlier storage L3 evidence remains scoped to production SHA `5d32cc3`.
- Next: inspect exact-head Process inventory and AI handoff Actions on THIS COMMIT; then continue the roadmap's P1 RC/PID 1 startup-result propagation work.

---
## 2026-12-26 17:48 CST — Complete detached-helper and canonical handoff assertions

- Exact checker-contract commit 829ccf15c9d446306d388912c026db38c4eb03ae successfully published four validation updates and triggered 17 workflows. Workflow-size guard 51928236521 PASS.
- Two residual contract failures were identified in exact-head logs: mdev security run 51928236441 now passed the revised launch-call assertions but found a second old helper signature locator in scripts/check_dev_init_boot.py at line 2321; AI handoff docs run 51928236525 found section headings were titled Active implementation / Historical production verification boundary instead of the required exact Active task / Verification boundary. Both are corrected here.
- Firewall Startup 51928236447, notification queue 51928236647, AliDDNS transport 51928236543, AliyunDrive 51928236567, Process inventory 51928236659, HTTPD 51928236530, USB storage 51928236565 and 802.1x 51928236499 were still in progress at last poll. Their exact outcomes must be checked on their own SHA before closing the validation slice.
- The helper source signature is now asserted as the two-argument form and the regression also checks script_argument is inserted into argv. No production C/shell source changes in this test-only commit. No new firmware L3 or hardware L4 claim.

---

## 2026-12-26 17:45 CST — Update source contracts for explicit WireGuard authorization argv

- Exact production SHA 7bfe7b6eb77a23e6980acbb097915e2ba43a320b had 59 push-triggered workflows. Six failed because four source-contract checkers retained pre-change launch syntax: notification queue 51927770076, Firewall Startup 51927770315, AliDDNS transport 51927770397, and shared boot checker consumers mdev 51927769970, AliyunDrive 51927769947 and Process inventory 51927770317.
- Confirmed failure causes from job logs: notification queue expected one-argument helper signature; firewall checker expected unparameterized launch strings; check_dev_init_boot.py expected the same old launch strings; AliDDNS required the old autostart marker. Each failure occurred in a source-contract assertion/ValueError after preceding functional tests.
- Updated the notification workflow to inspect the new two-argument helper and assert VPN grant propagation; updated shared boot checker, firewall integration checker and AliDDNS CA-order contract to the exact new argument-bearing calls. This is test-only and does not change production source.
- Exact 7bfe push results independently observed PASS: radio state 51927770337, 802.1x 51927770000, AI handoff docs 51927769962, HTTPD 51927770254, Process lifecycle inventory 51927770094, NFS 51927769943 and workflow size guard 51927770307. XY-C1 51927770097, Wireless DBDC 51927770300, NVRAM audit 51927770242 and USB storage 51927770012 were still in progress at last poll. No new L3/L4 claim.
- Current checker-contract commit is pending publication and exact-head reruns.

---

## 2026-12-26 17:31 CST — Carry checked WAN authorization into WireGuard autostart

- Exact validation SHA 2166c5a897d54bd670a767c557bb25a4610fba78: NFS daemon lifecycle run 51927482634 PASS, AI handoff documentation 51927482638 PASS, workflow size guard 51927482606 PASS, HTTPD security 51927482656 PASS, 802.1x 51927482693 PASS, and six MiniUPnP runs 51927482574/51927482591/51927482650/51927482661/51927482669/51927482598 PASS.
- Follow-on source review found autostart.sh directly launching WireGuard after its connectivity wait, while RC's start_wireguard()/restart_wireguard() paths enforce services_remote_listener_start_status("WireGuard") from the checked firewall/WAN authorization. Direct invocation could bypass the WAN/AP-mode gate despite firewall readiness.
- PID 1 now passes the already computed vpn_server_start_allowed as a dedicated autostart argument through the detached-exec argv. The autostart script defaults missing or malformed arguments to deny and only calls wireguard.sh start for an exact "1". The persistent custom started_script remains without arguments. FRP already dispatches through notify_frp and RC authorization.
- Extended the existing firewall source-contract checker and added BusyBox-compatible sh syntax validation to Firewall Startup workflow. This source/test/workflow/handoff slice is published as one atomic main commit; exact-head Firewall, XY-C1, Process and HTTPD checks are pending. No hardware L4 is claimed.

---

## 2026-12-26 17:24 CST — Repair stale NFS implementation locator and complete handoff checkpoint

- Exact checker-fix SHA 33bdeb63885c3ff7cf19e7259d806dfed73e51a1: Firewall Startup run 51927185282 PASS; HTTPD run 51927185283 PASS; six MiniUPnP checks 51927185195/51927185214/51927185219/51927185229/51927185264/51927185273 PASS; 802.1x run 51927185295 PASS.
- AI handoff docs run 51927185311 failed with a precise missing-string error: handoff must contain "Before context exhaustion". The previous exact mandatory checkpoint sentence was present, but the cross-session execution guard also requires that phrase. SESSION_HANDOFF.md is corrected with the required exact heading/content and complete current-state/active-task/verification/first-action sections.
- Prior NFS run 51926784139 failed only in the final source contract at its safe_remove_all locator. The old public safe_remove_all_stor_devices() is now a compatibility wrapper; the implementation is safe_remove_all_stor_devices_with_snapshot(), where the storage lock is acquired before stop_stor_apps(). The workflow assertion is updated to inspect that real implementation.
- Exact production XY-C1 run 51926784001 on production source SHA f32edef was still IN_PROGRESS at last poll (detector PASS, Build IN_PROGRESS, TRX/artifact pending). Wireless DBDC cross-build 51926784014 was also IN_PROGRESS; NVRAM transaction audit 51926783958 PASS. No new firmware L3 or hardware L4 is claimed.
- This commit changes the NFS workflow contract and session handoff/log only; it does not alter firmware production source. Exact-head NFS and handoff Actions are pending.

---

## 2026-12-26 17:18 CST — Correct firewall source-check order and handoff contract

- Exact main SHA f32edef397f6ec4ad84d6f7e1581bcfcda20ff02 exposed two validation-contract defects, not a production compile failure. Firewall Startup run 51926783883 passed its pre-existing runtime-policy and source checks, then the new integration checker asserted that copyscripts.sh ran before the checked firewall predicate assignment. The actual PID 1 order is deliberate: calculate the checked firewall gate, run start_services_once(), install the CA trust store, then branch to the persistent/autostart scripts. Correct the checker to assert assignment < CA copy < gated-script branch.
- AI handoff documentation run 51926783285 failed because SESSION_HANDOFF.md omitted the exact mandatory checkpoint statement required by scripts/check_ai_handoff_docs.py. Restore the canonical rule sentence; keep materiality conditional and avoid no-op synchronization commits.
- Other exact-head results already observed: HTTPD security run 51926783849 PASS; Process lifecycle inventory run 51926783356 PASS; workflow size guard run 51926783990 PASS; RC kernel console loglevel regression run 51926783764 PASS; AP/router checked-consumer regression run 51926783911 PASS. XY-C1 run 51926784001 is still building the production-source SHA and must finish same-SHA Build/TRX/artifact gates.
- This follow-up changes only the integration checker and canonical handoff text; no firmware production source is changed here. Exact-head reruns are pending. No hardware L4 is claimed.

---

## 2026-12-26 17:15 CST — Gate post-firewall user and optional startup scripts

- Exact validation SHA 858f390f6eb1dc5fe8ff540ec5fc24f145bdc419 completed all 11 push-triggered workflows successfully. USB storage run 51926091421 passed every step, including the checked-eject and persistence source checker. AI handoff docs, HTTPD security, 802.1x and all triggered MiniUPnP checks passed.
- XY-C1 run 51926091480 completed successfully in host-only mode: its production-input detector found no firmware source changes, so Build XY-C1, TRX verification and artifact upload were correctly SKIPPED. This is not a new firmware L3 claim. The earlier production SHA 5d32cc3 has its own successful Build/TRX/artifact evidence.
- Caller review found a firewall containment bypass: init_router() called start_services_once(), which intentionally stops or denies protected listeners when checked firewall or AP-mode prerequisites fail, but then unconditionally launched the persistent root script /etc/storage/started_script.sh and firmware /usr/bin/autostart.sh. The latter launches wildcard-sensitive services including AdGuardHome, Shadowsocks and WireGuard and executes the persistent ap_script.sh.
- Reuse firewall_startup_policy_protected_listeners_boot_allowed_checked(ap_mode_status, is_ap_mode, firewall_startup_status) at the PID 1 caller. Both persistent user startup and optional-service autostart now execute only when that exact checked predicate allows startup. Unknown AP mode and failed router firewall prerequisites skip both; verified AP mode retains its existing behavior. Added a Python integration checker, workflow path triggers and a dedicated firewall job step.
- The source, integration checker, workflow and handoff are published as one atomic commit. Exact-head Firewall Startup, Process, HTTPD and XY-C1 validation are the next acceptance gate. No hardware L4 is claimed.

---

## 2026-12-26 17:06 CST (UTC+8) — Repair storage eject source-checker Python syntax

- Exact main SHA 91c43c344e04b898775b3ce7dd8af65e71d613dc USB storage push run 51924821645 completed all 62 preceding storage steps, then failed when invoking python3 scripts/check_storage_safe_remove.py: Python reported SyntaxError at line 1096 because a Python source-contract assertion used C's && operator instead of and.
- Corrected only that boolean conjunction; the two declaration assertions and their error message remain intact. A focused Python compile reproduction confirmed the old expression raises SyntaxError and the corrected expression compiles. The complete checker and workflow remain to be validated by exact-head Actions because no local repository checkout is available in this session.
- Parent main: 91c43c344e04b898775b3ce7dd8af65e71d613dc; checker, handoff and log are published together in THIS COMMIT. Exact-head Actions are pending. This is a checker-only repair; no production source changes, local firmware build, or hardware test are claimed.

---

## 2026-12-26 00:56 PST (UTC-8) — Restore storage wrapper contract after exact-head regression

- Exact validation SHA `4759ce12582630b6e58e58c9bff7f4d30dd58f98` USB storage run `51924376853` failed only at the final whole-storage caller-graph source-contract step. The failing Python heredoc line 200 assigned `status_eject_all` to the new snapshot-aware implementation instead of the compatibility `safe_remove_all_stor_devices_with_status()` wrapper; the next assertion then correctly failed to find the wrapper's delegation call.
- Restored that locator to the status wrapper. The distinct `eject_all` and later `remove_all` implementation inspections still target `safe_remove_all_stor_devices_with_snapshot()`; both old API delegation assertions remain enabled. No test or source assertion was removed.
- On the same `4759ce1` validation SHA: HTTPD run `51924376866` PASS; AI handoff run `51924376765` PASS; 11/12 exact-head validation workflows PASS, with storage as the sole failure.
- Production source SHA `5d32cc3be2a54a32255cf4e4bae271e12b5e59b5` Process lifecycle run `51924033769` PASS, including detached-daemon rollback, Ralink 802.1X readiness and wireless-auth rollback fatal-gate regressions. XY-C1 run `51924033563` was still in Build at last poll; TRX/artifact pending. Current production L3 therefore remains unverified.
- Parent main `4759ce12582630b6e58e58c9bff7f4d30dd58f98`; this commit changes only the storage workflow source contract and this handoff/log. No local firmware build or physical-router result is claimed.

---

## 2026-12-26 16:51 CST (UTC+8) — Repair exact-head storage and handoff CI contracts

- Exact main SHA `5d32cc3be2a54a32255cf4e4bae271e12b5e59b5` published the snapshot-under-lock storage fix. Its first exact-head Actions exposed two validation-contract mismatches, not a demonstrated runtime regression: HTTPD run `51924033770` failed at `Verify storage safe-eject failure gates spindown` because the workflow inspected the old checked-status wrapper after its implementation moved behind `safe_remove_all_stor_devices_with_snapshot()`; AI handoff run `51924033788` rejected the handoff because the mandatory checkpoint phrase/headings and conditional-document-edit rule were not present.
- Updated both HTTPD and storage-hotplug workflow source checks to inspect the snapshot-aware implementation, explicitly verify the checked-status/legacy compatibility wrappers, and assert `flash_firmware()` uses the snapshot-returning API. Existing assertions remain; no storage test was removed or weakened.
- Reworked `SESSION_HANDOFF.md` to satisfy the repository's exact cross-session contract (current-state/task/verification/first-action sections plus mandatory accuracy checkpoint); it records the two failures and the still-running exact-head storage/XY-C1/Process/NVRAM runs.
- Parent main `5d32cc3be2a54a32255cf4e4bae271e12b5e59b5`; resulting workflow/handoff/log commit: THIS COMMIT. This is a validation repair only; no production source changes. Exact-head reruns are pending. The original `5d32cc3` XY-C1 full build/TRX run remains pending at this checkpoint; no L3/L4 claim.

---

## 2026-12-26 16:48 CST (UTC+8) — Fence firmware-eject rollback snapshot against hotplug races

- Confirmed race: `flash_firmware()` read removable-disk state before the safe-eject path acquired the shared storage-operation lock. An mdev ADD/REMOVE event could change mounted/swap state between snapshot and eject, leaving rollback with stale topology.
- Added `safe_remove_all_stor_devices_with_snapshot()`: acquire the existing cross-process lock before the checked inventory read, retain that snapshot through unmount/fallback/postcondition checks, and transfer ownership only after physical eject is verified. Existing checked-status and legacy APIs remain compatible. Firmware update now uses the lock-protected snapshot for immediate and later abort restoration.
- `scripts/check_storage_safe_remove.py` asserts lock → inventory → stop → unmount/fallback → postcondition → transfer order and rejects the old unlocked flash snapshot.
- Base main: `d05f1806bfbff8b6fa184c185567da91c42c4f38`; resulting commit: THIS COMMIT (resolve SHA on next recovery). Changed: `trunk/user/rc/src/services_stor.c`, `trunk/user/rc/src/rc.c`, `trunk/user/rc/src/rc.h`, `scripts/check_storage_safe_remove.py`, `dev_log.md`, `REFACTOR_ROADMAP.md`, `SESSION_HANDOFF.md`.
- L1 source-order/ownership review: PASS. Repository Python regression and exact-head Actions have not yet executed on this commit. No local target build or hardware test is claimed.
- L3: XY-C1 Build/TRX/artifact PASS on earlier production SHA `b67a0f634a79aa6fc9cb0e68d3081ef81217e801` (run `51921541717`, artifact `17902450474`); this later source is NOT L3 verified. Router L4 NOT VERIFIED.
- Exact-head push CI: PENDING at commit preparation. Next: check this SHA's storage/HTTPD/AI-handoff/XY-C1 runs, then continue P1 RC/PID 1 startup-result propagation; the stop-services caller review is complete.

---

## 2026-12-26 — Complete VPN link-state and service-stop caller reviews

- Exact docs commit `184f88c6ecc00a03749155d0208e4195ae2ff609` passed all eight exact-SHA checks, including `validate-handoff-records`; the literal required heading `Mandatory handoff checkpoint` is now accepted.
- XY-C1 run `51917704666` remains `in_progress` on firmware-source SHA `684fd210d69b5b4a4a72fa7bfed333b14bfeace1`. Its `Build XY-C1` step is still running; `Verify TRX output` and artifact upload are pending. No L3 build result is claimed.
- Reviewed `ipup_vpnc_main()` and all known `vpnc_state_t` consumers. The value is a tunnel/link-up marker used by the VPN client UI and L2TP lifecycle logic, not a promise that the route set was installed. OpenVPN follows the same distinction for link-up versus ancillary DNS policy. The callback continues to return the route-application error; no state semantic defect was found.
- Reviewed `stop_services()`, `stop_services_lan_wan()`, their firmware-update and `shutdown_router()` callers, and shutdown persistence gates. Stop groups are covered, error aggregation retains the first stop failure, firmware update separately stops UPnP/authentication/PPPoE relay/IPTV and storage-backed services, and the powerdown persistence predicate includes all relevant teardown statuses. No source defect was established.
- Reviewed `safe_remove_all_stor_devices()` and its storage-app stop/rollback boundary. It holds the storage operation lock, rolls back application services when stop preflight fails, verifies final mount inventory, and intentionally leaves storage apps stopped if unmount is incomplete. A separate question remains for post-eject firmware-update aborts: after a successful eject, a later persistence/wait/flash-command failure returns to the running router with storage still unmounted. Confirm hotplug ownership and intended remount semantics before changing this.
- Source files reviewed: `rc.c` (`565c2b9afb0a2530a554c609e041fc18b2f30b3d`), `services.c` (`00f826fcb7f94a677eae47f0eac1eed709b832b2`), `services_stor.c` (`9f674e621c1241aa7e5d1b16a2b1cd1a07b261f9`), and `storage_service_stop_policy.h` (`32425e731040f8cefca33ba8b741499340297fea`). These were inspection-only; no code change made in this review.
- Frozen backup rechecked unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## 2026-12-26 — Correct the exact mandatory checkpoint heading contract

- Exact docs SHA `aba92571ba8f03502a05dbf445a8cb7ae0015072` passed the eight non-handoff workflow checks, but `validate-handoff-records` failed because the checker requires the literal heading substring `Mandatory handoff checkpoint`; the prior heading inserted words between these required tokens.
- Corrected the handoff heading to `Mandatory handoff checkpoint — end-of-session accuracy checkpoint`, preserving the required statement that the checkpoint is mandatory while a document edit is conditional.
- Current source state is otherwise unchanged. XY-C1 run `51917704666` on source SHA `684fd210d69b5b4a4a72fa7bfed333b14bfeace1` remained at Build XY-C1; TRX and artifact steps remain pending.

## 2026-12-26 — Align the handoff checkpoint with the mandatory docs contract

- Exact docs SHA `0b5f2ed74bb348050db5f8fbeb42a64715385863` passed the MiniUPnP descriptor, UDP receive, NFQUEUE framing, SSDP header, text-policy, config-line, 802.1x event-loop/RADIUS and bounds checks. The AI handoff docs contract failed only because the handoff section omitted the required explicit end-of-session accuracy-checkpoint wording.
- Updated `SESSION_HANDOFF.md` to state the mandatory checkpoint and conditional document-edit rule explicitly, preserving the active VPN/XY-C1 first action. No source changes.
- XY-C1 run `51917704666` on source SHA `684fd210d69b5b4a4a72fa7bfed333b14bfeace1` remained in Build XY-C1 at last poll; TRX verification and artifact upload were pending. No L3 claim.
- The next exact-head handoff Actions must pass on this docs-only descendant; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.

## 2026-12-26 — Validate VPN client route selectors at backend and UI boundaries

- Product commit `745a73f3b38935431d1a47076c4dbeb9b7f80fb9` fixes a confirmed fail-open interpretation of `vpnc_dgw`: a direct string comparison treated malformed values as "disabled". The route-lease builder now uses the existing strict NVRAM boolean parser and rejects malformed values before publishing the route lease. Added GNU89 policy coverage for empty/default-off, 0, 1, whitespace-padded 1, malformed strings and null arguments.
- The first exact-SHA VPN server Actions run `51917274099` compiled and passed the route-lease policy test, route-lease source checker, secure route-lease file test and runtime NVRAM policy test, then failed only because `scripts/check_vpn_client_nvram_state.py` still required the old direct comparison. Checker-only commit `fbd474471eec2433fd1fe76961f0f8d9a3d406b4` aligned that contract; exact VPN server run `51917406221` passed.
- The same first SHA's WAN-route Actions run `51917274088` failed only at an inline workflow assertion that still required the removed `strcmp(default_gateway, "1")` assignment. Workflow-only commit `b01d28b263421e541919fabff8abafe161f29e26` now requires the strict helper call and normalized assignment; exact WAN-route run `51917474142` passed. Its AI handoff `51917474117`, workflow-size `51917474119` and HTTPD `51917474094` checks also passed.
- A second, related UI input gap was confirmed in `vpncli.asp::validForm()`: it previously invoked remote-subnet validation only when the network field was nonempty, allowing a mask-only half-pair through the form. Current product/UI commit `684fd210d69b5b4a4a72fa7bfed333b14bfeace1` invokes the pair validator when either field is present, and updates the route-lease source checker plus VPN workflow push/PR path filters.
- On current SHA `684fd210d69b5b4a4a72fa7bfed333b14bfeace1`, exact VPN server run `51917704721` passed all relevant C and source checks; process inventory `51917704665`, HTTPD security `51917704678`, AI handoff documentation `51917704708`, and workflow-size guard `51917704688` passed. XY-C1 run `51917704666` was still building at the last poll; do not claim Build/TRX/artifact success until those exact steps complete.
- Earlier XY-C1 run `51917474120` on checker-only workflow SHA `b01d28b` completed successfully but skipped Build, TRX verification and artifact upload after firmware-input detection found no production firmware changes. It is host-only validation, not an L3 firmware result.
- The original product SHA `745a73f` retains two CI failures from stale source contracts; subsequent exact-head checker/workflow commits pass the corrected gates. Other 745 SHA runs passed process lifecycle, inventory, DNSMasq, NVRAM, VPN DNS, PPP options, firewall, AP/router and HTTPD gates.
- No local target build or physical router was available/claimed. The next bounded task is to verify whether `ipup_vpnc_main()` publishing `vpnc_state_t=1` after route-apply failure matches the defined tunnel-state semantics; trace consumers before changing production behavior.

## 2026-12-26 — Persist explicit VPN client route-less session intent

- Confirmed a callback failure for valid VPN client configurations with no route intent: the route builder accepts absent optional remote selectors and can suppress a remote route that overlaps the LAN, but the route-lease validator rejected the resulting all-zero route flags. A simple no-journal workaround would also be unsafe: the down callback could mistake that modern route-less session for a legacy missing journal and, after live selectors changed, attempt to delete routes never installed by that session.
- Route lease records now permit a validated zero-route intent. The up callback persists that marker atomically, while route application is a no-op when both route flags are clear. The legacy down fallback also publishes an empty marker and treats any successfully published record as present, then removes it through the same validated teardown path.
- Added GNU89 route-less policy round-trip/apply coverage plus a real private-file publish/read/remove regression for the empty session marker. The route-lease and broader VPN NVRAM source contracts now verify the explicit empty-marker publication and teardown sequence. The first route-lease Actions run reached the new test but rejected its fixture because the canonical no-remote-route fields are "0.0.0.0", not empty strings; the test fixture now matches the production builder. The corrected exact-SHA Actions run is pending; no local firmware build or physical-router test is claimed.

## 2026-12-26 — Report detached update-worker rollback failures and align PID 1 source contract

- Product commit `c05aa2326aaaba408bf0c5d3dcd43e838874b406` fixes a caller-backed lifecycle gap: four Shadowsocks update workers called `rc_detached_exec_start(argv, NULL)`, discarding secondary rollback/SIGCHLD recovery status even though `rc.c::start_detached_script()` already logged it. A guarded shared helper now collects the cleanup status, preserves primary-error precedence, logs cleanup and launch failures separately, preserves errno, and routes `update_chnroute()`, `update_gfwlist()`, `update_dlink()` and `reset_dlink()` through the checked path.
- Added `check_shadowsocks_detached_worker_rollback_diagnostics()` to `scripts/check_optional_app_start_status.py`; the process-lifecycle source gate validates helper wiring and diagnostics. Exact c05 process-lifecycle `51910314128`, process inventory `51910314056`, NVRAM audit `51910314167`, Shadowsocks lifecycle `51910314080` and USB storage `51910314142` passed. Overall c05 push fanout: 39 PASS, one stale source-contract failure, one XY-C1 build still in progress at last poll.
- PID 1 run `51910314077` failed only because `.github/workflows/rc-notification-queue-stability.yml` asserted the old direct wrapper call for `update_chnroute`. Workflow-only commit `5c7df88ed9edf6993fcb71202ef11fa17fbb69e6` aligns the assertion to `start_detached_ss_worker(argv[0], argv)`. Exact child runs all PASS: PID 1 `51910646973`, AI handoff `51910646913`, workflow-size guard `51910646937`, HTTPD security `51910647013`.
- Test-only commit `988b7afff884cd546e3ad1e3808386645a032ae1` resolves the detached failed-launch race by accepting only child exit 127 or SIGKILL after the error frame is observed; exact process, PID 1, HTTPD, AP/router, process-inventory and NVRAM gates passed. Its XY-C1 run completed with Build/TRX/artifact skipped, so it is not L3.
- Scanned every production C source under `trunk/user/rc/src`: detached-exec header/use exists only in `rc.c` and `services.c`; the RC caller already reports cleanup status, and all four service callers are now covered. No local compile/build or physical-router test was performed. c05 XY-C1 run `51910314431` remains the pending production-build gate; no L3 claim is made until Build, TRX verification and artifact upload pass on that exact SHA.
## 2026-12-25 — Wire the IPTV port test into the XUPnPD workflow

- Exact WAN-route run 51908994560 for source SHA 8f88084bcece71129047ddd78a4d9437ea569e1d passed the preceding route and XUPnPD C regressions, then failed only when scripts/check_xupnpd_startup.py searched for a double-escaped newline delimiter (ValueError at line 208). Checker-only commit 82f8df3b825818e19e399805552c369c1a610cef changed the endpoint to the direct next-branch marker.
- The process-lifecycle run for the first source SHA was cancelled after 152/152 job steps completed; its new IPTV-port test step was marked skipped. The separate XUPnPD trusted-storage run 51908994545 passed, but it does not compile the new port policy.
- Added an explicit GNU89/ASan/UBSan compile-and-run of iptv_proxy_enable_port_policy.c to wan-route-status.yml and added both the header and test to its path filters. Its existing XUPnPD source checker runs immediately after those tests. This ensures the current policy and checker are tested together on the resulting exact head.
## 2026-12-25 — Correct XUPnPD source-checker branch delimiter

- Product implementation and policy regressions were committed as 8f88084bcece71129047ddd78a4d9437ea569e1d. Review of the generated Python checker found that its slice endpoint used a double-escaped newline and would search for literal backslash-n characters instead of the next source branch.
- Replaced the fragile newline/tab delimiter with the direct next-branch source marker, while retaining the assertion that the port guard runs before cfg.udpxy_url is emitted.
- On the initial source SHA, process inventory/lifecycle run 51908994480 and XUPnPD trusted-storage run 51908994545 were IN_PROGRESS at the last poll. The checker follow-up triggers a fresh exact-head run; no PASS or FAIL is claimed for those in-progress runs.
## 2026-12-25 — Enforce server-side distinct IPTV HTTP ports

- The IPTV configuration page's validForm() rejects identical active xupnpd_enable_x and udpxy_enable_x ports, but start_xupnpd_locked() only range-checked UDPXY while preparing cfg.udpxy_url. NVRAM changed outside the UI could bypass the UI constraint and configure two HTTP listeners on the same port.
- Added iptv_proxy_enabled_ports_distinct_status() to the existing port policy. It reuses canonical 0..1023 disabled / 1024..65535 enabled rules, returns EADDRINUSE only when both listeners are active on the same port, and returns ERANGE for invalid selectors.
- XUPnPD now applies this helper before writing the staged UDPXY URL. A conflict follows the existing configuration-preparation failure cleanup and aborts launch; no partial config is published.
- Added GNU89 unit cases for duplicate active ports, distinct active ports, disabled/active pairs, equal disabled values and invalid ranges. Strengthened scripts/check_xupnpd_startup.py to enforce source ordering and test coverage. The process-lifecycle workflow already covers the touched source, policy, test and checker paths.
- No local compiler or router is available in this connector-only session. Exact-SHA Actions are the required validation; no local/physical-device result is claimed.
## 2026-12-26 — Make truncated-exec rollback regression race-tolerant

- The previous two exact failures demonstrate that neither fixed wait-status expectation was deterministic: process-lifecycle run `51906734084` (SHA `491cdb53cf5beabe17deae3a47995522d85b8b3`) failed `WIFEXITED`, while notification-queue run `51907295689` (SHA `b905a1c5672a9e01c651bb38bfa953592d718b22`) failed `WIFSIGNALED`.
- The test reader deliberately drains the child's error pipe to EOF before returning a one-byte malformed frame. The child has already reported exec failure and may race the rollback callback: it can be SIGKILLed before exit, or complete its natural `exit(127)` first. Both are safe outcomes of an already-failed exec handshake.
- Added `wait_for_child_exit_or_sigkill()` and changed the truncated-frame regression to accept only `WIFEXITED && WEXITSTATUS==127` or `WIFSIGNALED && WTERMSIG==SIGKILL`. This preserves strictness against unexpected status/signal while removing the scheduling race.
- The new exact-SHA process-lifecycle and notification-queue gates must validate this fix. No PASS is claimed for this commit at handoff time; no local compile was performed.
## 2026-12-26 — Correct truncated-frame worker rollback wait expectation

- The exact process-lifecycle Action `51906734084` on `491cdb53cf5beabe17deae3a47995522d85b8b3` passed its first 125 workflow steps and failed only in the detached worker GNU89/ASan/UBSan test. The assertion was `WIFEXITED(status)` in `wait_for_child()` after `test_truncated_exec_error_frame_rolls_back_unverified_child()`.
- The test already verifies the rollback callback was invoked for the child with `SIGKILL`, and `record_truncated_frame_stop()` performs the actual `kill(child, signal_number)`. Therefore this child's correct wait result is signal termination, not a normal exit code 127. The previous assertion contradicted the behavior being tested.
- Changed only that final wait to `wait_for_child_signal(child, SIGKILL)`, reusing the existing helper that asserts `WIFSIGNALED` and the exact signal. The exact-SHA process-lifecycle rerun is pending; no PASS is claimed.
- The preceding process checker repair in `491cdb53cf5beabe17deae3a47995522d85b8b3` aligned the raw source assertion to the production message `rollback cleanup or SIGCHLD recovery incomplete (status=%d)`. Its process workflow reached and failed at the above unit test, so the integration checker had not yet been reached.
- This is a test expectation correction, not a runtime product-source change. No local compile/device test was performed. The latest meaningful product-source baseline remains `239177c88e1f1b97d0fa791c47a09a8e40ce5284`.
## 2026-12-26 — Match the full canonical handoff checkpoint wording

- AI handoff-doc run `51906733955` on `491cdb53cf5beabe17deae3a47995522d85b8b3a` reported that `SESSION_HANDOFF.md` did not explicitly require the mandatory end-of-session accuracy checkpoint. The validator also requires exact canonical section names, the `one atomic main commit` wording, and an explicit `Before context exhaustion` checkpoint.
- Added the exact required section headings and the sentence `The checkpoint is mandatory; a document edit is conditional.`, and clarified the context-exhaustion update gate. This is a documentation-contract correction, not a product-source change.
- Exact rerun is required; no AI-doc PASS is claimed for the previous failed SHA.
## 2026-12-26 — Align detached rollback checker with the production diagnostic

- The live `start_detached_script()` caller reports `rollback cleanup or SIGCHLD recovery incomplete (status=%d)`, but `scripts/check_process_lifecycle_integration.py` still asserted the former shorter `rollback cleanup incomplete` text. This made the required process-lifecycle gate reject the current implementation even though the helper/caller contract was intentionally expanded to include signal-mask recovery failures.
- Updated that single raw-source assertion to the exact production diagnostic. The independent compact PID 1 diagnostics were corrected in `aad714a3bff7dab45a95c8ab842082216c4409d3`: mdev run `51906549125` PASS and notification queue run `51906549095` PASS. AI handoff documentation `51906549150` PASS.
- Process-lifecycle regression `51906549081` for `aad714a` was still IN_PROGRESS at step 4 of 150; its later integration-check step had not yet been reached. AliyunDrive `51906549093`, HTTPD `51906549092`, USB storage `51906549094`, and MiniUPnP lease/network `51906549117` were also IN_PROGRESS at the last observation. This commit triggers a fresh exact-SHA process-lifecycle run; no PASS is inferred from the earlier in-progress run.
- Checker-only change; no product source or runtime behavior changed. No local compile/build or physical-router L4 verification was performed.
## 2026-12-26 — Align detached rollback checker with the production diagnostic

- The live `start_detached_script()` caller reports `rollback cleanup or SIGCHLD recovery incomplete (status=%d)`, but `scripts/check_process_lifecycle_integration.py` still asserted the former shorter `rollback cleanup incomplete` text. This made the required process-lifecycle gate reject the current implementation even though the helper/caller contract was intentionally expanded to include signal-mask recovery failures.
- Updated that single raw-source assertion to the exact production diagnostic. The independent compact PID 1 diagnostics were corrected in `aad714a3bff7dab45a95c8ab842082216c4409d3`: mdev run `51906549125` PASS and notification queue run `51906549095` PASS. AI handoff documentation `51906549150` PASS.
- Process-lifecycle regression `51906549081` for `aad714a` was still IN_PROGRESS at step 4 of 150; its later integration-check step had not yet been reached. AliyunDrive `51906549093`, HTTPD `51906549092`, USB storage `51906549094`, and MiniUPnP lease/network `51906549117` were also IN_PROGRESS at the last observation. This commit triggers a fresh exact-SHA process-lifecycle run; no PASS is inferred from the earlier in-progress run.
- Checker-only change; no product source or runtime behavior changed. No local compile/build or physical-router L4 verification was performed.
## 2026-12-26 — Preserve fork failure as primary when PID 1 mask recovery also fails

- Traced the fork-failure branch in `rc_detached_exec_start_with_session_ops_report_cleanup()`: after `fork()` fails, a later failure to restore PID 1's SIGCHLD mask caused the helper to return the mask error, replacing the earlier fork errno. The fallback unblock status was also reported instead of the earlier mask-restoration failure when both recovery calls failed.
- The branch now preserves the fork errno as the returned primary status, reports the first secondary cleanup/recovery error (mask restore before fallback unblock), and still attempts the emergency unblock. Added a reusable first-secondary-status policy helper and GNU89 assertions for primary and secondary ordering; the process source contract requires both policies in the fork failure branch.
- The preceding process-lifecycle run on `aad714a3bff7dab45a95c8ab842082216c4409d3` was in progress and may be superseded by this focused source follow-up; the new commit's exact-SHA compile/runtime and integration checks are the acceptance gate. No local compile/device test is claimed.
## 2026-12-26 — Correct compact launcher diagnostic spelling

- The `0ad1e3d6f00159e1148e312adb378cc5f640c2e3` mdev rerun `51906433054` executed all preceding PID 1 tests successfully and failed only because the new compact assertion incorrectly inserted underscores between words. The actual compacted source is `optionalstartupscript%scouldnotbelaunched(status=%d)`; whitespace removal concatenates words but does not add underscores. The notification-queue checker carried the same typo and was still queued at the last poll.
- Corrected both compact literals. This is a checker-only correction; the separate raw-source assertions remain unchanged. Exact mdev, AliyunDrive and notification-queue reruns are pending.
## 2026-12-26 — Fix remaining compact-string diagnostic checks for PID 1 startup

- The `c12291246c3fe27852499641441af4919c84170d` reruns confirmed one final stale checker literal in each independent PID 1 contract: mdev run `51906048567` and AliyunDrive run `51906048588` both failed in `scripts/check_dev_init_boot.py` at the compact `diagnostic.index(...)`; notification queue run `51906048578` failed at the corresponding embedded workflow `diagnostic.index(...)`. The raw diagnostic still has spaces, but each searched string was being taken from a whitespace-compacted function body.
- Updated only the compact search literal in both checkers while retaining the separate raw-source assertion for the original human-readable log message. The C policy tests completed before the checker exception; no runtime failure was reported. Exact reruns remain required.
## 2026-12-26 — Preserve child-side launch errors over later SIGCHLD-mask restoration failure

- Found a second first-error defect in the detached worker handshake: after a complete error frame from the child (for example `setsid()` or `execvp()` failure), `read_status` is still zero because the pipe read succeeded. The parent then restored its SIGCHLD mask; if that later operation failed, the existing branch incorrectly returned the mask error and discarded the earlier child-side launch error. The same ordering bug affected a malformed/partial status frame, whose EIO result was checked only after mask restoration.
- Added `rc_detached_exec_handshake_status()` to normalize read failure, EOF success, complete child error frames and malformed frames before mask restoration. Added `rc_detached_exec_primary_status()` so a nonzero handshake result remains primary over a later mask error. Cleanup/recovery status remains separately reported using the established first-secondary-error ordering.
- Added GNU89 unit regressions for complete child error frames, EOF, malformed partial frames, read errors and first-error precedence. Updated the process-lifecycle source contract to require handshake status resolution before mask restoration and the primary-status selection in the later failure branch. Exact-SHA Process inventory and detached-worker Actions are pending; no local compile or device test is claimed.
## 2026-12-26 — Fix compact diagnostic matching in PID 1 startup checkers

- The exact `48ea24b0f61df250fdb83d8912ae13be84201d38` mdev workflow run `51905875164` reached all PID 1 C policy builds/tests and earlier boot integration assertions, then failed because `check_dev_init_boot.py` searched a whitespace-compacted function body for a diagnostic string that still contained spaces. The workflow's independent notification-queue checker contained the same mistake.
- Corrected both source-checker literals to the compact form; no production source or test behavior changed. Exact reruns for mdev, notification queue and the process inventory workflow are required.
## 2026-12-26 — Update independent PID 1 boot checkers for detached rollback reporting

- Exact `2a9fe87a440c35ea3ea40af2e26430ea82514292` exposed two stale source contracts after the detached-worker API change: `PID 1 notification queue stability regression` run `51905525869` raised `ValueError` because its embedded checker still searched for `rc_detached_exec_start(argv,NULL)`; `PID 1 mdev hotplug configuration security regression` run `51905525762` reached the PID 1 boot checker and failed on the same old call string. Both failures were source-checker exceptions, not C compile/runtime failures. The mdev staging/config regression itself passed.
- Updated `scripts/check_dev_init_boot.py` and the notification workflow's independent source contract to require the new `rc_detached_exec_start_report_cleanup(argv,NULL,&cleanup_status)` call, a separate cleanup/recovery diagnostic before the primary launch error log, and preservation of the original errno/status. These are checker-only changes.
- Exact `2a9fe87` inventory run `51905526457` PASS and LLTD run `51905526495` PASS. The 151-step process lifecycle run `51905526629` was cancelled when later commits superseded its concurrency group. XY-C1 firmware `51905526802` remained IN_PROGRESS at the latest poll; no L3 claim is made. Re-run exact checks on this source SHA.
## 2026-12-26 — Preserve secondary cleanup error ordering

- Refined the detached-exec secondary status selection: when the handshake already failed, the child-stop result is first, mask-restore failure is next, and emergency SIGCHLD-unblock failure is last. The reported secondary status now retains the earliest nonzero outcome rather than accidentally preferring the later fallback result. The RC log label now covers either rollback or signal-mask recovery.
- Tightened the source contract to check this order. No primary error precedence changed; the handshake error remains the return value if it occurred before mask restoration.
## 2026-12-26 — Keep an earlier handshake failure primary when mask restoration also fails

- Tightened the detached-exec multiple-failure path before CI completed: a parent read/exec-handshake error occurs before SIGCHLD-mask restoration. When both fail, the handshake error must remain the returned primary status; the mask restoration or rollback error is reported through `cleanup_status_out`. The initial implementation already preserved the handshake error when mask restoration succeeded, but the double-failure branch still returned the later mask error.
- Updated the static integration contract to require the same first-error ordering in the mask-failure path. This is a narrow follow-up to `2a9fe87a440c35ea3ea40af2e26430ea82514292`; exact-SHA validation for both steps will be inspected, without claiming a completed run for the earlier SHA.
## 2026-12-26 — Preserve detached-worker startup errors and report failed rollback separately

- Found a concrete cleanup-reporting defect in `rc_detached_exec_start_with_session_ops()`: after a successful exec but a parent handshake failure, a failed targeted SIGKILL replaced the primary handshake errno; after parent SIGCHLD-mask restoration failed, the helper attempted to kill the launched worker but discarded the stop result entirely, and also discarded failure of the emergency SIGCHLD unblock. The `start_detached_script()` caller could not report those secondary outcomes.
- Added an explicit cleanup-status output API while retaining the existing helper signatures. The primary handshake/mask restoration status remains the return value and `errno`; the first failed child rollback or fallback mask recovery is returned separately. `start_detached_script()` now logs incomplete rollback cleanup without masking the original launch failure.
- Added a GNU89 regression that makes the exec handshake fail with EINTR after CLOEXEC EOF, injects EPERM for the targeted child SIGKILL, verifies EINTR remains primary and EPERM is returned through the cleanup output, then explicitly kills/reaps the test worker. Updated `check_process_lifecycle_integration.py` to require both failure paths to propagate cleanup status and the real RC caller to log it. Exact-SHA Process lifecycle Actions are pending.
- Prior exact CI: `a5feb40c48ae87ec7c145275faca846177616738` LLTD daemon lifecycle PASS (`51904871836`); AI handoff documentation PASS (`51904871867`); all nine other completed MiniUPnP/HTTPD/802.1x checks on that SHA PASS. Process inventory/lifecycle regression `51904871853` was IN_PROGRESS (116/151 steps at the latest poll); no PASS claim. No firmware L3 or physical-router L4 result is inferred from this slice.
## 2026-12-26 — Bring the LLTD lifecycle checker in line with PID-file stop postcondition

- LLTD lock workflow run `51904650878` on source SHA `4b39e3f6c20f3ef80eb295d49de23dee63435238` failed only in `scripts/check_lltd_lifecycle_lock.py`: the existing checker still required `stop_lltd_unlocked()` to immediately `return kill_services_with_pidfiles(...)`. The GNU89 ASan/UBSan LLTD lock test passed. The same production-source contract had already been updated in `check_process_lifecycle_integration.py`, but the dedicated LLTD checker was a second independent stale assertion.
- This commit updates the dedicated LLTD checker to require the targeted `br0` PID-file signal followed by a global `lld2d` inventory scan, `optional_daemon_stop_complete`, snapshot release and first-error mapping. It does not weaken or delete the PID-file identity requirement.
- cdb8931 Process inventory run `51904710822` had been queued at the last poll; its corrected compact-source assertions require a follow-up exact-SHA result. Exact LLTD checker and process-lifecycle reruns for this commit are pending.
## 2026-12-26 — Align compact-source postcondition assertions

- RStats policy run `51904389229` on `7b42581195750528578c03a0324e45d03eec9691` completed PASS: the GNU89/ASan/UBSan RStats test compiled and ran, and deferred dispatch/storage plus optional-daemon recovery checks passed. The process-lifecycle run `51904389201` executed its compile/runtime tests and all integration checks up to the RStats source contract, then failed only because the newly added checker searched a whitespace-compacted C function for the spaced token `return result;`; the actual compact token is `returnresult;`.
- LLTD source commit `4b39e3f6c20f3ef80eb295d49de23dee63435238` also introduced the same spaced-token assertion against a compact source string in two LLTD contract sections. This commit corrects all three checker assertions; no production C changes are made in this checker-only follow-up.
- MiniUPnP config workflow run `51904502677` on `f7578fbd3647ff55714b15b344a8f53d0da41d49` had reached its final regression steps and was still IN_PROGRESS at this poll. Exact-SHA result must be checked separately. 4b39 process-lifecycle rerun follows from the corrected static contract.
## 2026-12-26 — Confirm global LLTD absence after PID-file-targeted stop

- Applied the same singleton postcondition fix to LLTD after tracing its complete RC lifecycle: `start_lltd_enabled_unlocked()` launches only the `br0` instance and considers `lld2d` a process-name singleton, while `restart_lltd_unlocked()` already performs a global `process_inventory_scan("lld2d")` before starting a replacement. `stop_lltd_unlocked()` previously stopped only the br0 PID-file identity and returned success without checking for another live `lld2d` generation.
- LLTD stop now preserves the targeted PID/start-time signaling boundary, then requires a complete global inventory to confirm ABSENT before returning success. RUNNING maps to EBUSY, UNKNOWN preserves the scan errno, and a primary command failure remains primary. No non-PID-file generation is signaled.
- Updated both LLTD source-contract sections in `check_process_lifecycle_integration.py` to enforce command → global scan → stop postcondition ordering, snapshot release and first-error mapping. Existing `optional_daemon_policy.c` host regression already tests RUNNING/UNKNOWN/ABSENT postconditions and primary errno preservation; the process lifecycle workflow compiles/runs it and the integration checker.
- Exact-SHA process-lifecycle and lifecycle-inventory Actions are pending. No local compile or physical-router L4 is claimed.
## 2026-12-26 — Repair MiniUPnP heredoc assertion indentation

- Firewall Startup checker refresh on `e7eb91f91eccb2563899611c92efad43f45faaf2` passed (`51904166034`). MiniUPnP config run `51904166080` failed because the first inserted Python assertion line had 20 spaces while its heredoc peers had 10, causing `IndentationError` before the regression script executed. The C and all preceding MiniUPnP tests passed.
- This commit fixes only that heredoc line's indentation. The semantic assertions still distinguish boot-authorization revocation from the ordinary service selector path; exact-SHA MiniUPnP validation is pending.
## 2026-12-26 — Verify singleton RStats absence after PID-file-targeted stop

- Fixed a confirmed false-success path in `stop_rstats_unlocked()`: a stale PID file can identify a vanished process generation while a different `rstats` generation remains alive. The PID-file stop helper correctly avoids signaling an unowned generation, but the wrapper previously returned success without checking the singleton service's global postcondition.
- The stop path now performs a complete `process_inventory_scan("rstats")` after the targeted stop and only reports success when the command succeeded and the postcondition is ABSENT. RUNNING becomes `EBUSY`; UNKNOWN preserves the procfs scan error; a primary stop-command error remains primary. The inventory snapshot is always released.
- Added `test_pidfile_targeted_singleton_stop_requires_global_absence` to the GNU89 ASan/UBSan RStats policy test and updated the process-lifecycle integration checker to require command → global scan → stop postcondition ordering. `rstats-stability.yml` now includes the shared-header search path and asserts the regression is present.
- Exact-SHA RStats, process-lifecycle and compiler/checker Actions are pending for this commit. No local compilation or physical-router L4 is claimed.
## 2026-12-26 — Repair YAML heredoc indentation in the UPnP checker refresh

- The first checker-update commit `0c2b2cfc9ca4f430212dea5db1b7bb358c030ae2` created the intended assertion changes but omitted YAML block indentation on inserted heredoc lines. GitHub recorded Firewall run `51904100341` and MiniUPnP config run `51904101771` as failed with zero jobs; no test job ran and no product behavior was evaluated.
- This commit restores the required ten-space YAML `run: |` indentation while preserving the new assertions: UPnP boot authorization must default closed, and runtime revocation stop is distinguished from the ordinary NVRAM-selector stop. The exact-SHA reruns are the acceptance check.
## 2026-12-26 — Reconcile firewall and UPnP contracts with fail-closed boot authorization

- Main source commit `e4d62940a4685e8f4fe3640003932e613153ed00` removes the unsafe default-allow initialization of `upnp_boot_start_allowed`; PID 1 must explicitly grant the immutable boot authorization. Runtime UPnP update now stops an already-running daemon when that authorization is revoked, before reading the ordinary service selector.
- Exact `e4d62940` Actions confirmed the Process lifecycle inventory, RStats policy, AP/router mode, MiniUPnP daemon lifecycle, HTTPD security, wireless and other reached host regressions PASS. Firewall Startup run `51903401499` failed at a stale assertion still requiring the old `= 1` default. MiniUPnP configuration run `51903402347` failed at a stale ordering assertion that did not distinguish authorization revocation from the normal selector-driven stop path.
- This checker repair changes the firewall contract to require the zero-initialized fail-closed gate, and tests the two UPnP stop paths separately: revoked boot authorization stops a confirmed-running daemon before selector access; the normal path reads the selector before stop/signal. Exact reruns are pending.
- XY-C1 firmware run `51903402170` and JCG-Q10Pro/JCG-836PRO DBDC builds `51903402244` were IN_PROGRESS at the last poll. No firmware/trx PASS is claimed here. No local checkout/compile or physical-router L4 is claimed.

## 2026-12-26 — Enforce cgroup lifecycle for Shadowsocks proxy and DNS/watchdog launches

- The Shadowsocks lifecycle work after `e2fcadca83fddf76cfe4b8e97d488a1d65316815` spans `359eb2ee8e53c044900cf485826a3c27f777522c`, `6ab027ff0880be3cca0ffaa2cad20a135021f8c2`, `a647bb2f42f852fcf2c417ecab04b15bbb5d620a`, `f8dd9348066cc57bad2fe42865adb38fb584544f`, `e1ec852379d071ceaabe4e97e0f282bbbe04f577` and `92ea495b3d142bb0ea3279eb3824d6089303dace`.
- Cgroup cleanup attempts every task migration and directory removal while preserving the first error; `ssp_close()` propagates failed cleanup. DNS proxy launches and watchdog restart launches now use the cgroup-enforcing gate and bounded readiness/rollback handling. The initial source-checker failure was corrected without weakening the runtime assertions.
- Exact Shadowsocks lifecycle run `51903402720` and process fail-closed run `51903402477` PASS on main `e4d62940a4685e8f4fe3640003932e613153ed00`. Product-source XY-C1 Build/TRX/artifact had previously passed on `f8dd9348066cc57bad2fe42865adb38fb584544f`; subsequent changes in this series were checker/handoff edits, not firmware product inputs. Physical-router L4 remains NOT VERIFIED.
## 2026-12-26 — Compare the complete process identity during service lifecycle checks

- Source commit `e2fcadca83fddf76cfe4b8e97d488a1d65316815` fixes a concrete process-generation comparison gap: `service_lifecycle_identity_equal()` compared PID, start time, argv[0], argv[1] and comm, but omitted argv[2], while the process inventory validator compares all three argument hashes. The omission could incorrectly accept a PID-file replacement as the original generation during a notification transaction.
- Added argv[2] to the production comparator. The injected regression changes only `argv2_hash` on a replacement generation during notification validation and asserts UNKNOWN/EAGAIN with zero notification, TERM or KILL signals. The fake validator now compares the complete captured identity.
- Exact SHA Actions PASS: Service lifecycle ESRCH `51900350391`; Process inventory/lifecycle `51900350297`; process inventory job `51900350324`; AP/router mode `51900350360`; HTTPD auth/security `51900350307`; Crond lifecycle `51900350293`; NVRAM transaction boundary audit `51900350280`; Inadyn lifecycle `51900350273`; watchdog signal `51900350278`.
- XY-C1 firmware run `51900350308` was still IN_PROGRESS at its last poll: pre-build checks passed, but the firmware build itself and TRX verification had not completed. No firmware PASS is claimed.
- Completed the previous handoff's WDS/APCLI/DBDC review without finding a reproducible defect. Also traced PID1 boot gating and deferred mdev retry; no further source change was justified.
- Verification boundary: no local checkout/compile and no physical-router/L4 validation. The dedicated Actions job compiled and ran the updated C test with GNU89, Werror, ASan and UBSan.

## 2026-12-26 — Firewall cleanup retry and retained staged-hook rollback

- Source baseline: `d57a61875397f2e41e6fd09c0bf0451c782ae373`; the session handoff refresh is committed separately with this log entry in one complete tree on top of that baseline.
- Fixed firewall snapshot cleanup to use the bounded EINTR-aware unlink helper (`220413351d457a0e4846dd9189051a88650cb7a0`), and temporary firewall rule-file cleanup to use the shared bounded retry contract with transient/persistent EINTR regressions (`5f06eb6af06db48210bf07f3a1f59cf79f675d6a`).
- Added staged firewall-hook EINTR cleanup and regressions. The initial `d9aece0` test fixture edit accidentally removed existing test definitions and its action failed compilation; the complete fixture was restored from the original blob before adding new injected unlink tests. Firewall run `51898241078` on `a2e789f9e1023078b47ba3dc57c1353fa13482d9` passed.
- Fixed a second-order cleanup leak: the stage helper now preserves a failed temporary pathname, and a bounded eight-entry registry in `firewall_hook_file.h` tracks deferred failures. `firewall_ex.c` retries those paths before a later ruleset rebuild and refuses the rebuild if any path remains or could not be tracked. Regression covers duplicate tracking, retain-on-failure/retry success, invalid paths, and capacity overflow (`c8b277db7ff0e60bca2aaf2f6f957df5e28c3f04`).
- Reconciled stale workflow source contracts in firewall, HTTPD, and daemon lifecycle checks. The initial C8/149 workflow failures were stale assertions, not ignored; they were updated in `d5bd4240300e6d70799c48475dcc9475cf87783d` and `d57a61875397f2e41e6fd09c0bf0451c782ae373`. The d57 exact-SHA Firewall (`51899388632`), HTTPD (`51899388674`), USB modem (`51899388654`), WAN route (`51899388631`), and WAN DHCP (`51899388697`) runs passed. Process inventory (`51899388726`) and XY-C1 build (`51899388706`) were still in progress at the last poll.
- Other commits in this segment: `9a4e21c` aligned PID1/SSH mode-switch assertions; `a1fb10f` added FRP partial-launch rollback; `b1781bed` preserved failed staged-hook paths; `dc9c760` and `149b746` refined source checkers. All changes used full Git trees and expected-SHA non-forced ref updates.
- Verification boundary: no local checkout/build and no physical-router run. Exact Action outcomes above are the only CI claims.
- Next source task: focused review of WDS/APCLI per-interface stop/restore and DBDC state in `trunk/user/rc/src/net_wifi.c`, with a regression in `tests/wireless_radio_policy.c` or the relevant wireless test; first poll the two exact-SHA runs still in progress.

## 2026-12-25 — Detached-daemon rollback and exact-SHA CI follow-up

- Main before this log entry: `9a4e21cdbb023b38c3cc1d05578fa0034e225a65`; backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Implemented bounded, identity-safe rollback grace handling for Aria2 (`e06134e8`), Transmission (`49c3301c`), iperf3 (`7fc0e100`), vlmcsd (`68b8387f`), and Dropbear (`4c308dd2`). Added regression coverage for late detached children, sticky UNKNOWN states, launch/readiness status preservation, and shell globbing restoration.
- Fixed associated regression expectations: storage grace-sleep accounting (`d2bc3a3a`), SSHD confirmed-absence helper assertion (`789a83de`), and vlmcsd static/dynamic grace expectations (`4acf0eb6`).
- Exact PASS Actions observed: Aria2 `51894310852`; Transmission `51894474681`; storage hotplug `51894632555`; process inventory `51894632557`; iperf3 `51895048673` and inventory `51895048717`; vlmcsd inventory `51895793024`; Dropbear lifecycle `51896719635`, inventory `51896719668`, and fail-closed suite `51896719664`; PID1 queue `51896998077`; HTTPD auth `51896998019`; workflow-size guard `51896998041`.
- XY-C1 runs `51895048668` (iperf3 SHA) and `51896719753` (Dropbear SHA) were still in progress at their last checks; no firmware PASS is claimed.
- AI handoff-doc workflow `51896998002` failed because SESSION_HANDOFF lacked the required mandatory checkpoint section. This commit adds the required heading and exact checkpoint sentence; check its new run against the resulting commit SHA.
- Next: poll the two pending XY-C1 runs, verify the new handoff-doc workflow, then continue the next independently actionable source defect from `REFACTOR_ROADMAP.md`. Never wait idle for a pending workflow.
## 2026-12-26 — Reject leading whitespace in USB modeswitch integer tokens

- Current-main source commit `6216543c50543c226e4a0e99735cd3b425f18f0d` closes a strict-token gap: `strtol()` accepts and skips leading C-locale whitespace, but USB modeswitch numeric CLI/config values must be exact. The parser now rejects a leading byte for which `isspace((unsigned char)text[0])` is true before calling `strtol()`.
- Added C regression cases for leading space and tab, preserving the caller's output value on failure; the Python source contract checks the ctype include and whitespace guard.
- Exact USB modeswitch regression #51893830139 PASS: embedded Tcl generation, Jim Tcl dispatcher syntax, production libusb syntax, GNU89 ASan/UBSan policy binary, shell syntax and source/trigger checker. Process inventory #51893830186 and HTTPD Authentication/Security #51893830075 also PASS on this SHA.
- NVRAM audit #51893830017 remained IN_PROGRESS at raw userland ioctl/kernel API caller review; preceding compiled regressions passed. XY-C1 #51893830052 remained IN_PROGRESS at Build XY-C1; TRX and artifact upload pending. These are not recorded as PASS.
- No local shell/C execution or physical-router validation was performed.

## 2026-12-26 — Shadowsocks INPUT firewall cleanup

- Product commit `7603c358ab64ecfc64150662ecd2b5e1150ef008` replaces four blind `iptables -D` calls with validated SOCKS5 port parsing and exact rule check/delete loops for IPv4 and available IPv6, bounded to 32 removals per family. Missing rules are success; backend/NVRAM/invalid-port errors are returned and logged.
- `ssp_close()` now records INPUT cleanup failure as the first shutdown error if applicable while still attempting DNSMasq restart and PPPoE detection. Regression coverage includes duplicates, absent rules, invalid/injected/out-of-range ports, NVRAM errors, family failure continuation, bounded retries and shutdown propagation.
- First Actions run #51890893655 failed in a stale source-check literal (expected a missing space in the zero-trim shell condition), not because the source behavior was found failing. Checker-only commit `748d780e36c7406333114714088b3601f9927d79` fixes the literal. Corrected exact-head run #51891084417 PASSed all lifecycle steps; HTTPD Authentication/Security #51891084416 also PASSed.
- No local shell test execution or physical-router validation. L4 remains NOT VERIFIED.

## 2026-12-26 — HTTPD HTTPS fallback port collision

- Product commit `6a6ec05157dc355554ce44140a40432907998d3c` fixes the bundled HTTPD equal-port behavior: if HTTP and HTTPS both resolve to 443, the daemon disables HTTPS. RC now chooses HTTPS fallback 8443 when HTTP is already on 443; otherwise it uses 443. Valid distinct ports remain unchanged, and normalization precedes NVRAM publication.
- Added GNU89 policy tests for invalid/missing HTTPS values, HTTP/HTTPS collisions, valid distinct ports, HTTPS-only defaults and invalid arguments. Workflow checks assert the actual bundled HTTPD collision branch and helper-before-publication ordering.
- First lifecycle run #51888829866 failed only because the PR path filter omitted `trunk/user/httpd/src/httpd.c`; the C policy compile/run passed. Checker-only commit `98cd22b0417c7db6be760f255519870b68bd8d4e` fixed the PR filter. Exact HTTPD lifecycle #51889126297 PASS; HTTPD Authentication/Security #51889126272 PASS; AI handoff #51889126237 PASS; size guard #51889126318 was IN_PROGRESS at last poll.
- Exact product SHA `6a6ec051...` fanout observed PASS: Process inventory #51888829597, AliDDNS #51888829539, AliyunDrive #51888829968, WAN route #51888829903, AdGuardHome #51888829530, Firewall #51888829852, DNSMasq #51888829891, LAN bridge #51888829641 and AP/router #51888829881.
- XY-C1 #51888829893 on product SHA `6a6ec051...` remained IN_PROGRESS at Build, with TRX and artifact upload pending. Previous L3 on `79122d9...` is not transferable. No local C build or physical-router L4 was performed.

## 2026-12-25 — Handoff: LAN DHCP callback and DHCPv6 checked-lifetime fixes

- Carried forward source fix `bd829872c630ca4d2313f872586237c04c504a6f`: RA-only DHCPv6 preparation uses the checked DHCPv6 information-refresh lifetime and fails closed on invalid/missing config instead of falling back to an unchecked static-address read.
- Carried forward source fix `79122d9989b383acd3d81ff472e46ac7ed3e9d5e`: a failure to replay ancillary LAN classless routes after the DHCP lease has committed must not return a lease-rejection status to BusyBox, because the persisted/kernel lease state has already advanced.
- Follow-up `5775d3d317451b53794abeffab6fc0b74225279c` adjusts the HTTPD workflow's embedded source/test assertion after the LAN DHCP regression suite expanded. Exact push results and XY-C1 states were re-fetched for this handoff and recorded in `SESSION_HANDOFF.md`; pending and failed checks are not called PASS.
- Next distinct investigation is PID1 session/signal/child-wait lifecycle, guided by source and test contracts. Previously completed WAN DHCP, DNSMasq cross-process retry, WDS/APCLI/DBDC, and RC boot-result audits should not be repeated absent new evidence.
- No local C test/build or physical router verification was performed.

## 2026-12-26 — Fail closed on unknown RA lifetime and preserve committed LAN DHCP lease

- Product commit `bd829872c630ca4d2313f872586237c04c504a6f` fixes DNSMasq RA-only preferred-lifetime selection: a failed static/dynamic LAN IPv6 selector read can no longer silently publish the dynamic 600-second lifetime. The checked DHCPv6 IRT is obtained before staging, and policy tests pin error propagation plus 600/1800 values. Checker-only descendants `7760145e...`, `3133a2b...` and `7d1b5e...` aligned the exact source contracts.
- Product commit `79122d9989b383acd3d81ff472e46ac7ed3e9d5e` fixes LAN DHCP post-commit consistency: once the new address and ten-key lease tuple are committed, a failed classless-route replay is logged and retried on the next BOUND/RENEW rather than returning an error that makes BusyBox retain its previous in-memory lease. Extended the callback policy test and checker.
- Exact product SHA Actions: WAN DHCP callback #51887582800, LAN bridge #51887582844, WAN route #51887582909, IPv6 service-type #51887582710, DNSMasq #51887582784, Firewall #51887582712, AP/router #51887582720, manual LAN resolver #51887582801, process inventory #51887582669/#51887582729, NVRAM audit #51887582735, and the listed detect_link/detect_internet/Samba/wireless/switch/VLAN workflows all completed SUCCESS.
- The embedded HTTPD DHCP checker on product SHA `79122d9...` exposed a stale expectation for the old single-line ancillary failure array; the actual LAN callback C regression and dedicated WAN DHCP integration checker passed. Workflow-only commit `5775d3d317451b53794abeffab6fc0b74225279c` updates that expectation. Exact corrected HTTPD #51887858640, AI handoff #51887858611 and workflow-size #51887858550 completed SUCCESS.
- XY-C1 #51887582715 is still IN_PROGRESS at Build XY-C1; TRX and artifact are pending. No firmware L3 or physical-router L4 claim. No local checkout/shell/C tests were available.

## 2026-12-26 — Close RC/PID1 boot-result audit; DNSMasq retry fix verified

- Completed the requested boot-result trace: `init_router()` in `rc.c` aggregates first nonzero optional boot statuses and the one-shot `start_services_once()` result; wireless 802.1X cleanup uncertainty is separately fatal. PID1 maps no error to READY, ordinary service errors to DEGRADED and explicit fatal prerequisites/rollback to FATAL; `init_main_loop()` gates router-ready behavior on that result.
- Boot `system()` wait statuses are only tested for zero/nonzero and logged as wait statuses in the audited startup call sites. Callers needing child exit semantics explicitly use `WIFEXITED/WEXITSTATUS`. No wait-status normalization defect or other reproducible boot-result bug was found; no product-source change was made for this audit.
- Exact-source-lineage PASS remains: Process #51884914605 (151/151), Process inventory #51884914512 (5/5), DNSMasq lifecycle #51884914427 (26/26), WAN DHCP callback #51884914624 (35/35), Wireless radio #51884914397 (25/25), NVRAM transaction #51884914620 (25/25); exact-head e04 split-DNS #51885073043 (7/7), HTTPD #51885073079 (59/59).
- Exact docs SHA `6c376abb...` passed AI handoff #51885553157, 802.1x #51885553098 and all six MiniUPnP runs #51885553088/#53090/#53100/#53101/#53108/#53109.
- XY-C1 #51884914420 remains IN_PROGRESS at Build XY-C1 (55/62); TRX and artifact steps are pending. No firmware L3 or physical L4 claim. No local source/test execution was available.

## 2026-12-26 — Validate cross-process DNSMasq reload retry and finish WAN callback audit

- Confirmed the cross-process defect and product fix in `702f487a38a46cc841f2fdc134501c8a22a3c82c`: the local static pending bit could not survive separate BusyBox `udhcpc.script` applet processes. A shared volatile NVRAM marker now spans resolver/split-DNS publication, checked reads, ordered-lock clearing, and restart-failure re-arming.
- Follow-up commit `5375482...` corrected the DNSMasq lifecycle lock-unlock source-check count; `7c76dd8...` fixed a declaration-bound checker contract; `e04b53f...` made the checked shared-key read assertion explicit. Exact PASS: DNSMasq lifecycle #51884914427 (26/26), WAN DHCP callback #51884914624 (35/35), Process lifecycle #51884914605 (151/151), process inventory #51884914512 (5/5), Wireless radio #51884914397 (25/25), NVRAM audit #51884914620 (25/25) on source lineage 7c76dd8; live-head e04 DNS split marker #51885073043 (7/7) and HTTPD #51885073079 (59/59).
- A bounded source review of WAN `udhcpc_deconfig/bound/renew`, route-snapshot/rollback flow and DHCP start argv composition found no additional reproducible defect; no source changes were made in that audit.
- XY-C1 run #51884914420 was IN_PROGRESS at 55/62, in Build XY-C1. No L3 result is claimed until it completes; no physical L4 testing was performed. No local checkout/test execution was available.

## 2026-12-26 — Persist DNSMasq reload requests across DHCP callback processes

- Confirmed that `update_resolvconf()`'s function-local static pending bit was not persistent across WAN DHCP callbacks: `udhcpc.script` is a standalone RC applet invoked for each DHCP event. A first callback could publish changed split-DNS bytes and then fail to scan/restart DNSMasq; on a later unchanged renewal, the new process reset the static bit and regenerated identical files, suppressing the needed retry.
- Commit `702f487a38a46cc841f2fdc134501c8a22a3c82c` adds volatile NVRAM key `dnsmasq_reload_pending`. Split-DNS and resolver publishers mark it before atomic publication. Each callback performs checked read and strict 0/1 validation. Clearing uses `resolv` then `dservers` locks to serialize against both publishers; running-daemon restart failures re-arm the marker, while confirmed ABSENT may clear because the next DNSMasq start reads the latest files.
- Changed `rc.h`, `services_ex.c`, `net_wan.c`, `wan_resolver_refresh_policy.h`, GNU89 policy tests, and the independent source checker in one six-file atomic tree/commit. The focused workflow `#51884626433`, Process `#51884626581`, NVRAM audit `#51884626537`, DNSMasq lifecycle `#51884626513` were QUEUED at last poll; WAN DHCP callback `#51884626408` was IN_PROGRESS. Exact-SHA runs already completed SUCCESS are listed in `SESSION_HANDOFF.md`; the remaining checks are not claimed PASS.
- No local test/build or firmware/hardware validation was run in this connector-only session.

## 2026-12-25 — Align Infosvr restart integration contract with confirmed-absence semantics

- Parent main SHA: `209d749cceae4513a1b250e61078be99046758ad`. Exact Process inventory/lifecycle push run `#51882908746` reached the final integration checker and failed at `scripts/check_process_lifecycle_integration.py:3620`: its Infosvr assertion still required the pre-fix early return for disabled mode.
- Reviewed the current production path: `restart_infosvr_unlocked()` deliberately runs the stop transaction and a complete `process_inventory_scan("infosvr")`, then permits restart only when `infosvr_restart_can_start()` sees ABSENT. STOP_ONLY returns the original stop result/errno; RUNNING and UNKNOWN fail closed. The matching policy and C regression already cover failed stop + confirmed absence, remaining RUNNING, UNKNOWN and invalid process states.
- Corrected the source integration checker to enforce stop → inventory → policy gate → STOP_ONLY status/errno preservation → enabled launch, and to cross-check the policy plus explicit RUNNING/UNKNOWN tests. No product source or C test behavior changed. Exact Actions for the resulting checkpoint SHA are required; no local test or firmware/hardware validation is claimed.

## 2026-12-25 — Confirmed-absence restart recovery for Infosvr and Crond

- Infosvr commit `63a667aa30f4378f6514a4c3c5c70659644dec68`: updated the restart gate so a complete process inventory confirming ABSENT can authorize restart even when the stop command reports a compensated error. RUNNING/UNKNOWN remain fail-closed; disabled STOP_ONLY still returns the stop error/errno. Source, policy, GNU89 tests and source checker were committed atomically. Actions: #51877722933 HTTPD daemon lifecycle stability: completed/success; #51877723136 infosvr packet and signal lifecycle stability regression: completed/success; #51877723039 Process inventory and lifecycle fail-closed regression: completed/cancelled; #51877722904 HTTPD Authentication and Security Regression: completed/cancelled.
- Crond source commit `1074cdb156569756c35783e5800e3fdaa8657dc9`: added complete post-stop inventory and equivalent gating, retaining STOP_ONLY error visibility. Updated source, policy, GNU89 tests and checker. The first workflow's compiled test step completed, then source-contract validation failed because the checker incorrectly searched for RUNNING/UNKNOWN enum tokens inside the caller body. A follow-up checker-only commit is current main `a1001a754092668c6e6ece14d31d81daeb7cd84b`; the checker now inspects the policy and explicit RUNNING/UNKNOWN test assertions. Actions: #51878515286 HTTPD Authentication and Security Regression: queued/PENDING; source-SHA run state: #51877926226 LLTD daemon lifecycle stability regression: completed/success; #51877926470 Crond daemon lifecycle stability regression: completed/failure; #51877926399 HTTPD daemon lifecycle stability: completed/success; #51877926414 HTTPD Authentication and Security Regression: completed/success; #51877926223 Process inventory and lifecycle fail-closed regression: completed/failure.
- Wireless restart-marker and bridge wait checker updates were also integrated: `d258abef...`, `6a95049...`, and `fb25ce8...`. Actions at this checkpoint: wireless #51877926285 Wireless restart NVRAM marker failure regression: completed/success; #51877926397 XY-C1 Firmware Validation: in_progress/PENDING; #51877926302 LAN bridge and wireless settle wait regression: completed/success; #51877926223 Process inventory and lifecycle fail-closed regression: completed/failure; bridge #51876905580 LAN bridge and wireless settle wait regression: completed/success.
- No local tests, exact-main firmware/TRX verification, or physical router validation were performed. Do not claim L3/L4 from these source-level workflows alone.

## 2026-12-26 — OpenSSH 9.7 host-key startup and regression alignment

- OpenSSH 9.7p1 upstream `ssh-keygen -A` does not generate DSA. `sshd.sh` still configured and required RSA, DSA and ED25519, so a fresh install could generate all supported keys and then fail required validation because DSA was absent. Commit `e1951189d34b40013b3545394861e85f254e676a` removed DSA from active host-key validation/configuration while preserving migration of a legacy DSA file.
- Added an end-to-end startup test with a mock `ssh-keygen -A` that creates RSA/ECDSA/ED25519 and no DSA; SSH starts and generated config only advertises RSA/ED25519. Workflow filters and steps include the test.
- First SSH workflow #51875758124 failed because the test mock produced empty placeholder files; `81e09b36a8ee96d1322aa32d61a35f2384823288` corrected the fixture to be nonempty. Exact SSH run #51875855326 on that commit PASSed.
- The broader process checker #51875758235 then exposed stale test assumptions that DSA was still required. Commit `b2b83276cf775f61b9c6cd44cdb06692ab4f4caf` moved symlink/hardlink checks to ED25519, requires ED25519 when the mock generator omits a key, and explicitly asserts DSA is neither generated nor in a fresh config. Exact process workflow #51876131550 on this SHA was IN_PROGRESS at the checkpoint; #51876131549 HTTPD and #51876131597 LLTD passed.
- XY-C1 run #51875758154 on production-source SHA `e195118...` had completed host checks and was in the firmware build step; TRX verification and artifact upload remained pending. The later b2 changes are test/checker-only. Exact source-SHA `c6b8b7f...` XY-C1 build/TRX/artifact, DBDC, process inventory and DNSMasq focused workflow have all passed. No exact-current-main L3 or physical-router L4 claim.

## 2026-12-26 — Restore the previous DNSMasq daemon after compensated failed-start rollback

- Parent main SHA: `cc9c96e07ce2875a1ba3e0a41ae91e060c05362c`. Confirmed that `dnsmasq_rollback_failed_start()` restored previous generated DNS/ARP state and confirmed the process ABSENT, but a nonzero stop command status was an `else if` that suppressed restarting the previous daemon. This left the last known-good resolver down after a failed refresh even when the complete rollback postconditions were satisfied.
- Commit `c6b8b7f6e2d322f5dff6b23d1352aa0a6980e21e` updates the rollback decision so process ABSENT + successful prior-state restoration + previously-running daemon authorize recovery; stop status is retained as a diagnostic and the primary start failure is preserved. Updated the policy helper, GNU89 tests (including invalid inventory values) and source checker.
- Exact DNSMasq run #51874554948 first failed after all C policy tests passed because the checker searched for the helper signature in a body-only extraction. Checker correction `15c32f7f3a62cbbcf5dd789d0f3f6fd397c517ad` moved signature checking to the whole policy file; exact run #51874656586 on that descendant PASSed the full DNSMasq workflow.
- Current main at this checkpoint: `56e744eff2a25c76131cdaa257390e2ac4158e78`; it is a descendant with only an additional storage checker change after `15c32f7...`. Current-main HTTPD regression #51874748804 PASSed; XY-C1 #51874748785 and USB storage #51874748808 remained IN_PROGRESS. Source-SHA `c6b8b7f...` XY-C1 #51874554943, DBDC #51874554981 and process inventory #51874555016 were also IN_PROGRESS at last poll.
- No local tests or router validation were performed. The DNSMasq C regression and source checker passed in GitHub Actions. Do not claim current-main L3 or physical L4.

## 2026-12-26 — Protect IAPP lifecycle lock from parent-directory replacement

- Parent main SHA: `53a950dabcfcfe8a26daf97f65535e7eb97cee2d`. Previous IAPP hardening created/validated a mode-0700 lock directory and mode-0600 owner file, but its parent `/var/run` is explicitly mode 0777 without sticky bit (`dev_init.sh: required_dir 777 /var/run`). Unprivileged users can unlink/replace the lock directory entry through that parent; child metadata checks do not protect the parent entry.
- Changed default to `/var/lock/ralinkiappd/lifecycle.lock`. PID1 provisions sticky `/var/lock` mode 1777 and a root-owned private child `/var/lock/ralinkiappd` mode 0700 before `mdev -s` coldplug starts unprivileged workers.
- Extended `dev_init_boot_policy.sh` to assert the private directory creation and exact mode; extended `check_iappd_select_fd.py` to enforce the new runtime path and ensure provisioning order precedes coldplug.
- Added `dev_init.sh` and its boot regression to both dedicated IAPP path filters, and added the boot regression step to the IAPP workflow. XY-C1 workflow now also watches and runs the boot regression so the production source change triggers current-SHA build/TRX/artifact verification.
- Local tests were NOT run in this connector-only session. Exact-head Actions are pending at commit creation. Previous L3 is verified on SHA `51fd4dc...` only; no new-SHA L3/L4 claim.

## 2026-12-26 — Match IAPP source checker to path-token text

- Parent main SHA: `aa4896d80ef9fc0e8c450a87d810ea47a39bbc14`. Exact IAPP run `51870195706` on e4 descendant showed POSIX syntax PASS, all lifecycle shell cases PASS (including new existing-lock metadata cases), header dependency PASS and select policy tests PASS; the Python source checker failed at its final IAPP fixture contract.
- Failure cause: checker required quoted standalone tokens (`"insecure-iappd-lock"`, `"insecure-owner-iappd-lock"`, `"pid-link"`), but test paths include directory-prefix strings (`$tmp/insecure-iappd-lock`) and `pid-link` as a suffix. Changed checks to look for the stable token names rather than quote delimiters.
- Production source and runtime tests are unchanged. Exact-head IAPP Actions for this checker-only correction are required. No local test or L3/L4 claim.

## 2026-12-26 — Restore single-copy handoff after lock-test follow-up

- The test-fixture correction commit `e4e979ac2a5207f24ccfdd0861cbe4e3f6f4b072` was created with an unexpected duplicate of the first two handoff sections; this was detected by re-reading the committed file and counting headings.
- Rebuilt `SESSION_HANDOFF.md` from the known-good single-copy file at parent `9b52dfd9ac107da94e4bbd17ae6488ee4b0cc32b`, then re-applied the current state, prior completed slices, active IAPP validation, and exact next actions using position-based section replacement. All eight top-level headings are verified unique.
- This is a documentation repair only; no source or regression changes. Exact AI handoff validation on this new SHA is required.

## 2026-12-26 — Correct IAPP lifecycle lock test fixture scope and owner PID

- Parent main SHA: e8400cf7a84ecfac58f30343f8a584c00b481756. Exact IAPP run `51869969724` failed because the world-writable-lock fixture directly called `iappd_lifecycle_lock_acquire()` before its function definitions were sourced.
- Moved the fixture immediately after the LAST `. "$tmp/iappd-functions.sh"` source, not an earlier short-lived subshell source used by the procfs test. Corrected held-lock owner records to write the actual process PID (`$$`).
- No production source changed. Local tests NOT RUN; exact-head Actions on this descendant are required. The previous source-checker quote correction is in parent e8400cf.

## 2026-12-26 — Align IAPP stat source-contract quoting with the shell implementation

- Parent main SHA: 74b8341225e759e3fa2d6121e0c84d139c88a73f. Review caught that `check_iappd_select_fd.py` expected a double-quoted stat format while the production shell deliberately uses single quotes around the format string.
- Corrected the source contract to match `stat -c '%u %a'` and `stat -c '%u %h %a'` exactly. No production source or runtime regression changed in this follow-up.
- This checker correction was caught by direct source review before claiming any Actions result; no local execution is claimed. The exact-head IAPP workflow for the corrected commit must pass.

## 2026-12-26 — Reject insecure metadata on existing Ralink IAPP lifecycle locks

- Parent main SHA: 9b52dfd9ac107da94e4bbd17ae6488ee4b0cc32b. Exact IAPP workflow 51869591822 passed its lifecycle test, Python checker, host sanitizer policy test and optional XY-C1 MIPS compile.
- Confirmed upgrade gap: the prior umask fix secures only newly-created lock directories. A pre-fix mode-0777 lock can survive firmware upgrade; old acquisition validated only symlink/type and PID text. Group-readable or hard-linked PID files were also accepted.
- Existing-lock acquisition now requires directory owner/current UID + exact mode 0700, and the regular PID file to be same-owner, single-linked and exact mode 0600. Missing stat/id tools, malformed metadata and mismatches fail closed.
- Expanded iappd_lifecycle.sh with world-writable directory, group-readable PID and hard-linked PID cases; updated check_iappd_select_fd.py to require metadata gates and regressions. Existing workflow already path-filters all changed paths.
- Local tests NOT RUN in this remote-only session; exact-head Actions required. No L3/L4 claim.
## 2026-12-26 — Keep the Ralink IAPP lifecycle lock private under PID 1 umask

- Parent main SHA: f06c8e35e9f804a48fe1576c270f868ff0fe15c6. init_main_loop() sets process umask to 0000, and services.c invokes /usr/bin/iappd.sh restart synchronously from PID 1.
- Confirmed defect: iappd_lifecycle_lock_acquire() used bare mkdir for /var/run/ralinkiappd.lifecycle.lock. With inherited umask 0000 this creates a mode-0777 lock directory. Although its pid owner file is mode 0600, a local user can write the parent directory and unlink/replace that entry, undermining start/stop/restart transaction exclusion.
- Changed lock-directory creation to (umask 077; mkdir ...), preserving the caller mask. Added a lifecycle regression that acquires the lock inside a zero-umask subshell and requires mode 0700 for the directory and 0600 for its owner file. Updated check_iappd_select_fd.py to require both fix and regression.
- iappd-lifecycle.yml already path-filters all three changed files and runs the lifecycle script and checker. Local tests were NOT RUN in this remote-only session; exact-head push Actions are PENDING at commit creation. No L3/L4 claim.
## 2026-12-26 — Make CA trust-store directory creation independent of PID 1 umask

- Parent main SHA: `5fb74001d23ea6c5e1dd101a6d5e6c348afa6dd7`. Startup sets `umask(0000)` in PID 1 before `init_router()` synchronously runs `/usr/bin/copyscripts.sh`.
- Confirmed defect: `ensure_trusted_child_directory()` used bare `mkdir`, so on a fresh image without `/etc/ssl`, it created `/etc/ssl` and `/etc/ssl/certs` as 0777 under the inherited zero umask. The subsequent CA path policy rejects group/world-writable directories, preventing CA bundle installation before autostart.
- Changed the trusted-child helper to run `(umask 022; mkdir "$copyscripts_child_path")`, without changing the caller mask. Added a fresh-destination regression to `copyscripts_ca_status.sh`: invoke the installer under `umask 0000` and require both directory modes to be 0755.
- Updated `scripts/check_aliddns_api_transport.py` to require the explicit restrictive mkdir mask and the zero-umask regression. The existing AliDDNS API transport workflow already path-filters the production script, test and checker.
- Local shell execution was NOT RUN in this remote-only session. Exact-head push Actions are PENDING at commit creation; no firmware L3 or physical L4 claim.

## 2026-12-26 — Correct OpenVPN argv2 source-contract dependency

- Base main SHA: `0d8c1c3ee6c8c10ceeeb854d70ffc11dfdd9994e`; product-source baseline remains `a1763bf383741d354398b5efb8f1b5ea4f2a28cf`.
- Exact push run `51868173239` on the base SHA compiled and passed both GNU89/`-Werror` ASan/UBSan C regressions, then failed at the final Python contract. The checker expected `process_inventory_argument_hash` inside `openvpn_process_stop_policy.h`, but that policy correctly delegates argv matching to `process_identity_argv2_matches`; the hash helper is implemented in `process_inventory.h`.
- Corrected `.github/workflows/openvpn-pidfile-authority.yml` to assert the role-policy helper call and the shared-header hash implementation. No production C or C regression behavior changed. Local compilation was NOT RUN in this remote-only session; exact-head push Actions for THIS COMMIT are required.
- AI handoff documentation `51868173195`, workflow-size guard `51868173180`, HTTPD authentication/security `51868173210`, 802.1X `51868173175`, and the other 0d8c exact-push suites completed SUCCESS; OpenVPN PID authority was the sole failure. No L3/L4 claim.

## 2026-12-26 — Correct OpenVPN role-authority source-check ordering

- Parent source SHA: `a1763bf383741d354398b5efb8f1b5ea4f2a28cf`. The OpenVPN PID-file authority Actions run `51868007272` passed both compiled C regressions: the stop-policy test and the shared procfs argv[2] capture/revalidation test, using GNU89, `-Werror`, ASan and UBSan.
- The final Python source contract failed because it compared the role-check offset against the first `process_identity_validate()` call in the function, which belongs to an earlier missing-pidfile branch. The actual direct PID-file identity validation occurs after the role match. Adjusted the checker to search for that call starting at the role-check offset; no production code changes.
- OpenVPN client-secret `51868007311`, Process lifecycle `51868007195`, XY-C1 `51868007281`, HTTPD `51868007277` and workflow-size `51868007248` were pending/in progress at last poll. Exact-head rerun is required before marking the source-contract gate green.
- No L3 claim for current source SHA; physical-router L4 remains NOT VERIFIED.
- Rolling root log retains its newest 20 complete records; its oldest entry is appended to `part-083.md`.

## 2026-12-26 — Bind OpenVPN PID-file authority to the daemon role argv

- Parent main SHA: `76c51bff379912232be447c43da8c60a2d1ed5cd`. The server and client exec with `--daemon openvpn-srv` / `--daemon openvpn-cli`. OpenVPN 2.5.10 uses the progname as a syslog label; POSIX `daemon(3)` does not rewrite argv, so the role remains visible in procfs argv[2].
- The defect: shared inventory recorded argv[0]/argv[1] only, so an opposite-role PID from the other writepid file could pass generic `openvpn` identity checks and authorize a signal. The same generic identity was used to recognize the opposite role during missing-PID-file recovery.
- Added argv[2] hashing to process identity, capture and revalidation. Added fake-procfs regression proving server/client argv[2] differs and a same-PID role change invalidates the saved identity.
- Bound server PID file to `openvpn-srv` and client PID file to `openvpn-cli` before stop authority is returned. Unknown PID-file mappings and wrong-role processes fail closed; missing-PID-file role comparison includes argv[2]. Added policy tests and made PID-authority Actions compile/run procfs inventory tests under GNU89, `-Werror`, ASan and UBSan.
- Parent exact Actions: PID1, mdev, Process lifecycle, HTTPD, 802.1X, NVRAM, workflow-size, AP/router, MiniUPnP and handoff checks passed. Parent XY-C1 run `51866963480` remained IN_PROGRESS at Build XY-C1; TRX/artifact pending, so no L3 claim for parent. Exact-head Actions for this role-identity commit are pending at creation; physical-router L4 remains NOT VERIFIED.
- Rolling root log: previous root contained 20 records. Its oldest complete record is appended chronologically to `part-083.md`; newest 20 remain in root.

## 2026-12-25 — Preserve PID 1 shutdown on both synchronous child-wait backoff paths

- Exact parent main SHA: `01148652c3fe25744bf6ec5c14a45159a1d660f6`. PID 1 emergency wait run `51866371864` failed in its GNU89/Werror/ASan/UBSan regression: the shutdown-during-backoff test set shutdown from the backoff callback after WNOHANG returned zero, but production code entered blocking wait and the fixture rejected the unexpected second wait. The hard-WNOHANG-error branch already checked shutdown; the ordinary empty-poll branch did not.
- Added the missing shutdown-pending check before the ordinary polling branch switches to blocking wait. On shutdown, the exact child is marked reap-pending and `EINTR` is returned to PID 1's normal shutdown/reaper path.
- Added a second regression for shutdown during failed backoff after a hard WNOHANG error, and updated the mdev workflow's stale inline-`waitpid` contract to check the extracted PID 1 helper, shutdown handling and both tests.
- On parent `01148652c3fe25744bf6ec5c14a45159a1d660f6`, mdev run `51866371834` failed at the obsolete source assertion (not a C failure); Process lifecycle `51866371839`, HTTPD `51866371776`, 802.1X `51866371845`, NVRAM transaction audit `51866371860`, AP/router checked-consumer `51866371995` and handoff docs `51866371910` passed. Parent XY-C1 run `51866371817` remained in Build with TRX/artifact pending.
- PID 1 L3 is verified on SHA `b21741187b4cd4b95a8d9e9fec1f42588b66f734` (run `51864838092`, Build/TRX/artifact PASS); RADIUS L3 is separately verified on `244b7d285e1412d4962629e69b74206be1e05688` (run `51863924028`). Neither result transfers to this newer source SHA. L4 remains NOT VERIFIED.
- Rolling log window: the root had 22 complete records; the two oldest have been appended to `part-083.md`, leaving the newest 20 in the root.

## 2026-12-25 — Do not block PID 1 after shutdown interrupts child-wait backoff

- A follow-up race review found that the fallback introduced for repeated backoff interruptions could consume the shutdown signal itself: after a failed sleep, the policy immediately switched to blocking `waitpid()`. If the interruption was caused by a shutdown signal and no further signal arrived, PID 1 could block indefinitely waiting for a still-running recovery shell instead of returning to shutdown handling.
- Added a shutdown-pending check after a failed backoff and before enabling blocking wait. When shutdown is pending, the policy records the exact child as reap-pending, returns `EINTR`, and leaves the normal PID 1 reaper responsible for it.
- Added a regression that injects shutdown during the backoff callback and proves there is no second (blocking) wait, the child is retained for reaping, and `EINTR` is returned. The previous hard-WNOHANG-error-to-blocking-wait fix and its regression remain in place.
- Exact-head PID1 Actions and fresh XY-C1 Build/TRX/artifact validation are required for this source update. No L3 or physical-router L4 claim is made.

## 2026-12-25 — Trigger XY-C1 validation for PID 1 wait-policy dependencies

- Exact-head mdev boot-contract validation on the PID 1 source lineage reported that `trunk/user/rc/src/pid1_sync_child_wait_policy.h` was included directly by `init.c` but was absent from the XY-C1 firmware workflow's changed-path filters. This meant changing the new wait policy could run the source checker without scheduling a matching production firmware build.
- Added both the policy header and its GNU89/ASan/UBSan regression source to every XY-C1 push/pull-request path-filter block adjacent to the existing `init.c` entry. No product C behavior changed; the change ensures future policy/header or unit-test edits trigger the relevant CI.
- Current head before this workflow-only commit: `dab19902910afe468a7caedd592213787b5b64ff`. Exact-head XY-C1 must now run on the policy source lineage; require Build, TRX verification and artifact upload on one identical SHA before claiming L3. PID 1 source tests passed on their original product SHA; L4 physical-router validation remains NOT VERIFIED.

## 2026-12-26 — Finish PID 1 helper contract cleanup and move HTTPD source checks below workflow size budget

- Parent main SHA: `55cc53381f4a42fcd4ca1990cab6ce8d68e663f2`. Exact mdev run `51865374142` / job `160349747299` and Process lifecycle fail-closed run `51865374126` / job `160349772384` passed their preceding C and shell regressions, then failed in `scripts/check_dev_init_boot.py:1108`: duplicate legacy checker sections still required the removed inline `waitpid(WNOHANG)` loop in `run_shell()`. The same stale block remained at line 1955.
- Updated both duplicate checker sections to assert the existing `pid1_sync_child_wait_with()` integration while retaining the SIGCHLD mask-before-fork ordering checks. The first checker block still validates the helper implementation, production callback table and regression cases.
- HTTPD security run `51865374267` passed on `55cc53381f4a42fcd4ca1990cab6ce8d68e663f2`; workflow-size guard `51865374216` found `.github/workflows/httpd-security.yml` at 488049 bytes, above its 486400-byte cap. Moved the full 168-line PID 1 source-contract checker to `scripts/check_pid1_signal_contract.py` and retained its workflow invocation. The standalone contract checks its scripts/** trigger and both new synchronous-wait policy paths.
- No production C changed. Local compile was unavailable in this remote-only session. Exact-head Actions for this correction are pending at commit creation.
- XY-C1 run `51864838092` for product SHA `b21741187b4cd4b95a8d9e9fec1f42588b66f734` remained in progress at Build XY-C1; TRX and artifact upload pending, so b217 L3 is not verified. RADIUS source SHA `244b7d285e1412d4962629e69b74206be1e05688` completed Build, TRX and artifact upload PASS in exact run `51863924028`; L3 is VERIFIED for that SHA only. L4 remains NOT VERIFIED.
- Rolling-window rotation: root held 121 dated records before this entry. Oldest 102 are archived chronologically in `docs/dev-log/2026/12/part-083.md`; newest 20 remain in `dev_log.md`.

## 2026-12-25 — Normalize PID 1 adapter source contracts before matching C statements

- Exact checker-fix SHA `9262158fcce0c3573db8a532d99115c4257bf1b0` re-ran the mdev hotplug boot checker, and the updated contract progressed past the removed inline-WNOHANG assertions. It then failed only because it matched a C callback statement with a whitespace-sensitive Python substring: the actual adapter calls `pid1_signal_record_child_reaped(&signal_state, (sig_atomic_t)pid)` with a space after the comma, while the contract used a compact spelling.
- Updated both mdev and HTTPD embedded source checks to normalize adapter function bodies with `"".join(body.split())` before checking the child-reaped and reap-pending calls. This preserves semantic assertions and avoids whitespace-only false failures; product source and regression logic are unchanged.
- The mdev unit-test step on `9262158` had passed before the checker reached this line. HTTPD exact job `51865246982` was still running at the last poll. PID1 focused tests passed on the original product-source SHA `b217411`; XY-C1 build for b217 was still running, so L3/L4 remain NOT VERIFIED.

## 2026-12-25 — Update PID 1 boot and HTTPD source contracts for supervised synchronous wait

- Exact b217 PID 1 emergency-shutdown wait workflow `51864838248` passed, including the new GNU89/Werror/ASan/UBSan synchronous child-wait regression. The 802.1X event-loop job `51864838147` also passed.
- Two integration contracts still assumed the old inline WNOHANG loop: `scripts/check_dev_init_boot.py` and HTTPD security run `51864838124` expected direct `waitpid(pid,NULL,WNOHANG)` and reap handling inside `run_shell()`. The implementation intentionally moved synchronous wait/reap into `pid1_sync_child_wait_with()` and its callbacks, while retaining asynchronous child tracking/mask ordering in `run_shell()`.
- Updated both source contracts to assert the new policy integration, bounded-backoff-to-blocking-wait transition, blocking EINTR retry, reap-pending propagation and callback wiring. Added the new policy/test files to the mdev workflow's push/PR path filters; HTTPD already monitors the full RC source tree.
- No runtime source behavior changed in this checker/workflow-only commit. Exact-head mdev and HTTPD workflows must rerun these contracts. PID1 focused test passed on b217; XY-C1 build run `51864838092` remained in progress at last poll. L3 for the new PID1 source and L4 hardware validation remain NOT VERIFIED.

## 2026-12-25 — Keep PID 1 synchronous recovery-shell reaping bounded under signal storms

- Confirmed a concrete PID 1 wait-loop bug in `init.c`: when SIGCHLD supervision is unavailable, `run_shell()` polls the exact recovery-shell PID using `waitpid(WNOHANG)`. All three no-child/EINTR/error branches discarded the return from `init_sync_recovery_shell_wait_backoff()`. That helper deliberately returns failure after the bounded `SERVICE_WAIT_MAX_INTERRUPTS` retry budget is exhausted, but the caller immediately restarted WNOHANG polling anyway. Under a sustained signal storm the documented bounded backoff therefore failed open into a CPU-intensive poll loop.
- Added a testable synchronous child-wait policy. Normal operation retains WNOHANG plus the full one-second bounded sleep; if sleep backoff fails, it switches to blocking `waitpid(child_pid, ..., 0)` for the same tracked child and handles EINTR without returning to WNOHANG. A shutdown request or hard blocking-wait error schedules PID 1's reap pass before returning, so the child is not silently dropped.
- Added GNU89/Werror/ASan/UBSan regression coverage for normal polling, interrupted backoff fallback, WNOHANG EINTR fallback, blocking EINTR retry, shutdown/reap-pending propagation, hard blocking wait error, ECHILD and invalid inputs. Extended the PID 1 workflow path filters and source contract to exercise the new policy.
- Local compile: NOT RUN in this remote-only editing session; exact-head Actions must compile and run the focused regression. The 802.1X checker-only commit `bd5a223a59128d9755e9f8291b9ef1967cea8475` was created to select the real reload implementation instead of its prototype; its exact-head 802.1X run is pending at commit time. The RADIUS source XY-C1 job `51863924028` was still building at the last poll. RADIUS L3 and physical-router L4 remain NOT VERIFIED.

## 2026-12-25 — Extract the 802.1X reload implementation instead of its prototype

- Exact Actions on main `86c8c40c829325572c72a5a32ecddb143dc06100`: the RADIUS transaction regression and deferred-signal/FD-set regressions passed; the source checker failed at `AUTH_RELOAD_WRAPPER` because it selected the earlier forward declaration of `auth_reload_configuration()` and then extracted the wrong brace block. The actual definition is later in `rtdot1x.c` and invokes `auth_config_reload_with_rollback()`.
- Replaced first-occurrence extraction with `RTO.rindex()` so the contract inspects the implementation body. This is checker-only; runtime RADIUS reload logic and tests are unchanged.
- The XY-C1 source build on `244b7d285e1412d4962629e69b74206be1e05688` remains IN_PROGRESS at Build XY-C1; TRX verification and artifact upload are pending. This build SHA includes both transactional reload entry points. L3 remains unverified until all three steps pass on that exact SHA; L4 remains NOT VERIFIED.

## 2026-12-26 — Remove obsolete global RADIUS teardown call-count assertion

- Exact Actions for checker follow-up `863d3e88699943b26e80e3e6ad7605e6cc2ef275`: all GNU89/Werror/ASan/UBSan tests passed, and the source checker passed its deferred-signal/FD_SET and RADIUS UDP prefix contracts. It then failed only on a leftover global count assertion requiring exactly three direct `Radius_client_clear(rtapd)` occurrences.
- The second live reload path is now transactional too: direct RADIUS teardown in both handlers is delegated to the typed callback; on current source there is one unrelated direct legacy call plus one adapter call using `Radius_client_clear((rtapd *)context)`. The checker already inspects both reload bodies to prohibit direct lifecycle calls, and verifies the adapter itself contains the RADIUS clear. The global count has no additional coverage value and is brittle to call-site refactors, so removed it rather than replacing it with another magic count.
- Exact XY-C1 run for source commit `244b7d285e1412d4962629e69b74206be1e05688`, `51863924028`, remained in Build XY-C1 at the last poll; TRX and artifact upload pending. That source includes both transactional reload entry points and requires a fresh full build. L3 remains NOT VERIFIED for this RADIUS source; L4 remains NOT VERIFIED.

## 2026-12-26 — Anchor 802.1X reload contract to the function definition, not its prototype

- Exact 802.1X Actions on source/checker commit `244b7d285e1412d4962629e69b74206be1e05688` passed the complete GNU89/Werror/ASan/UBSan regression suite, including the new transactional RADIUS reload test, then failed in the source checker at `auth_config_reload_with_rollback(` not found in `reload_wrapper`.
- The source change correctly added a forward declaration before the earlier driver-triggered handler. The checker helper `body(source, marker)` uses the first marker occurrence and then searches forward for the next opening brace, so it matched the prototype rather than the later function definition. Updated the checker to slice from the last exact function marker (`RTO.rindex`) before extracting the wrapper body. Production source and runtime semantics are unchanged by this checker-only follow-up.
- The new source commit `244b7d2` now routes both signal and driver internal-command reloads through the common rollback transaction; the exact-head XY-C1 build for that source SHA was in dependency setup at the last poll, with Build/TRX/artifact still pending. Exact-head 802.1X contract must pass on this checker follow-up. L3 for the RADIUS fixes remains NOT VERIFIED; L4 remains NOT VERIFIED.

## 2026-12-26 — Route driver-triggered 802.1X reload through transactional RADIUS rollback

- Exact-head Actions for checker commit `13d01514e2c12fb2530e6dc86fbdb818b0f464e2` ran all RADIUS and event-loop GNU89/Werror/ASan/UBSan regressions successfully, then failed in the source checker at the old `Handle_reload_config()` ordering assertion.
- Inspection established this was not dead code: `Handle_read()` dispatches the driver's `DOT1X_RELOAD_CONFIG` internal command to `Handle_reload_config(rtapd)`. Unlike signal-driven `Handle_usr1()`, that second live reload path still cleared RADIUS, freed the active `rtapd->conf`, and installed the candidate before checking whether `Radius_client_init()` succeeded. A candidate initialization failure therefore left the driver-triggered path with no active RADIUS configuration and no rollback.
- Reworked `Handle_reload_config()` to call the shared `auth_reload_configuration()` transaction. It releases a candidate only on pre-adoption INVALID, returns safely when the previous config was restored or rollback failed, and logs the active socket set only after the candidate is fully initialized. The checker now verifies the internal-command dispatch and enforces that both signal- and driver-triggered reload entry points delegate lifecycle ownership to the same rollback-safe helper.
- The `13d0151` source checker run had no C test failures; this is a second-path runtime source correction and requires exact-head Actions plus a fresh XY-C1 firmware build. The older PPP-only source commit `64b75c1` is already fully built/TRX-verified/artifacted; that result does not validate these RADIUS changes. L3 for the RADIUS reload remains NOT VERIFIED; L4 remains NOT VERIFIED.

## 2026-12-26 — Update 802.1X RADIUS clear-count contract for adapter refactor

- Exact `cf8b6837c1ac1042a2bd8c1eb681dd24c58a58b7` umbrella Actions run `51863409588` re-ran every GNU89/Werror/ASan/UBSan test successfully, including the transactional RADIUS reload, event-loop signal/FD safety, retry timer, RADIUS bounds, MPPE and frame tests. The source contract then stopped at the old hardcoded `RTO.count("Radius_client_clear(rtapd);") == 5` assertion.
- The transaction moved two direct signal-handler teardown calls behind the typed `auth_reload_clear_radius(void *context)` adapter, where the call is deliberately cast as `Radius_client_clear((rtapd *)context)`; the remaining direct production call sites now correctly total three. Updated the source contract from five to three; adapter wiring is separately asserted. No C source/runtime behavior changed.
- The exact XY-C1 build for RADIUS source SHA `ad2236087c3ca00826348c713d420df9917cce22` remains in progress at the last poll (`51863064248`, job `160342319839`, Build XY-C1 running; TRX/artifact pending). The previous independent PPP C-source SHA `64b75c1` already has a full XY-C1 Build/TRX/artifact PASS. Do not transfer that result to the newer RADIUS source.
- This checker-only fix requires exact-head 802.1X Actions. L3 for `ad223` remains NOT VERIFIED until its production build, TRX and artifact pass on that exact SHA; L4 remains NOT VERIFIED.

## 2026-12-26 — Allow freeing an unadopted 802.1X reload candidate

- The callback-aware checker correction on `e25aeaa16bf26cfaecc3c72f5a7239b73cce1838` re-ran the transactional RADIUS unit test successfully, then stopped at the new negative assertion for direct `Config_free()` calls inside `Handle_usr1()`.
- Inspection of the exact handler showed the remaining call is only `Config_free(newconf)` on the `AUTH_CONFIG_RELOAD_INVALID` path, where the candidate was rejected before adoption. That free is required to avoid leaking the unadopted candidate; it does not free the active `rtapd->conf` and does not bypass rollback. Narrowed the contract to forbid direct active-config free and direct RADIUS/station lifecycle operations, while explicitly requiring release of this rejected candidate. Production C code remains unchanged.
- The ad223 transactional test, event-loop test, retry-timer policy, Radius bounds tests and frame bounds tests all passed before the checker assertion. The e25 checker-only follow-up is pending exact-head Actions. The XY-C1 build for source SHA ad223 is independently still pending at its last observation; L3 for the RADIUS change remains NOT VERIFIED. The earlier XY-C1 full Build/TRX/artifact pipeline on 64b source SHA passed. L4 remains NOT VERIFIED.

## 2026-12-26 — Align 802.1X reload source contract with transactional callbacks

- Exact Actions for source commit `ad2236087c3ca00826348c713d420df9917cce22`: the new GNU89/Werror/ASan/UBSan transactional RADIUS reload regression compiled and PASSed. The umbrella 802.1x workflow then failed only in `scripts/check_rtdot1x_eloop_safety.py` at the pre-existing assertion block which still expected `Radius_client_clear()`, `Config_free()`, `Apd_free_stas()` and `Radius_client_init()` to be called directly inside `Handle_usr1()`.
- The production fix intentionally delegates those operations to `auth_reload_configuration()` and its typed callback adapters so candidate/previous config ownership is transactional. Updated the source contract to verify the wrapper call and status handling in the signal callback, and separately assert each underlying production operation is wired through its corresponding callback. No runtime source or test behavior changed in this checker-only correction.
- The XY-C1 production build attached to source commit `64b75c14610aadd6b00e61d90b49a3f4ae4004cc` (run `51861851772`, job `160338439764`) has now completed Build, TRX verification and artifact upload PASS. That exact SHA includes the VPN PPP rollback-grace prototype fix. This closes the pending XY-C1 build gate for that source SHA; this does not yet validate later unrelated 802.1X reload changes on `ad223`.
- The `ad223` XY-C1 job `51863064248` was still in dependency installation / pre-build at the last poll. Exact-head CI for this checker correction and the `ad223` firmware build remain to be checked. L3 is verified only for `64b75c1`; L4 physical-router validation remains NOT VERIFIED.

## 2026-12-26 — Make RADIUS configuration reload transactional

- Confirmed a runtime 802.1X reload failure path in `trunk/user/802.1x/src/rtdot1x.c`: `Handle_usr1()` closed the active RADIUS sockets/timer, immediately freed the active configuration, installed the candidate and freed all stations; if `Radius_client_init()` then failed, it cleared the partial candidate and returned while the long-running authenticator remained alive with no initialized RADIUS client and no previous configuration to restore.
- Added a reusable transactional reload policy. It keeps the old config alive, clears the old RADIUS runtime and sessions, attempts the candidate, and on candidate failure clears partial state and reinitializes the old config before freeing the candidate. A successful restore preserves service while reporting the rejected candidate; if both initializations fail, it terminates the event loop and makes the daemon exit nonzero rather than continue in a broken state.
- Added GNU89/ASan/UBSan regression coverage for candidate success, candidate failure with successful restore, double failure, ownership/free order, preserved errors and invalid inputs. The local standalone test was compiled with `-Wall -Wextra -Werror -fsanitize=address,undefined` and passed. Integrated the test and source contract into `rtdot1x-eloop-safety.yml`; the XY-C1 workflow already includes the complete `trunk/user/802.1x/**` tree.
- Full firmware compile and the integrated workflow for THIS atomic commit are pending. The separate XY-C1 build on source-fix SHA `64b75c14610aadd6b00e61d90b49a3f4ae4004cc` was still in progress at the last poll; build/TRX/artifact status remains unverified, and L3/L4 remain NOT VERIFIED.

## 2026-12-26 — Correct VPN client source-check string escaping

- Review of the exact diff for `64b75c14610aadd6b00e61d90b49a3f4ae4004cc` caught that the new Python contract encoded newline/tab matchers as double-escaped text. It would compare literal backslash sequences instead of matching the C declaration, causing the source checker to fail before validating the forward declaration.
- Corrected the matcher text to use Python's single-escape `\\n` and `\\t` literals. The production forward declaration in `vpn_client.c` is unchanged. The preceding exact-main VPN server checker correction on `a89d304` completed all 10 attached workflows successfully, including VPN server lifecycle and AI handoff documentation.
- This checker-only correction is included with the log and handoff in one atomic main commit (THIS COMMIT). Full checkout/source-check execution is unavailable in this runtime; require the exact-head VPN client contract and fresh XY-C1/DBDC target builds before closing the compile issue. L3/L4 remain NOT VERIFIED.

## 2026-12-26 — Declare the VPN client PPP rollback-grace callback before use

- Exact XY-C1 run `51860876346` failed its production MIPS build, and DBDC run `51860876455` failed both MT7615 and MT7915 board builds. The first fatal compiler diagnostic in both logs was `vpn_client.c:879:29: error: 'vpn_client_pppd_start_rollback_with_grace' undeclared`. The callback existed later in the same file (around line 977), but only the non-grace callback had a forward declaration before `start_vpn_client_locked()`.
- Added the missing static forward declaration before the startup function and strengthened the already-invoked `scripts/check_vpn_client_pppd_start.py` contract to require that declaration before the callback's first use and verify that the later wrapper still uses the shared bounded detached-daemon rollback helper. No behavior or cleanup policy was changed.
- The exact builds did not reach TRX verification or artifact upload; L3 remains NOT VERIFIED for `e36f15f`. This fix is included with the source contract, log and handoff in one atomic main commit (THIS COMMIT). Local MIPS build and full checkout test are NOT RUN in this runtime; exact-main XY-C1/DBDC Actions must recompile the changed C source.

## 2026-12-26 — Fix VPN server lifecycle checker NameError

- Exact push SHA `e36f15f2ae02ddc0e863bbe50e1eff45bf66326b` completed 58 of 61 workflows successfully; the VPN server lifecycle run `51860876198` failed only when its final source-contract script reached line 2241 and referenced undefined `vpn_server`. The file had already loaded `trunk/user/rc/src/vpn_server.c` into `vpn`.
- Corrected the checker to extract `start_vpn_server_locked()` from the existing `vpn` source buffer. The earlier GNU89/ASan/UBSan OpenVPN rollback, TUN/TAP presence, and dependent VPN policy regressions in that run passed; this is a checker-only fix and does not weaken or remove coverage. No firmware C source changed.
- Local full-checkout execution: NOT RUN (the 94-file checker input tree is not present locally). Exact-head Actions for THIS COMMIT are required. At last inspection, XY-C1 run `51860876346` was building and DBDC run `51860876455` was still in progress; L3 remains NOT VERIFIED until Build, TRX verification and artifact upload all pass on one production SHA. L4 remains NOT VERIFIED.

