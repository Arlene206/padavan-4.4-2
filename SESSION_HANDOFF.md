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

`restart_wifi_wl()` and `restart_wifi_rt()` previously discarded the initiating status in four failure paths per radio: AP/WDS/AP-client short-circuit chains and primary/peer 802.1X launch failures returned `wireless_restart_rollback_status(restart_status, -1)` after cleanup. These paths lost the exact negative helper status and allowed rollback/logging to overwrite errno. This atomic fix captures each failure immediately, preserves any earlier reload-marker failure, keeps established DBDC/APCLI rollback order, then restores errno and returns the normalized initiating status.

Added focused GNU89 policy regression coverage and checker assertions for both radio sequences, both authenticator sequences, marker err## Verification boundary

- Pre-change main SHA: `6905aac83ab51ab9ff15e2175322153e80a41510`.
- Parent exact-head Actions on `6905aac83ab51ab9ff15e2175322153e80a41510`: AI handoff and eight MiniUPnP / 802.1x checks passed; previous storage/Samba gates passed on their exact ancestor SHAs as recorded in `dev_log.md`.
- Updated source/header/test/checker paths are covered by the existing wireless-radio-state workflow. Exact-commit Actions must be checked after this commit.
- No local repository checkout, host execution, MIPS firmware build, or physical-router test was available. No new L3/L4 claim is made.

 passed WAN DHCP callback, Firewall Startup, AI handoff, Process lifecycle and Process inventory checks; its XY-C1 run `52527718146` completed firmware build, TRX verification and artifact upload (L3). No physical-router L4 test is claimed.
- No local firmware checkout/toolchain or physical-router test was available in this session.

## Exact first action for the next GPT

1. Continue the bounded wireless restart/reload audit in `trunk/user/rc/src/net_wifi.c`; inspect exact return conventions, primary/peer radio rollback, APCLI WAN reconciliation and every lock release. Only implement an evidenced defect.
2. Add a focused policy regression and source-order checker if a new first-error or cleanup-order defect is found; commit the complete change in one tree and check exact-SHA Actions.
3. Do not revisit the completed USB deferred-start checker or Samba transaction checker unless the exact-head Actions above show a new failure.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect live main, exact-head Actions, blocke## Exact first action for the next GPT

1. Check exact-commit Wireless radio state regression and AI handoff Actions. Read the first failing step/log and fix only a demonstrated problem.
2. Continue the remaining `net_wifi.c` reload/guest-isolation/APCLI WAN reconciliation paths; inspect every NVRAM transaction and operation-lock release so cleanup errors are not ignored or allowed to mask the primary result.
3. After this bounded wireless audit, continue the next independent P1 caller in `REFACTOR_ROADMAP.md`. Do not repeat completed USB deferred-start or Samba checker repairs.

ch. Fetch live main immediately before every write and set expected_sha to that head.
- Do not claim tests, commits, CI, firmware builds, artifacts, or hardware checks that were not actually completed.
