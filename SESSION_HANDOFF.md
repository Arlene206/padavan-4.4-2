# Cross-session execution mandate

## Current repository state

- NAT/DMZ snapshot base SHA: e92308b42507983e1e00344307dd43d9318aa930; this commit is the successor. Resolve its exact SHA from live main during the next recovery.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 = 72f4f157a084f8184b9597ca5bf334b8080e5807; preserve it byte-for-byte and read-only.
- Continue only on main; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host CI is not target firmware or hardware validation.

## Active task

### Keep firewall NAT enable and DMZ target in one NVRAM generation

- start_firewall_ex_locked() formerly fetched wan_nat_x and dmz_ip independently, then passed them to IPv4 NAT and filter builders. Concurrent updates could combine values from different generations.
- Added firewall_nat_dmz_snapshot_policy.h to capture the checked NAT selector and conditional DMZ target under one NVRAM transaction. Disabled/missing NAT skips the optional read; missing/oversized DMZ remains empty; backend or transaction-close errors discard the tuple.
- Added a deterministic regression for a two-generation update, disabled/missing NAT, missing/oversized DMZ, each read failure, begin/end failure and invalid arguments. Firewall Startup Stability compiles it against repository headers under GNU89, -Werror, ASan and UBSan and checks caller wiring/path inventory.
- The HTTPD LAN snapshot source contract was aligned in e92308b42507983e1e00344307dd43d9318aa930. Its HTTPD run #53166795705 was IN_PROGRESS at handoff time; AI handoff check #53166795768 passed on that exact SHA.

## Verification boundary

- Firewall Startup Stability #53166285262 passed on predecessor cd4dd51fb5ec5e2329b0cff0880fd599a9f5f87f. No firewall workflow was triggered by the later HTTPD/handoff-only e92308b42507983e1e00344307dd43d9318aa930 commit.
- HTTPD Authentication and Security #53166795705: IN_PROGRESS on exact SHA e92308b42507983e1e00344307dd43d9318aa930 at last poll.
- AI handoff documentation #53166795768: PASS on exact SHA e92308b42507983e1e00344307dd43d9318aa930.
- NAT/DMZ regression and related workflow result are PENDING until Actions for this commit complete.
- No target firmware build or hardware validation is claimed.

## Exact first action for the next GPT

1. Fetch live main and inspect Firewall Startup Stability, HTTPD Authentication and Security, and AI handoff documentation runs for this commit's exact SHA. Diagnose any failing step using the full log.
2. Continue the P1 firewall/NAT tuple audit in start_firewall_ex_locked(). Inspect WAN/MAN interface and IP/protocol inputs consumed together; capture a single transaction only if the current flow demonstrates a generation-mixing defect, with a focused test.
3. Preserve the frozen backup and completed WAN/USB startup snapshot work. No feature branch, PR, force-push or hardware claims.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
