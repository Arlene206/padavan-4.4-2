# Cross-session execution mandate

Continue development on `main`, one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. Fetch the live ref before every write and use its exact SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never write, rename, reset, merge, prune, or delete it.
- Do not create development branches or PRs. Build all changed blobs into one complete Git tree, create one commit, and advance `main` non-forcibly with compare-and-swap.
- PR #1 is closed; its valid CA trust-store change was ported to `main` at `74b66ff960457379518d13c723c44a3515e6a228`.

## Completed work carried forward

- Runtime protected-listener revocation preserves positive errno-style callback statuses; Firewall Startup Stability run `52526373202` passed 33/33 on `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565`.
- SMB fastpath refresh failure propagation was fixed at `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`.
- Samba daemon first-error capture was fixed at `35e4a2530985ed3eb6d5271563999855a7544afc`; the updated transaction checker passed run `52530630989` on `a3c6fcfe9b36ad7330a0bc4145b62587a034b55c`.
- USB deferred-start checker correction passed run `52531218832` on `eda988824a32544fd46d89caabf83b903e7eaef2`.
- Wireless startup status/errno capture and marker failure normalization were implemented in `488d0ef4122c4ee2c056a1eae9547da79ce84784` and `ac9fc6fd6ce9aaa73a31dd8325facea39869c712`. They preserve the first AP/WDS/AP-client or authenticator error through rollback and retain marker callback errno.
- No physical-router L4 validation is claimed. Earlier firmware L3 result `52527718146` applies only to source SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460`, not the later wireless changes.

## Active task

The current production slice is complete; the next defects are checker/CI-contract mismatches found on main SHA `32a1d7a6967d6680b2e83d0250a32f0b731aae39`:

- Wireless restart NVRAM marker run `52537883323` failed at the old direct-return assertion. Production now computes `result_status`, restores the saved marker errno, then returns `result_status`; the checker is updated to this contract.
- HTTPD Security run `52537883313` failed with a workflow source-inspection `ValueError` at inline Python line 88. The workflow was missing an explicit manual-dispatch event delimiter; the current checkpoint adds `workflow_dispatch` to the affected workflow triggers.
- Workflow file-size guard run `52537883270` reported the HTTPD workflow 36 bytes above the 486,400-byte cap. One standalone comment line is trimmed; no workflow step or assertion is removed.
- The process lifecycle integration checker previously searched for errno restoration after `returnresult_status`; production restores errno before returning. Its ordering assertion is corrected to match the actual control flow.
- Wireless radio state run `52537883271` was pending at the last recorded poll. Recheck it on the latest commit rather than assuming a result.

## Verification boundary

- Wireless production commit `488d0ef4122c4ee2c056a1eae9547da79ce84784`; checker and continuity follow-ups `57b36525d35cd4f2af07e72ee789395bbdfd1518`, `ac9fc6fd6ce9aaa73a31dd8325facea39869c712), and concurrent checker baseline `32a1d7a6967d6680b2e83d0250a32f0b731aae39`.
- On `488d0ef...`, AI handoff `52535529546`, wireless 802.1X boot rollback `52535529469`, and process lifecycle inventory `52535529454` passed. Other later checker gates exposed the stale contracts described above.
- The current commit's exact-SHA Actions must be checked. No local repository checkout, host test execution, MIPS toolchain run, new firmware L3 result, or physical-router L4 result is available in this connector session.

## Exact first action for the next GPT

1. Check exact-SHA Wireless radio state, Wireless restart NVRAM marker, HTTPD Security, workflow file-size guard, and Process lifecycle Actions for this commit. Read the first failing log and fix only demonstrated defects.
2. Continue the remaining `net_wifi.c` guest-isolation/reload/APCLI WAN reconciliation and lock/transaction error audit; add focused regressions for demonstrated failures.
3. Before context exhaustion, complete a safe slice, commit the complete tree, and update this handoff and `dev_log.md` with exact SHA/test/CI state.

## Mandatory handoff checkpoint

At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. The checkpoint is mandatory; a document edit is conditional.

## Required execution rules

- Every logical fix is one atomic main commit, assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Before context exhaustion, finish the current safe slice and leave the precise next action here.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push or write the frozen backup branch. Fetch live `main` immediately before every write and set `expected_sha` to that head.
- Do not claim tests, commits, CI, firmware builds, artifacts, or hardware checks that were not actually completed.
