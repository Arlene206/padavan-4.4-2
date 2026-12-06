## Current repository state

- Current main parent: `0ccb81d36e2c9bafa76d89445325fd3741c053a4`; product-source change is `ae68adcf725df08ef18308fc9a492b960291e317` (fingerprint persistence after keeper close), with lifecycle fixture isolation in `0ccb81d36e2c9bafa76d89445325fd3741c053a4`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched.
- AliDDNS run #47668036518 on exact `0ccb81d`: all shell tests PASS, including the new read/write retry and close → write → start order regression. Its Python source checker failed only because an old assertion still demanded `aliddns_find_keeper_pids || return 1`; the production call now returns the exact process-discovery status with `|| return $?` and remains fail-closed. THIS COMMIT updates that stale checker expectation only.
- AI docs #47668036583 PASS and Process lifecycle inventory #47668036586 PASS on `0ccb81d`. Other exact-host runs should be inspected. XY-C1 #47667866384 is attached to product-source SHA `ae68adcf`; detector PASS, Build in progress, TRX/artifact pending at the last inspection.
- Prior exact source L3 remains only `d1d1abbdbcb2368921c83f97a8aae5dfd417c186` (#47663976954 Build/TRX/artifact PASS); no current AliDDNS L3 claim. Physical-router L4 NOT VERIFIED.
- Wireless exact SHA `eede25a60aae20a18e6605ffe145a4ad7e2aa97f`: Wireless #47666770866, AI #47666770897, HTTPD #47666770882, 802.1x #47666770936, NFQUEUE #47666770922, UDP #47666770904, select #47666770923 and workflow-size #47666770944 all PASS. XY-C1 #47666770941 host-only; firmware stages SKIPPED.
- AliyunDrive WebDAV source `a67b4cb0d1dba9899ea5fada914f25140d9b50d7`: lifecycle #47642662402 and process inventory #47642662399 PASS; main is descendant.
- Legacy PR #1 CLOSED/unmerged; all 13 paths reviewed and superseded by ancestor main import `74b66ff960457379518d13c723c44a3515e6a228`; no missing work to port.

## Active task

1. Inspect exact-head AliDDNS run for THIS COMMIT; require full shell suite and updated Python source checker to PASS.
2. Finish inspecting XY-C1 #47667866384 against the AliDDNS production SHA `ae68adcf`, requiring Build, TRX and artifact upload PASS on that same product tree before L3.
3. Continue a distinct caller-backed reliability fix while pending Actions run; keep backup immutable.

## Verification boundary

- On `0ccb81d`: all AliDDNS shell regressions PASS, including fingerprint comparison/persistence and retry after failed close; source checker FAIL solely on stale `find_keeper_pids || return 1` matcher. THIS COMMIT updates the matcher to the exact-status propagation now implemented.
- AI docs and Process inventory Actions PASS on `0ccb81d`.
- XY-C1 #47667866384 detector PASS, Build running, TRX/artifact pending on product source `ae68adcf`; no L3 result until all three target stages pass.
- AliDDNS firmware L3 still only on earlier `d1d1abb...`; physical router L4 NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main, inspect this commit's exact-head AliDDNS lifecycle/source-contract Actions, and confirm the checker passes. Inspect XY-C1 #47667866384 Build, TRX and upload. If the source checker reveals another stale predicate, correct it without changing runtime behavior; if target build fails, use the first toolchain error and repair the production source.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform a handoff checkpoint before ending.
A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

# Cross-session execution mandate

Each logical task must be one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main non-forcibly with expected-SHA compare-and-swap. Never split multi-file work into partial commits, force-push, modify the frozen backup, or create a development branch or PR.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first action, commit SHA, test result and CI status.
