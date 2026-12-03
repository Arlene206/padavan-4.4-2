# Current session handoff — 2026-12-04

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Main at checkpoint: `52238b68e2884cc0a3f99715f374c80f08c3363b`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only; do not move it).
- Current firmware source includes PID 1 SIGUSR1 fail-closed initialization, DHCPv6 start-rollback ownership and its matching `rc.h` prototype, VPN client route-lease ownership and paired selector validation, VPN server peer-name validation, and Redsocks atomic staged ipset replacement.
- Recent checker/workflow descendants were kept on main with fast-forward-only expected-SHA updates; no force push was used.

## Active task

### BusyBox tar extraction path/link safety audit

- Current BusyBox `safe_extract_path.h` rejects absolute member names, `..` path components and existing symlink/non-directory parents before extraction writes. Directory entries also validate their leaf; symlink targets must be non-null/non-empty; hardlink source paths are checked; overwrite removes old leaves and recreates using exclusive semantics to avoid following an old symlink or truncating a hard-linked inode.
- No new bypass was proven in the first pass. Do not reject ordinary tar symlink targets without evidence; trace PAX/global-PAX path and link overrides, GNU long-name/link extensions, hardlink targets and final extraction paths to prove every effective path is checked after header mutation.
- Implement a focused archive regression and source fix only if a concrete bypass is demonstrated. Do not repeat the already completed VPN/Redsocks reviews without new evidence.

## Verification boundary

- Exact current main SHA: `52238b68e2884cc0a3f99715f374c80f08c3363b`.
- Exact current-head push runs completed SUCCESS: MiniUPnP select descriptor bounds regression #47187316631 PASS; AI handoff documentation contract #47187316650 PASS; 802.1x event-loop signal and descriptor safety #47187316811 PASS; MiniUPnP NFQUEUE SSDP packet framing regression #47187316797 PASS; MiniUPnP UDP datagram receive framing regression #47187316726 PASS.
- Product-source XY-C1 #47185476702 for the tree containing the VPN client netmask policy and VPN server peer-name guard: PASS. Jobs: [{"name":"Cross-build XY-C1 firmware","status":"completed","conclusion":"success"}]. Build/TRX/artifact steps: [{"name":"Detect firmware production input changes","status":"completed","conclusion":"success"},{"name":"Build XY-C1","status":"completed","conclusion":"success"},{"name":"Verify TRX output","status":"completed","conclusion":"success"},{"name":"Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9","status":"completed","conclusion":"success"},{"name":"Report host-only validation","status":"completed","conclusion":"skipped"}]. L3 is confirmed only if Build XY-C1, TRX verification and artifact upload are each SUCCESS.
- Exact `781db47` VPN lifecycle #47185295480 completed SUCCESS, covering VPN client route-lease and peer-identity host regressions. Exact `add7ef` XY-C1 #47181921265 passed Build, TRX verification and artifact upload for the earlier DHCPv6 API + VPN client source tree.
- Exact `6ec648b` checks previously confirmed PASS: Redsocks lifecycle #47185576458, workflow-size #47185576448, MiniUPnP NFQUEUE #47185576533, UDP framing #47185576457, select bounds #47185576473, 802.1x #47185576464, AI handoff docs #47185576444.
- Historical PID 1 SIGUSR1 source `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` retains XY-C1 Build/TRX/artifact PASS #47170529315.
- Physical-router L4, BusyBox/MIPS runtime and live VPN end-to-end behavior remain NOT VERIFIED. No local checkout/build or physical device was available.

## DHCPv6 rollback ownership and CI contract repair

- Source commit `6047034b45ab26f858923ec6cff7b289922b9e9f` changes `start_dhcp6c()` to report whether this attempt still owns a live client after environment-cleanup compensation. `wan6_up()` rolls back only while `dhcp6_client_started` is true.
- The production build exposed the missing public declaration update: `net_wan6.c` used the two-argument API while `rc.h` still advertised the old one-argument prototype. Commit `e1350aa8d6345d59637942506cfd025a3f25c2dc` updated `rc.h`. The exact `add7ef` XY-C1 run later passed Build, TRX verification and artifact upload.

## VPN client route lease — selector hardening

- `add7ef178280b8345a700e9f0d88f6f63230fd1d` requires optional `vpnc_rnet`/`vpnc_rmsk` to be both empty or both valid IPv4 literals, returning `EINVAL` for partial/malformed pairs.
- This follow-up additionally requires remote netmasks to be contiguous prefix masks, both for current configuration and persisted VCL1 lease records. It also repairs the malformed-mask test so it exercises the validator rather than the NULL-output guard.

## Exact first action for the next GPT

Fetch live `main` and inspect its exact-head Actions plus XY-C1 #47185476702. If the current-source build has not completed all three gates, diagnose its exact job log and keep L3 unclaimed. Then continue the BusyBox tar audit: trace PAX/global-PAX path and link-name overrides, GNU long-name/link extensions, hardlink targets and symlink-parent checks from header parsing through the final write. Add a focused archive regression only for a demonstrated path-check bypass. Preserve the frozen backup and all PID-1, DHCPv6, VPN lease and Redsocks fail-closed invariants.

