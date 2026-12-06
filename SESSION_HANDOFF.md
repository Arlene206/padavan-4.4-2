## Current checkpoint — 2026-12-06 UTC

Latest product-source SHA on `main`: `06d41f08f9cc96c72ce909d558450b0234c3c3f6`, parent `c6e9f563180bd925063b30dd4277134975f0a39d`.

- `c6e9f563` fixes DHCPv6 DUID hardware-address inventory handling: each `SIOCGIFHWADDR` probe clears errno; expected interface churn/unsupported-device errors are ignored, while the first hard error (or EIO when errno is absent) is preserved if no usable interface is found. GNU89/`-Werror`/ASan/UBSan regression and source contract passed. All 16 push workflows for this exact SHA completed SUCCESS; XY-C1 #47625292787 passed Build, TRX verification and artifact upload. L3 is verified for this source SHA.
- `06d41f08` fixes single-MAC router startup readiness: failure to create WAN-side CPU VLAN `IFNAME_MAC.2` is merged into the independent `switch_wan_status` PID-1 gate before WAN start. A later VLAN result cannot clear an earlier switch/PHY failure; AP and non-single-MAC paths are unchanged. The GNU89/`-Werror`/ASan/UBSan regression passed locally. Exact-head host/source Actions include WAN route #47625781760, LAN bridge #47625781711, AI handoff #47625781548, process lifecycle #47625781553 and process inventory #47625781625; all completed SUCCESS.
- Exact-head Actions for `06d41f0`: 22 of 23 push runs completed SUCCESS. XY-C1 #47625781659 was still IN_PROGRESS at the latest check (2026-12-06 08:02:35 UTC): Build XY-C1 in progress; TRX verification and artifact upload pending. Do not claim L3 on this SHA until all three steps succeed for this exact SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. No physical-router L4 validation has been performed.

## Current repository state

- Latest product-source commit on `main`: `06d41f08f9cc96c72ce909d558450b0234c3c3f6` (parent `c6e9f563180bd925063b30dd4277134975f0a39d`). This session's final checkpoint is a documentation-only handoff update; fetch live `main` on takeover and confirm the source-bearing baseline has not advanced.
- Development remains main-only. No feature branches, PRs, force pushes, or backup writes. Multi-file work uses complete blobs, one tree and one commit, then a non-forced expected-SHA compare-and-swap.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- GitHub Actions are the available full-repository test/build evidence. Do not claim local MIPS/uClibc builds, firmware flash or physical-device validation unless directly verified.

## Completed source slice — Preserve hard DHCPv6 hardware-address probe failures

- Commit `c6e9f563180bd925063b30dd4277134975f0a39d` changes `gethwid()`: clear errno before each `SIOCGIFHWADDR`; ignore only expected `ENODEV`, `ENXIO`, `EOPNOTSUPP` and `ENOTTY`; preserve the first other failure if no later usable hardware address is found; map errno-less failures to EIO.
- Added host regression coverage for expected misses, first hard error preservation, previous-error precedence and errno-less failures. The XY-C1 DUID semantic check and focused DHCPv6 workflow now cover the changed production path.
- Local GNU89/`-Werror`/ASan/UBSan test passed. Exact SHA Actions: 16/16 completed SUCCESS; XY-C1 #47625292787 passed Build, TRX verification and artifact upload. L3 is verified for `c6e9f563`.

## Completed source slice — Gate single-MAC WAN on CPU VLAN2 setup

- Commit `06d41f08f9cc96c72ce909d558450b0234c3c3f6` adds `rc_bridge_init_wan_readiness_accumulate()` and merges the router-mode single-MAC `create_vlan_iface(IFNAME_MAC, 2, ...)` result into `switch_wan_status`. This closes a PID-1 gap where the generic bridge status recorded VLAN2 failure but the WAN-specific readiness value remained successful.
- The helper preserves the first existing switch/PHY error; a failed VLAN2 setup blocks WAN start. Regression covers successful accumulation, VLAN2 failure and earlier-error preservation. `scripts/check_wan_vlan_setup.py` verifies production ordering and test registration.
- Local GNU89/`-Werror`/ASan/UBSan regression passed. On this exact SHA, WAN route #47625781760 and LAN bridge #47625781711 passed. XY-C1 #47625781659 remains pending at the Build step; TRX and artifact status must be rechecked.

## Completed source slice — RFC3442 option-121 precedence over legacy option 33

- `2e1d51345a8b71342d99ef96a966dcf30b95a1d0` (parent `28541aa6b127fd59c9c7e5e286d57a8352167e65`) adds `dhcp_lease_effective_legacy_route_list()` and uses it across WAN/IPTV bound and renewal handling. Option 121 suppresses option 33, including malformed option-33 input and present-empty option 121. When option 121 is absent, option 33 retains its normal validation and legacy routing behavior.
- `control_dhcp_routes()` skips stale legacy and Microsoft option route lists when option 121 is authoritative. Regression coverage includes populated and malformed ignored option 33 with option 121 present, plus valid/malformed option 33 fallback behavior when option 121 is absent.
- The source checker, WAN DHCP callback workflow and HTTPD source contract were updated with the production code and C regression in one atomic six-file commit.
- Exact SHA Actions: WAN DHCP callback #47621589916 SUCCESS; HTTPD #47621589999 SUCCESS; WAN route #47621589788 SUCCESS; workflow-size guard #47621589765 SUCCESS; WAN IPv4 connectivity #47621589795 SUCCESS; WAN sysfs counter #47621589806 SUCCESS; AI handoff contract #47621589824 SUCCESS. No failure on these checks.
- Exact XY-C1 #47621589933 was still in progress at last check: Build XY-C1 running, TRX verification and artifact upload pending. L3 is NOT YET VERIFIED for this SHA. No physical-router L4 result is claimed.

## Completed source work — Network interface ioctl errno normalization

- `7c043f0fc7625c3387c591ab17e1b57e4d1d9a1e`: normalize all five `ifconfig()` ioctl failures to positive errno status with EIO fallback while preserving the legacy socket/name `-1` ABI; add a GNU89 sanitizer regression and source contract. Checker-only correction `245278b7f28c615ed648759470ee1b725576fbd3` aligned the old assertion.
- `d7f2a6cbab8f50be74db0be75e797e02073ec6b9`: clear errno before the SIOCGIFFLAGS, SIOCGIFINDEX and SIOCGIFMAP probes so errno-less failures cannot inherit an unrelated stale value; preserve positive errors and use EIO fallback.
- `23579603c5f5cba3d53e1833f37582a3ba48abd4`: extend the same rule to checked MTU, hardware-address and IPv4-address reads. The follow-up `165c0763fdab3996ec19f711f0a87d3c5c88cd8c` scopes the MTU/HW source assertions to the ioctl branch, keeping the distinct close-failure fallback valid.
- `91efb5d746f7d85180eb890894fd946f9e432a15`: clear errno immediately before every remaining network-helper ioctl in `netutils.c` (MTU/MAC setters, VLAN, bridge operations, inventory and bridge-port teardown). Final source inspection found all 27 ioctl call sites immediately preceded by `errno = 0;`.
- `374a27c30c3e3352cea2e0761a37076682923a13` aligns the WAN VLAN static contract with the checked interface-flag probe. The production code in that commit is unchanged.
- Exact host results: Interface IRQ #47611464853 SUCCESS, WAN route #47611464816 SUCCESS and ifconfig IPv4 #47611465074 SUCCESS on `91efb5d`; MTU #47611513318 and hardware-address #47611513354 SUCCESS on checker-only descendant `165c076` (same production tree). Process lifecycle #47611464919 and NVRAM boundary #47611464752 also completed SUCCESS on `91efb5d`.
- Exact XY-C1 run #47611464945 on production source `91efb5d` remains `in_progress`: Build XY-C1 is running; TRX verification and artifact upload are pending. Do not mark L3 passed until all three steps succeed. No physical router was flashed.

## Completed source work — OpenVPN and Optware

### OpenVPN certificate and key lifecycle

- `c7c127bbf1fae3782d78a81c764c08fe4e299e70`: validate direct `openvpn-cert.sh -d` lifetimes as canonical positive decimals in the accepted 1–36500 day range before creating certificate storage or invoking crypto commands.
- `c1d8c93fbc5d456022233609acb16d25b70fe888` and `73827698fe1ec112457196ec9399c26678d9b943`: preserve reused CA/server/client/TLS keys when permission repair fails; discard only material generated by the failing invocation. New weak or uninspectable RSA keys are also removed.
- `580bbb615e7e00a7e81e0102c5f8c5dda9d5a8f5`: stage CSR and CA-certificate output in private sibling directories, validate non-empty output and destination identity, preserve existing destination mode, then publish atomically. Failed or empty OpenSSL output does not destroy an existing last-good certificate.
- `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`: repair the DH target-race implementation/test after the intermediate malformed `1dfd050` commit. A regular file appearing at an initially absent `dh1024.pem` must survive and the operation must fail closed.
- `4b118a53cb89e4caa65f74a34fbb48c7f208ef4e`: keep the CA `ca.srl` counter persistent across client-sign operations and validate it as a safe write target before OpenSSL updates it. Regression models OpenSSL `-CAcreateserial` and proves consecutive signatures advance the counter from `01` to `02`; a serial symlink is rejected without touching its victim.
- Exact OpenVPN certificate workflow #47608261749 completed SUCCESS on SHA `4b118a53cb89e4caa65f74a34fbb48c7f208ef4e`. Earlier DH/certificate workflow #47607787517 and XY-C1 workflow #47607787549 both completed SUCCESS on SHA `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`. No router was flashed.

### Optware default-hook publication

- `58d02be3b3d49263ce7a0bfaefe261254d8307d1`: fail closed if all 16 private staging-directory candidates already exist. Previously the helper could fall through and write `content` into the last directory even though exclusive `mkdir` had not created/owned it.
- `b0048f8722d0f0130e237f7878973592fac5f90b`: replace the brittle PID-name collision fixture with an injected `mkdir` wrapper that creates and records a directory at each of the 16 exclusive attempts. It asserts every sentinel is preserved, no `content` is written, publication fails, and all fixtures are removed.
- The initial collision test on `58d02be` failed because its fixture constructed the wrong literal PID suffix; that was a test-fixture defect, not a production pass. The deterministic replacement is included in `b0048f8` and has passed the later exact Storage workflow below.

## Completed source work — BusyBox atomic no-clobber rename

- Concurrent source commit `1588f8223365718889a9eb44877d21e33b379bd5` replaces the racy BusyBox `mv -n` precheck/rename sequence with Linux `renameat2(RENAME_NOREPLACE)`, preserves dangling-symlink destination detection, and fails closed rather than falling back to a racy copy path on unsupported cases. It adds a shell race regression and an LD_PRELOAD C concurrency test.
- Follow-up `335d010c6b71e187ec4a3d4e9030ec15e89b170b` adds Linux 4.4 VFS `->rename2` adapters for the firmware's writable filesystem implementations (ext2, vfat, UBIFS, YAFFS2 and JFFS2), allowing the VFS to enforce the no-replace check while parent directories are locked before invoking legacy filesystem rename callbacks.
- `f26640f1fadbb5f0a0e98eb9af9945e6778a1a83` adds `coreutils/mv.c` to the XY-C1 firmware path filter and includes the workflow file itself, ensuring future changes to this source or its trigger contract start a build.
- Exact XY-C1 run #47609124413 on source SHA `335d010c6b71e187ec4a3d4e9030ec15e89b170b` completed SUCCESS: Build XY-C1, TRX output verification and artifact upload all passed. Artifact `XY-C1-firmware-335d010c6b71e187ec4a3d4e9030ec15e89b170b` is 12,951,829 bytes and was unexpired at checkpoint. L3 is verified for that exact BusyBox/filesystem source SHA; no physical router validation was performed.

## Completed source slice — MTD destructive MEMERASE errno boundary

- Base `main` SHA: `a33656a4480600c302feec7efb7a5f06c298684d`; source and regression changes are included in THIS COMMIT.
- `mtd_io_retry_policy.h` now exposes `mtd_io_ioctl_no_retry()` for destructive operations whose completion is ambiguous after EINTR. It clears stale errno, issues exactly one call, preserves the kernel errno and uses EIO only when a failing call leaves errno unset.
- Replaced both raw `MEMERASE` call sites in `trunk/user/mtd_write/src/mtd.c`: the legacy block writer and the full-partition erase callback. `MEMUNLOCK` remains best-effort; its error can no longer contaminate the later erase result.
- New host regression covers errno-less failure after a stale EOPNOTSUPP, real ENOSPC preservation, single-call EINTR, success with stale errno and invalid arguments. The isolated local GNU89/-Werror/ASan/UBSan harness passed. Exact repository Actions are pending for THIS COMMIT.
- The MTD workflow watches the new regression on both push and pull_request and compiles it with ASan/UBSan. The XY-C1 workflow already watches the changed production C file and shared policy header.
- No firmware build, MIPS/uClibc runtime or physical-router L4 result is claimed until exact-head Actions complete.

## Active task

1. First check XY-C1 run #47625781659 and confirm its `head_sha` is exactly `06d41f08f9cc96c72ce909d558450b0234c3c3f6`. L3 requires Build XY-C1, TRX output verification and artifact upload all SUCCESS. If any step failed, inspect the first causal failure and fix it in a new atomic commit. If it is still pending, continue independent work rather than polling repeatedly.
2. Continue the P1 process-lifecycle review only against reachable current code. `PROCESS_LIFECYCLE_SEMANTIC_REVIEW.md` contains historical findings that have since been closed: current VPN stop/restart code uses an all-target identity-bound stop and explicit restore path; USB modem removal checks transport-specific process teardown and result status; firmware update checks `stop_services(0)` and critical subordinate stops; Samba WINS/restart paths explicitly gate UNKNOWN. Reconcile each older claim with current code and `scripts/check_process_lifecycle_integration.py`; do not repeat the completed broad inventory or patch unreferenced legacy helpers.
3. A specific unresolved lead is remaining PID-file signal callers not yet migrated to `process_pidfile_signal()`. Enumerate tracked callsites with the lifecycle inventory/checker, establish each is reachable, then migrate only a real target-identity gap with focused regression. Do not infer an active raw-PID risk from a historical audit paragraph.
4. Keep main-only development, complete-tree atomic commits, non-forced expected-SHA updates and exact-head Actions. Backup remains read-only. Physical-router L4 remains NOT VERIFIED.

## Verification boundary

- Exact product SHA `c6e9f563180bd925063b30dd4277134975f0a39d`: all 16 push workflows SUCCESS. DHCPv6 DUID host/source regression passed; XY-C1 #47625292787 passed Build XY-C1, TRX verification and artifact upload. L3 verified for this exact source SHA only.
- Exact product SHA `06d41f08f9cc96c72ce909d558450b0234c3c3f6`: 22/23 push workflows completed SUCCESS; one XY-C1 run #47625781659 remained IN_PROGRESS at the latest check. WAN route #47625781760 SUCCESS; LAN bridge #47625781711 SUCCESS; AI handoff docs #47625781548 SUCCESS; process lifecycle #47625781553 SUCCESS; process inventory #47625781625 SUCCESS; NVRAM transaction #47625781537 SUCCESS. XY Build was running; TRX verification and artifact upload pending. L3 NOT YET VERIFIED on this SHA.
- Current source baseline `06d41f08f9cc96c72ce909d558450b0234c3c3f6`; backup `backup/pre-plugin-overhaul-2026-11-14` SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched.
- No physical router was available for validation. L4 is NOT VERIFIED. Do not imply firmware was flashed or hardware behavior tested.

## Exact first action for the next GPT

Fetch exact-head XY-C1 run #47625781659. Verify `head_sha=06d41f08f9cc96c72ce909d558450b0234c3c3f6`, then check Build XY-C1, TRX output verification and artifact upload. Claim L3 only if all three succeed on that SHA. If it remains pending, proceed to the targeted current-source PID-file caller review under Active task; do not repeat repo bootstrap or broad lifecycle inventory. The DHCPv6 DUID L3 result applies only to `c6e9f563`; the backup remains read-only.

## Mandatory handoff checkpoint

Every session MUST perform an end-of-session handoff checkpoint. Every GPT MUST inspect live repository state and exact-head CI before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs and one complete tree, then create one atomic main commit per logical task. Update `main` through a non-forced compare-and-swap using the exact expected parent SHA. Keep changes atomic and tests attached to the exact source SHA. Do not ask the user what to do next. Do not touch the frozen backup.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions, and leave the next GPT a concrete first action, production SHA, test results and CI boundary.
