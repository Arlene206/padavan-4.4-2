# Current session handoff — 2026-12-04

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Main base immediately before this atomic VPN route-netmask validation repair: `53bb22e82d3be072347936cae5297197abc65fec`. This commit advances `main`; fetch the live ref before any next write.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable. Legacy PR #1 remains closed/unmerged; do not resume it.
- Current product source includes PID 1 SIGUSR1 fail-closed initialization from `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6`, DHCPv6 start-rollback ownership and matching `rc.h` API declaration (`6047034` + `e1350aa`), VPN client route selector hardening (`add7ef`), and VPN server peer identity validation (`2c6ae`). The latest Redsocks service change is at `568ef2f` with its fixture correction at `53bb22e`.
- L3 is verified for product-source SHA `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` by XY-C1 run #47170529315: Build XY-C1, TRX verification and artifact upload all PASS. Artifact `XY-C1-firmware-67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` was available and nonexpired. This does not prove physical-router L4.
- Physical-router L4 remains NOT VERIFIED.

## Active task

### BusyBox tar extraction path/link safety audit

- The current BusyBox libarchive extraction path already rejects absolute member names, `..` components and non-directory/symlink parent components before filesystem writes. Directory entries also validate the leaf; symlink targets must be non-null/non-empty; hardlink source paths are checked; overwrite removes the old leaf and recreates with exclusive semantics to avoid following an old symlink or truncating a hard-linked inode.
- No new exploit was proven in the first pass. Do not change extraction semantics merely to reject ordinary tar symlink targets; trace `get_header_tar.c`/PAX name and link handling into `data_extract_all.c`, confirm every effective path is checked after header overrides, and add a focused regression only for a demonstrated bypass.
- Previously completed VPN and Redsocks changes are recorded below; do not repeat their source audits without new exact-head failures.


### VPN client contiguous remote-route netmask validation

- Previous paired-selector validation still used `inet_pton(AF_INET)` for a netmask. That validates dotted IPv4 syntax, not subnet-mask contiguity, and therefore accepted values such as `255.0.255.0`.
- The earlier test also had a hole: it passed `configured == NULL` for that malformed mask, so it only verified the null-output guard. This slice tests it with a valid output pointer, requires `EINVAL` and a cleared result, and adds an invalid VCL1 persisted-record parse case.
- New invariant: remote netmasks must be contiguous prefix masks (ones followed by zeroes, including `/0` and `/32`), enforced both for live selector configuration and for lease records before replay.

## Verification boundary

- Current exact main before this handoff-only checkpoint: `6ec648b69cb351c293ad7b65ba7c58286cd15578`.
- Exact `6ec648` Actions PASS: Redsocks lifecycle #47185576458; workflow-size #47185576448; MiniUPnP NFQUEUE #47185576533; MiniUPnP UDP framing #47185576457; MiniUPnP select bounds #47185576473; 802.1x event-loop #47185576464; AI handoff documentation #47185576444.
- VPN lifecycle exact `781db47e7ba1c8302d03e3d4540f1b076648126e` #47185295480 completed SUCCESS, including the VPN route-lease policy/file/callback and VPN server peer-identity host regressions.
 - XY-C1 product-source run #47185476702 on the tree containing the VPN server peer-name source change and VPN client contiguous-netmask policy: PENDING; job state [{"name":"Cross-build XY-C1 firmware","status":"in_progress","conclusion":null}]; selected steps [{"name":"Detect firmware production input changes","status":"completed","conclusion":"success"},{"name":"Build XY-C1","status":"in_progress","conclusion":null},{"name":"Verify TRX output","status":"pending","conclusion":null},{"name":"Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9","status":"pending","conclusion":null}]. Record L3 only if Build XY-C1, TRX verification and artifact upload all conclude SUCCESS.
- `add7ef178280b8345a700e9f0d88f6f63230fd1d` XY-C1 #47181921265 completed Build, TRX verification and artifact upload SUCCESS; this is exact L3 evidence for that tree's DHCPv6 API declaration and VPN client source as then present. The later VPN server peer-name and contiguous-netmask updates require the later XY-C1 run cited above.
- Historical PID 1 SIGUSR1 source `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` retains XY-C1 Build/TRX/artifact PASS (#47170529315).
- Physical-router L4, BusyBox/MIPS runtime, and live VPN end-to-end behavior remain NOT VERIFIED. No local checkout/build or physical device was available.


- Exact main SHA `2c6ae28d803e9c8cf1e638903392532f92f2d047`: VPN server lifecycle #47183188759 PASS; AI handoff #47183188710 PASS; Process lifecycle #47183188773 PASS; Process inventory/lifecycle #47183188991 PASS; NVRAM transaction audit #47183188915 PASS. The VPN server workflow includes its peer-identity policy regression/source checker.
- Exact `2c6ae` XY-C1 #47183188742 had detected firmware changes and was still IN_PROGRESS at the last poll in `Build XY-C1`; TRX verification and artifact upload were pending. Do not claim L3 for VPN server peer-validation source until all three pass.
- Exact `add7ef178280b8345a700e9f0d88f6f63230fd1d` XY-C1 #47181921265 later completed SUCCESS: Build XY-C1, TRX verification and artifact upload all PASS. This covers the VPN client selector-pair source and DHCPv6 two-argument API/prototype correction on that tree.
- Exact `53bb22e82d3be072347936cae5297197abc65fec` Redsocks lifecycle #47184861717 PASS after `568ef2f`'s firewall-preserving staged ipset replacement and `53bb22e`'s nounset-safe test double. The current action also included MiniUPnP UDP/NFQUEUE and 802.1x IN_PROGRESS and select regression PASS at the last poll.
- Physical-router L4, BusyBox/MIPS runtime and live VPN end-to-end runtime remain NOT VERIFIED. No local checkout/build or physical device was available.

## DHCPv6 rollback ownership and CI contract repair

- Source commit `6047034b45ab26f858923ec6cff7b289922b9e9f` changes `start_dhcp6c()` to report whether this attempt still owns a live client after environment-cleanup compensation. `wan6_up()` rolls back only while `dhcp6_client_started` is true.
- The production build exposed the missing public declaration update: `net_wan6.c` used the two-argument API while `rc.h` still advertised the old one-argument prototype. Commit `e1350aa8d6345d59637942506cfd025a3f25c2dc` updated `rc.h`. The exact `add7ef` XY-C1 run later passed Build, TRX verification and artifact upload.

## VPN client route lease — selector hardening

- `add7ef178280b8345a700e9f0d88f6f63230fd1d` requires optional `vpnc_rnet`/`vpnc_rmsk` to be both empty or both valid IPv4 literals, returning `EINVAL` for partial/malformed pairs.
- This follow-up additionally requires remote netmasks to be contiguous prefix masks, both for current configuration and persisted VCL1 lease records. It also repairs the malformed-mask test so it exercises the validator rather than the NULL-output guard.

## Exact first action for the next GPT

Fetch live `main` and check its exact-head Actions plus the current state of XY-C1 #47185476702. If that run passes Build, TRX verification and artifact upload, record L3 for the current source tree; otherwise diagnose the exact failed step from its job log. Then continue the BusyBox tar audit: trace PAX/global-PAX path and link-name overrides, GNU long-name/link extensions, hardlink targets and symlink-parent checks from header parsing through the final write. Create a focused archive regression only if a path bypass is demonstrated. Preserve the frozen backup and all existing PID-1, DHCPv6, VPN lease and Redsocks fail-closed invariants.


Fetch live `main` and inspect exact-head VPN lifecycle, Redsocks, AI handoff and XY-C1 Actions for this netmask-validation commit. Require the GNU89/ASan/UBSan policy regression, persisted VCL1 parse regression and Python source checker to pass. Require production XY-C1 Build, TRX verification and artifact upload to pass for the current firmware tree before claiming L3. While Actions run, continue an independent open subsystem; preserve the frozen backup and all DHCPv6/VPN/PID-1 fail-closed invariants.

