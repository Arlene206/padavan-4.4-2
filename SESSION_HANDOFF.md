# Cross-session developer handoff

# Cross-session execution mandate

Continue the same authorized maintainer work from live GitHub state; do not ask the user to repeat repository rules or select a task already specified here. Work and validate only on `main`. Each coherent multi-file change must land as one atomic main commit built from all blobs and one tree, then published with a non-forced expected-SHA update. Do not create development branches or PRs, and never modify the preserved backup branch.

Before context exhaustion, complete the active safe slice, inspect exact-head `push` Actions, record truthful test/build boundaries, and leave this file with one precise first action. A pending independent workflow does not stop other engineering work; a failed exact-head workflow must be triaged before its slice is called validated.

## Current repository state

- Parent main before this workflow-contract repair: `eedae047d0f5997b55fe643cd1312df865fb4bb4`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged.
- All 10/10 exact-head `push` Actions on `eedae047d0f5997b55fe643cd1312df865fb4bb4` completed PASS, including HTTPD security #53047986862 and AI handoff docs #53047986880. This confirms the escaped function delimiter is corrected and the handoff passes the documentation validator.
- The workflow-contract commit `ff376cc48d594a7f4f721ff5a26a35e28f63cfa4` still had two stale source assertions:
  - WAN route #53047877704 / job #164262817559: teardown address validator expected canonical `dhcp_lease_ipv4_is_valid(wan_addr)`, but legacy previous-address cleanup correctly uses `wan_ipv4_legacy_literal_is_usable_unicast(wan_addr)`.
  - WAN DHCP callback #53047877742 / job #164262817418: checker expected a one-line MAN host-tuple call, while the correct strict `dhcp_wan_manual_endpoint_tuple_is_valid(man_addr, man_mask)` invocation is line-wrapped across C lines.
- Those two source-contract assertions are aligned in this commit. Production C and existing C regression tests are unchanged.
- Exact-head XY-C1 validation for checker-only commits has not established firmware L3; production target remains `3d2c1e31170784338f1427dffc32b7927fce016c`. Do not treat checker/docs runs as a product build.

## Active task

1. Inspect this commit's exact-head `push` Actions for WAN route, WAN DHCP callback, AI handoff docs and HTTPD security. Confirm `head_sha`; if a workflow fails, inspect the first failing assertion/test and repair it.
2. Recheck XY-C1 against the actual production-input SHA. Build XY-C1, TRX verification and artifact upload must all PASS on that same SHA before recording firmware L3.
3. After the current CI-contract slice passes, continue the bounded LAN DHCPv4/Multi-WAN callback integration review. The current static review found sound AP-mode transaction snapshots, strict host/netmask validation, DHCP route option precedence, rollback and retry behavior; no new production defect is confirmed yet.

## Verification boundary

- Exact main parent `eedae047d0f5997b55fe643cd1312df865fb4bb4`: 10/10 exact-head push Actions PASS.
- Earlier workflow-contract parent `ff376cc48d594a7f4f721ff5a26a35e28f63cfa4`: WAN route and WAN DHCP callback failed only at the two stale Python assertions described above; their preceding C/policy regression steps passed.
- No local checkout/compiler/test, firmware build, TRX/artifact or physical-router validation was run in this session. Hardware L4 remains NOT VERIFIED.
- The handoff includes exactly one `## Exact first action for the next GPT` section.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session must inspect live main, the frozen backup, exact-head Actions and the current first action. Record only facts that changed. If the handoff remains accurate, leave it untouched and do not create a no-op commit.



## Exact first action for the next GPT

1. Fetch the live `main` ref and exact-head `push` Actions for this commit. Start with WAN route, WAN DHCP callback, AI handoff docs and HTTPD security; inspect the first failing step for any failure.
2. Check current XY-C1 workflow state and source `head_sha`. The production target is `3d2c1e31170784338f1427dffc32b7927fce016c`; require Build XY-C1, TRX verification and upload all PASS on that source SHA to establish L3.
3. Continue the LAN DHCPv4/Multi-WAN review after CI contract repairs, preserving backup `72f4f157a084f8184b9597ca5bf334b8080e5807` and using one complete Git tree/commit with expected-SHA non-forced main update for each logical slice.
