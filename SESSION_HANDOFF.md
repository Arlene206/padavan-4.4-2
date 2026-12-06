## Current checkpoint — 2026-12-06 UTC

Live `main` source SHA: `2e1d51345a8b71342d99ef96a966dcf30b95a1d0`, parent `28541aa6b127fd59c9c7e5e286d57a8352167e65`.
- `2e1d513` fixes a further RFC3442 consistency defect: option 121 supersedes legacy Static Routes option 33, not only Router option 3 and Microsoft option 249. WAN/IPTV bound callbacks now validate option 121 first, suppress option 33 when option 121 is present (including an empty option-121 list), and publish only the effective option-33 route inventory. Both renewals compare the same normalized option-33 value; stale option 33 changes cannot force a rebind while option 121 remains authoritative.
- `control_dhcp_routes()` now skips option-33 and option-249 validation/installation whenever a persisted non-empty option-121 route list is authoritative. Callback persistence normalizes option-33 and option-249 to empty when option 121 is present, including present-empty option 121.
- Regression additions cover present/absent option 121, valid and malformed ignored option 33, and preserved validation when option 121 is absent. The WAN DHCP source checker, WAN callback workflow contract and HTTPD source contract were updated in the same atomic commit.
- Exact-head Actions on `2e1d513`: WAN DHCP callback #47621589916 SUCCESS; HTTPD security #47621589999 SUCCESS (including “Verify DHCP lease input and renewal reconciliation”); WAN route status #47621589788 SUCCESS; workflow-size guard #47621589765 SUCCESS; AI handoff contract #47621589824 SUCCESS; WAN IPv4 connectivity #47621589795 SUCCESS; WAN sysfs counter #47621589806 SUCCESS. Additional listed process, service and lifecycle jobs also completed SUCCESS.
- Exact-head XY-C1 #47621589933 is still running. At the latest check, Build XY-C1 was in progress; TRX verification and artifact upload were pending. Do not claim L3 until all three build/verify/upload steps succeed for this exact SHA. No physical-router L4 validation has been performed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Current repository state

- Current `main` source SHA: `2e1d51345a8b71342d99ef96a966dcf30b95a1d0`. Documentation-only follow-up commits must use this exact expected parent and update `main` only through a non-forced compare-and-swap.
- Development remains main-only. No feature branches, PRs, force pushes, or backup writes. Multi-file work uses complete blobs, one tree and one commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: last verified `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- GitHub Actions are the available test/build evidence. Do not claim local compilation, MIPS toolchain validation, firmware flash or physical device verification unless a corresponding exact-head workflow proves it.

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

1. Check exact-head XY-C1 run #47621589933 for SHA `2e1d51345a8b71342d99ef96a966dcf30b95a1d0`. Require Build XY-C1, TRX output verification and artifact upload all SUCCESS before claiming L3. If a step fails, inspect the first causal failure, fix it atomically and recheck a new exact SHA.
2. WAN DHCP callback #47621589916, HTTPD #47621589999 and WAN route #47621589788 have already passed on exact source SHA `2e1d513`. Do not repeat their audits unless a new source change affects their contracts.
3. Continue with the next concrete network reliability defect after closing the exact-head XY-C1 result. Preserve existing parser, retry and route ownership contracts; do not duplicate completed policy work.
4. Keep main-only development, one-tree/one-commit atomic writes, non-forced expected-SHA updates, and no backup writes. Physical-router L4 remains NOT VERIFIED.

## Verification boundary

- Exact SHA `2e1d51345a8b71342d99ef96a966dcf30b95a1d0`: WAN DHCP callback #47621589916 SUCCESS; HTTPD #47621589999 SUCCESS; WAN route #47621589788 SUCCESS; workflow-size guard #47621589765 SUCCESS; AI handoff contract #47621589824 SUCCESS; WAN IPv4 #47621589795 SUCCESS; WAN sysfs counter #47621589806 SUCCESS. XY-C1 #47621589933 was still building; Build XY-C1 in progress, TRX verification and upload pending. L3 remains unverified until all three pass.
- Exact SHA `fec328e54a068c6e2e7b3d2f8c5c8c9aceb58ed6`: WAN DHCP callback #47620156653 SUCCESS; WAN route operation #47620156660 SUCCESS; MiniUPnP UDP receive #47620156655 SUCCESS; AI handoff documentation #47620156641 SUCCESS.
- Exact SHA `fec328e54a068c6e2e7b3d2f8c5c8c9aceb58ed6`: XY-C1 #47620156643 completed SUCCESS as host-only validation. All host regressions/source checks and the firmware-input detector passed, but Build XY-C1, TRX output verification and artifact upload were SKIPPED because this checker-only SHA did not change firmware production inputs. Do not call this firmware L3.
- Exact production SHA `dda7d93a447c234b57a56cec4df68ccdae369386`: WAN callback #47619933230 SUCCESS; XY-C1 #47619933370 stopped at a stale checker that still required removed inline option-121 parsing. The checker was updated on the later `fec328e` SHA; a new production-source commit is required to trigger actual XY-C1 build.
- Exact SHA `7a6924255685cccfacab8f4d72e23d58b1ad7bcb`: DHCP socket errno #47619316203 SUCCESS, DHCPv6 IA publication #47619316206 SUCCESS, WAN callback #47619316320 SUCCESS and workflow-size guard #47619316215 SUCCESS. XY-C1 status from that SHA was not conclusively rechecked and is not used as current L3 evidence.
- CA production source SHA `e93f87dbd08e686983fdcbe6b56ead79ec86ed98`: XY-C1 #47617667719 passed Build, TRX verification and artifact upload. This evidence covers the CA production tree at that SHA only.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. No physical-router L4 result is claimed.

## Exact first action for the next GPT

Fetch exact-head XY-C1 run #47621589933 and check Build XY-C1, TRX output verification and artifact upload for production SHA `2e1d51345a8b71342d99ef96a966dcf30b95a1d0`. Report L3 only if all three succeed. If they fail, inspect the failing job logs and fix the first causal issue; then continue with the next concrete network source defect. WAN DHCP, HTTPD, WAN route and workflow-size jobs already passed on `2e1d513`. Backup remains read-only.

## Mandatory handoff checkpoint

Every session MUST perform an end-of-session handoff checkpoint. Every GPT MUST inspect live repository state and exact-head CI before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs and one complete tree, then create one atomic main commit per logical task. Update `main` through a non-forced compare-and-swap using the exact expected parent SHA. Keep changes atomic and tests attached to the exact source SHA. Do not ask the user what to do next. Do not touch the frozen backup.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions, and leave the next GPT a concrete first action, production SHA, test results and CI boundary.
