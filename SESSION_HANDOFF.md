# Cross-session execution mandate

## Current repository state

- Baseline at the start of this atomic slice: `7a614ee37b52fc20dad7d73fe4314df2e497eedd`; resolve the resulting commit SHA from live `main` after this slice.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- Continue only on `main`; no feature branch, PR or force-push.
- No local target cross-toolchain or physical router is available. Host Actions do not establish target firmware or hardware validation.

## Active task

### Include the global MAN endpoint address in the firewall WAN snapshot

- Firewall startup used `wanx_ipaddr` as `man_ip` in MAN/NAT rules, but read it separately from the five-field WAN tuple. This allowed the MAN endpoint address and WAN identity/protocol selectors to come from different NVRAM generations.
- Audited `net_wan.c`: MAN DHCP uses the `wanx_` namespace and publishes its lease IP through the lease NVRAM transaction; manual endpoint setup publishes the same global endpoint address; teardown/reset clears it. It directly participates in firewall rule identity.
- This slice adds `wanx_ipaddr` as field six of the checked snapshot, consumes it from that snapshot, and extends generation-switch, missing-value, read-failure, begin/end-failure and oversized-field tests. The direct checker and Firewall Startup Stability/HTTPD source contracts are updated in the same atomic tree.
- HTTPD's previous extraction matched a forward declaration and raised `ValueError: substring not found` at Python line 1008. Its updated contract anchors on the definition followed by its opening brace.
- The mandatory `## Verification boundary` heading was restored in commit `7a614ee37b52fc20dad7d73fe4314df2e497eedd`; exact-head AI handoff documentation run `#53171477033` passed.

## Verification boundary

- Base main SHA: `7a614ee37b52fc20dad7d73fe4314df2e497eedd`.
- On `5e79cffc1d6ef13d4311fa678e03e6dd25e2a5e7`, HTTPD Authentication/Security `#53171304645` and WAN route status `#53171304659` passed; WAN DHCP callback `#53171304685` passed. XY-C1 firmware validation `#53171304716` was still in progress at the latest query.
- AI handoff documentation `#53171477033` passed on `7a614ee37b52fc20dad7d73fe4314df2e497eedd`. Other MiniUPnP and 802.1X regressions also passed on that exact SHA.
- Firewall Startup Stability and NVRAM transaction audit passed on earlier relevant exact heads; inspect whether this slice triggers new runs and confirm the exact `head_sha`.
- No local host C test was run outside Actions. Target firmware L3 build and hardware L4 validation remain NOT RUN.

## Exact first action for the next GPT

1. Fetch live `main` and inspect exact-head Actions for Firewall Startup Stability, HTTPD Security, WAN route status, XY-C1 and AI handoff documentation; include NVRAM audit and workflow-size guard if triggered. Confirm each run's `head_sha`, and diagnose any FAIL from the complete job log.
2. When this six-field slice passes, continue the next unfinished stability item in `REFACTOR_ROADMAP.md`; do not reopen the WAN/MAN tuple without a new concrete defect.
3. Preserve the frozen backup and completed WAN/USB fixes. Do not claim an unrun target build or hardware test.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live repository state and Actions before ending. Before context exhaustion, finish the current safe slice, verify its exact SHA and relevant Actions, and make the next task explicit. If all checkpoint facts and first action remain accurate, leave this file untouched and make no no-op commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve existing handoff/roadmap archives byte-for-byte; do not create routine snapshots or chase documentation-only SHAs.
