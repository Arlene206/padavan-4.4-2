## Current checkpoint — 2026-12-06 UTC

This is the authoritative current state and supersedes older active-task/status notes below.

- Current `main`: `5c89fb7554ba7438b245745e642ef5844f098407`.

- Network errno source work: `91efb5d746f7d85180eb890894fd946f9e432a15`; host IRQ, WAN route, IPv4, process lifecycle and NVRAM tests passed on that SHA. MTU/MAC checks passed on checker-only descendant `165c0763fdab3996ec19f711f0a87d3c5c88cd8c`.
- HTTPD image header now matches mkimage's 64-byte wire format, with the 23-byte product ID at offset 36 and `sub_fs`/`ih_ksz` at offsets 59/60. Header C tests were added.
- Multi-word board identity parsing is fixed by the anchored sed `BOARD_PID` extraction; tests cover TX1801, JDCLOUD and XY-C1, reject commented-out definitions and verify exact producer/HTTPD round-trip. Source/test commit: `2aaf5e898c76676671e3dc28a1d70b9ecc265c58`.
- Template text for all 56 board config templates has been updated to the 23-byte limit; the mkimage regression asserts no stale 12-symbol guidance remains and workflow paths include template changes. Template/docs commit: `2f171f3ad91339722605d6c2d75e5ef1252d5a55` (mkimage run #47614037279 completed/success (2f171f3ad913); HTTPD run #47614037216 completed/success (2f171f3ad913)).
- XY-C1 firmware validation: #47614037256 in_progress (2f171f3ad913); job details: [{"id":145969976289,"status":"in_progress","conclusion":null,"current":"Build XY-C1","completed":["Verify Ralink IAPP daemon firewall lifecycle:success","Compile and run WAN link NVRAM mirror retry regression:success","Compile and run Internet status NVRAM retry regression:success","Test XY-C1 firmware input detector:success","Verify atomic musl sys/queue.h installation:success","Detect firmware production input changes:success"]}].
- Parallel SSHD/process lifecycle validation: #47614561865 in_progress (5c89fb7554ba); job details: [{"id":145971642003,"status":"in_progress","conclusion":null,"current":"Inventory all tracked process lifecycle consumers","completed":["Set up job:success","Run actions/checkout@v4:success"]}].
- MTD errno cleanup commit: `5c89fb7554ba7438b245745e642ef5844f098407`; exact workflow: #47614561874 completed/success (5c89fb7554ba); jobs: [{"id":145971641963,"status":"completed","conclusion":"success","completed":["Set up job:success","Run actions/checkout@v4:success","Compile and run GNU89 errno policy regression:success","Verify MEMGETINFO clears and restores errno around close:success","Post Run actions/checkout@v4:success","Complete job:success"]}].
- Most recent main commits: 5c89fb7554ba fix(mtd): preserve metadata ioctl errno across close; acfd091c446f test(sshd): align final postcondition ordering contract; 2f171f3ad913 docs(config): align board templates with 23-byte product IDs; e6ef0e18d5a8 test(sshd): align firewall contract with fail-closed snapshot; 8113d6c9a762 fix(sshd): stop listeners after failed final postcondition; 2aaf5e898c76 fix(mkimage): ignore commented board product IDs; 4ed50ab59173 test(mkimage): use NUL padding in multi-word ID fixture; 52044faecff3 test(firmware): round-trip multi-word board product IDs; e2bdff434f73 test(httpd): fix board ID checker regex escaping; c899a342f0cd test(httpd): accept sed-based board product ID extraction.
- No physical router was flashed; do not claim hardware/L4 validation.

---


# Session handoff — 2026-12-06 UTC

## Current repository state

- Live `main` checkpoint: `165c0763fdab3996ec19f711f0a87d3c5c88cd8c`. Latest production-source commit is `91efb5d746f7d85180eb890894fd946f9e432a15`; `165c0763` changes only source-contract scripts and development logs, so the production tree is unchanged after `91efb5d`.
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

## Active task

1. Inspect XY-C1 run #47614037256 on SHA `2f171f3ad91339722605d6c2d75e5ef1252d5a55`; if pending, continue an independent task instead of waiting; if failed, inspect the first causal log and repair.
2. Inspect process/SSHD run #47614561865 on `5c89fb7554ba7438b245745e642ef5844f098407`; resolve any failure before extending the same slice.
3. The MTD ioctl errno cleanup at `5c89fb7554ba7438b245745e642ef5844f098407` passed its workflow; continue to a separate source-backed defect.
4. Continue distinct source-backed fixes; preserve complete-tree atomic commits and non-forced expected-SHA main updates. Update this handoff with the exact resulting SHA, test/CI status, and first next task before the next context handoff.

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
- SHA `91efb5d746f7d85180eb890894fd946f9e432a15`: XY-C1 firmware validation #47611464945 remains `in_progress`; job #145961873786 has Build XY-C1 in progress, with TRX verification and artifact upload pending. L3 for the network errno changes is NOT VERIFIED yet.
- No physical router validation has been performed. Firmware flash, runtime behavior on a device, and physical L4 remain NOT VERIFIED.

## Exact first action for the next GPT

Fetch live `main` and inspect exact XY-C1 run #47611464945 / job #145961873786 for production source SHA `91efb5d746f7d85180eb890894fd946f9e432a15`. At checkpoint, Build XY-C1 was in progress while TRX verification and artifact upload were pending. Mark L3 passed only if Build, TRX verification and artifact upload all succeed on that exact SHA. If it fails, fix the first causal issue with a regression and an atomic commit; if it remains pending, continue a distinct unfinished source-backed roadmap task instead of waiting. The process-inventory and NVRAM audits already passed on the same source SHA. Remember that `165c0763` is checker/docs-only and does not change the production source tree.

## Mandatory handoff checkpoint

Every session MUST perform an end-of-session handoff checkpoint. Every GPT MUST inspect live repository state and exact-head CI before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs and one complete tree, then create one atomic main commit per logical task. Update `main` through a non-forced compare-and-swap using the exact expected parent SHA. Keep changes atomic and tests attached to the exact source SHA. Do not ask the user what to do next. Do not touch the frozen backup.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions, and leave the next GPT a concrete first action, production SHA, test results and CI boundary.
