# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Live `main` at this handoff baseline: `eb0c12090bf2c7833172587046ba4edcfe6d184b` (Adbyby source/test validation follow-up); production source baseline: `8c65317a506593fa5eb5f585bd73833fc6faa032`. XY-C1 run #46662476520 on the production source SHA was still IN_PROGRESS at the last exact poll; host regressions are green. Continue on live `main` only.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, read-only, never modify or delete.
- Startup protocol recovery is complete. Use complete Git-tree commits and one atomic main commit, then update `main` with `force:false` and exact `expected_sha`. No development branches, PRs or force pushes.
- RStats bounded speed-ring catch-up `d065152c0ef5b1646cacf339e874185a21247d1c` passed exact RStats, Process, AI handoff and XY-C1 Build/TRX/artifact checks. Do not repeat it.

## Closed slice — NFS startup mount revalidation

- Production change `7de46354c1081bbac302b4ab4ee588c23c9bffa5` revalidates reserved nfsd/rpc_pipefs mount tuples before startup state setup and before truncating etab, rmtab and xtab; conflicting or unreadable inventory aborts before the next destructive write.
- The regression injects an unexpected rpc_pipefs mount after initial preflight. Xtrace confirmed the guard detects the conflict and exits before truncation; the newline sentinel fixture and workflow checker binding were corrected.
- Exact NFS lifecycle #46575912680 and AI handoff #46575912726 passed on descendant `71d81d1e703dc97a94eabfa23a9d1658c1d10c6c`. XY-C1 #46574625239 on the NFS production source SHA passed Build, TRX verification and artifact upload. No router hardware L4 claim.

## Closed slice — FRP daemon effective-UID identity

- `trunk/user/frp/frp.sh:frp_process_matches()` now checks the `Uid:` row in `/proc/<pid>/status` after exact executable and NUL-delimited argv validation, validates all four numeric UID fields, and requires effective UID 0. A non-root lookalike is a definite mismatch; missing/unreadable/malformed metadata while the proc directory exists remains UNKNOWN and blocks signals.
- Regression fixtures cover non-root exact-argv impostors, missing status metadata, and no-signal behavior.
- On exact descendant SHA `06f05488fba4c02565909d2532a0be2a55e74d65`: FRP lifecycle #46579807247 PASS, Process inventory #46579807355 PASS, AI handoff #46579807012 PASS, and XY-C1 #46579807194 PASS including Build, TRX and artifact upload. No physical-router L4 claim.

## Closed slice — Make WireGuard resolver teardown match exact DNS tokens

- The AWK filter now initializes per-record `drop=0`, removes a nameserver only when its second field exactly equals one of the configured addresses, and removes configured domains token-by-token from a multi-domain `search` line. Overlapping resolver addresses and unrelated domains remain intact.
- Exact descendant `f1078370f657fa5c662a40fbde413780759677be`: WireGuard host #46591456744 PASS; Process inventory #46591456778, AI handoff #46591456739 and XY-C1 #46591456775 were IN_PROGRESS at last poll. Follow-up exact-head results are required before calling this fully verified.

## Closed slice — Remove WireGuard route data from eval execution

- `ip_ro_add()` now validates `-4`/`-6` and destination, then invokes `ip "$@"` with distinct route destination/gateway/device/metric/table arguments. Its route token cannot be reparsed as shell syntax.
- Exact SHA `6ad762c9304c5f9b94cc1334746617f9fd5152d0`: WireGuard host #46592274846 PASS, Process #46592274819 PASS, AI handoff #46592274760 PASS, MiniUPnP select/NFQUEUE/UDP and 802.1X PASS; XY-C1 #46592274941 remained IN_PROGRESS.

## Closed slice — WireGuard parser and direct-command argument regressions

- The parser fixtures now reset process globals between every independent config, and the direct privileged address/MTU assertions seed their own `INTERFACE=wg0` state.
- Exact SHA `9ef6507b5abe114594e058b62fbd1259197fd510`: WireGuard #46593818937 PASS (all syntax, private-config, resolver and parser/argv regressions); Process inventory #46593819144 PASS; AI handoff #46593818861 PASS; MiniUPnP select/NFQUEUE/UDP #46593819082/#46593818926/#46593818888 PASS; 802.1X #46593818844 PASS.
- These were host checks on a test-only descendant; no new XY-C1 or hardware L4 result is inferred. The inherited firmware run #46592976891 on production-source SHA `7524c4303311a02c139a585859d0f36caec23552` was still IN_PROGRESS at last observation.

## Closed slice — DHCPv6 receive cleanup pointer initialization

- `client6_recv()` now initializes the peer-name cleanup pointer to `NULL` before malformed-option paths can jump to the shared `fail:` cleanup. The follow-up Python checker selects the final of two valid `free(a);` sites using `.rindex()`.
- Exact successor SHA `5330e733ed3c41fd58cd765910c14242368cfdee`: DHCPv6 IA publication/delegated-prefix retry #46594582449 PASS; MiniUPnP select/NFQUEUE/UDP #46594582404/#46594582570/#46594582524 PASS; 802.1x #46594582528 PASS; AI handoff #46594582494 PASS. The earlier #46594307336 on parent `427edd82` was a checker-only FAIL; the corrected run on `5330e733` is green.
- XY-C1 #46594307289 is still IN_PROGRESS on production source SHA `427edd82b54ef04fa091864272539a6b6224e9d9`; all host checks and pre-build validation steps had passed, with Build running and TRX/artifact pending at last observation. Verify its final outcome separately; it is not a build of the checker-only descendant.

## Closed slice — DHCPv6 receive cleanup pointer initialization

- client6_recv() now initializes the peer-name cleanup pointer to NULL before malformed-option paths can jump to the shared fail: cleanup. The follow-up Python checker selects the final of two valid free(a); sites using .rindex().
- Exact successor SHA 5330e733ed3c41fd58cd765910c14242368cfdee: DHCPv6 IA publication/delegated-prefix retry #46594582449 PASS; MiniUPnP select/NFQUEUE/UDP #46594582404/#46594582570/#46594582524 PASS; 802.1x #46594582528 PASS; AI handoff #46594582494 PASS.
- XY-C1 #46594307289 on production source SHA 427edd82b54ef04fa091864272539a6b6224e9d9 later completed successfully; exact jobs reported Build, TRX verification and artifact upload success. This is the inherited product-source build, not a build of later checker/test-only commits.

## Closed slice — Switch VLAN fail-closed policy implementation and source-checker alignment

- Production `switch_config_vlan()` now uses `rc_bridge_vlan_topology_apply()`: WAN PHY quiesce first, ordered per-rule writes, bridge-mode transition only after every rule succeeds. `init_bridge()` aggregates switch-only VLAN/bridge/base/storm/link failures and leaves WAN quiesced on incomplete setup; runtime VLAN failure retries WAN quiesce and skips PVID-triggered WAN restart.
- Host regression source SHA `edb1adf75ebea71679d18c77e7f24b6aa90df61c`: bridge/VLAN GNU89/Werror/ASan/UBSan test PASS; WAN DHCP callback #46596106985 PASS; Process inventory #46596106956, AI handoff #46596106845, MiniUPnP select/NFQUEUE/UDP #46596106911/#46596106906/#46596106937, 802.1x #46596107013 and NVRAM audit #46596106810 PASS.
- The first WAN source checker on `edb1adf` failed at its obsolete direct `phy_vlan_rule_set()` expectation. Main checker correction `c020161c556c9fb177c3aaa0bf31d0cb55c66c9b` now checks the shared topology transaction and passed exact WAN route #46596464935 plus AI handoff #46596465025. Other exact tests on `c020161` passed: MiniUPnP select #46596464911, NFQUEUE #46596464948, UDP framing #46596465074 and 802.1x #46596464887.
- Process fail-closed umbrella #46596106850 on `edb1adf` passed all C policy binaries, including bridge/VLAN, then failed only at the duplicated inline source contract (stdin line 476), which still expected direct driver calls and a local `vlan_status` accumulator. Production and C regression did not fail. This next slice aligns those assertions with the ops table and transaction policy; exact Process rerun pending.
- XY-C1 #46596106884 completed as a host-only validation; its Build XY-C1/TRX/artifact steps were SKIPPED. The production-source firmware run #46595867949 on `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283` was still IN_PROGRESS at the last check. Do not claim L3 until that run or a later exact production-source run completes Build, TRX verification and artifact upload. Physical switch L4 remains NOT VERIFIED.

## Closed slice — Switch VLAN fail-closed transaction and Process/WAN source contracts

- `switch_config_vlan()` uses WAN quiesce → ordered VLAN-rule writes → bridge-mode-last; startup aggregates switch-only failures and only powers all PHYs up after full success. Host C regression passed on exact SHA `edb1adf75ebea71679d18c77e7f24b6aa90df61c`; WAN route checker passed on `c020161c556c9fb177c3aaa0bf31d0cb55c66c9b` (run #46596464935).
- Follow-up checker integration commit `36be4c21d628ab0876d7c9bff07fc0c7b5118af0` aligned the Process lifecycle workflow's duplicate inline source contract; Process umbrella #46597033999 and other same-SHA host Actions were still running at last poll.
- XY-C1 #46595867949 targets production source SHA `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283`; Build was still IN_PROGRESS, TRX verification and artifact upload PENDING. No L3 claim.

## Closed slice — Fail-closed switch VLAN topology and XY-C1 L3 build

- `switch_config_vlan()` now quiesces WAN, applies VLAN rules in order, aborts at first rule failure, and sets bridge mode only after all rules pass. Startup leaves WAN down on incomplete switch configuration and only powers all PHYs up after successful VLAN/bridge/base/storm/link setup.
- Host GNU89/Werror/ASan/UBSan bridge policy regression passed after correcting its mock bookkeeping on exact SHA `edb1adf75ebea71679d18c77e7f24b6aa90df61c`. WAN route source contract passed on `c020161c556c9fb177c3aaa0bf31d0cb55c66c9b` (#46596464935); Process lifecycle and AI checker alignment landed in `36be4c21d628ab0876d7c9bff07fc0c7b5118af0`.
- L3 is confirmed for the production switch fail-closed source SHA `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283`: XY-C1 #46595867949 SUCCESS, including firmware production-input detection, XY-C1 Build, TRX verification and artifact upload. Artifact `XY-C1-firmware-0c3b52b30c7b2a7acf8ba421ab9329ae3c275283` (ID 15462161438, 12,882,352 bytes). This does not include later runtime WAN-restore commit `404445c513eea80256d83690d1868c69add51827`.

## Closed slice — Runtime WAN PHY restoration after successful VLAN reconfiguration

- `restart_switch_config_vlan()` now restores the WAN PHY only after `switch_config_vlan(0)` succeeds. Restore failures are returned as the operation result, trigger a WAN-quiesce retry, and prevent PVID-triggered full WAN restart; startup still powers all ports only after complete switch setup.
- The GNU89/Werror/ASan/UBSan C policy tests cover restore success, failed topology, missing callback and restore ioctl failure. Process inventory/lifecycle #46597531545 on `404445c513eea80256d83690d1868c69add51827` PASS; WAN DHCP callback #46597531687 PASS; AI handoff #46597531351 PASS.
- WAN route #46597531462 then failed at the source checker only. The test fixture name was corrected in `b9f8b22b00392ec1f7fd2ed0459ae0170600b88c`, but the checker also incorrectly read `bridge_config_policy.h` for the new `rc_bridge_vlan_topology_restore_wan()` function; it is defined in `bridge_init_policy.h`. This follow-up corrects the last stale binding. The production source and fault-injection C tests passed.
- XY-C1 #46597531501 and NVRAM audit #46597531574 were still IN_PROGRESS at the last poll on source SHA `404445c513eea80256d83690d1868c69add51827`. The earlier production-source XY-C1 #46595867949 completed Build, TRX verification and artifact upload PASS on SHA `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283`; that predates runtime WAN restore. Physical switch L4 remains NOT VERIFIED.

## Closed slice — Runtime WAN PHY restoration and exact checker repair

- `restart_switch_config_vlan()` restores the WAN PHY only after `switch_config_vlan(0)` succeeds. Restore failures are returned, trigger WAN-quiesce retry and prevent PVID-triggered full WAN restart; the GNU89/Werror/ASan/UBSan tests cover success, topology failure, missing callback and restore ioctl failure.
- On `404445c513eea80256d83690d1868c69add51827`, Process #46597531521 and WAN DHCP callback #46597531687 passed; AI handoff #46597531351 passed. WAN route #46597531462 exposed two stale checker bindings: first the test fixture name, corrected by `b9f8b22b00392ec1f7fd2ed0459ae0170600b88c`; then policy header lookup, corrected by `ce1c638b9b6dd37cb908faebd540e2692f412d9b`. The exact WAN rerun on ce1c was IN_PROGRESS at last poll. Production and host C tests passed before the static checker.
- XY-C1 #46597531501 and NVRAM audit #46597531574 on `404445c`: NVRAM completed PASS; XY-C1 remained IN_PROGRESS when last checked. Earlier production-source XY-C1 #46595867949 passed Build, TRX validation and artifact upload on `0c3b52b`; this does not include runtime WAN restore. Hardware L4 remains NOT VERIFIED.

## Closed slice — Preserve ZeroTier route inventory failures during legacy firewall cleanup

- `zerotier_kernel_route_segment()` now captures `ip route` output/status before AWK parsing, so a failed route dump remains UNKNOWN instead of looking like an empty table. Valid saved firewall checkpoints remain authoritative; legacy no-checkpoint cleanup/stop abort before firewall mutation or daemon signalling. Fault-injected `TEST_ROUTE_DUMP_STATUS=1` regression and source contract passed on exact source SHA `5fa1d48a6cb2bc3a55bada72bfbd28e14f31d464` (ZeroTier #46598413312).
- Same-source WAN route #46598413055, Process inventory #46598413100, 802.1x #46598413026 and MiniUPnP select/NFQUEUE/UDP #46598413238/#46598413132/#46598413042 passed. AI handoff documentation was repaired in `df23b2df05e33f16d4a2d5e131c703a894231a7c`; its exact run #46598641790 passed.

## Closed slice — Bound USB modem metadata writes and retry progress

- `modem_node_file_write()` serves root-run USB WDM/NDIS hotplug identity and QMI owner-file publication. It now caps consecutive `write(2)` EINTR retries at the shared eight-retry limit and resets the budget after positive partial-write progress. GNU89/Werror/ASan/UBSan regressions cover 8×EINTR then success, 9 consecutive EINTR then bounded failure, and 8×EINTR → 1-byte progress → 8×EINTR → successful completion.
- Exact USB workflow #46600501293 and AI handoff #46600501253 PASS on test/source head `4804301a694eab512d073122ad48abf3319433e3`; Process #46600501056, NVRAM audit #46600501121, HTTPD #46600501156, 802.1x #46600501075 and MiniUPnP select/UDP/NFQUEUE #46600501031/#46600501038/#46600501152 also PASS.
- Production-source XY-C1 run #46599713545 on `a3cceba280480766da91167d23575bc275b1bae7` completed successfully: Build XY-C1, TRX verification and artifact upload all PASS; artifact #15463004367 (`XY-C1-firmware-a3cceba280480766da91167d23575bc275b1bae7`, 12,882,630 bytes). The later `4804301` commit adds test-only coverage, so its XY-C1 run #46600501107 correctly skipped Build/TRX/artifact. This confirms L3 for production modem writer source through `a3cceba`; hardware L4 remains unverified.

## Closed slice — Dropbear host-key ownership before mutation

- Production SHA 7d12019225f8176de0c6d430b7cd2a14aaa82a2b adds func_key_owner_check() using stat owner/link metadata against id -u, called before host-key parsing in func_validate_key() and before chmod in func_ensure_key().
- Exact Process umbrella #46644851879, Process inventory #46644851986 and AI handoff #46644851882 PASS; MiniUPnP NFQUEUE/UDP/select and 802.1x checks PASS. XY-C1 #46644851905 on source SHA 7d12019225f8176de0c6d430b7cd2a14aaa82a2b is currently completed/success.
- Test-only follow-up 8101decd80c836987012a7bbeeff0f6467224593 adds parser-attempt logging and invokes both callers under current/foreign ownership. Process umbrella #46645519259, Process inventory #46645519564 and AI handoff #46645519293 PASS; MiniUPnP and 802.1x checks PASS.

## Closed slice — NTP fallback after failed one-shot synchronization

- refresh_ntp() rotates the two-server selector after every completed one-shot ntpd attempt, including failure. NVRAM transaction boundary audit #46643785322 PASS on SHA d440ce1c36b28d011721dd2d247068a8052f6027.

## Closed slice — OpenSSH host-key/config trust metadata

- Process umbrella #46643374120, Process inventory #46643373572 and AI handoff #46643373426 PASS. XY-C1 #46642802502 completed SUCCESS on production-input SHA 205f40dfa9b4de94acf80e303addc7c0936cafc9, including Build, TRX verification and artifact upload. Hardware L4 NOT VERIFIED.

## Active task

### Adbyby: transactional publication of the five custom policy files

- add_rules() previously wrote five live files through direct grep pipelines. Each redirection truncated its target before the full source was read, and an early grep/read error could be masked by a later successful pipeline stage, leaving a mixed or partial firewall/DNS/adblock policy.
- Production change ed0983168de876a81abdd7c22bcb389bdae10b01 adds adbyby_prepare_custom_config_files() and adbyby_recover_custom_config_transaction(). All five inputs (rules.txt, blockip.conf, adblack.conf, adesc.conf, adhost.conf) are filtered into a private 0700 sibling stage with individually checked grep status; empty/no-match status 1 is accepted, hard errors abort. A mode-0600 journal and snapshots restore the last-good generation if a publish rename fails or the process is interrupted. Startup/update callers fail closed before daemon launch.
- Regression trunk/user/adbyby/tests/custom_config_transaction.sh checks the successful five-file generation, comment-only input, partial stdout followed by failures in both grep stages, a mid-publication rename failure, rollback of all five old files, and interrupted-transaction recovery.
- The preceding user-rule slice also replaced the combined remote grep/sort pipeline with separately checked private-stage commands; filter errors preserve the last-good user.txt and compiled cache. Local base-rule grep status 1 means no matches; hard errors propagate.
- Current validation: Adbyby workflow #46662803435 PASS on checker/test-only descendant eb0c12090bf2c7833172587046ba4edcfe6d184b; Process inventory #46662476646, Process umbrella #46662477039, HTTPD #46662476614 and DNSMasq lifecycle #46662476526 PASS on production source SHA 8c65317a506593fa5eb5f585bd73833fc6faa032. Exact source run #46662477193 failed only a comment-sensitive static checker; the checker was corrected in eb0c... and the successor Adbyby run passed. XY-C1 #46662476520 on source SHA 8c653... remained IN_PROGRESS at last poll; do not claim L3 until Build, TRX verification and artifact upload all complete successfully.
- Next: close the exact-source XY-C1 result; then select a distinct, concrete cross-userland reliability/security defect from the governance ledger. Do not repeat this Adbyby slice or historical completed modules.

## Verification boundary

- ZeroTier L3 is confirmed on production-input SHA f735d04783351549ee734c9769c54d28c643cc8c: XY-C1 #46640798189 Build, TRX verification and artifact upload all PASS.
- NTP L2 is confirmed on SHA d440ce1c36b28d011721dd2d247068a8052f6027: NVRAM transaction boundary #46643785322 SUCCESS.
- OpenSSH L3 is confirmed on production-input SHA 205f40dfa9b4de94acf80e303addc7c0936cafc9: XY-C1 #46642802502 SUCCESS including Build, TRX verification and artifact upload.
- Dropbear test follow-up 8101decd80c836987012a7bbeeff0f6467224593: Process umbrella #46645519259, Process inventory #46645519564 and AI #46645519293 PASS; Dropbear XY #46644851905 on source SHA 7d12019225f8176de0c6d430b7cd2a14aaa82a2b completed successfully.
- Shadowsocks/Adblock staging production source is d205e1e9381f49f48056e59099bf2fb605fbe126: Shadowsocks #46647533204, Process inventory #46647533104, AI handoff #46647## Exact first action for the next GPT

1. Recheck XY-C1 run #46662476520, whose exact production source SHA is 8c65317a506593fa5eb5f585bd73833fc6faa032. Confirm final Build, TRX verification and artifact-upload job steps; if failed, inspect the exact failed step log and fix the root cause before claiming L3.
2. After the XY-C1 result closes, continue with a different concrete P1/P2 reliability or security defect across Padavan userland; avoid repeating completed Adbyby, Shadowsocks, Dropbear, OpenVPN, NFS, FRP, WireGuard, DHCPv6, switch/VLAN, ZeroTier, USB modem, NTP or OpenSSH slices.
3. Keep backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807 immutable and read-only.

TRX verification and artifact upload all PASS.
- NTP L2 is confirmed on SHA d440ce1c36b28d011721dd2d247068a8052f6027: NVRAM transaction boundary #46643785322 SUCCESS.
- OpenSSH L3 is confirmed on production-input SHA 205f40dfa9b4de94acf80e303addc7c0936cafc9: XY-C1 #46642802502 SUCCESS including Build, TRX verification and artifact upload.
- Dropbear test follow-up 8101decd80c836987012a7bbeeff0f6467224593: Process umbrella #46645519259, Process inventory #46645519564 and AI #46645519293 PASS; Dropbear XY #46644851905 on source SHA 7d12019225f8176de0c6d430b7cd2a14aaa82a2b completed successfully.
- Shadowsocks/Adblock staging production source is d205e1e9381f49f48056e59099bf2fb605fbe126: Shadowsocks #46647533204, Process inventory #46647533104, AI handoff #46647533113 and XY-C1 #46647532866 all PASS. XY-C1 completed Build, TRX verification and artifact upload #15490046524. DNSMasq directory security #46647533120 initially failed its obsolete mktemp checker expectation; checker-only follow-up ce735fdf20550c96f083147bf9d6e98407807aaf passed exact DNSMasq run #46648072599. L3 verified for the d205 production source; hardware L4 NOT VERIFIED.
- OpenVPN certificate-generation serialization production source 072096f8c12336cba38380598e6e3bfc605b0aed: certificate-lock workflow #46656662706 PASS on test descendant 2119fc16dc162004e142ef63c5a3808d754016d8; XY-C1 #46656497100 on the exact production source SHA completed SUCCESS, including Build/TRX/artifact. L3 verified; hardware L4 NOT VERIFIED.
- Adbyby user-rule filtering source 338e2a844c555da2bbe6279a95e98c5e68f06f9b and its checker/test follow-up a23f38abe3ff30d42dbf0ea4afdcd33e2a0fc63f: exact Adbyby workflow #46659401860 PASS on a23f...
- Adbyby five-file custom-config transaction source ed0983168de876a81abdd7c22bcb389bdae10b01, with runtime-unset-stage correction 8c65317a506593fa5eb5f585bd73833fc6faa032 and checker-only follow-up eb0c12090bf2c7833172587046ba4edcfe6d184b. Adbyby #46662803435, Process inventory #46662476646, Process umbrella #46662477039, HTTPD #46662476614 and DNSMasq #46662476526 PASS. XY-C1 #46662476520 on exact production source SHA 8c653... was IN_PROGRESS at last poll; L3 remains pending. Hardware L4 NOT VERIFIED.

## Exact first action for the next GPT

1. Check source SHA ce735fdf20550c96f083147bf9d6e98407807aaf exact-SHA Shadowsocks lifecycle, Process inventory, Process umbrella and AI handoff Actions; diagnose any failed job from its logs, and do not conflate a documentation descendant with the production-input SHA.
2. Poll Dropbear XY-C1 #46644851905 independently; its production-input SHA is 7d12019225f8176de0c6d430b7cd2a14aaa82a2b.
3. Keep backup/pre-plugin-overhaul-2026-11-14 immutable and read-only.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
