## Current checkpoint — 2026-12-06 UTC

Live repository state at this handoff:
- Current development parent `main`: `21b1e7e74a3e33e1f92235a03117fb12cdeacfe7`. AliDDNS checker fix #47618433453 completed SUCCESS on this exact SHA; shell syntax, signed API, IPv4/IPv6 discovery, DNS lifecycle, custom scripts, keeper lock, fingerprint, CA bootstrap, CA/default-script status, HMAC privacy and the complete source/package/RC contract all passed.
- The CA production installer through source commit `e93f87dbd08e686983fdcbe6b56ead79ec86ed98` has XY-C1 run #47617667719 completed SUCCESS: source input detection, Build XY-C1, TRX verification and artifact upload all passed. The five commits from that production source to current `main` change only test/checker/docs, not CA production code. No physical router L4 validation is claimed.
- Current main's MiniUPnP UDP #47618433443, NFQUEUE SSDP #47618433408, 802.1x event-loop #47618433516, MiniUPnP select FD #47618433446, AI handoff #47618433483 and HTTPD security #47618433463 completed SUCCESS on `21b1e7e74a3e33e1f92235a03117fb12cdeacfe7`.
- New source slice: DHCP socket send paths currently close descriptors before reporting bind/connect/send/write failures. Because `close(2)` can overwrite `errno`, diagnostics lose the primary failure. The next atomic commit introduces a shared errno policy, preserves/reset-checks the primary errno in both raw and kernel UDP send functions, and adds GNU89/ASan/UBSan regression plus source/workflow contract. Its exact-head CI is pending until commit.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. No target router has been flashed.

## Current repository state

- Live `main` parent for the DHCP socket send-error slice is `21b1e7e74a3e33e1f92235a03117fb12cdeacfe7`; the prior CA checker slice has exact AliDDNS L2 PASS and exact CA production XY-C1 Build/TRX/artifact PASS on its own source SHA `e93f87d`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: last verified `72f4f157a084f8184b9597ca5bf334b8080e5807`. It remains read-only and must not be moved.
- Development is main-only: no feature branches, PRs, force pushes or backup writes. Multi-file changes use blobs + a complete tree + a single commit, then a non-forced compare-and-swap against the exact parent.
- GitHub Actions are the only test/build evidence available in this session. Do not claim local compilation, MIPS toolchain success, device testing or router flash.
- Startup recovery and backup check were completed earlier in this session. Do not repeat broad history audits; refresh live main and exact-head Actions before each subsequent write.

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

1. Verify the new `DHCP socket send errno preservation` workflow on the exact commit SHA. The host test must pass under GNU89/`-Werror`/ASan/UBSan and the checker must prove both raw `sendto` and kernel `bind/connect/write` paths snapshot errno before close and restore it before logging.
2. Inspect the corresponding XY-C1 run for the exact production source SHA. Require Build XY-C1, TRX verification and artifact upload to pass on that same SHA before claiming L3; hardware L4 remains unverified.
3. The fixed defect is bounded: raw PACKET send and kernel UDP packet send previously called `close(fd)` before `bb_perror_msg()` without preserving operation errno. The code now clears errno before each failing syscall so an errno-less failure maps to EIO; close cannot replace the syscall's primary errno. The SO_BINDTODEVICE branch retains its own explicit preserve/restore path.
4. If this workflow fails, inspect the first causal test/checker assertion and repair atomically. While it is pending, continue a separate source-backed P1 gap; do not wait idly or re-audit the already-closed CA work.
5. Preserve the frozen backup and make no physical-router L4 claim.

## Verification boundary

All results below are exact-head GitHub Actions results. Do not combine statuses from different SHAs into a single PASS claim.

- SHA `21b1e7e74a3e33e1f92235a03117fb12cdeacfe7`: AliDDNS #47618433453 completed SUCCESS; all runtime regressions, including CA trust-store extraction/publication, and the final static source contract passed.
- CA production source SHA `e93f87dbd08e686983fdcbe6b56ead79ec86ed98`: XY-C1 #47617667719 completed SUCCESS; Build XY-C1, Verify TRX output and artifact upload passed in job #145981395599. The later five commits to `21b1e7e74a3e33e1f92235a03117fb12cdeacfe7` do not change CA production source. This is L3 build evidence, not physical-router L4.
- SHA `21b1e7e74a3e33e1f92235a03117fb12cdeacfe7`: MiniUPnP UDP #47618433443, MiniUPnP NFQUEUE #47618433408, 802.1x event-loop #47618433516, MiniUPnP select FD #47618433446, AI handoff #47618433483 and HTTPD security #47618433463 all completed SUCCESS.
- DHCP socket send errno workflow for the next commit: not yet triggered at this checkpoint.
- Exact AliDDNS host boundary: #47618052171 on `67c56a219da7b5ea81601379924f0ab8ff2fdbfa` failed at the final source contract only; all 12 preceding runtime/syntax steps, including both CA tests and HMAC privacy, completed SUCCESS. This commit changes only the stale staged-bundle assertion; exact-head rerun is PENDING.
- Exact HTTPD result: #47618052133 completed SUCCESS on `67c56a219da7b5ea81601379924f0ab8ff2fdbfa`. Exact Process and HTTPD results #47617783240/#47617783273 completed SUCCESS on `457a0bbec92423fbdc076e023c274656c3d43154`.
- Exact XY-C1 result for the earlier DNS source only: #47616054848 completed Build XY-C1, TRX verification and artifact upload on `c761f0bc1d08bfd6197771b5ebcb2aa8b44b79d9`; it does not validate the later CA installer.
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

Fetch live `main` and the run for the DHCP socket send errno commit. Confirm the run's `head_sha` exactly matches main, then inspect the test and source-contract steps. The regression must prove that bind/sendto/bind/connect/safe_write failures retain their own errno across close, and that an errno-less failure becomes EIO. Also inspect XY-C1 on the exact production source SHA; require Build, TRX and artifact upload on one SHA. If either workflow fails, repair the first causal defect in a new atomic commit. The CA source already has separate L3 evidence on `e93f87d`; do not claim current DHCP L3 until its XY-C1 completes.

## Mandatory handoff checkpoint

Every session MUST perform an end-of-session handoff checkpoint. Every GPT MUST inspect live repository state and exact-head CI before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs and one complete tree, then create one atomic main commit per logical task. Update `main` through a non-forced compare-and-swap using the exact expected parent SHA. Keep changes atomic and tests attached to the exact source SHA. Do not ask the user what to do next. Do not touch the frozen backup.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions, and leave the next GPT a concrete first action, production SHA, test results and CI boundary.
