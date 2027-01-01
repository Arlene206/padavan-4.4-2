# Cross-session execution mandate

## Current repository state

- Current main: `f69d5ffac6b36ce2f5e2fefbe12c4ae476bf1f78` introduced the five-key firewall WAN snapshot. This follow-up corrects its exact-head regression expectation and a stale workflow assertion atomically.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions are not target firmware or hardware validation.

## Active task

### Close the five-key WAN snapshot regression gap

- Commit `f69d5ffac6b36ce2f5e2fefbe12c4ae476bf1f78` moved the firewall snapshot from two fields to five, but `test_begin_and_end_failures_do_not_publish_partial_data()` retained the old assertion `read_calls == 2`. The five-key read correctly performs five gets before the close failure is returned; the test expectation was stale.
- The same commit still had an old two-field function name in the top-level Firewall Startup Stability workflow contract. This follow-up updates it to the five-field test, includes all field keys, and extends begin/end failure clearing assertions to all outputs.
- The original WAN tuple production logic itself was not the cause of the reported failure. Its C source compiled with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan before the stale assertion aborted the test process.

## Verification boundary

- Exact push Firewall Startup Stability run `#53170504802` on `f69d5ffac6b36ce2f5e2fefbe12c4ae476bf1f78`: FAIL, step “Compile and run firewall WAN IPv4 NVRAM snapshot regression”, assertion `fake.read_calls == 2 && fake.end_calls == 1` at test line 243. Earlier workflow contracts and prior firewall regression binaries passed; later steps were skipped.
- Exact push HTTPD Authentication and Security run `#53170505238`, AI handoff documentation run `#53170504730`, NVRAM transaction audit run `#53170505113`, and workflow size guard run `#53170505161` were on the exact same SHA; HTTPD/NVRAM were still in progress at last query, handoff succeeded, size guard succeeded.
- This follow-up commit requires fresh exact-head Actions. Local host test: NOT RUN outside Actions. Target firmware L3 build: NOT RUN. Hardware L4 validation: NOT RUN.

## Exact first action for the next GPT

1. Fetch live `main` and inspect the exact-SHA Firewall Startup Stability, HTTPD Authentication/Security, AI handoff and NVRAM transaction Actions. Diagnose any new failure using the failed job's complete logs.
2. After the WAN tuple slice passes, audit `wanx_ipaddr` producer/consumer semantics. It is read by firewall NAT rules as the MAN address and is already written as part of manual WAN endpoint publication; decide only after checking DHCP lease update and teardown semantics whether it belongs in the same firewall snapshot transaction.
3. Preserve the frozen backup and completed WAN/USB fixes. No branch, PR, force-push or L3/L4 claims.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
