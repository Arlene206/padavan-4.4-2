# Cross-session execution mandate

Continue development in one atomic main commit per logical source/test/checker slice. Before context exhaustion, leave an accurate handoff checkpoint in Git. The backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development branch: `main` only. Latest committed source/test/checker baseline: `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565`; fetch live HEAD before every write and use the exact expected SHA.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Immutable: never write, rename, reset, merge, prune or delete it.
- No development branches or PRs. Create all blobs, one complete tree, one commit and use non-force `update_ref` with exact `expected_sha`.
- Closed PR #1 valid CA trust-store work was ported to main in `74b66ff960457379518d13c723c44a3515e6a228`; no PR action remains.

## Completed baseline

### Runtime protected-listener revocation errno

Runtime listener stop failures now preserve positive errno-style callback statuses. Exact-head Firewall Startup Stability passed 33/33 on `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565` (run `52526373202`); AI handoff `52526373224`, Process lifecycle `52526373419`, NVRAM `52526373220`, and Process inventory/lifecycle `52526373170` passed on the same SHA.

### Bounded service-stop return-contract audit

Verified the shared stop errno normalizer and the known `kill_services()` callers in DNSMasq, MiniUPnP, Samba, FTP/DMS and grouped PID 1 teardown. The Samba fastpath write helper returns positive errno and explicitly treats ENOENT as an optional-hook success; existing callers capture errors before later probes/locks. No additional service-stop defect was evidenced, so this audit is closed.

## Active task

### Propagate checked SMB fastpath failures from `restart_all_sysctl()`

`restart_all_sysctl()` aggregates failures from conntrack, SYN-cookie, IGMP/MLD, WAN stop and PPPoE passthrough, and PID 1 uses the returned status to decide whether to acknowledge the restart notification. Under `APP_SMBD` it currently calls the legacy `void config_smb_fastpath(1)` wrapper, which discards the result from `config_smb_fastpath_status(1)`. The checked helper still publishes the safe disabled state when selector/process/address/write work fails and returns a positive errno-style cause. Capture that status and merge it with `rc_first_service_start_status()` so the first failure remains authoritative and PID 1 can retry the event. The source change, regression and exact workflow contract are in this commit.

## Verification boundary
- Exact SHA `313f7248aafddcf42f5d23d1fc2bbcd090dd4b42`: VPN server lifecycle run `52525680223` was completed at last poll (its source was subsequently identified as retaining a one-line expectation in the up-callback assertion); AI handoff run `52525680374` in_progress; process inventory run `52525680227` pending. This checker correction changes only the up-callback assertion to accept the actual multi-line first-errno call. The down-hook/relay-stop source fix is included in this SHA and remains unvalidated pending exact-head Actions.
- Exact SHA `ceac5e851e3ea6e45c0f9040c3f638d4aa3c8d67`: AI handoff documentation contract run `52525221232` success. VPN## Verification boundary

- Exact parent SHA `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565`: Firewall Startup Stability run `52526373202` SUCCESS (33/33 steps); AI handoff `52526373224` SUCCESS; Process lifecycle `52526373419` SUCCESS; Process inventory/lifecycle `52526373170` SUCCESS; NVRAM audit `52526373220` SUCCESS.
- Exact parent SHA `ac6dd04d08c30c0ad4ee546791d39fdcd4a14565`: XY-C1 run `52526373251` completed host-only validations successfully; firmware Build, TRX verification and artifact upload were skipped. This is not an L3 firmware-build pass.
- The active SMB fastpath propagation slice requires exact-head WAN DHCP callback stability, XY-C1 host regression, Firewall Startup (common_ex path filter) and AI handoff checks. No local checkout/toolchain is available here; no physical-router L4 test is claimed.

## Exact first action for the next GPT

1. Verify exact-head WAN DHCP callback stability and XY-C1 host regression Actions for the SMB fastpath status propagation commit. The WAN workflow must pass its new `restart_all_sysctl()` source contract; XY-C1 must compile/run `service_start_status.c` under GNU89/Werror and sanitizers.
2. Check the exact-head Firewall Startup and AI handoff runs as well; do not infer pass from the parent SHA.
3. If all host checks pass, continue to the next independent checked service-start caller. No full firmware/TRX or physical-router L4 result is implied unless the exact-head workflow reports those steps successful.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

At each session end inspect live main, exact-head Actions, available worktree state, blockers and the first actionable next step. Update this file only when one of those facts materially changes. Do not create a no-op documentation commit for an unchanged checkpoint.

## Required execution rules

- One logical source/test/checker slice, one atomic main commit; blobs → one tree → one commit → non-forced compare-and-swap.
- Modify source, test, commit and inspect Actions for the exact SHA. PENDING does not block independent work.
- Run `python3 scripts/check_vpn_server_lifecycle.py` and relevant GNU89/Werror tests in CI; run locally when a full checkout is not available.
- Do not repeat startup recovery, backup audit, NVRAM lock-release work, WAN-up notification fix or WAN-down route/conntrack audit absent new evidence.
