# Current session handoff — 2026-12-04

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Main parent before this handoff/source checkpoint commit: `b9c1be27a9db356cd6e6e1029a1285a9a7907abd`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Product source includes PID 1 SIGUSR1 fail-closed initialization; DHCPv6 start rollback ownership with matching public prototype; VPN client VCL1 route-lease ownership, paired selector and contiguous netmask validation; VPN server bounded peer identity validation; Redsocks staged atomic ipset replacement.
- No force-push has been used. All recent main writes are fast-forward commits guarded by expected parent SHA.

## Active task

### BusyBox tar PAX/GNU extension parsing and extraction safety

- Main source/test baseline at takeover was `b9c1be27a9db356cd6e6e1029a1285a9a7907abd`. Exact-head BusyBox tar #47200046221, Process inventory #47200046344, USB hotplug #47200046222, HTTPD security #47200046225 and NVRAM audit #47200046414 all PASS on this SHA; XY-C1 #47200046219 was still building.
- The current extraction path checks the effective post-override member path and hardlink source, rejects absolute/parent/symlink-parent traversal, and ignores `.`/repeated `./` directory entries so archive metadata cannot chmod/chown the caller's extraction root. Hardlinks to symlink inodes skip path-based chmod/chown.
- A concrete compatibility gap remains in `process_pax_hdr()`: per-file POSIX PAX `linkpath=` records are ignored, so the parser uses the raw ustar/GNU target rather than the effective extended link target. This slice adds per-file `linkpath=` handling in the existing pending GNU K slot; regression coverage verifies a long symlink target, a >100-byte valid hardlink source, and rejection of an unsafe effective hardlink source before alias creation.
- Global-PAX `path/linkpath` semantics and remaining extension ordering still require a focused standards/compatibility review. Do not conflate global records with per-file records or reject ordinary symlink targets that legitimately point outside the extraction root.

## Verification boundary

- Exact validation ancestor: `b9c1be27a9db356cd6e6e1029a1285a9a7907abd`; the PAX linkpath source/test commit created from it must be validated by exact head SHA.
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

Fetch the live `main` SHA and inspect the BusyBox tar extended-header Actions run whose `head_sha` exactly matches it; do not count parent SHA `b9c1be2` as validation for the new parser/test commit. Triage any failure before declaring the PAX `linkpath=` slice complete. Then review POSIX global-PAX `path/linkpath` semantics against BusyBox's current per-file-only model and decide whether unsupported global overrides must be rejected or represented explicitly; add regression coverage before any behavior change. Keep the frozen backup unchanged and preserve PID-1, DHCPv6, VPN lease and Redsocks fail-closed invariants.

