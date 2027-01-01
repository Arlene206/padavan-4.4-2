# Cross-session execution mandate

## Current repository state

- LAN-subnet snapshot base SHA: 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0; the successor commit containing this checkpoint is THIS COMMIT. Resolve the exact SHA from live main during next recovery.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 = 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve it byte-for-byte and read-only.
- Continue only on main; never create a feature branch, PR, or force-push.
- No local target cross-toolchain or physical router is available. Host Actions are not target firmware or hardware validation.

## Active task

### Capture the firewall LAN IPv4 address and netmask transactionally

- start_firewall_ex_locked() used independent checked reads for lan_ipaddr and lan_netmask, then passed the combined pair to ip2class(). A concurrent LAN reconfiguration could mix different generations.
- This commit adds firewall_lan_ipv4_snapshot_policy.h using the existing rc_wan_nvram_copy_snapshot() transaction helper and reuses the firewall NVRAM transaction adapters. Both values now publish only after one complete transaction; the address fallback and contiguous-mask rejection remain in the caller.
- Added a dedicated C regression for generation changes during the read, missing fields, each field read error, begin/end failures and oversize/truncation failure. The firewall workflow also checks the real caller and both push/PR path filters.

### Earlier transactional NAT loopback fix

- Commit 1841415d1e73e031276c742fd4291a57ce21f492 changed ipt_nat_default_with_snapshot() to read lan_ipaddr, lan_netmask and nf_nat_loop in one transaction.
- Firewall Startup Stability Regression #53165310320 on that exact commit passed the new C regression and new call-site contract, then failed on an obsolete later assertion expecting the removed individual lan_ipaddr/lan_netmask/nf_nat_loop reads.
- Commit 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0 updates that old checker and its source-path inventory. Its exact-head Actions must still be checked; the new LAN snapshot commit also retriggers the workflow.

## Verification boundary

- Current LAN snapshot host test: GCC -std=gnu89 -Wall -Wextra -Werror compile and execution PASS with a local stub for the NVRAM helper interface. Exact repository-header integration and ASan/UBSan run are pending on Actions.
- NAT loopback exact SHA 1841415d1e73e031276c742fd4291a57ce21f492: new C regression and static call-site contract PASS; workflow overall FAIL only at the stale nat_ip_read contract. Checker correction is in 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0.
- Exact-head workflow state for 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0: not yet observed at last poll. Inspect it and the current commit's firewall-startup-stability run.
- XY-C1 run #53165310394 was still in progress on ancestor source SHA 1841415d1e73e031276c742fd4291a57ce21f492 at last poll. That run cannot validate this later LAN snapshot commit. No L4 hardware result is available.

## Exact first action for the next GPT

1. Fetch live main and inspect Firewall Startup Stability Regression runs for both checker SHA 31ae1f2c5a943157b1c3a0b2d1f46bb064ecb5a0 and this LAN snapshot commit. Match each run's head_sha exactly; the corrected NAT contract, LAN IPv4 C regression, call-site assertions, and path inventory must all pass.
2. Continue P1 firewall/NAT tuple audit in start_firewall_ex_locked(): inspect WAN interface, MAN interface, WAN IP/protocol, NAT/DMZ and optional selector values for remaining cross-generation dependencies. Convert only confirmed tuples used together into transactional snapshots and add focused tests.
3. Preserve the frozen backup and the completed WAN/USB startup snapshot work. No feature branch, PR, or force push.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and Actions before ending. Before context exhaustion, finish the current safe implementation slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and the first action are accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses **one atomic main commit**: create all blobs, one complete Git tree and one commit, then update `main` using the expected parent SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries; never create partial per-file commits.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
