# Current session handoff — 2026-12-04

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Main checkpoint parent: `8feef4a33f8b8ba83ae59c4ee72d088eeebfacd8`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Product source includes PID 1 SIGUSR1 fail-closed initialization; DHCPv6 start rollback ownership with matching public prototype; VPN client VCL1 route-lease ownership, paired selector and contiguous netmask validation; VPN server bounded peer identity validation; Redsocks staged atomic ipset replacement.
- No force-push has been used. All recent main writes are fast-forward commits guarded by expected parent SHA.

## Active task

### BusyBox tar extraction path/link safety audit

- Existing `safe_extract_path.h` rejects absolute member names, parent components and existing symlink/non-directory parents; directory entries also validate their leaf. Symlink targets must be non-empty; hardlink source paths are separately checked; overwrite recreates leaves with exclusive semantics.
- No concrete parser-to-extractor bypass has been demonstrated yet. Trace PAX/global-PAX path and link overrides and GNU long-name/link extensions through the final `file_header` consumed by `data_extract_all.c`; verify effective member and hardlink paths are checked after all overrides.
- Only modify BusyBox source when a reproducible unsafe extraction path is proven. Do not reject valid tar symlink semantics without a demonstrated escape.

## Verification boundary

- Exact main parent SHA: `8feef4a33f8b8ba83ae59c4ee72d088eeebfacd8`.
- Exact-head completed push workflows: MiniUPnP select descriptor bounds regression #47187537552 PASS; 802.1x event-loop signal and descriptor safety #47187537406 PASS; AI handoff documentation contract #47187537396 PASS; MiniUPnP UDP datagram receive framing regression #47187537326 PASS; MiniUPnP NFQUEUE SSDP packet framing regression #47187537517 PASS.
- XY-C1 production-source run #47185476702: PASS. Jobs: [{"name":"Cross-build XY-C1 firmware","status":"completed","conclusion":"success"}]. Relevant build steps: [{"name":"Detect firmware production input changes","status":"completed","conclusion":"success"},{"name":"Build XY-C1","status":"completed","conclusion":"success"},{"name":"Verify TRX output","status":"completed","conclusion":"success"},{"name":"Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9","status":"completed","conclusion":"success"},{"name":"Report host-only validation","status":"completed","conclusion":"skipped"}]. L3 requires Build XY-C1, TRX verification and artifact upload all SUCCESS.
- VPN lifecycle #47185295480 on `781db47` passed its policy/file/callback and source-contract tests. `add7ef` XY-C1 #47181921265 passed Build, TRX verification and artifact upload for the earlier DHCPv6 API + VPN client tree.
- The exact `6ec648` Redsocks lifecycle, workflow-size, MiniUPnP NFQUEUE/UDP/select, 802.1x and AI handoff runs were recorded PASS.
- Historical PID 1 SIGUSR1 source `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` retains XY-C1 Build/TRX/artifact PASS #47170529315.
- Physical-router L4, BusyBox/MIPS runtime and live VPN end-to-end behavior remain NOT VERIFIED. No local firmware checkout/build or physical device was available.

## DHCPv6 rollback ownership and CI contract repair

- Source commit `6047034b45ab26f858923ec6cff7b289922b9e9f` changes `start_dhcp6c()` to report whether this attempt still owns a live client after environment-cleanup compensation. `wan6_up()` rolls back only while `dhcp6_client_started` is true.
- The production build exposed the missing public declaration update: `net_wan6.c` used the two-argument API while `rc.h` still advertised the old one-argument prototype. Commit `e1350aa8d6345d59637942506cfd025a3f25c2dc` updated `rc.h`. The exact `add7ef` XY-C1 run later passed Build, TRX verification and artifact upload.

## VPN client route lease — selector hardening

- `add7ef178280b8345a700e9f0d88f6f63230fd1d` requires optional `vpnc_rnet`/`vpnc_rmsk` to be both empty or both valid IPv4 literals, returning `EINVAL` for partial/malformed pairs.
- This follow-up additionally requires remote netmasks to be contiguous prefix masks, both for current configuration and persisted VCL1 lease records. It also repairs the malformed-mask test so it exercises the validator rather than the NULL-output guard.

## Exact first action for the next GPT

Fetch live `main`, poll XY-C1 #47185476702, and reconcile its exact Build, TRX verification and artifact upload steps before recording L3. Then continue the BusyBox tar parser trace across PAX/global-PAX and GNU long-name/link overrides into the final extraction path; add a focused regression only if a concrete bypass is proven. Keep the frozen backup unchanged and preserve PID-1, DHCPv6, VPN lease and Redsocks fail-closed invariants.

