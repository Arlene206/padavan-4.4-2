# Cross-session execution mandate

## Current repository state

- Main baseline for this atomic source slice: `8dc43279a88ecfe4a9ccc3a23cea91136dce1e47`. Resolve the resulting commit SHA from the live `main` ref; code, tests, CI contracts and this handoff update are in one commit.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions are not target firmware or hardware validation.

## Active task

### Snapshot every selector used by IPv4 firewall WAN/MAN rule selection

- The preceding slice paired `wan0_ipaddr` and `wan0_proto`, but `start_firewall_ex_locked()` still independently read `wan0_ifname`, `wan0_ifname_t`, and `wan0_pppoe_man`. Those values jointly select PPPoE MAN rules and could belong to a different NVRAM generation.
- This commit extends `firewall_wan_ipv4_snapshot_policy.h` to copy all five keys in one checked transaction. The raw PPPoE-MAN selector remains text until the PPPoE manual-interface branch is actually used, preserving legacy conditional parsing/default behavior.
- The caller validates MAN and transport interface strings from that tuple, retains the legacy `get_wan_ifname()` fallback for an empty transport identity, and parses PPPoE-MAN through the existing checked status mapper.
- The generation-switch regression verifies all five values remain from the held generation and covers each read failure, begin/end failures, missing values, all field bounds and malformed PPPoE-MAN text. Firewall Startup Stability, its direct Python checker and HTTPD source contract assert no split reads remain.

## Verification boundary

- Baseline SHA `8dc43279a88ecfe4a9ccc3a23cea91136dce1e47` had exact `push` Actions PASS: Firewall Startup Stability #53168622578; HTTPD Authentication/Security #53168622566; AI handoff documentation #53168622584; NVRAM transaction boundary audit #53168622581. XY-C1 workflow #53168622588 completed successfully; this is not a target-build claim.
- The five-field change in current `main` requires fresh exact-head `push` Actions validation. Verify `head_sha` for each relevant run.
- Local host compile/test: NOT RUN. Target firmware L3 build: NOT RUN. Hardware L4 validation: NOT RUN.

## Exact first action for the next GPT

1. Fetch live `main`, record its exact SHA, then inspect Firewall Startup Stability, HTTPD Authentication/Security and AI handoff documentation Actions for that exact SHA. Diagnose and repair any relevant failure before declaring the slice validated.
2. On PASS, inspect whether `wanx_ipaddr` is another independently sampled input participating in MAN firewall rule identity; confirm its producer/consumer semantics before extending the tuple. Patch only a demonstrated mixed-generation decision, then resume the highest-priority unfinished stability item in `REFACTOR_ROADMAP.md`.
3. Preserve the frozen backup and completed WAN/USB fixes. No branch, PR, force-push or L3/L4 claims.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
