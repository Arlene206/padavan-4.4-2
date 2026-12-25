# Cross-session execution mandate

Continue autonomous implementation on `main` only. Startup recovery, branch inventory and protected-backup checks have already been completed. Do not repeat them without drift evidence. Work from the current repository state and implement confirmed defects with regression tests.

For every logical source slice: create all blobs, one complete Git tree and one atomic main commit; update `main` with `force=false` and `expected_sha` equal to the fetched parent. Before context exhaustion, complete the safe slice and preserve an accurate handoff. Never create partial per-file commits, force-push, or modify the protected archival branch. Check GitHub Actions for the exact resulting SHA. PENDING checks do not block independent work. Never claim a compile, firmware build, CI result or hardware validation unless it was observed.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`; default branch: `main`.
- Main immediately before this handoff checkpoint: `e36f15f2ae02ddc0e863bbe50e1eff45bf66326b` (OpenVPN rollback grace plus existing-role preflight compatibility follow-up; exact CI state below).
- Protected backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not update or force-push it.
- This session created the following atomic commits on main: `3b39e8f991c86950845ebcc1772d82b342fc8d3d`, `03b0ad45bf270dece63cb45d128067321e36d4c7`, `df472da615b5abf8ef2f9aa91074bb3b4f6ef77d`, `d2fa178df32564a5dac9fcbec5df9d0b9f94c5e0`, `355605d80c1aa2198ec1ab79178627397b1163fd`, `0b364255830018454e4723dd13fc49b25b98c0c3`, `d4230f8d08f19370c09aae6eb8f13f63dca36e36`, `19f4deb29dde101601040e670a7b399c76927071`, `1e863b061faf15cbe45ba8019c42998399ca313b`, `67e57b36a73daab557ee95d1210ef64d8543a274`, `bab1394b07f518751e1943eb9679749e0beeb46b`, `5a57f22211073316c6ddf979681a38a9ba3518e5`, `ecf2caf1c5f6cb2a52f200c72b31aeeff3c99a04`, and `42329195f3e04f049987da5b564e0c3adcc8fa21`, `4103d762527d82d648ba0a5b9f5c464f05481749`, and `6586cb30309061fbfe68a2947b49c7a4113af2a8`.
- Concurrent commits also landed on main, including wireless restart rollback source/contract work; always re-read main before the next write.
## Completed implementation in this session

### MiniUPnP late-daemon rollback grace — main `2a4546749447f2baaf793811d35c81627da56f22`

- Found the same detached-launch race after the DNSMasq sibling fix: MiniUPnP's failed-start path performed one stop and one immediate process scan after its bounded launcher confirmation. The main commit now routes cleanup through the shared three-pass grace helper while holding the MiniUPnP lifecycle lock; it stops late children and does not treat UNKNOWN as stable absence.
- The exact MiniUPnP lifecycle workflow run #51856030244 was IN_PROGRESS at the last poll. The other workflows on this exact parent SHA were also still starting/running; do not call this change CI-verified yet.


### DNSMasq late-daemon rollback grace window

- Confirmed a lifecycle gap in both failed start_dns_dhcpd() and failed restart_dhcpd(): the launcher-success probe waited for a bounded interval, then rollback issued one DNSMasq stop followed by one immediate process inventory. A daemon child that became visible just after that single ABSENT observation could still be using the replacement configuration while rollback restored the previous generated files and static-ARP set.
- services_ex.c now routes failed-start cleanup through the existing detached_daemon_start_rollback_with_grace_ops() policy. It performs the original full DNSMasq stop, then three one-second process-presence checks; if a late child appears, it repeats the serialized DNSMasq stop. Configuration and ARP rollback remain blocked unless the complete grace window proves ABSENT. An UNKNOWN observation or failed grace wait remains fail-closed, and the launch failure status/errno remains primary.
- The DNSMasq lifecycle workflow now compiles and runs the shared late-daemon rollback policy regression under GNU89, -Werror, ASan and UBSan, and the source-contract checker verifies all DNSMasq callback wiring and exact push/PR path filters.
- Parent main SHA: 78c2a8af9d5e088a7d772a606a05df7b33b5cef9. The source, regression integration, workflow, development log and handoff are in one atomic main commit. Its resulting SHA must be taken from the live main ref after the commit; no self-referential hash is guessed.
- At commit creation, Actions for this exact resulting SHA are PENDING. No XY-C1 L3 firmware or physical-router L4 validation is claimed.


### Main AP bridge-attach rollback

- Source/test/workflow commit: `5dfcaa1adfcc08ddd6aa7a8329dd76a9f491b559` — `fix(wifi): roll back AP when bridge attach fails`.
- Workflow contract correction: `4ca1d84ebe6a596a2d68d7955be37650c65460ea` — `test(wifi): read radio policy in AP rollback contract`.
- Confirmed defect: the 5 GHz and non-MII 2.4 GHz normal AP startup paths could raise the main AP VIF, fail to attach it to `br0`, report startup failure, and leave that VIF administratively up outside the LAN bridge.
- `wireless_bridge_membership_record()` now returns its checked status. Both normal AP startup paths gate subsequent work on the main VIF attach result and immediately compensate on failure.
- The compensation uses `wireless_stop_interface()`: the interface-down request must be confirmed before the bridge detach is attempted. The original bridge-attach error remains the primary result; rollback failure is separately logged.
- RT3352 MII startup already has its own `start_inic_mii()` fail/rollback path and was not changed.
- Added `wireless_radio_bridge_attach_failure_rollback()` policy and `test_main_ap_bridge_attach_failure_rolls_back_interface()` regression coverage for the success no-op, preservation of the attach error, successful compensation, and compensation failure.
- Extended the Wireless radio state workflow source contract to require the ordered 5 GHz and 2.4 GHz rollback paths and the interface-down-before-detach helper.

### Wireless restart stop-failure and startup rollback recovery

- Source slice A: `5df1a9c4cc44d03e336d25c2818a0c32e1ba9e41` — `fix(wifi): shut down partial stop-failure restores`. A failed stop can leave an arbitrary subset of AP/WDS/APCLI interfaces down. The old rollback restored interfaces sequentially but could leave a partially reactivated band running when one restoration failed. The new `wireless_restart_restore_after_stop_failure()` policy compensates by shutting the whole band down again; if that cleanup also fails, it invokes the explicit guest-isolation fail-closed path. All affected 2.4/5 GHz and DBDC peer rollback callers use the wrapper.
- Source slice B: `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e` — `fix(wifi): retry full shutdown after startup failure`. Startup rollback previously attempted a full-band stop only once after an AP/WDS/APCLI or authenticator startup error. If it failed, a non-guest interface could remain active while the caller only applied guest-specific fail-closed handling. `wireless_restart_stop_band_with_retry()` now retries the full-band stop once and reports success only when the retry confirms shutdown; if both attempts fail, the first failure remains the returned status and the existing fail-closed path remains active.
- Tests: `wireless_restart_policy.h` adds the restore/stop/fail-closed and first-stop/retry status policies; `tests/wireless_restart_policy.c` covers successful restoration, failed restore with confirmed full stop, failed full stop escalation, invalid callback tables, retry success, and retry failure with first-error preservation.
- Workflow follow-ups corrected only stale source-contract expectations after the implementation changed the cleanup call sites: `ad095fd737f8821c33055ca05f0cefde27ae4660`, `b6acc09e861fcf60f229a7f9b7f89eaaff1ee7f3`, `2a523823f7756a89e887279f385b827c94009fa1`, and `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7`. No production source was changed by these contract-only descendants.

### 2026-12-25 additional implementation slices

### PID 1 retry-alarm fallback signal responsiveness

- Production defect fixed in `4103d762527d82d648ba0a5b9f5c464f05481749`: when getitimer/setitimer failed, PID 1 fell back to nanosleep while its queued-work wait mask still blocked SIGTERM/SIGQUIT, SIGUSR1, SIGALRM and SIGCHLD. Shutdown, notification dispatch and child reaping could therefore be delayed until the full retry interval expired.
- Fallback polling now temporarily restores PID 1's original signal mask, checks queued work before sleeping, uses at-most-one-second slices, subtracts actual elapsed time (including fractional EINTR remainders), and reblocks the queued-work mask before returning to the main loop.
- Added GNU89 policy regressions for mask restore/reblock semantics, critical signal unblocking, mask-operation failures, bounded poll slices and fractional deadline advancement. The PID 1 workflow's compile/run step passed on `4103d76` under ASan/UBSan.
- The first exact PID 1 workflow #51854167173 failed at the Python source contract only: a stale assertion still required `pid1_signal_alarm_fallback_update_remaining` in init.c. The C test had already passed. Checker-only atomic follow-up `6586cb30309061fbfe68a2947b49c7a4113af2a8` updated the assertion to the elapsed-slice advancement helper; exact PID 1 run #51854284775 PASS and exact HTTPD security run #51854284833 PASS.
- At this checkpoint, unrelated checks on source SHA `4103d76` passed: USB storage #51854167169, NVRAM transaction audit #51854167146, PID 1 mdev #51854167256, PID 1 notification queue #51854167239, DNSMasq #51854167245, DNS Forwarder #51854167154, AP/router mode #51854167171, timezone NVRAM #51854167184, HTTPD #51854167237, Process lifecycle inventory #51854167232 and Process inventory/fail-closed #51854167217. XY-C1 firmware #51854167234 remains in progress at the Build XY-C1 step; TRX verification and artifact upload are still pending. Firmware L3 and physical-router L4 are not claimed.


- `66e834069ded19d6c40c9eada905577155d82d98` exports the existing full-band wireless stop-retry helper and applies it to both 5GHz and 2.4GHz 802.1X startup rollback paths in `start_services_once()`. Boot rollback therefore receives the same retry behavior already used by `restart_wifi_wl/rt()`; one successful retry confirms shutdown, while two failed stops preserve the first cleanup error and retain the existing fatal-startup gate. The public prototype is in `rc.h`.
- `wireless_restart_policy.c` now composes the retry status with `wireless_auth_start_rollback_status()` in regression coverage, including retry-success, retry-failure, and authenticator-stop-error priority. `.github/workflows/wireless-restart-marker.yml` watches `services.c` and `rc.h` and checks the boot call sites. A workflow-only follow-up corrected the checker to match the exported function signature.
- WAN6 reset test coverage was extended for transaction-begin failure (no field reads or close call; output remains zeroed) and native DHCPv6 manual DNS in the unified reset snapshot. The runtime reset snapshot still reads service mode, 6rd mode, DNS mode, address fields, relay data and resolver tuple within a single checked NVRAM generation.
- Earlier completed source slices remain: wireless stop-failure compensation `5df1a9c4cc44d03e336d25c2818a0c32e1ba9e41`; wireless startup full-band retry `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e`; PID1 synchronous shell wait pacing/tracking `c51cb5a91eae1b632ae8176b38e902b010ec4b0b` and `81a2eabb094eb7df75324cc14433c2e9c5739dfd`; WAN6 DNS mode+tuple snapshot `4d41563b1469b55b69bc5c88607228e4fb8cac9b`; and unified WAN6 reset snapshot `7309ec718adb659b7a2e66b126598e4b91bc1a2c`.

## Active task

Latest production changes on main:
- OpenVPN failed-start rollback now uses role-scoped PID-file stop plus shared bounded grace after daemon launch; pre-launch failures retain the no-stop absence-confirmation path.
- Existing OpenVPN server/client roles are preflighted by exact PID-file identity. RUNNING is a no-op, ABSENT permits launch, UNKNOWN/invalid fails closed. Server manager performs this preflight before clearing live VPN leases.
- The preflight policy maps only the stable `PROCESS_PRESENCE_ABSENT/RUNNING/UNKNOWN` values; explicit log labels avoid dependencies on optional global macros.
- Regression coverage includes late-child/second-stop, pre-launch no-stop, sticky UNKNOWN, interrupted wait, and existing-role preflight outcomes. Both OpenVPN source-contract checkers enforce the new ordering.

Exact-head CI snapshot:
Exact push SHA: `e36f15f2ae02ddc0e863bbe50e1eff45bf66326b`
Workflow count: 61
PASS (57): AI handoff documentation contract (#51860876135): PASS; OpenVPN PID-file authority regression (#51860876234): PASS; GPIO button daemon startup and press timing stability regression (#51860876162): PASS; MiniUPnP NFQUEUE SSDP packet framing regression (#51860876227): PASS; MiniUPnP SSDP M-SEARCH header bounds regression (#51860875893): PASS; rstats persistence and signal lifecycle stability regression (#51860875899): PASS; MiniUPnP options parser whitespace and pointer safety (#51860876190): PASS; PID 1 mdev hotplug configuration security regression (#51860875830): PASS; Wireless radio state regression (#51860875820): PASS; Adbyby download and dnsmasq configuration stability regression (#51860876199): PASS; NFS daemon start and reload lifecycle regression (#51860876255): PASS; DNS Forwarder launch path stability regression (#51860875900): PASS; DDNSTO lifecycle stability regression (#51860876142): PASS; FRP asynchronous startup lifecycle regression (#51860876240): PASS; HTTPD daemon lifecycle stability (#51860875851): PASS; WAN route operation status regression (#51860875884): PASS; AP/router mode checked-consumer regression (#51860876261): PASS; AliDDNS signed API transport security regression (#51860875868): PASS; IPv6 service-type checked-read regression (#51860875910): PASS; PID 1 notification queue stability regression (#51860876122): PASS; WAN IPv4 connectivity status regression (#51860876396): PASS; OpenVPN client credential staging regression (#51860875877): PASS; USB modem WDM/NDIS physical identity stability (#51860876250): PASS; iNIC signal lifecycle stability regression (#51860876231): PASS; EEPROM MTD exact-read and NAND logical read/write bad-block mapping policy (#51860876330): PASS; PPP options file stability (#51860875887): PASS; DNSMasq split-DNS reload regression (#51860876279): PASS; detect_internet signal lifecycle stability regression (#51860875836): PASS; AliyunDrive WebDAV lifecycle stability regression (#51860876409): PASS; Wireless restart NVRAM marker failure regression (#51860876186): PASS; ZeroTier lifecycle stability regression (#51860876258): PASS; AP-client association status regression (#51860876376): PASS; DNSMasq lifecycle stability regression (#51860876148): PASS; networkmap signal lifecycle stability regression (#51860876169): PASS; LAN bridge and wireless settle wait regression (#51860876150): PASS; 802.1x event-loop, descriptor and RADIUS safety (#51860876406): PASS; detect_link signal lifecycle stability regression (#51860876338): PASS; infosvr packet and signal lifecycle stability regression (#51860876431): PASS; vsftpd configuration publication stability regression (#51860876390): PASS; WAN DHCP callback state stability regression (#51860876284): PASS; AdGuardHome config security regression (#51860876363): PASS; MiniUPnP UDP datagram receive framing regression (#51860876375): PASS; Manual DDNS hostname result failure regression (#51860876379): PASS; Crond daemon lifecycle stability regression (#51860876289): PASS; Telnetd lifecycle serialization regression (#51860876232): PASS; Samba share configuration stability regression (#51860876348): PASS; HTTPD Authentication and Security Regression (#51860876256): PASS; MiniUPnP network and lease text input safety (#51860876369): PASS; miniupnpd atomic configuration publication regression (#51860876435): PASS; Inadyn fail-closed lifecycle regression (#51860876225): PASS; Process lifecycle inventory - e36f15f2ae02ddc0e863bbe50e1eff45bf66326b (#51860876266): PASS; Router mode NVRAM update failure regression (#51860876185): PASS; MiniUPnP select descriptor bounds regression (#51860875857): PASS; Firewall Startup Stability Regression (#51860876412): PASS; watchdog signal lifecycle stability regression (#51860876347): PASS; Process inventory and lifecycle fail-closed regression (#51860875906): PASS; NVRAM transaction boundary audit (#51860876355): PASS
FAIL (1): VPN server lifecycle stability regression (#51860876198): FAIL
PENDING (3): USB storage hotplug stability regression (#51860876334): PENDING/in_progress; Wireless DBDC production cross-build (#51860876455): PENDING/in_progress; XY-C1 Firmware Validation (#51860876346): PENDING/in_progress
Other completed (0): none

L3 target Build/TRX/artifact validation and L4 physical-router behavior remain NOT VERIFIED unless a same-SHA run explicitly proves them.

## Exact-SHA verification

### MiniUPnP checker correction `2f3583686535143c63b7e32fe77d127c40913828`

- MiniUPnP atomic configuration publication #51856817531: PASS, including both firewall backend builds and the corrected independent source checker.
- Process inventory/lifecycle regression #51856817529: PASS. AI handoff #51856817586 and HTTPD authentication/security #51856817595: PASS. All attached MiniUPnP unit tests on that SHA completed PASS.

### FTP rollback grace `53a5ef5ee412de42a64d0c551ba680e807668a01`

- VSFTPD configuration publication #51857225281: QUEUED at the last poll. Storage checked-enable #51857225266 and other attached workflows were also QUEUED. No FTP CI result is recorded yet.


### MiniUPnP checker correction `2f3583686535143c63b7e32fe77d127c40913828`

- MiniUPnP atomic configuration publication run #51856817531: PASS. This run compiled both iptables and nftables backends, then passed the independent lifecycle-lock source checker after the second stale one-shot assertion was replaced.
- AI handoff documentation #51856817586: PASS; HTTPD Authentication and Security #51856817595: PASS; attached MiniUPnP parser/SSDP/UDP/select tests #51856817558, #51856817574, #51856817557, #51856817616, #51856817626 and #51856817500: PASS.
- Process inventory/lifecycle regression #51856817529 was IN_PROGRESS at the last poll. It is not recorded as PASS.


### Inadyn rollback grace source checkpoint 5b33c957dc20cc09098734a4fa7e4afa9eeee7a5

- Inadyn fail-closed lifecycle regression #51856670174: PASS; includes the shared detached-daemon late-child/UNKNOWN C regression and updated production source contract.
- MiniUPnP daemon lifecycle signal regression #51856670170: PASS; AI handoff documentation #51856670146: PASS; workflow-size guard #51856670196: PASS.
- Process lifecycle inventory #51856670299 and DNSMasq lifecycle #51856670166 were IN_PROGRESS at the last poll. MiniUPnP atomic configuration #51856670157 was QUEUED. These are not PASS results.
- The earlier MiniUPnP atomic configuration run #51856406541 on 0de0f22 failed at the second stale source contract; its line-222 correction is committed in the current checkpoint and awaits exact-SHA rerun.

### Previous main checkpoint `f6484d2ba26abec870b3b8fe371a61a1bcf85b7e`

- DNSMasq lifecycle run #51855596121: PASS, including the shared detached-daemon rollback-grace C regression and DNSMasq source checker.
- Process lifecycle inventory #51855596109: PASS; workflow-size guard #51855596018: PASS; AI handoff documentation #51855596309: PASS.
- XY-C1 #51855595870 was still at Build XY-C1 when last polled; DBDC #51855596060 and LAN bridge/wireless #51855596000 were IN_PROGRESS. No firmware L3 claim.

### Current MiniUPnP parent checkpoint `2a4546749447f2baaf793811d35c81627da56f22`

- MiniUPnP daemon lifecycle run #51856030244: IN_PROGRESS at the last poll. Its focused workflow now includes the shared rollback-grace C regression and a source contract for MiniUPnP's callbacks, 1U/3U grace window and fail-closed restore decision.
- DNSMasq lifecycle #51856030261 and AI handoff docs #51856030299 were IN_PROGRESS at the last poll. LAN bridge/wireless #51856030219 completed SUCCESS. The XY-C1 and DBDC exact-parent runs were IN_PROGRESS; no L3 claim.


### Current wireless rollback source and checker lineage

- `ad095fd737f8821c33055ca05f0cefde27ae4660` is the workflow-contract follow-up for source SHA `5df1a9c4cc44d03e336d25c2818a0c32e1ba9e41`. Exact Wireless restart regression run `51846003038` PASSed, including the C policy regression and the new partial-stop rollback source contract. Workflow-size guard `51846003061`, AI docs `51846003062`, and HTTPD security `51846003100` were checked; the HTTPD result at the checkpoint was still pending and must not be represented as pass here.
- `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e` contains the startup full-band stop retry source, policy, tests, and workflow assertion. Its first exact Wireless restart run `51846326003` and Wireless radio state run `51846325994` failed in later Python source contracts after the focused C policy regression had passed. The failures were stale checker expectations for the wrapped cleanup operations, not evidence of a C test failure.
- Contract corrections were made in atomic workflow-only descendants. `b6acc09e861fcf60f229a7f9b7f89eaaff1ee7f3` corrected the expected initial+retry call count; `2a523823f7756a89e887279f385b827c94009fa1` updated the remaining restart cleanup expectations. Exact Wireless restart run `51846439399` on `2a523...` PASSed; its AI handoff `51846439377`, workflow-size guard `51846439327`, and HTTPD security `51846439296` also PASSed.
- `6e1fca5dcf606429d4966b2b250ad11e8d27a7b7` corrected the corresponding startup cleanup matcher in `.github/workflows/wireless-radio-state.yml`. Exact Wireless radio state run `51846645857` PASSed, as did HTTPD `51846645774`, AI handoff `51846645813`, and workflow-size guard `51846645894`.
- Exact production-source DBDC run `51846326014` still had MT7615 and MT7915 cross-build jobs IN_PROGRESS at the last poll. Exact production-source XY-C1 run `51846326010` still had Build XY-C1 IN_PROGRESS. No L3 claim is made until Build, TRX verification, and artifact upload all PASS on one exact production source SHA.
- The XY-C1 run `51846645803` on workflow-only SHA `6e1fca5...` completed SUCCESS as host-only validation; Build XY-C1, TRX verification and artifact upload were SKIPPED. It is not a production firmware build.


### Source commit `5dfcaa1adfcc08ddd6aa7a8329dd76a9f491b559`

- The C wireless radio/interface policy regression compiled and ran successfully; it printed `Wireless radio and interface lifecycle policies: PASS`.
- First Wireless radio state workflow run `51839475331` FAILED later in its Python source-contract step because the newly added assertion used `policy` and `test`, which in that block refer to the guest-schedule files rather than the radio policy header/test.
- This was a test-harness variable-scope defect, not a production or C policy-test failure. The source assertion was corrected in the next commit to read dedicated `radio_policy` and `radio_test` files.
- Other observed runs on this SHA passed: Wireless restart marker `51839475316`, AP/router checked-consumer regression `51839475283`, iNIC signal lifecycle `51839475288`, watchdog signal lifecycle `51839475294`, USB modem physical identity `51839475277`, HTTPD security `51839475326`, AI handoff docs `51839475297`, workflow size guard `51839475212`, process lifecycle inventory `51839475305`, process inventory/fail-closed `51839475298`, and NVRAM transaction audit `51839475269`.
- At the last poll, XY-C1 validation `51839475299` and Wireless DBDC production cross-build `51839475309` were still IN_PROGRESS. DBDC contains separate MT7615 and MT7915 board jobs. Poll their final results before treating either target build as verified.

### Workflow correction commit `4ca1d84ebe6a596a2d68d7955be37650c65460ea`

- Wireless radio state regression `51839609978`: PASS, including the new bridge-attach regression and source contract.
- GitHub Actions workflow file size guard `51839610000`: PASS.
- AI handoff documentation contract `51839610005`: PASS.
- HTTPD authentication/security regression `51839609995`: PASS.
- XY-C1 run `51839609997` completed SUCCESS as a host-only validation. The firmware build, TRX verification and artifact upload steps were SKIPPED because this workflow-only follow-up commit contained no production firmware input change; do not count this as an L3 build.

## Verification boundary

- The production-source wireless rollback slice `d51cbd3be73ae413caf1119cd0a44aaaf4b1be1e` has exact DBDC (MT7615 + MT7915) and XY-C1 cross-build/TRX/artifact PASS records listed above. These firmware results do not apply to later production changes.
- The PID1 and previous wireless restart regression PASS records are exact-run references, not proof that the newest boot-startup retry commit has completed CI.
- The WAN6 reset source has transaction-generation, partial-read, close-failure, begin-failure, and native DHCPv6 manual DNS regression cases. The latest test commit Actions must be checked before marking this slice complete.
- Do not claim a firmware build for the newest boot rollback changes until the exact latest SHA has a successful production build job. No physical router validation was performed; L4 remains NOT VERIFIED.

## Production firmware and hardware evidence

- IPTV bridge-preflight production fix is `d957446ed3c2304c0b473d81758d887ab48386e7`. XY-C1 validation run `51837250359` completed SUCCESS with Build, TRX verification and artifact upload all successful. Artifact `17869146140` is 13,030,210 bytes.
- Previous confirmed L3 baseline on `3b277fbaab8ca63717039dbcacec90a0b6caa1da`: XY-C1 Build/TRX/upload passed in run `51831220389`, artifact `17865658984` (13,030,570 bytes, SHA-256 `64fbdc8931dbd5acad7394d3d2495ba49e0a65ddd5976cb0ad7e6aeda2c316d0`). The same SHA passed IPv6 service-type and GNU89/Werror/ASan/UBSan WAN6 startup-snapshot validation in run `51831220431`.
- Physical-router L4 validation remains NOT VERIFIED. The GitHub Actions policy tests and build jobs are not a substitute for a physical-router test.

## Exact first action for the next GPT

1. Inspect failures and pending checks above for exact push SHA `e36f15f2ae02ddc0e863bbe50e1eff45bf66326b`. Require OpenVPN client-secret and VPN server lifecycle workflows to PASS on that SHA; repair the first causal failure without weakening regression checks.
2. Check XY-C1 Build, TRX verification and artifact upload on the same production SHA; do not claim L3 from host tests alone.
3. After exact-head OpenVPN CI passes, continue to another independent remaining failed-start rollback path. Do not reopen completed DNSMasq, MiniUPnP, DNS Forwarder, Inadyn, FTP, storage, Samba/nmbd or PPPD work.
4. L4 remains NOT VERIFIED until physical-router testing is recorded.

## Mandatory handoff checkpoint

At every future handoff, inspect the live repository state and compare it with this file. The checkpoint is mandatory; a document edit is conditional. If the next action and all checkpoint facts remain accurate, do not create a documentation-only commit.


Protected backup branch HEAD: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify this branch.
