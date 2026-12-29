# Cross-session execution mandate

Continue development on main, one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The backup branch is archival and immutable.

## Current repository state

- Repository: Arlene206/padavan-4.4-2.
- Development branch: main only. Product source/test baseline: 35e4a2530985ed3eb6d5271563999855a7544afc. Main currently also contains checker/continuity-only descendants; fetch the live ref before every write and use its exact SHA as expected_sha.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807. Never write, rename, reset, merge, prune, or delete it.
- Do not create development branches or PRs. Build all changed blobs into one complete Git tree, create one commit, and advance main non-forcibly with compare-and-swap.
- PR #1 is closed; its valid CA trust-store change was ported to main at 74b66ff960457379518d13c723c44a3515e6a228. No PR action remains.

## Completed this session

### Runtime protected-listener revocation errno

Runtime listener stop failures preserve positive errno-style callback statuses. Exact Firewall Startup Stability run 52526373202 passed 33/33 on ac6dd04d08c30c0ad4ee546791d39fdcd4a14565; AI handoff, Process lifecycle/inventory and NVRAM runs 52526373224, 52526373419, 52526373170 and 52526373220 also passed on that source.

### SMB fastpath status propagation

Commit 3aa74558728c5bc8ed5ee61e84e80fd19aba5460 changes restart_all_sysctl() to use config_smb_fastpath_status(), merge failure with the first startup status, and prevent PID 1 from acknowledging an incomplete sysctl refresh. The notification-pending regression and WAN DHCP source contract are included.

### Samba daemon first-error preservation

Commit 35e4a2530985ed3eb6d5271563999855a7544afc captures nmbd and smbd transition errno immediately, captures post-transition SMB fastpath failure before diagnostics, and preserves the first error through the out/cleanup path. It includes a GNU89/Werror policy regression and source-order assertions.

### Samba transaction checker

Commit a3c6fcfe9b36ad7330a0bc4145b62587a034b55c separates start_wins()'s one-time errno snapshot contract from run_samba()'s per-operation first-error capture and conditional fallback. Exact Samba share stability run 52530630989 passed on that SHA, including the durability checker.

## Active task

The USB deferred-start checker now handles the actual multiline `rc_first_service_start_status()` call and scopes its lock assertion to the unlock after integrated startup. The Samba transaction checker now keeps separate contracts for `start_wins()`'s errno snapshot and `run_samba()`'s immediate first-error captures. Both fixes have been committed; their exact-head runs are recorded below.

Next source audit: inspect `net_wifi.c` wireless restart/reload and rollback paths for any remaining status/errno loss or lock-release error propagation gap. Do not change production code without a concrete failure path and a focused regression. Preserve the established DBDC/APCLI rollback and WAN reconciliation behavior.

## Verification boundary

- Exact main SHA: `eda988824a32544fd46d89caabf83b903e7eaef2`.
- Exact-head Actions:
- MiniUPnP SSDP M-SEARCH header bounds regression `52531218958`: PASS (head `undefined`).
- AI handoff documentation contract `52531218725`: PASS (head `undefined`).
- GitHub Actions Workflow File Size Guard `52531218934`: PASS (head `undefined`).
- 802.1x event-loop, descriptor and RADIUS safety `52531218817`: PASS (head `undefined`).
- MiniUPnP select descriptor bounds regression `52531218824`: PASS (head `undefined`).
- MiniUPnP network and lease text input safety `52531218816`: PASS (head `undefined`).
- MiniUPnP UDP datagram receive framing regression `52531218743`: PASS (head `undefined`).
- MiniUPnP options parser whitespace and pointer safety `52531218877`: PASS (head `undefined`).
- MiniUPnP NFQUEUE SSDP packet framing regression `52531218836`: PASS (head `undefined`).
- Validate storage hotplug workflow syntax `52531218753`: PASS (head `undefined`).
- HTTPD Authentication and Security Regression `52531219011`: PASS (head `undefined`).
- USB storage hotplug stability regression `52531218832`: PASS (head `undefined`).
- Exact-head completed failures: 0; pending/in-progress: 0.
- USB deferred-start checker fix and Samba transaction errno checker fix are present on main. The product SHA `3aa74558728c5bc8ed5ee61e84e80fd19aba5460` previously passed WAN DHCP callback, Firewall Startup, AI handoff, Process lifecycle and Process inventory checks; its XY-C1 run `52527718146` completed firmware build, TRX verification and artifact upload (L3). No physical-router L4 test is claimed.
- No local firmware checkout/toolchain or physical-router test was available in this session.

## Exact first action for the next GPT

1. Continue the bounded wireless restart/reload audit in `trunk/user/rc/src/net_wifi.c`; inspect exact return conventions, primary/peer radio rollback, APCLI WAN reconciliation and every lock release. Only implement an evidenced defect.
2. Add a focused policy regression and source-order checker if a new first-error or cleanup-order defect is found; commit the complete change in one tree and check exact-SHA Actions.
3. Do not revisit the completed USB deferred-start checker or Samba transaction checker unless the exact-head Actions above show a new failure.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect live main, exact-head Actions, blockers and the first actionable next step. Update this file only when one of those facts materially changes.

## Required execution rules

- Every logical fix is one atomic main commit, assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Before context exhaustion, complete the current safe slice, inspect exact-SHA Actions, and leave the precise next action here.
- Modify source, add a meaningful regression, commit atomically, and inspect Actions attached to that exact commit. PENDING does not block independent work.
- Never force-push or write the frozen backup branch. Fetch live main immediately before every write and set expected_sha to that head.
- Do not claim tests, commits, CI, firmware builds, artifacts, or hardware checks that were not actually completed.
