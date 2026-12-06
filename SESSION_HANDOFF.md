## Current checkpoint — 2026-12-06 UTC

`3b2f50700387f905dc09b26b900e26c46a2ebd73` introduced the SCUT/MentoHUST status fix. Its HTTPD Security run compiled and passed the tri-state C regression, then failed only because the inline path-filter checker used escaped-newline delimiters. Follow-up `c18369a` corrects those delimiters; the next exact-head HTTPD run must confirm the checker passes. The completed Shadowsocks slice adds tri-state aggregate status and neutral UNKNOWN labels for the Shadowsocks, dns2tcp and dnsproxy rows. SmartDNS status now preserves UNKNOWN in its hook and Advanced_smartdns.asp renderer. The Adbyby hook and Advanced_adbyby.asp renderer have also been migrated to the same tri-state/neutral-label contract.

- `c6e9f563` fixes DHCPv6 DUID hardware-address inventory handling: each `SIOCGIFHWADDR` probe clears errno; expected interface churn/unsupported-device errors are ignored, while the first hard error (or EIO when errno is absent) is preserved if no usable interface is found. GNU89/`-Werror`/ASan/UBSan regression passed. All 16 push workflows on this exact SHA completed SUCCESS; XY-C1 #47625292787 passed Build, TRX verification and artifact upload. L3 is verified for this SHA.
- `06d41f08` fixes single-MAC router startup readiness by merging WAN CPU VLAN `IFNAME_MAC.2` creation failure into the independent `switch_wan_status` PID-1 gate. Local GNU89/`-Werror`/ASan/UBSan regression passed. WAN route #47625781760 and LAN bridge #47625781711 passed. XY-C1 #47625781659 was in progress at last check; require Build, TRX and artifact success before claiming L3.
- Current HTTPD slice: SCUT and MentoHUST status hooks expose RUNNING=1 / ABSENT=0 / UNKNOWN=-1 instead of the legacy Boolean `pids()` mapping. Both WebUI pages render UNKNOWN neutrally rather than green Running. GNU89 host test and integration source check are wired to HTTPD Security; exact-head Actions pending.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. No physical-router L4 validation has been performed.

## Current repository state

- Latest source-bearing commit at recovery: `3b2f50700387f905dc09b26b900e26c46a2ebd73`; current follow-up is limited to the HTTPD Security path-filter checker and handoff. Fetch live `main` on the next takeover.
- Development remains main-only. No feature branches, PRs, force pushes or backup writes. Multi-file work uses complete blobs, one tree and one commit, then a non-forced expected-SHA compare-and-swap.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- GitHub Actions are the available full-repository test/build evidence. Do not claim local MIPS/uClibc builds, firmware flash or physical-device validation unless directly verified.

## Completed source slice — Preserve hard DHCPv6 hardware-address probe failures

- Commit `c6e9f563180bd925063b30dd4277134975f0a39d` clears errno before each `SIOCGIFHWADDR` probe, ignores expected `ENODEV`/`ENXIO`/`EOPNOTSUPP`/`ENOTTY`, and preserves the first hard failure if no usable link-layer address is found.
- Added GNU89 host regression, source contract and focused DHCPv6/XY-C1 triggers. All 16 exact-SHA push workflows passed; XY-C1 Build, TRX and artifact upload passed. L3 verified for this SHA.

## Completed source slice — Gate single-MAC WAN on CPU VLAN2 setup

- Commit `06d41f08f9cc96c72ce909d558450b0234c3c3f6` merges router-mode single-MAC `create_vlan_iface(IFNAME_MAC, 2, ...)` into `switch_wan_status`, so PID 1 cannot start WAN after CPU VLAN2 creation failure. Earlier switch/PHY errors remain authoritative; AP and non-single-MAC paths are unchanged.
- Local GNU89/`-Werror`/ASan/UBSan regression passed. WAN route #47625781760 and LAN bridge #47625781711 passed; XY-C1 #47625781659 was not yet L3-complete at last check.

## Completed source slice — Keep process inventory UNKNOWN visible in HTTPD

- The fail-closed legacy `pids()` Boolean adapter maps UNKNOWN to true. SCUT and MentoHUST status hooks therefore reported failed `/proc` inventory as a confirmed running daemon, and the pages styled every nonzero status green.
- Hooks now use `pids_presence()` with explicit RUNNING=1 / ABSENT=0 / UNKNOWN=-1. Both WebUI pages use a neutral label for UNKNOWN; only confirmed RUNNING is green.
- Added GNU89/`-Werror` host coverage and an integration source/UI/path-filter check. Exact-head Actions pending.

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

1. Check all Actions on the exact live `main` commit containing the SCUT/MentoHUST status correction. HTTPD Security must pass the new GNU89 tri-state regression and source/UI checker. Do not claim firmware validation unless an exact-SHA XY-C1 build is triggered and its Build, TRX and artifact steps all pass.
2. Recheck XY-C1 #47625781659 for source SHA `06d41f08f9cc96c72ce909d558450b0234c3c3f6`; do not repeatedly poll while pending.
3. The Shadowsocks slice uses `pids_presence()` for the six alternative proxy processes plus `ss-local`; aggregate precedence is RUNNING if any candidate is confirmed active, ABSENT only when all are confirmed absent, otherwise UNKNOWN. The Shadowsocks, dns2tcp and dnsproxy rows style UNKNOWN neutrally. SmartDNS and Adbyby now follow the tri-state contract in their actual frontend status pages. Adbyby's hook uses `pids_presence()` and its page shows UNKNOWN neutrally. Next, inspect one more optional-daemon hook together with its real consumer; do not bulk-convert unrendered hooks.
4. Reconcile any remaining process-lifecycle findings only against reachable current code. Older findings for VPN, USB modem, firmware stop, Samba and crond have since been closed; do not patch unreferenced legacy helpers.
5. Maintain main-only, complete-tree atomic commits, non-forced expected-SHA updates and read-only backup. Physical-router L4 remains NOT VERIFIED.

## Verification boundary

- Exact SHA `c6e9f563180bd925063b30dd4277134975f0a39d`: 16/16 push workflows SUCCESS; DHCPv6 DUID host/source regression passed; XY-C1 Build, TRX verification and artifact upload passed. L3 verified for this exact SHA only.
- Exact SHA `06d41f08f9cc96c72ce909d558450b0234c3c3f6`: 22/23 push workflows completed SUCCESS at last check; WAN route #47625781760 and LAN bridge #47625781711 passed. XY-C1 #47625781659 had not yet completed Build/TRX/artifact.
- Current HTTPD SCUT/MentoHUST tri-state update has GNU89/`-Werror` host coverage and inline C/UI/path-filter checks wired to HTTPD Security. Exact-head CI pending at commit creation.
- Backup branch SHA `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched. No physical router was available; L4 is NOT VERIFIED.

## Exact first action for the next GPT

Fetch the live `main` head and its exact-SHA Actions. Confirm HTTPD Security passes after the newline parser correction (the C tri-state test already passed on `3b2f507`). XY-C1 #47627218867 for `3b2f507` was still building at takeover; check its Build/TRX/artifact steps once, without repeated polling. Then migrate the Shadowsocks status/tunnel hook and its actual page renderer, preserving Boolean runtime gates. Backup remains read-only.

## Mandatory handoff checkpoint

Every session MUST perform an end-of-session handoff checkpoint. Every GPT MUST inspect live repository state and exact-head CI before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs and one complete tree, then create one atomic main commit per logical task. Update `main` through a non-forced compare-and-swap using the exact expected parent SHA. Keep changes atomic and tests attached to the exact source SHA. Do not ask the user what to do next. Do not touch the frozen backup.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions, and leave the next GPT a concrete first action, production SHA, test results and CI boundary.
