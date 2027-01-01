# Cross-session execution mandate

## Current repository state

- Atomic source-fix base: de7a87615b03ec96ba6837ca969e3666445c72d6; the successor commit containing this checkpoint is THIS COMMIT. Resolve the exact commit SHA from live main during the next recovery.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 = 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve it byte-for-byte and read-only.
- Continue only on main; never create a feature branch, PR, or force-push.
- No local target cross-toolchain or physical router is available. Host tests/Actions are not target firmware or hardware validation.

## Active task

### Keep IPv4 default NAT loopback settings generation-consistent

- In trunk/user/rc/src/firewall_ex.c, ipt_nat_default_with_snapshot() previously read lan_ipaddr, lan_netmask, and nf_nat_loop through independent NVRAM operations.
- A concurrent configuration update could mix a LAN address from one generation with a mask/loopback switch from another, creating a hairpin-SNAT network that was never configured.
- This commit adds firewall_nat_loopback_snapshot_policy.h, transaction adapters for nvram_transaction_begin/get/end, and a focused regression. The address is checked before dependent fields are read, preserving the previous no-NAT/invalid-address lazy path. Read/close failures discard the complete snapshot.
- The workflow now compiles/runs the regression under ASan/UBSan and statically verifies that the production NAT restore caller no longer performs the three split reads.
- Previous caller-backed review of init_router() and start_services_once() found no confirmed result-propagation, first-error, errno, fatal-rollback, or optional-start defect. Do not repeat that broad audit; continue with firewall/NAT configuration paths.

## Verification boundary

- Host unit test in the current container: GCC -std=gnu89 -Wall -Wextra -Werror compile and execution PASS using a temporary stub for the generic NVRAM helper API. The exact repository-header integration is covered by the new Actions step.
- ASan/UBSan execution in the current container: NOT RUN; the ASan runtime failed to initialize because it was not first in the process library list. The committed Actions step uses ASan/UBSan.
- Firewall-startup Actions on the current commit: PENDING inspection after push; next GPT must match the run's head_sha exactly and inspect the new test + static contract steps.
- Earlier XY-C1 run #53162371426 completed PASS (firmware Build, TRX validation, and artifact upload) on exact SHA 055ff8afb57a15a25eb0ab942605c6ff9ee59d1c. That ancestor predates this NAT loopback fix; it is not L3 evidence for the current commit.
- Current NAT loopback change L3 target build: NOT RUN; L4 hardware validation: NOT RUN.

## Exact first action for the next GPT

1. Fetch live main and inspect the firewall-startup-stability.yml push run for the exact NAT loopback snapshot commit SHA. Confirm the ASan/UBSan regression and Python source-integration contract both passed; inspect the first causal failure and repair on main if either failed.
2. Continue the P1 firewall/NAT input-consistency audit beyond ipt_nat_default_with_snapshot(): trace the caller and selector/configuration snapshots in start_firewall_ex_locked(), especially values used together to generate NAT/filter rules. Convert only reproducible cross-generation mixtures into source fixes with focused regression tests.
3. Preserve the verified WAN/USB startup snapshot and the frozen backup; do not reopen completed get_wan_ifname() / MAN route snapshot work absent new exact-head evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and Actions before ending. Before context exhaustion, finish the current safe implementation slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and the first action are accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses **one atomic main commit**: create all blobs, one complete Git tree and one commit, then update `main` using the expected parent SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries; never create partial per-file commits.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
