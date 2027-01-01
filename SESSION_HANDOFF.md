# Cross-session execution mandate

## Current repository state

- Checker-repair base SHA: 1841415d1e73e031276c742fd4291a57ce21f492; the successor commit containing this checkpoint is THIS COMMIT. Resolve the exact commit SHA from live main during next recovery.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 = 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve it byte-for-byte and read-only.
- Continue only on main; never create a feature branch, PR, or force-push.
- No local target cross-toolchain or physical router is available. Host Actions are not target firmware or hardware validation.

## Active task

### Keep the firewall source contracts aligned with transactional NAT loopback settings

- Production fix is committed in 1841415d1e73e031276c742fd4291a57ce21f492: ipt_nat_default_with_snapshot() now reads lan_ipaddr, lan_netmask and nf_nat_loop in one NVRAM transaction, preserving the previous no-NAT and invalid-address lazy behavior and discarding partial snapshots on read/close errors.
- Its new workflow test step compiled/executed the NAT loopback C regression and passed the Python call-site contract on that exact SHA.
- The complete Firewall Startup Stability Regression #53165310320 failed only after those new steps: a later pre-existing static assertion still looked for the removed split reads. This checker-only commit updates the expected contract and the workflow's internal path inventory. Do not revert the production fix.

## Verification boundary

- Host GCC test with a local shim: PASS for the NAT loopback policy.
- Exact-head Actions #53165310320 on 1841415d1e73e031276c742fd4291a57ce21f492: new C regression PASS; new source-integration contract PASS; full workflow FAIL at the obsolete nat_ip_read lookup in the final source-contract step. This commit retriggers it.
- XY-C1 run #53165310394 on exact SHA 1841415d1e73e031276c742fd4291a57ce21f492: in_progress / conclusion pending. Inspect the exact run before assigning L3 status; no L4 hardware status is available.
- The NAT loopback source change's final exact-head CI result is NOT VERIFIED until the retry on the current main SHA completes.

## Exact first action for the next GPT

1. Fetch live main and inspect the Firewall Startup Stability Regression push run for the checker-repair commit SHA. Confirm the NAT loopback C regression, the integration assertion, and the updated final source-contract step pass. Diagnose any new exact-head failure.
2. After that workflow passes, fix the remaining LAN-subnet consistency race: start_firewall_ex_locked() reads lan_ipaddr and lan_netmask separately before calling ip2class(). Capture both in a single NVRAM transaction, preserve the invalid-address fallback and contiguous-mask rejection, and add a focused two-generation/read-failure regression.
3. Continue the P1 firewall/NAT input-consistency audit from there. Preserve the frozen backup and the already-verified WAN/USB snapshot work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and Actions before ending. Before context exhaustion, finish the current safe implementation slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and the first action are accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses **one atomic main commit**: create all blobs, one complete Git tree and one commit, then update `main` using the expected parent SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries; never create partial per-file commits.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
