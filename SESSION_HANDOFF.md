# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; production baseline is `31c2119a6cdcd7a3c16cc1e6f17f20f3b11877f2`, containing the Adbyby DNSMasq multi-file publication/rollback implementation and the same-inode hard-link restore correction. Test-only follow-up `ed6ca09462d8876f4e44c5510086acf5eb35ad1c` added rollback coverage for deletion of an optional Douyin fragment when a later WAN publication fails. This checkpoint adds caller-level anti-AD cleanup failure coverage. On exact production SHA 31c, Adbyby `#46706984692`, DNSMasq `#46706984649`, HTTPD `#46706984498`, Process inventory `#46706984688`, USB storage `#46706984618`, and Process umbrella `#46706984470` PASS; XY-C1 `#46706984560` is still IN_PROGRESS at this checkpoint, so no Adbyby L3 claim until Build, TRX verification and artifact upload all PASS. On test-only SHA ed6, Adbyby `#46708177439` and Process inventory `#46708177385` are IN_PROGRESS. On exact SHA `012fa8b94e2b3683835228aa15314ae8d54013ab`, Adbyby #46708470541 FAILED only at the new sentinel-content assertion: the fixture used a double-escaped newline and wrote literal backslash-n text, so its comparison was invalid. Shell syntax and all earlier Adbyby regressions passed before reaching this new case. Process inventory #46708471354, AI handoff #46708470219, MiniUPnP NFQUEUE #46708470536, 802.1x #46708470436, MiniUPnP UDP #46708470499 and select #46708470224 PASS. This follow-up corrects the fixture; exact rerun is pending.
- PPP custom-option tokenization is L3 VERIFIED on `6652aac33d0a48981c09771b34a3e8a59de5a7cc`: WAN `#46704265224`, VPN `#46704265127`, HTTPD `#46704265119`, Process inventory `#46704265091`, Process umbrella `#46704265452`, NVRAM `#46704265102`, and XY-C1 `#46704265107` all PASS, including Build/TRX/artifact. USB modem metadata identity remains L3 VERIFIED on `66acf84a3035812be001469ae00a4689887365f5`; DHCPv6 callback I/O remains L3 VERIFIED on `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`.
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

### Adbyby anti-AD cleanup failure must block sibling DNSMasq publication

- Production `add_dns()` treats optional `anti_ad()` failure as nonfatal only when `ADBYBY_ANTI_AD_FILE` is genuinely absent. A failed unlink that leaves a symlink or unexpected directory aborts before publishing sibling fragments or reloading DNSMasq with a stale/untrusted conf-dir entry.
- Test-only SHA `ed6ca09462d8876f4e44c5510086acf5eb35ad1c` added rollback coverage for a previously-present or absent Douyin fragment when a later WAN publication fails. This checkpoint extends `trunk/user/adbyby/tests/dnsmasq_output_publication.sh` to exercise the actual `add_dns()` caller with an anti-AD failure and both leftover types; it asserts failure, preserves the symlink target and top-level config, retains unexpected directories, and verifies that escaped/blacklist/Douyin/WAN siblings are not published.
- Exact production-source parent `31c2119a6cdcd7a3c16cc1e6f17f20f3b11877f2`: Adbyby #46706984692, DNSMasq #46706984649, HTTPD #46706984498, Process inventory #46706984688, USB storage #46706984618 and Process umbrella #46706984470 PASS. XY-C1 #46706984560 remained IN_PROGRESS at this checkpoint; Build/TRX/artifact must all complete before claiming Adbyby L3. Test-only SHA ed6 added Douyin deletion rollback coverage; its Adbyby #46708177439 and Process inventory #46708177385 were IN_PROGRESS. The first caller-regression SHA `012fa8b94e2b3683835228aa15314ae8d54013ab` ran Adbyby #46708470541 and failed only because the new sentinel fixture emitted a literal backslash-n rather than a newline; this follow-up corrects the fixture. Exact results for the corrected head are pending. Process inventory and AI docs on 012fa8 passed. No physical-router L4 claim.
- Next independent P1 work remains in `REFACTOR_ROADMAP.md` under broad RC startup-result propagation and independent service lifecycle/rollback coverage; do not repeat closed PPP, USB modem identity or DHCPv6 callback slices.

### Recently closed — PPP custom-option tokenization (L3 VERIFIED)

- `ppp_options_write_text()` serializes first and then applies the PPPD 2.4.7 `getword()`-compatible reserved-`ipparam` guard. The scanner handles quote-only-at-token-start, closing-quote word termination, adjacent suffix parsing and legacy `key=value` delimiters without misclassifying serializer-escaped backslash data.
- Exact source SHA `6652aac33d0a48981c09771b34a3e8a59de5a7cc`: WAN route #46704265224, VPN server #46704265127, HTTPD #46704265119, Process inventory #46704265091, Process umbrella #46704265452 and NVRAM #46704265102 PASS; XY-C1 #46704265107 passed Build, TRX verification and artifact upload. This establishes L3 for that PPP production SHA only; physical-router L4 is unverified.

### USB modem physical-identity metadata reader — fail closed on unsafe records

- \`find_modem_node_by_usb_identity()\` duplicated the metadata parser with \`fopen()/fgets()\`, bypassing \`modem_node_file_read_identity_ex()\`. The existing helper pins the parent directory, opens with \`openat(O_NOFOLLOW|O_NONBLOCK)\`, checks regular-file ownership/mode/link count, caps the file size, validates the complete schema and bounds consecutive EINTR retries.
- Both WDM and TTY identity discovery now use that reader. Missing candidate files (\`ENOENT\`) are the only skippable result; malformed, unsafe, oversized or unreadable metadata returns UNKNOWN (\`-2\`) and cannot trigger preferred-to-fallback selection. Manual index remains an exact pin. Huawei NCM fails closed on unknown WDM identity.
- Unknown metadata keys are covered by regression; existing GNU89/ASan/UBSan tests cover symlink, hard-link, FIFO, ownership/mode, parent-directory, truncation and EINTR boundaries. USB #46697595606, WAN callback #46697595475, Process inventory #46697595159, Process umbrella #46697595296, NVRAM #46697595208 and AI #46697595217 PASS. The stale HTTPD stdio assertion #46697595183 was repaired; exact-head HTTPD #46698186224 PASS. Product XY-C1 #46697595444 passed Build (43), TRX verification (44) and artifact upload (45). USB modem slice L3 VERIFIED on \`66acf84a3035812be001469ae00a4689887365f5\`; physical router L4 NOT VERIFIED.

### Recently closed — DHCPv6 callback generation-file EINTR handling (L3 VERIFIED)

- Commits `d17f699bb181febcd3f0642915e1a7e5eadcebdd` and `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa` added injectable bounded read/write operations with an eight-consecutive-EINTR budget, reset only after positive progress, and removed outer retries that could defeat the budget.
- Exact DHCPv6 IA #46692706361, Process #46692706100, NVRAM #46692706448 and corrected WAN callback #46694667455 all PASS. Exact product-source XY-C1 #46692706261 passed Build XY-C1, TRX verification and artifact upload. The initial stale wrapper-body checker failure #46692706090 was corrected in commit `58356c64fde452c6a5010825681cc666b0370001`; the exact corrected WAN run passed.
- Follow-up test-only SHA `5c6770b615ede5d129a5264fc5d4a7c163c5b56b` passed DHCPv6 IA #46694957059, WAN #46694957020, Process #46694956943 and NVRAM #46694956939. Its XY-C1 #46694956923 workflow passed but skipped Build/TRX/artifact because the commit changed tests only. L3 is based on the earlier production SHA `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`; physical router L4 NOT VERIFIED.

### Recently closed — Networkmap DHCP lease record boundaries (L3 VERIFIED)

- `lookup_dhcp_list()` previously used `fgets(buff, 256, fp)` and parsed each returned fragment as a full dnsmasq lease row; overlong physical rows and fixed-width `sscanf` tokens could therefore be accepted as truncated records.
- Commit `3039157fa8972b480400eddc46863f357b5f9501` adds bounded complete-line reading, drains and skips oversized rows, preserves the next row boundary, accepts a final unterminated row only when it fits, and rejects scan-width-truncated fields.
- Exact Networkmap host/source #46690143777 and NVRAM #46690143794 PASS; XY-C1 #46690143852 passed Build XY-C1, TRX verification and artifact upload on the same production SHA. Artifact `XY-C1-firmware-3039157fa8972b480400eddc46863f357b5f9501` size 12,890,790 bytes. Networkmap L3 VERIFIED; router L4 not verified.

### Recently closed — ttyd detached-start rollback (L3 VERIFIED)

- `ttyd.sh` now invokes tri-state `pl_stop_named ttyd 3 2` when detached-start readiness fails. It refuses to signal UNKNOWN, requires a fresh ABSENT postcondition, logs incomplete cleanup separately and preserves the primary readiness error.
- The regression covers interrupted readiness with a live child (TERM and confirmed cleanup) and a stubborn child (TERM/KILL attempts, incomplete rollback log, original readiness status preserved). Exact Process lifecycle umbrella #46688427649 passed on descendant fixture SHA `d8f9c95e78c9e0ef712fc7489c354864a79423e9`. Production-source XY-C1 #46686358116 passed on exact source SHA `7638c3e328c91c106e0aeb945b69a3c7f3b36910`: Build XY-C1, TRX verification and artifact upload all SUCCESS; artifact size 12,890,676 bytes. L3 verified; physical router L4 not verified.

### Recently closed — MTD restore decompression resource bound (L3 VERIFIED)

- MTD production SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` passed the host and firmware BusyBox restore transaction tests, including a compressed <64 KiB archive expanding to 9 MiB and injected `bzcat` failure (storage #46682276258 step 23). AI #46682276139 and Process #46682276143 passed, and XY-C1 #46682276231 completed Build/TRX/artifact successfully.
- The follow-up storage checker correction initially failed on malformed Python quoting at #46683242822; the literal was fixed in `061e65e3895e3510c0832a4858b928bbec00f262`. Exact storage checker rerun #46685028018 and AI #46685028159 PASS. HTTPD bounded-extraction contract #46684572654 also PASS on `c8fa4f14a09e0cc39d773b715df6cb519a9c41b3`. MTD L3 verified; physical hotplug L4 unverified.

### Recently closed — UDPXY received HTTP request buffer termination (L3 VERIFIED)

- UDPXY `read_command()` now reserves a byte beyond the 2048-byte payload and explicitly NUL-terminates received data before `%s` diagnostics; the checked helper rejects invalid lengths.
- UDPXY host/source contract #46681521777 and AI docs #46681522746 PASS on checker/docs SHA `d5e68248fe86a10ed192be307fad3e54bf80b004`. Production-source XY-C1 #46680927680 on `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c` passed Build/TRX/artifact. UDPXY L3 verified; multicast hardware L4 unverified.

### Recently closed — RStats interface-counter epoch and rollover (L3 VERIFIED)

- Interface recreation establishes a new byte-counter baseline, adds no traffic/history for that transition interval, and resumes deltas on the next sample. 32-bit rollover includes the rollover byte.
- RStats #46677862628, AI docs #46677862796, Process #46677863263/#46677863556 and exact XY-C1 #46677863274 PASS on production SHA `1f7512222029765fbf8d8453d65c484d38230249`, including Build/TRX/artifact.

### Recently closed — MTK ESW PHY power ioctl boolean selectors (L3 VERIFIED)

- Strict 0/1 validation rejects invalid UAPI `power_on`/`is_wan` aliases before PHY MDIO/port selection. Switch CLI #46676526436, AI docs #46676526301 and exact XY-C1 #46676527195 PASS on `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec`, including Build/TRX/artifact.

### Recently closed — OpenVPN signed certificate atomic publication (L3 VERIFIED)

- OpenVPN certificate regression #46674904228 and AI docs #46674904873 PASS on `b51a3fab35c599b998186037ac40f245be9622c0`; production-source XY-C1 #46673329297 on `0c2b951b6caeaf9dec7d5a4672ea2584c3a6b2c3` passed Build/TRX/artifact.

## Verification boundary

- DHCPv6 callback generation-file I/O L3 VERIFIED on product SHA `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`: DHCPv6 IA #46692706361, Process #46692706100, NVRAM #46692706448 and corrected WAN callback #46694667455 PASS; XY-C1 #46692706261 passed Build/TRX/artifact. Test-only descendant #5c6770b passed IA #46694957059, WAN #46694957020, Process #46694956943, NVRAM #46694956939; its XY #46694956923 Build steps were skipped because no firmware input changed. Router L4 NOT VERIFIED.
- USB modem metadata identity finder L3 VERIFIED on source SHA `66acf84a3035812be001469ae00a4689887365f5`: USB #46697595606, WAN callback #46697595475, Process inventory #46697595159, Process umbrella #46697595296, NVRAM #46697595208, AI #46697595217, repaired HTTPD #46698186224 and XY-C1 #46697595444 Build/TRX/artifact PASS. Physical router L4 NOT VERIFIED.
- Networkmap DHCP lease line-boundary fix L3 VERIFIED on production SHA `3039157fa8972b480400eddc46863f357b5f9501`: host/source #46690143777 and NVRAM #46690143794 PASS; XY-C1 #46690143852 passed Build/TRX/artifact upload, artifact size 12,890,790 bytes. Router L4 NOT VERIFIED.
- ttyd detached-start rollback L3 VERIFIED: Process lifecycle umbrella #46688427649 PASS on descendant test SHA `d8f9c95e78c9e0ef712fc7489c354864a79423e9`; production-source XY-C1 #46686358116 PASS on `7638c3e328c91c106e0aeb945b69a3c7f3b36910`, including Build, TRX verification and firmware artifact upload (12,890,676 bytes). Physical router L4 NOT VERIFIED.
- MTD restore decompression cap L3 VERIFIED on `e91678b7c2a2b768f93dc40b552d8ead21268fd4`: host + firmware BusyBox restore regression, AI, Process and XY-C1 Build/TRX/artifact all passed; exact checker-only rerun #46685028018 and HTTPD bounded-extraction contract #46684572654 also passed. Physical router L4 unverified.
- UDPXY request-buffer termination L3 VERIFIED: exact host/source contract #46681521777 and AI docs #46681522746 PASS; production-source XY-C1 #46680927680 on `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c` passed Build, TRX verification and artifact upload. Multicast hardware L4 NOT VERIFIED.
- RStats L3 VERIFIED on exact `1f7512222029765fbf8d8453d65c484d38230249`: RStats #46677862628, AI #46677862796, Process #46677863263/#46677863556, and XY-C1 #46677863274 all PASS including Build/TRX/artifact. MIPS/uClibc live runtime and physical L4 unverified.
- MTK ESW selector L3 VERIFIED on exact production `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec`: Switch CLI #46676526436, AI #46676526301 and XY-C1 #46676527195 PASS including Build/TRX/artifact. Hardware L4 unverified.
- OpenVPN signer L3 VERIFIED: OpenVPN workflow #46674904228 and AI docs #46674904873 PASS on `b51a3fab35c599b998186037ac40f245be9622c0`; production-source XY-C1 #46673329297 on `0c2b951b6caeaf9dec7d5a4672ea2584c3a6b2c3` passed Build/TRX/artifact. Hardware L4 NOT VERIFIED.
- VSFTPD final-ABSENT gate L3 verified on `151d05b953e3a12a8906ee1f20412d3654ac4662`: supporting VSFTPD/Firewall/USB modem/WAN route/Process/Storage checks and XY-C1 #46668809228 Build/TRX/artifact PASS. Hardware L4 NOT VERIFIED.
- No local checkout is available; validation is based on exact-SHA GitHub Actions. MIPS/uClibc runtime and physical-router L4 remain NOT VERIFIED unless explicitly stated.

## Exact first action for the next GPT

1. Read the live `main` SHA and poll the Adbyby config-stability, Process inventory and AI handoff workflows for the corrected caller-regression checkpoint. The prior exact Adbyby run #46708470541 failed at a double-escaped sentinel newline in the fixture; this commit corrects that test-only formatting error. Inspect exact-head results and logs.
2. Finish polling XY-C1 run #46706984560 on production source SHA `31c2119a6cdcd7a3c16cc1e6f17f20f3b11877f2`. At checkpoint time it remained IN_PROGRESS. Require Build XY-C1, TRX verification and artifact upload all SUCCESS to claim Adbyby L3. The Process umbrella #46706984470 and other 31c host workflows listed above PASS.
3. PPP reserved-option tokenization is L3 VERIFIED on `6652aac33d0a48981c09771b34a3e8a59de5a7cc`; USB modem physical-identity discovery is L3 VERIFIED on `66acf84a3035812be001469ae00a4689887365f5`; DHCPv6 callback state-file I/O is L3 VERIFIED on `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`. Do not repeat these slices.
4. After the Adbyby caller regression passes, continue the next independent P1 item in `REFACTOR_ROADMAP.md` (broad RC startup-result propagation / independent service lifecycle rollback). Keep product-source Build/TRX/artifact evidence separate from host-only tests; no hardware L4 claim without device testing.
5. Keep frozen backup `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify or delete it.

## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
