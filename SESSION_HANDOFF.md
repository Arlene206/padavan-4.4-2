## Current checkpoint — 2026-12-06 UTC

Live repository state at handoff:
- `main` parent for the DNS Forwarder shell-state fix: `c761f0bc1d08bfd6197771b5ebcb2aa8b44b79d9`. MTD no-retry regression #47616054721, Process inventory #47616054769, NVRAM audit #47616054713 and AI docs #47616054781 all completed SUCCESS on this exact SHA. XY-C1 #47616054848 remained in progress at Build XY-C1; TRX and artifact upload were pending at last inspection. This independent DNS change restores the caller `set -f` state after procfs enumeration and adds an executable regression; exact DNS Actions are pending.
- Network interface ioctl errno normalization: production commit `91efb5d746f7d85180eb890894fd946f9e432a15`; all 27 `netutils.c` ioctl call sites clear errno before the call. Host IRQ, WAN route, IPv4, process, NVRAM, MTU and MAC checks passed on the exact SHAs recorded above (MTU/MAC on checker-only descendant `165c0763fdab3996ec19f711f0a87d3c5c88cd8c`). XY-C1 on `91efb5d` passed Build, TRX and artifact upload; no physical router was flashed.
- HTTPD image header consumer now matches mkimage's 64-byte wire header: 23-byte product ID at offset 36, `sub_fs` at 59, `ih_ksz` at 60. C layout regression added; HTTPD tests on the later product-ID slice passed.
- Ralink board PID parser uses anchored sed extraction, preserving multi-word values and ignoring commented-out definitions. Tests cover TX1801 ("H3C TX1801 Plus"), JDCLOUD-RE-CP-02 ("RE-CP-02"), XY-C1 and a synthetic commented definition. Producer and HTTPD round-trip regressions passed on `2aaf5e898c76676671e3dc28a1d70b9ecc265c58`.
- All 56 board templates were updated from obsolete 12-symbol wording to the actual 23-byte limit; mkimage regression checks every template and CI watches the template glob. Commit `2f171f3ad91339722605d6c2d75e5ef1252d5a55`. Latest mkimage: #47614037279 completed/success SHA 2f171f3ad913; latest HTTPD security: #47614740657 completed/success SHA 2b2a02e4fc55.
- MTD metadata errno cleanup present in current source: true. Latest MTD workflow: #47614561874 completed/success SHA 5c89fb7554ba.
- Ralink mkimage invocation reviewed: `trunk/vendors/Ralink/Makefile` passes `-n "$(BOARD_PID)"`, so multi-word board IDs are one shell argument. No production fix was needed; the existing producer regression verifies extraction and multi-word field encoding.
- Latest completed XY-C1 firmware run: #47614740653 on exact SHA `2b2a02e4fc55ec949d964c685bea275f5dd3916d` SUCCESS; Build, TRX verification and artifact upload all passed. Artifact #15973296978, 12,952,098 bytes, unexpired at handoff.
- No router hardware/L4 validation has been claimed.

---

## Current repository state

- Live `main` parent for this DNS slice is `c761f0bc1d08bfd6197771b5ebcb2aa8b44b79d9`. The MTD production change and regression correction are both present, and the complete MTD host workflow #47616054721 passed on this exact SHA. Process #47616054769, NVRAM audit #47616054713 and AI docs #47616054781 also passed. XY-C1 #47616054848 was still compiling at the last check; no L3 PASS is claimed until Build, TRX and upload all pass on one SHA.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: last verified `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains read-only and has not been updated.
- Development remains main-only: no feature branches, PRs, force pushes, or backup writes. Build each logical change as all blobs + one complete tree + one commit, then update `main` with non-forced compare-and-swap against the exact parent SHA.
- The GitHub data API is the active development interface. Do not claim local tests, a local toolchain build, hardware checks, or a firmware flash. Firmware and host results below are GitHub Actions evidence, each bound to its exact `head_sha`.
- The most recent mandatory startup recovery and backup check has already been completed for this session. Do not re-audit settled history; fetch live `main` and current Actions before any next write.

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

1. Verify the DNS Forwarder lifecycle workflow for the current source/test/checker commit. Require the test-only `set -f` procfs scan to preserve the option, the full lifecycle suite and `scripts/check_dns_forwarder_launch.py` to pass on the exact head SHA.
2. Separately finish checking XY-C1 #47616054848 on exact source SHA `c761f0bc1d08bfd6197771b5ebcb2aa8b44b79d9`. Build XY-C1 was running; TRX verification and artifact upload had not started at last inspection. Do not carry this state onto a later DNS commit.
3. The DNS procfs scanner previously turned globbing back on even when the caller entered with `set -f`. The restore path now uses `set -f`; the regression invokes the actual production scan against the synthetic proc tree in a child shell and asserts that the option remains disabled. If exact CI fails, inspect the first causal step and repair atomically.
4. MTD no-retry regression #47616054721, Process inventory #47616054769, NVRAM audit #47616054713 and AI docs #47616054781 all passed on `c761f0bc1d08bfd6197771b5ebcb2aa8b44b79d9`. Preserve the frozen backup branch.
## Verification boundary

All results below are exact-head GitHub Actions results. Do not combine statuses from different SHAs into a single PASS claim.

- SHA `335d010c6b71e187ec4a3d4e9030ec15e89b170b`: USB storage hotplug regression #47609124421 completed SUCCESS. The BusyBox no-clobber and Optware collision suites run as part of this Storage workflow, including BusyBox ash startup regression coverage.
- SHA `335d010c6b71e187ec4a3d4e9030ec15e89b170b`: process inventory/lifecycle regression #47609124416 completed SUCCESS.
- SHA `335d010c6b71e187ec4a3d4e9030ec15e89b170b`: AI handoff documentation contract #47609124384 completed SUCCESS.
- SHA `335d010c6b71e187ec4a3d4e9030ec15e89b170b`: XY-C1 firmware validation #47609124413 completed SUCCESS; job #145954483356 passed Build XY-C1, Verify TRX output and artifact upload. Artifact `XY-C1-firmware-335d010c6b71e187ec4a3d4e9030ec15e89b170b` (12,951,829 bytes) was unexpired at checkpoint. L3 is verified for this exact source SHA only.
- SHA `335d010c6b71e187ec4a3d4e9030ec15e89b170b`: NVRAM transaction boundary audit #47609124392 completed SUCCESS.
- OpenVPN certificate workflow #47608261749: SUCCESS on SHA `4b118a53cb89e4caa65f74a34fbb48c7f208ef4e`. This covers shell syntax and its fake-crypto fault-injection suite, including persistent CA serial increment and symlink rejection.
- SHA `91efb5d746f7d85180eb890894fd946f9e432a15`: Interface IRQ errno preservation #47611464853, WAN route operation #47611464816, ifconfig IPv4 input #47611465074 and process lifecycle #47611464919 completed SUCCESS.
- SHA `91efb5d746f7d85180eb890894fd946f9e432a15`: NVRAM transaction boundary audit #47611464752 completed SUCCESS.
- Checker-only descendant `165c0763fdab3996ec19f711f0a87d3c5c88cd8c`: shared interface MTU #47611513318, hardware-address query #47611513354, HTTPD authentication/security #47611513332 and AI handoff documentation contract #47611513299 completed SUCCESS. These host checks run against the same production source as `91efb5d`.
- SHA `91efb5d746f7d85180eb890894fd946f9e432a15`: XY-C1 firmware validation #47611464945 completed SUCCESS; job #145961873786 passed Build, TRX verification and artifact upload. Artifact #15971808184 (12,952,278 bytes) was unexpired at checkpoint. L3 is verified for this exact network-ioctl source SHA; no physical router was flashed.
- No physical router validation has been performed. Firmware flash, runtime behavior on a device, and physical L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and inspect the DNS Forwarder lifecycle workflow triggered by this source/test/checker commit. Require the isolated `set -f` procfs scan to preserve the caller option, the complete lifecycle suite and `scripts/check_dns_forwarder_launch.py` to pass on the same exact SHA. If it fails, inspect the first causal log and repair atomically. Separately recheck whether XY-C1 #47616054848 completed Build, TRX verification and artifact upload on its exact source SHA `c761f0bc1d08bfd6197771b5ebcb2aa8b44b79d9`; it was pending at last inspection and must not be conflated with this DNS commit. No physical-router L4 validation has been performed.
`mtd_destructive_ioctl_policy.c` compile succeeds under GNU89/`-Werror`, then all remaining tests and the source checker pass. For XY-C1, require Build, TRX verification and artifact upload to succeed on the same head SHA. If any fail, inspect the first causal log and repair atomically. If pending, continue an independent unfinished source-backed roadmap task. The first attempt #47615877133 on `b8c2062be01c549e632076183d3461f9f41ce684` failed because a header-local helper was not inline; the checker also retained an outdated raw-MEMERASE assertion, both corrected in the latest main commit. No physical-router L4 validation has been performed.

## Mandatory handoff checkpoint

Every session MUST perform an end-of-session handoff checkpoint. Every GPT MUST inspect live repository state and exact-head CI before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs and one complete tree, then create one atomic main commit per logical task. Update `main` through a non-forced compare-and-swap using the exact expected parent SHA. Keep changes atomic and tests attached to the exact source SHA. Do not ask the user what to do next. Do not touch the frozen backup.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions, and leave the next GPT a concrete first action, production SHA, test results and CI boundary.
