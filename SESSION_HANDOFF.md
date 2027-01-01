# Cross-session execution mandate

## Current repository state

- Checker-fix base SHA: 62a2db97f861f0567bb7b17877b1c2d6f5e2cda0; the successor commit is THIS COMMIT. Resolve the exact SHA from live main during next recovery.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 = 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve it byte-for-byte and read-only.
- Continue only on main; no feature branch, PR, or force-push.
- No local target cross-toolchain or physical router is available. Host CI is not target firmware or hardware validation.

## Active tasks

### Align LAN and NAT snapshot checkers with their transactional implementations

- Production commit 1841415d1e73e031276c742fd4291a57ce21f492 reads lan_ipaddr, lan_netmask and nf_nat_loop in one NVRAM transaction inside ipt_nat_default_with_snapshot().
- Checker repair 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0 updated the firewall startup workflow's stale split-read assertions. Its Firewall Startup Stability Regression #53165632629 completed PASS exact-head.
- Production commit 62a2db97f861f0567bb7b17877b1c2d6f5e2cda0 reads lan_ipaddr and lan_netmask in one transaction before deriving the LAN subnet in start_firewall_ex_locked().
- Exact Firewall Startup Stability run #53165808096 on 62a2db97f861f0567bb7b17877b1c2d6f5e2cda0 failed at step 6 before tests: scripts/check_firewall_ip_nvram_status.py line 81 still expected independent lan_ipaddr/lan_netmask checked string-copy calls. This commit updates the checker to require the transactional policy call, status gate, transaction fields, regression tests and pre-side-effect ordering.
- Exact HTTPD run #53165632591 on checker base 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0 failed at stale NAT helper call-count / inline-validation assertions. The validation moved into firewall_nat_loopback_snapshot_policy.h as a callback. This commit updates that contract.
- No production source changes are part of this checker commit.

## Verification boundary

- NAT loopback host regression: local GCC gnu89/Wall/Wextra/Werror compile and run PASS using a local generic NVRAM helper shim; actual repository-header + ASan/UBSan passed on exact SHA 1841415d1e73e031276c742fd4291a57ce21f492 before later checker-only failure.
- LAN IPv4 snapshot host regression: local GCC gnu89/Wall/Wextra/Werror compile and run PASS using a local generic helper shim. Exact-head CI on SHA 62a2db97f861f0567bb7b17877b1c2d6f5e2cda0 failed before this C step due stale checker; it must run on the next commit.
- Checker repair 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0: firewall startup workflow PASS. HTTPD auth/security job failed on stale NAT helper assumptions, diagnosed at Python line 982 (direct address-call count >= 9); line 983 also expected an obsolete inline validation call.
- Current checker update has not yet been run by Actions. Exact-head status pending.
- XY-C1 #53165310394 remained in progress on ancestor SHA 1841415d1e73e031276c742fd4291a57ce21f492 at last check; it does not validate the LAN snapshot commit. No L3/L4 result for 62a2db9.

## Exact first action for the next GPT

1. Check live main and inspect Firewall Startup Stability Regression plus HTTPD Authentication and Security for this checker-fix commit. Firewall workflow must pass check_firewall_ip_nvram_status.py, run NAT and LAN IPv4 snapshot ASan/UBSan tests, and pass updated Python contracts. HTTPD must pass the transactional NAT callback contract.
2. After the checkers are green, continue P1 input-consistency review within start_firewall_ex_locked(): assess WAN/MAN interface names, WAN IP/protocol, NAT/DMZ and dependent selectors for tuples consumed together. Avoid revisiting completed boot-policy and LAN/NAT snapshot work without new evidence.
3. Preserve frozen backup and verified WAN/USB work. No feature branch, PR, force push, or hardware claims.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and Actions before ending. Before context exhaustion, finish the current safe implementation slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and the first action are accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses **one atomic main commit**: create all blobs, one complete Git tree and one commit, then update `main` using the expected parent SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries; never create partial per-file commits.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
