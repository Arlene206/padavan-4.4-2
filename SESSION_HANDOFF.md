# Cross-session execution mandate

## Current repository state

- Current main at the start of this follow-up: `7e08d5100de87e411ea20d42cfda27a9c909479b`. It corrected the five-field regression count and updated Firewall Startup Stability's top-level source assertions.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions are not target firmware or hardware validation.

## Active task

### Correct the HTTPD integration contract's statement of source order

- The five-field WAN selector snapshot itself was not the cause of HTTPD's failed check.
- Exact push run `#53170505238` on commit `f69d5ffac6b36ce2f5e2fefbe12c4ae476bf1f78` failed because the workflow contract searched for the WAN-interface copy *after* the MAN-interface validation. The source intentionally copies both interface strings immediately after the coherent snapshot, then validates MAN and WAN before `ipt_raw_rules()`. The correct contract is: snapshot, MAN copy, WAN copy, MAN validation, WAN validation, rule generation.
- Commit `7e08d5100de87e411ea20d42cfda27a9c909479b` corrected the five-field regression's stale read count (2 -> 5), added full tuple clearing assertions for begin/end failures, and updated the Firewall Startup Stability top-level Python contract from the old two-field function name and two-field keys. This new commit requires fresh exact-head validation.

## Verification boundary

- Firewall Startup Stability run `#53170504802` on `f69d5ffac6b36ce2f5e2fefbe12c4ae476bf1f78` failed on the stale `read_calls == 2` assertion in the close-failure test. The follow-up at `7e08d5100de87e411ea20d42cfda27a9c909479b` fixes that and the top-level workflow assertion; exact-head Actions must verify.
- HTTPD Authentication/Security run `#53170505238` on `f69d5ffac6b36ce2f5e2fefbe12c4ae476bf1f78` failed in the firewall source contract at the reversed ordering assumption described above. This follow-up corrects the expected source order.
- The AI handoff documentation run `#53170504730` and workflow size guard `#53170505161` passed on the earlier five-field commit. NVRAM transaction audit run `#53170505113` was not yet confirmed at the prior checkpoint; check exact SHA/status on latest main.
- Local test outside Actions: NOT RUN. Target firmware L3 build: NOT RUN. Hardware L4 validation: NOT RUN.

## Exact first action for the next GPT

1. Fetch live `main`; inspect exact-head push runs for Firewall Startup Stability, HTTPD Authentication/Security, AI handoff documentation, NVRAM transaction boundary and workflow size guard. Confirm each run's `head_sha`. Diagnose any new failing job from full logs.
2. Once the tuple passes, inspect the `wanx_ipaddr` producer/consumer semantics before deciding whether this global MAN address belongs in the same firewall snapshot transaction. Confirm manual endpoint publish, DHCP renewal, and teardown/fallback behavior before changing it.
3. Preserve the frozen backup and completed WAN/USB fixes. No branch, PR, force-push or L3/L4 claims.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
