## Current checkpoint — 2026-12-06 UTC

Current `main` at checkpoint: `a00f815df4085087a293488127a9bd3d2c2da59e` (parent `8916c6e7bce1787fe149811bc108611a3894dd4c`). The HTTPD process-status WebUI slice now covers all identified, page-backed status consumers in `web_ex.c`: SCUT/MentoHUST, Shadowsocks aggregate+tunnel, dns2tcp, dnsproxy, SmartDNS, Adbyby, ZeroTier, DDNSTO, FRPC/FRPS, AliyunDrive and DNS Forwarder. Each page distinguishes RUNNING / ABSENT / UNKNOWN; UNKNOWN is neutral, and only confirmed RUNNING is green. The legacy Boolean `pids()` adapter remains unchanged for runtime gates. The Shadowsocks aggregate now short-circuits further `/proc` scans as soon as one candidate is confirmed RUNNING, while continuing past ABSENT/UNKNOWN to avoid false negatives.

- `c18369ad28541dc3b194e7cf47f0844414fb731f` fixed escaped-newline delimiters in the HTTPD Security path-filter checker; its exact-head HTTPD Security, workflow-size guard and five other returned checks completed SUCCESS.
- `de635f5a34389685bc3f046938cf77c9e44c55f6` added a tri-state reducer for the six alternative Shadowsocks proxy processes; exact-head HTTPD Security #47627731315 and workflow-size guard #47627731285 completed SUCCESS.
- `7ed10aaca13627e6c3aaef3f56faf73e18243f1f`, `4935179f690aa11dd3e40b8e3e9aeef72769d048`, `1dfeebd968d1270e5406dd077a02c9b43faa3ee3`, `7d29ac225598204a834b5029358a8a5eb590eda2`, `67c57c914fb9d3dcf218e6f3331ba8314d17c6a1` and `d81c0fd2d7a9296f6c9f15c5f2ce354572c7ccbc` added tested hook/page tri-state contracts for SmartDNS, Adbyby, ZeroTier, DDNSTO, FRPC/FRPS and AliyunDrive respectively.
- `5c355dc85e46665476229b77f8a80c9b0c91dfa7` converts DNS Forwarder to `pids_presence()`, styles UNKNOWN neutrally in `dns-forwarder.asp`, and adds exact hook/page/path-filter assertions to HTTPD Security.
- Exact SHA `8916c6e7bce1787fe149811bc108611a3894dd4c` added the Shadowsocks short-circuit guards. Its HTTPD Security #47628524514 failed in the source checker at AssertionError: ssr-redir; the GNU89 tri-state C regression passed. The failure was in the newly added checker whitespace literal, not production code.
- Follow-up `a00f815df4085087a293488127a9bd3d2c2da59e` corrected that assertion with `chr(9)`/`chr(10)`. Exact-head HTTPD Security #47628570550 SUCCESS (both C regression and source/UI checker); workflow-size guard #47628570515 SUCCESS; AI handoff #47628570481, MiniUPnP UDP #47628570579, NFQUEUE SSDP #47628570497, 802.1x #47628570490 and MiniUPnP select #47628570492 also SUCCESS.
- XY-C1 #47628524608, triggered by source commit `8916c6e`, was still in progress at the last check: Build XY-C1 running, TRX verification and artifact upload pending. No L3 claim.
- Exact SHA `5c355dc85e46665476229b77f8a80c9b0c91dfa7`: HTTPD Security #47628227640 SUCCESS (including GNU89 tri-state C test and source/UI checker); workflow-size guard #47628227718 SUCCESS; process-lifecycle inventory #47628227649 SUCCESS; MiniUPnP select bounds #47628227666, MiniUPnP UDP #47628227612, NFQUEUE SSDP #47628227642, WAN sysfs counter #47628227849, AI handoff #47628227778, 802.1x #47628227621, Inadyn #47628227698, HTTPD shared-file safety #47628227628, AdGuardHome #47628227688, FRP lifecycle #47628227686 and AliyunDrive lifecycle #47628227681 all SUCCESS. No failure was returned in the exact-head run list.
- Still running at the last check on `5c355dc`: XY-C1 #47628227609 (Build XY-C1 in progress; TRX verification and artifact upload pending), NVRAM transaction boundary #47628227677, process inventory/fail-closed #47628227590 and USB storage hotplug #47628227591. No L3 claim for `5c355dc` until Build, TRX and artifact all pass.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only. No physical-router L4 validation has been performed.

## Current repository state

- Latest production source commit: `8916c6e7bce1787fe149811bc108611a3894dd4c`. Current `main` is `50d9414356507bb0e2ceaddc6a3c593048eed1dd`; follow-up commits `a00f815` and `50d9414` change only the HTTPD regression check and handoff metadata, not firmware source.
- Development remains main-only. No feature branches, PRs, force pushes or backup writes. Multi-file work uses complete blobs, one tree and one commit, then a non-forced expected-SHA compare-and-swap.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- GitHub Actions are the available full-repository test/build evidence. Do not claim local MIPS/uClibc builds, firmware flash or physical-device validation unless directly verified.

## Current repository state

- Latest production source baseline at this checkpoint: `8916c6e7bce1787fe149811bc108611a3894dd4c`; exact-head verification pending for its Shadowsocks short-circuit and follow-up checker correction.
- Development remains main-only. No feature branches, PRs, force pushes or backup writes. Multi-file work uses complete blobs, one tree and one commit, then a non-forced expected-SHA compare-and-swap.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only.
- GitHub Actions are the available full-repository test/build evidence. Do not claim local MIPS/uClibc builds, firmware flash or physical-device validation unless directly verified.

## Completed source slice — Preserve hard DHCPv6 hardware-address probe failures

- Commit `c6e9f563180bd925063b30dd4277134975f0a39d` clears errno before each `SIOCGIFHWADDR` probe, ignores expected `ENODEV`/`ENXIO`/`EOPNOTSUPP`/`ENOTTY`, and preserves the first hard failure if no usable link-layer address is found.
- Added GNU89 host regression, source contract and focused DHCPv6/XY-C1 triggers. All 16 exact-SHA push workflows passed; XY-C1 Build, TRX and artifact upload passed. L3 verified for this SHA.

## Completed source slice — Gate single-MAC WAN on CPU VLAN2 setup

- Commit `06d41f08f9cc96c72ce909d558450b0234c3c3f6` merges router-mode single-MAC `create_vlan_iface(IFNAME_MAC, 2, ...)` into `switch_wan_status`, so PID 1 cannot start WAN after CPU VLAN2 creation failure. Earlier switch/PHY errors remain authoritative; AP and non-single-MAC paths are unchanged.
- Local GNU89/`-Werror`/ASan/UBSan regression passed. WAN route #47625781760 and LAN bridge #47625781711 passed; XY-C1 #47625781659 was not yet L3-complete at last check.

## Completed source slice — Keep process inventory UNKNOWN visible in HTTPD

- The fail-closed legacy `pids()` Boolean adapter maps UNKNOWN to true. SCUT and MentoHUST status hooks therefore reported failed `/proc` inventory as a confirmed running daemon, and the pages styled every nonzero status green.
- Hooks now use `pids_presence()` with explicit RUNNING=1 / ABSENT=0 / UNKNOWN=-1. Both WebUI pages use a neutral label for UNKNOWN; only confirmed RUNNING is green.
- Added GNU89/`-Werror` host coverage and an integration source/UI/path-filter check. Exact-head Actions pending.

## Completed source slice — RFC3442 option-121 precedence over legacy option 33

- `2e1d51345a8b71342d99ef96a966dcf30b95a1d0` (parent `28541aa6b127fd59c9c7e5e286d57a8352167e65`) adds `dhcp_lease_effective_legacy_route_list()` and uses it across WAN/IPTV bound and renewal handling. Option 121 suppresses option 33, including malformed option-33 input and present-empty option 121. When option 121 is absent, option 33 retains its normal validation and legacy routing behavior.
- `control_dhcp_routes()` skips stale legacy and Microsoft option route lists when option 121 is authoritative. Regression coverage includes populated and malformed ignored option 33 with option 121 present, plus valid/malformed option 33 fallback behavior when option 121 is absent.
- The source checker, WAN DHCP callback workflow and HTTPD source contract were updated with the production code and C regression in one atomic six-file commit.
- Exact SHA Actions: WAN DHCP callback #47621589916 SUCCESS; HTTPD #47621589999 SUCCESS; WAN route #47621589788 SUCCESS; workflow-size guard #47621589765 SUCCESS; WAN IPv4 connectivity #47621589795 SUCCESS; WAN sysfs counter #47621589806 SUCCESS; AI handoff contract #47621589824 SUCCESS. No failure on these checks.
- Exact XY-C1 #47621589933 was still in progress at last check: Build XY-C1 running, TRX verification and artifact upload pending. L3 is NOT YET VERIFIED for this SHA. No physical-router L4 result is claimed.

## Completed source work — Network interface ioctl errno normalization

- `7c043f0fc7625c3387c591ab17e1b57e4d1d9a1e`: normalize all five `ifconfig()` ioctl failures to positive errno status with EIO fallback while preserving the legacy socket/name `-1` ABI; add a GNU89 sanitizer regression and source contract. Checker-only correction `245278b7f28c615ed648759470ee1b725576fbd3` aligned the old assertion.
- `d7f2a6cbab8f50be74db0be75e797e02073ec6b9`: clear errno before the SIOCGIFFLAGS, SIOCGIFINDEX and SIOCGIFMAP probes so errno-less failures cannot inherit an unrelated stale value; preserve positive errors and use EIO fallback.
- `23579603c5f5cba3d53e1833f37582a3ba48abd4`: extend the same rule to checked MTU, hardware-address and IPv4-address reads. The follow-up `165c0763fdab3996ec19f711f0a87d3c5c88cd8c` scopes the MTU/HW source assertions to the ioctl branch, keeping the distinct close-failure fallback valid.
- `91efb5d746f7d85180eb890894fd946f9e432a15`: clear errno immediately before every remaining network-helper ioctl in `netutils.c` (MTU/MAC setters, VLAN, bridge operations, inventory and bridge-port teardown). Final source inspection found all 27 ioctl call sites immediately preceded by `errno = 0;`.
- `374a27c30c3e3352cea2e0761a37076682923a13` aligns the WAN VLAN static contract with the checked interface-flag probe. The production code in that commit is unchanged.
- Exact host results: Interface IRQ #47611464853 SUCCESS, WAN route #47611464816 SUCCESS and ifconfig IPv4 #47611465074 SUCCESS on `91efb5d`; MTU #47611513318 and hardware-address #47611513354 SUCCESS on checker-only descendant `165c076` (same production tree). Process lifecycle #47611464919 and NVRAM boundary #47611464752 also completed SUCCESS on `91efb5d`.
- Exact XY-C1 run #47611464945 on production source `91efb5d` remains `in_progress`: Build XY-C1 is running; TRX verification and artifact upload are pending. Do not mark L3 passed until all three steps succeed. No physical router was flashed.

## Completed source work — OpenVPN and Optware

### OpenVPN certificate and key lifecycle

- `c7c127bbf1fae3782d78a81c764c08fe4e299e70`: validate direct `openvpn-cert.sh -d` lifetimes as canonical positive decimals in the accepted 1–36500 day range before creating certificate storage or invoking crypto commands.
- `c1d8c93fbc5d456022233609acb16d25b70fe888` and `73827698fe1ec112457196ec9399c26678d9b943`: preserve reused CA/server/client/TLS keys when permission repair fails; discard only material generated by the failing invocation. New weak or uninspectable RSA keys are also removed.
- `580bbb615e7e00a7e81e0102c5f8c5dda9d5a8f5`: stage CSR and CA-certificate output in private sibling directories, validate non-empty output and destination identity, preserve existing destination mode, then publish atomically. Failed or empty OpenSSL output does not destroy an existing last-good certificate.
- `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`: repair the DH target-race implementation/test after the intermediate malformed `1dfd050` commit. A regular file appearing at an initially absent `dh1024.pem` must survive and the operation must fail closed.
- `4b118a53cb89e4caa65f74a34fbb48c7f208ef4e`: keep the CA `ca.srl` counter persistent across client-sign operations and validate it as a safe write target before OpenSSL updates it. Regression models OpenSSL `-CAcreateserial` and proves consecutive signatures advance the counter from `01` to `02`; a serial symlink is rejected without touching its victim.
- Exact OpenVPN certificate workflow #47608261749 completed SUCCESS on SHA `4b118a53cb89e4caa65f74a34fbb48c7f208ef4e`. Earlier DH/certificate workflow #47607787517 and XY-C1 workflow #47607787549 both completed SUCCESS on SHA `49155286e9b10d2c4d38f2c2a6a1d4019bbb7623`. No router was flashed.

### Optware default-hook publication

- `58d02be3b3d49263ce7a0bfaefe261254d8307d1`: fail closed if all 16 private staging-directory candidates already exist. Previously the helper could fall through and write `content` into the last directory even though exclusive `mkdir` had not created/owned it.
- `b0048f8722d0f0130e237f7878973592fac5f90b`: replace the brittle PID-name collision fixture with an injected `mkdir` wrapper that creates and records a directory at each of the 16 exclusive attempts. It asserts every sentinel is preserved, no `content` is written, publication fails, and all fixtures are removed.
- The initial collision test on `58d02be` failed because its fixture constructed the wrong literal PID suffix; that was a test-fixture defect, not a production pass. The deterministic replacement is included in `b0048f8` and has passed the later exact Storage workflow below.

## Completed source work — BusyBox atomic no-clobber rename

- Concurrent source commit `1588f8223365718889a9eb44877d21e33b379bd5` replaces the racy BusyBox `mv -n` precheck/rename sequence with Linux `renameat2(RENAME_NOREPLACE)`, preserves dangling-symlink destination detection, and fails closed rather than falling back to a racy copy path on unsupported cases. It adds a shell race regression and an LD_PRELOAD C concurrency test.
- Follow-up `335d010c6b71e187ec4a3d4e9030ec15e89b170b` adds Linux 4.4 VFS `->rename2` adapters for the firmware's writable filesystem implementations (ext2, vfat, UBIFS, YAFFS2 and JFFS2), allowing the VFS to enforce the no-replace check while parent directories are locked before invoking legacy filesystem rename callbacks.
- `f26640f1fadbb5f0a0e98eb9af9945e6778a1a83` adds `coreutils/mv.c` to the XY-C1 firmware path filter and includes the workflow file itself, ensuring future changes to this source or its trigger contract start a build.
- Exact XY-C1 run #47609124413 on source SHA `335d010c6b71e187ec4a3d4e9030ec15e89b170b` completed SUCCESS: Build XY-C1, TRX output verification and artifact upload all passed. Artifact `XY-C1-firmware-335d010c6b71e187ec4a3d4e9030ec15e89b170b` is 12,951,829 bytes and was unexpired at checkpoint. L3 is verified for that exact BusyBox/filesystem source SHA; no physical router validation was performed.

## Completed source slice — MTD destructive MEMERASE errno boundary

- Base `main` SHA: `a33656a4480600c302feec7efb7a5f06c298684d`; source and regression changes are included in THIS COMMIT.
- `mtd_io_retry_policy.h` now exposes `mtd_io_ioctl_no_retry()` for destructive operations whose completion is ambiguous after EINTR. It clears stale errno, issues exactly one call, preserves the kernel errno and uses EIO only when a failing call leaves errno unset.
- Replaced both raw `MEMERASE` call sites in `trunk/user/mtd_write/src/mtd.c`: the legacy block writer and the full-partition erase callback. `MEMUNLOCK` remains best-effort; its error can no longer contaminate the later erase result.
- New host regression covers errno-less failure after a stale EOPNOTSUPP, real ENOSPC preservation, single-call EINTR, success with stale errno and invalid arguments. The isolated local GNU89/-Werror/ASan/UBSan harness passed. Exact repository Actions are pending for THIS COMMIT.
- The MTD workflow watches the new regression on both push and pull_request and compiles it with ASan/UBSan. The XY-C1 workflow already watches the changed production C file and shared policy header.
- No firmware build, MIPS/uClibc runtime or physical-router L4 result is claimed until exact-head Actions complete.

## Active task

1. Check XY-C1 #47628524608 for production source SHA `8916c6e7bce1787fe149811bc108611a3894dd4c` and #47628227609 for parent source SHA `5c355dc85e46665476229b77f8a80c9b0c91dfa7` once: Build, TRX verification and artifact upload must all succeed before L3 can be claimed. NVRAM transaction boundary #47628227677, process inventory/fail-closed #47628227590 and USB hotplug #47628227591 are now SUCCESS. The follow-up `a00f815` and `50d9414` changed only the checker/handoff, not firmware source.
2. Continue only with a concrete reachable defect and a focused regression. The identified page-backed WebUI process-status hooks are migrated. Do not change `pdnsd_status_hook()` until an actual frontend consumer is proven; its hook string was not located in the inspected WebUI/code-search results. Preserve PPP/L2TP's conservative UNKNOWN-to-PPP_WAIT behavior unless a concrete UI defect is established.
3. Do not re-audit lifecycle areas already marked closed or convert unreferenced legacy helpers.
4. Keep main-only, complete-tree atomic commits, non-forced expected-SHA updates and the backup read-only. Physical-router L4 remains NOT VERIFIED.

## Verification boundary

- Exact SHA `c6e9f563180bd925063b30dd4277134975f0a39d`: 16/16 push workflows SUCCESS; DHCPv6 DUID host/source regression passed; XY-C1 Build, TRX verification and artifact upload passed. L3 verified for this exact SHA only.
- Exact SHA `06d41f08f9cc96c72ce909d558450b0234c3c3f6`: WAN route #47625781760 and LAN bridge #47625781711 passed. XY-C1 #47625781659 was not L3-complete at the last authoritative checkpoint; do not infer an L3 pass from descendants.
- Exact SHA `c18369ad28541dc3b194e7cf47f0844414fb731f`: HTTPD Security #47627553245, workflow-size guard #47627553178, AI handoff #47627553248, MiniUPnP UDP #47627553219, NFQUEUE SSDP #47627553209, 802.1x #47627553255 and MiniUPnP select bounds #47627553288 completed SUCCESS.
- Exact SHA `de635f5a34389685bc3f046938cf77c9e44c55f6`: HTTPD Security #47627731315 and workflow-size guard #47627731285 SUCCESS. XY-C1 was still running at its last check.
- Exact SHA `d81c0fd2d7a9296f6c9f15c5f2ce354572c7ccbc`: HTTPD Security #47628092220 SUCCESS; XY-C1 #47628092302 Build was still in progress with TRX/artifact pending at its last check.
- Exact SHA `5c355dc85e46665476229b77f8a80c9b0c91dfa7`: HTTPD Security #47628227640, workflow-size guard #47628227718, process-lifecycle inventory #47628227649, MiniUPnP select #47628227666, MiniUPnP UDP #47628227612, NFQUEUE SSDP #47628227642, WAN sysfs #47628227849, AI handoff #47628227778, 802.1x #47628227621, Inadyn## Exact first action for the next GPT

Fetch live `main` and exact-head Actions. Check AI handoff run #47628799987 and XY-C1 #47628524608 (source `8916c6e`) plus #47628227609 (source `5c355dc`) Build, TRX verification and artifact upload. Claim L3 only if all three firmware steps succeed on one exact source SHA. Then select one concrete reachable defect and add its focused regression before changing production code. Keep the backup read-only.

## Mandatory handoff checkpoint

Every session MUST perform an end-of-session handoff checkpoint. Every GPT MUST inspect live repository state and exact-head CI before ending. The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS or FAIL is checkpoint information. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.

## Cross-session execution mandate

This repository is one continuous cross-conversation development effort. Recover once, then execute. Use Git data APIs to create all blobs and one complete tree, then create one atomic main commit per logical task. Update `main` through a non-forced compare-and-swap using the exact expected parent SHA. Keep changes atomic and tests attached to the exact source SHA. Do not ask the user what to do next. Do not touch the frozen backup.

Before context exhaustion, finish the current safe slice, commit it, inspect exact-SHA Actions, and leave the next GPT a concrete first action, production SHA, test results and CI boundary.
