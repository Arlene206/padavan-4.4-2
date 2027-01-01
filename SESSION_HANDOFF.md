# Cross-session execution mandate

## Current repository state

- WAN IPv4 snapshot base SHA: d1b928d405d46485005aa15acf386e5238136d3e; successor commit is THIS COMMIT. Resolve the new exact main SHA during next recovery.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions are not target firmware or hardware validation.

## Active task

### Keep WAN IPv4 address and protocol in one NVRAM generation

- `start_firewall_ex_locked()` previously read `wan0_ipaddr` through `get_wan_unit_value_copy_status()` and later read `wan0_proto` separately through `get_wan_unit_proto_checked_status()`. A concurrent WAN mode change could pair an address with a different protocol generation.
- This commit introduces `firewall_wan_ipv4_snapshot_policy.h`, which reads both generated keys in one checked transaction. The caller continues using the existing protocol parser and status mapper after the snapshot succeeds.
- A focused C regression covers generation changes, unit-key formatting, missing fields, read/begin/end failures, truncation and invalid arguments. Firewall Startup Stability, the direct Python checker and HTTPD source contract assert the transactional call.

## Verification boundary

- Prior exact-main Firewall Startup Stability #53167373836 on `d1b928d405d46485005aa15acf386e5238136d3e`: PASS.
- Prior exact-head AI handoff docs #53167373761 and HTTPD Authentication/Security #53167373786: PASS.
- New WAN IPv4 snapshot C regression: FAILED on exact SHA `ba9c8bb8c6116efe73844b42a840abd64fb96da3`, run #53168354110. The oversized fixture `203.0.113.12345` was actually 15 bytes and fit the 16-byte destination including NUL; this commit corrects it to a 16-byte string, which must be rejected. All earlier workflow steps, including the IPv4 C compile, passed.
- Target firmware L3 build: NOT RUN. Hardware L4 validation: NOT RUN.

## Exact first action for the next GPT

1. Fetch live `main` and inspect Firewall Startup Stability, HTTPD Authentication/Security and AI handoff documentation Actions for this test-fixture correction. Match each `head_sha` exactly and confirm the corrected oversized-address test passes before additional production changes.
2. If those checks pass, continue the P1 firewall WAN consistency review into the PPPoE-MAN selector and WAN interface/protocol generation, checking whether values that jointly choose manual-interface rules are still independently read; patch only a confirmed mixed-generation case.
3. Preserve the frozen backup and completed WAN/USB fixes; no branch, PR, force-push or L3/L4 claims.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
