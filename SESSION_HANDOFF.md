## Current checkpoint — 2026-12-06 UTC

Live repository state at this handoff:
- Parent `main` was `67c56a219da7b5ea81601379924f0ab8ff2fdbfa`. The CA trust-store installer now extracts into a bounded private sibling stage, validates the staged bundle and every top-level CApath file/hash link, preflights destinations, then atomically publishes regular files before relative hash links. Existing live CA directory ownership/mode is preserved.
- The exact AliDDNS push #47618052171 on `67c56a219da7b5ea81601379924f0ab8ff2fdbfa` failed only at the final Python source contract. Shell syntax, API transport, IPv4/IPv6, DNS lookup, custom-script lifecycle, lock, fingerprint, CA bootstrap, CA/default-script status and HMAC privacy regressions all passed. The remaining stale assertion checked the live bundle variable where the production staged-bundle gate uses `$copyscripts_ca_stage_bundle`; this commit aligns the checker.
- The previous AliDDNS run #47617783264 on `457a0bbec92423fbdc076e023c274656c3d43154` also failed only at the source contract. Checker-only commits `d7653a3acc036a2ccae2917a05305df02afaff94` and `67c56a219da7b5ea81601379924f0ab8ff2fdbfa` corrected the direct-extraction and assertion-grouping checks but left the staged-bundle variable stale.
- HTTPD Authentication and Security #47618052133 completed SUCCESS on `67c56a2`. Process inventory #47617783240 and HTTPD #47617783273 completed SUCCESS on `457a0bb`.
- The DNS Forwarder caller-`set -f` restoration is present from `c761f0bc1d08bfd6197771b5ebcb2aa8b44b79d9`; XY-C1 #47616054848 completed Build, TRX verification and artifact upload on that exact older SHA. Do not transfer that firmware result to the later CA changes.
- No target MIPS/uClibc build, router flash or physical-router L4 result is claimed for the current CA installer. Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Current repository state

- The source/test baseline for the isolated CA installer is in main history through `457a0bbec92423fbdc076e023c274656c3d43154`; checker-only descendants are `d7653a3acc036a2ccae2917a05305df02afaff94` and `67c56a219da7b5ea81601379924f0ab8ff2fdbfa`. This commit corrects the final staged-bundle source assertion.
- Remote development refs remain main-only plus the frozen `backup/pre-plugin-overhaul-2026-11-14`; do not create feature branches or PRs. The backup SHA last verified is `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Use complete blobs + one tree + one commit for multi-file logical edits; move main only with a non-forced compare-and-swap against the exact parent SHA. Never force-push or touch the backup.
- The GitHub data API is the active development interface. Do not claim local tests, a local toolchain build, hardware checks or a firmware flash. Every Actions result must be tied to its exact head SHA.
- The previous mandatory startup recovery is complete for this session. Do not repeat settled history; refresh live main and exact-head Actions before each write.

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

1. Verify the staged CA bundle checker correction in this commit on its exact main push SHA. The prior run #47618052171 failed only in `scripts/check_aliddns_api_transport.py` after every host regression passed; the corrected contract must pin both live-bundle symlink refusal and staged-bundle regular/nonempty/readable validation.
2. Inspect the entire AliDDNS workflow log. PASS requires shell syntax, signed API byte equivalence/privacy, public IPv4, IPv6, DNS lifecycle, custom script, keeper/lock, configuration fingerprint, CA bootstrap, CA status aggregation, HMAC helper and the full semantic source/package/RC contract. On FAIL, fix the first causal assertion or test without weakening neighboring checks; PENDING must not block independent work.
3. After exact L2 closure, rotate to an unfinished P1 network reliability item. Start with the LAN DHCP / WAN DHCP status rows in `REFACTOR_ROADMAP.md`; read the exact current production caller and regression before changing anything. Do not rework the already-covered DHCPv6 IA timer, delegated-prefix retry or DUID tests without a newly demonstrated defect.
4. Preserve the frozen backup. Do not infer L3 from host tests or reuse the earlier XY-C1 success on `c761f0b` for the newer CA installer; no physical-router L4 validation has been performed.

## Verification boundary

All results below are exact-head GitHub Actions results. Do not combine statuses from different SHAs into a single PASS claim.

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

Fetch live `main` and the AliDDNS push run for this checkpoint's checker-fix SHA. Confirm the exact SHA matches the branch head, then inspect the full job log: the staged CA bundle variable assertion must pass after all shell, API, IPv4/IPv6, DNS, lock, CA, HMAC and RC checks. The preceding run #47618052171 on `67c56a2` failed only because the checker still expected the live `$copyscripts_ca_bundle` at the staged-file gate; this commit corrects it to `$copyscripts_ca_stage_bundle`. If the rerun fails, fix the first causal item atomically; if pending, move to a separate LAN DHCP / WAN DHCP source-backed P1 gap. The previous XY-C1 success #47616054848 belongs only to `c761f0b`; current CA firmware L3 and physical-router L4 are NOT VERIFIED.

## Mandatory handoff checkpoint

Every session MUST perform an end-of-session handoff checkpoint. Every GPT MUST inspect live repository state and exact-head CI before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs and one complete tree, then create one atomic main commit per logical task. Update `main` through a non-forced compare-and-swap using the exact expected parent SHA. Keep changes atomic and tests attached to the exact source SHA. Do not ask the user what to do next. Do not touch the frozen backup.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions, and leave the next GPT a concrete first action, production SHA, test results and CI boundary.
