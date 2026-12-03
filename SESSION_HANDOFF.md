# Current session handoff — 2026-12-04

# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Main parent before this handoff/source checkpoint commit: `c83a2bbfc71099fdf6278b100860d77129c36d41`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Product source includes PID 1 SIGUSR1 fail-closed initialization; DHCPv6 start rollback ownership with matching public prototype; VPN client VCL1 route-lease ownership, paired selector and contiguous netmask validation; VPN server bounded peer identity validation; Redsocks staged atomic ipset replacement.
- No force-push has been used. All recent main writes are fast-forward commits guarded by expected parent SHA.

## Active task

### BusyBox tar PAX/GNU extension parsing and extraction safety

- Source checkpoint `b9c1be27a9db356cd6e6e1029a1285a9a7907abd`: BusyBox tar #47200046221, Process inventory #47200046344, USB hotplug #47200046222, HTTPD security #47200046225 and NVRAM audit #47200046414 all PASS; XY-C1 #47200046219 was still building at its last poll.
- Per-file POSIX `linkpath=` is now parsed into the same pending target slot as GNU K. Exact-head BusyBox tar #47200805953 on source `c83a2bbfc71099fdf6278b100860d77129c36d41` PASSed all GNU89/ASan/UBSan policy tests, source contract, safe-extract unit, host BusyBox tar build and malformed/oversized archive integration, including the new long symlink / long hardlink / unsafe-hardlink PAX linkpath cases.
- Exact-head c83 ancillary results at last poll: AI docs #47200805704, MiniUPnP select #47200805798, NFQUEUE #47200805866, UDP #47200805979 and Process inventory #47200805716 PASS. XY-C1 #47200805689, USB hotplug #47200805670, NVRAM #47200805652 and 802.1x #47200805956 were still running at last poll; XY-C1 was building with TRX verification and artifact upload pending.
- Current extraction path validates final member and hardlink source names, rejects absolute/parent/symlink-parent traversal, ignores `.`/repeated `./` directory entries so archive metadata cannot chmod/chown the caller's extraction root, and skips chmod/chown for hardlinks to symlink inodes.
- Global PAX `path=` and `linkpath=` are POSIX-wide overrides, but this BusyBox reader does not maintain their persistent state. Applying them partially could rename multiple members or make a link target leak across member types. This slice explicitly rejects these two global keys before any following archive member is extracted; ordinary global keys such as `comment=` remain ignored. Per-file PAX overrides remain supported.
- A broader review of GNU L/K vs per-file PAX ordering and empty-value deletion semantics remains active. Do not reject ordinary symlink targets that legitimately point outside the extraction root.

## Verification boundary

- Exact validation ancestor: `c83a2bbfc71099fdf6278b100860d77129c36d41`; exact-head BusyBox tar run #47200805953 PASSed on that SHA. The global-PAX rejection slice from it requires its own exact-head regression run.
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

Fetch the live `main` SHA and inspect the BusyBox tar extended-header regression run whose `head_sha` exactly matches it; do not count parent SHA `c83a2bb` as validation for the global-PAX policy commit. Triage any failure using exact job logs. If it passes, continue the PAX/GNU extension ordering and empty-value audit: test that per-file `path/linkpath` takes precedence over preceding GNU L/K, that later extension records replace earlier values consistently, and that zero-length per-file path/linkpath falls back to the ustar field without reusing stale global or GNU state. Keep the frozen backup unchanged and preserve PID-1, DHCPv6, VPN lease and Redsocks fail-closed invariants.

