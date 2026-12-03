## 2026-12-03 — Restore ZeroTier after firmware-update abort

- Added APP_ZEROTIER tri-state snapshot/rollback using the launcher’s exact executable identity, `zerotier-one`. The script verifies `/proc/PID/exe`, argv and process start-time identity; the firmware path now snapshots that name before teardown and restores through `start_zerotier()`, retaining its checked NVRAM enable gate.
- Extended the complete snapshot baseline, reverse teardown-order regression and both firmware rollback source contracts to require the ZeroTier slot, daemon identity and starter.
- Exact parent-head Actions were queued/pending when this slice was prepared. Inspect the new commit’s exact-SHA runs before claiming verification. No local build or physical-router test was performed; hardware L4 remains unverified.

---
## 2026-12-03 — Restore TTYD after firmware-update abort

- Added an APP_TTYD tri-state process snapshot before firmware teardown using the script's exact daemon identity, `ttyd`. On abort, the existing restore policy restarts only an originally running, currently absent daemon through `start_ttyd()`, which retains the checked NVRAM gate and startup postcondition checks.
- Added the TTYD slot to the complete-snapshot baseline and reverse-teardown policy test. The Process lifecycle workflow now checks the snapshot identity, build-option gate, restore callback and test linkage.
- The exact parent-head Actions had not reached terminal status when this slice was prepared; inspect the new commit's Actions before treating the regression or firmware build as verified. No local build or physical-router test was performed; hardware L4 remains unverified.

---
## 2026-12-03 — Fix VPN client rollback declaration and close exact-head firmware validation

- Production source commit `b2a06efddbe424514ac18023923f003e279f1e01` adds the required static forward declaration for `restart_vpn_client_locked()` before the WAN/process-lifecycle wrapper calls it. The XY-C1 compiler had reported an implicit declaration and then rejected the later static definition; this is fixed in source, not hidden by a test-only change.
- Exact production-source Actions run #47052499104 on SHA `b2a06efddbe424514ac18023923f003e279f1e01` completed SUCCESS. `Build XY-C1`, `Verify TRX output`, and artifact upload all succeeded. Artifact `XY-C1-firmware-b2a06efddbe424514ac18023923f003e279f1e01`, ID `15693783439`, size 12,912,251 bytes. L3 is verified for this source tree; physical-router L4 remains unverified.
- Added a sequence of test-only fixes for stale VPN source checkers whose unrestricted signature search confused forward-declaration suffixes with function definitions. The VPN lifecycle source parser now handles complete identifier boundaries, prototype skipping, C line/block comments, and legacy K&R parameter declarations. Latest VPN server lifecycle regression #47054241108 is SUCCESS on current main `476ef557e077ab5abdcc927f9316f59ca9f591fc`.
- Process inventory and lifecycle fail-closed #47052499269 is SUCCESS on the production-source SHA; Process lifecycle regression #47052775550 is SUCCESS on `f27d5bae2d44a1040b15ab24bf9407ff7f9cc723`. The latter is not being misreported as a result for a different process-lifecycle implementation; following commits changed only the VPN checker.
- Other exact-source b2 checks observed PASS: DNSMasq #47052499256, Firewall #47052499229, WAN route status #47052499116, HTTPD security #47052499194, AP/router mode #47052499159, PPP options #47052499246, and NVRAM transaction audit #47052499189.
- Main checkpoint before this documentation commit: `476ef557e077ab5abdcc927f9316f59ca9f591fc`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. No local checkout/compiler or physical router was available.
- Next P1 task: fix `flash_firmware()` abort rollback after the pre-`stop_misc()` teardown stages. Inventory exact pre-stop daemon identity and NVRAM-aware start hooks; snapshot tri-state and restore only daemons confirmed active. Do not blindly restart all optional services.

---

## 2026-12-03 — P1 firmware rollback and lifecycle validation

- Main checkpoint before this record: `d5899a6cbe21fe8c02dbc69a52fb45f10e4a98d2`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Latest production-source checkpoint: `d5899a6cbe21fe8c02dbc69a52fb45f10e4a98d2`.
- Confirmed source changes in this workstream: checked `detect_wan` snapshot/restore during firmware-update abort, shared VPN-server `xl2tpd` recovery after incomplete teardown, and PID 1 discarded-status checker hardening. The latest source also restores the VPN client after a partial firmware-stop failure.
- Exact-run observations: Process #47049624759 completed/success; PID 1 mdev #47049323462 completed/success; XY-C1 #47048323254 completed/success; VPN server #47049087972 completed/success. Each result is tied to its recorded head SHA.
- No local tests, MIPS build, or hardware test were run. Do not claim L3/L4 beyond the exact CI artifact evidence.
---

## 2026-12-02 — WAN abort monitor restoration and PID 1 initializer result contract

- Completed the WAN gateway-ARP monitor recovery path: `detect_wan` is snapshotted before `stop_misc()` and restored after firmware-update abort only if it had been running. Restoration uses current checked WAN identity/protocol and the same idempotent process-postcondition helper as normal WAN-up.
- `gw_arp_ping` read failure remains explicit; modem and non-DHCP WANs do not start the optional detector.
- Fixed the WAN source checker’s status-aggregation range after observing the exact failure on the earlier commit. The checker now anchors at the route-status merge statement. Follow-up commit: `aa41baa394980a4b2cce5e484575e751df1cda73`.
- Added a PID 1 source-contract check so integer-returning initializers cannot be called as bare statements and silently discard their return status. The source was patched in the same logical task if an unhandled integer-returning call was present; current scan: no remaining bare calls among init_time/init_nodes/init_mdev/init_sysctl.
- Main at checkpoint: `b8e1238da1a8ae08480638390858e8b92efe90f1`. Exact workflow states at checkpoint:
- Current main `b8e1238da1a8ae08480638390858e8b92efe90f1`: #47048344892 Process inventory and lifecycle fail-closed regression=queued.
- WAN checker fix `aa41baa394980a4b2cce5e484575e751df1cda73`: #47047005930 WAN route operation status regression=success.
- XY-C1 source baseline `4cab3a9928e24ca78b25caee2716ba9b13de37e3`: #47044551009 rstats persistence and signal lifecycle stability regression=success; #47044550670 IPv6 service-type checked-read regression=success; #47044550819 watchdog signal lifecycle stability regression=success; #47044550763 infosvr packet and signal lifecycle stability regression=success; #47044550662 RC kernel console loglevel NVRAM failure regression=success; #47044550600 PID 1 notification queue stability regression=success; #47044550936 Router mode NVRAM update failure regression=success; #47044550669 EEPROM MTD exact-read and NAND logical read/write bad-block mapping policy=success; #47044550764 Adbyby download and dnsmasq configuration stability regression=success; #47044550752 AdGuardHome config security regression=success; #47044551005 vsftpd configuration publication stability regression=success; #47044550796 DNS Forwarder launch path stability regression=success; #47044551016 Inadyn fail-closed lifecycle regression=success; #47044550823 DDNSTO lifecycle stability regression=success; #47044550806 Router runtime NVRAM reset failure regression=success; #47044550681 iNIC signal lifecycle stability regression=success; #47044550606 Wireless radio state regression=success; #47044550750 FRP asynchronous startup lifecycle regression=success; #47044550919 GPIO button daemon startup and press timing stability regression=success; #47044551071 detect_internet signal lifecycle stability regression=success; #47044550856 HTTPD daemon lifecycle stability=success; #47044550772 Telnetd lifecycle serialization regression=success; #47044550921 WAN gateway ARP probe socket stability regression=success; #47044551086 detect_link signal lifecycle stability regression=success; #47044551542 OpenVPN client credential staging regression=success; #47044551004 HTTPD Authentication and Security Regression=failure; #47044550959 RC timezone environment NVRAM failure regression=success; #47044551055 AP/router mode checked-consumer regression=success; #47044551006 miniupnpd atomic configuration publication regression=success; #47044550727 Process lifecycle inventory - 4cab3a9928e24ca78b25caee2716ba9b13de37e3=success; #47044550939 Manual DDNS hostname result failure regression=success; #47044551061 ZeroTier lifecycle stability regression=success; #47044551029 USB modem WDM/NDIS physical identity stability=success; #47044551011 DNSMasq lifecycle stability regression=success; #47044550979 NFS daemon start and reload lifecycle regression=success; #47044550923 WAN route operation status regression=success; #47044550840 VPN server lifecycle stability regression=success; #47044550986 Samba share configuration stability regression=success; #47044551019 Crond daemon lifecycle stability regression=success; #47044551158 networkmap signal lifecycle stability regression=success; #47044550956 Firewall Startup Stability Regression=success; #47044550932 AliDDNS signed API transport security regression=success; #47044551246 Process inventory and lifecycle fail-closed regression=failure; #47044551419 SkipDBv2 Regression=success; #47044551089 AliyunDrive WebDAV lifecycle stability regression=success; #47044550947 USB storage hotplug stability regression=failure; #47044550966 NVRAM transaction boundary audit=success; #47044550874 WAN DHCP callback state stability regression=success; #47044550837 XY-C1 Firmware Validation=success. Its earlier exact firmware validation #47044550837 was recorded as Build/TRX/artifact PASS; do not extend L3 to later code without a matching firmware run.
- The earlier XY-C1 firmware-validation PASS is limited to SHA `4cab3a9928e24ca78b25caee2716ba9b13de37e3`; no later source tree is claimed as firmware-L3 verified. No physical hardware validation; L4 NOT VERIFIED.

---

## 2026-12-03 — Restore guest-isolation workflow dependency contract

- Beijing checkpoint time (UTC+8): 2026-12-03T13:50:34. This commit adds the guest isolation policy header and regression source back to the Wireless workflow's explicit source-path contract tuple. Both paths were still present in actual push and pull-request filters; the missing tuple entries had weakened the guard against future trigger omissions.
- The inline workflow checker continues to run the dedicated `check_guest_lan_isolation_status.py` source contract. This change does not alter firmware source.
- Local test execution was NOT RUN (no local checkout). Exact-head Wireless and AI documentation Actions are PENDING for THIS COMMIT.
---

## 2026-12-03 — Align shutdown recovery contracts with shared firmware-abort helper

- Commit `0231906ea829275b773c34cbb77e184ead9bc2b2` updates the Process lifecycle, USB storage and HTTPD consumers to assert the shared watchdog/GPIO/optional-SkipDBv2 recovery helper rather than old inline watchdog-only logic.
- At the last exact-head observation, AI handoff docs #47045377563 and workflow-size guard #47045377476 passed. Process #47045377616, HTTPD #47045377637, USB storage #47045377510 and XY-C1 #47045377552 were IN_PROGRESS. No latest-source firmware L3 claim.
---

## 2026-12-03 — Restore SkipDBv2 after firmware-update abort

- Source commit `4cab3a9928e24ca78b25caee2716ba9b13de37e3` extends firmware-abort recovery to restart optional SkipDBv2 through the checked `start_skipdbv2()` path while preserving the original preparation errno.
- SkipDBv2 #47044551419, GPIO button #47044550919 and Process inventory #47044550727 passed. Process lifecycle #47044551246 and HTTPD #47044551004 failed stale checker contracts; USB storage #47044550947 and XY-C1 #47044550837 were in progress before downstream contract correction.
---

## 2026-12-03 — Pin checked AP DHCP guest-isolation state

- Commit `d33c60f12685223430404c8ef6e276b2e795c605` strengthens the guest-isolation source checker to require checked AP DHCP reads, failure reporting, fail-closed fallback and the dedicated unknown-state regression.
- Wireless #47043668459 passed. Process #47043668510 failed on the then-stale firmware-abort checker.
---

## 2026-12-03 — Restore watchdog and GPIO button after firmware-update abort

- Commit `6b307b41aba193c2b3cafc077fb0c4958afbe6d5` adds a shared recovery helper on all four abort paths after `stop_misc()` is attempted; the initiating errno remains authoritative.
- GPIO #47043608926 passed. XY-C1 #47043608476, USB storage #47043608659 and HTTPD #47043608857 exposed stale checker assumptions, subsequently corrected by descendant commits.
---

## 2026-12-03 — Report unknown AP DHCP state in guest isolation

- Commit `efea440aa270502285e323dc9721d74ce8537991` replaces the unchecked AP DHCP boolean read with a checked selector, records read failures, and retains fail-closed drop-all INPUT behavior. Added `test_unknown_ap_dhcp_state_is_reported_and_dropped`.
- Process #47043008090 passed. Wireless #47043004682 was an empty failed run with no jobs; descendant Wireless #47044550606 passed. Commit `0285b39d46829ef069dc7f32ce42200c8482b00e` had removed new path-contract tuple entries, restored by this checkpoint.
---

## 2026-12-03 — Preserve LAN gateway when DHCP selector is unknown

- Commit `8752bf59ed8bedcf1fbc2827981c1d3eaeabb53e` makes runtime LAN gateway publication use checked DHCP server state and abort before metadata publication on UNKNOWN, avoiding an unintended switch from the lease gateway to static LAN address.
- Regression covers AP independence, DHCP/static choice, EIO and ENODEV. WAN DHCP callback #47042483208, Process #47042483318, AP/router mode #47042483205 and XY-C1 #47042483340 passed on this source SHA. Later product changes require their own L3 validation.
---

## 2026-12-02 — XY-C1 firmware build and TRX verification completed

- XY-C1 run #47040727386 on source/workflow checkpoint `37845ef252721770416ad72d5d6acd4abd740fd4` completed SUCCESS (GitHub Actions updated 2026-12-03T05:20:30Z). Host regression steps, production-input detection, `Build XY-C1`, `Verify TRX output`, and artifact upload all passed.
- Uploaded firmware artifact: `XY-C1-firmware-37845ef252721770416ad72d5d6acd4abd740fd4`, artifact ID `15688249960`, 12,911,174 bytes.
- Compared `37845ef...` with current pre-documentation main `19da89e81ce57b30c541f6d47d8f1754cff6c657`: the three descendant commits changed only `.github/workflows/nfsd-start-stability.yml`, `.github/workflows/watchdog-signal-stability.yml`, `SESSION_HANDOFF.md`, and `dev_log.md`. No production-source files changed, so the XY-C1 build validates the same production-source tree as main. Firmware L3 is VERIFIED for the source tree containing the PID 1 console-status fixes, NFS IPv4/IPv6 export ACL hardening, and CPU-watchdog restart policy.
- Exact supporting host checks: NFS daemon start/reload #47040152414 PASS on `e485c34248c9b5d35cffe6f45bc4a624164558d0`; NFS XY-trigger contract #47040874238 PASS on `11e9c6c89b8d84aa206e0531e0f46a95b1ef84cd`; watchdog signal lifecycle #47041216501 PASS on `0231381ce7c0e4c3869dcac1a5b89df05e4598b5`; AI handoff documentation contract #47041606668 PASS on main `19da89e...`. The same main SHA also passed MiniUPnP NFQUEUE packet framing #47041606619, UDP datagram receive framing #47041606592, select descriptor bounds #47041606679, and 802.1x event-loop signal/descriptor safety #47041606601.
- The first NFS policy run exposed an authoring error in two test-only C NUL literals (multi-character `'\\0'`); the follow-up changed them to the correct `'\0'`. The corrected NFS exact-source run #47040152414 passed GNU89/`-Werror` IPv4/IPv6 policy compilation and execution, NFS start/reload checks, and the sanitizer-backed shared wait-policy regression.
- Current main before this checkpoint was `19da89e81ce57b30c541f6d47d8f1754cff6c657`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. Firmware L3 is verified by the same-production-tree comparison and completed Build/TRX/artifact run; physical-router/hardware L4 remains NOT VERIFIED. No local target build or physical-router test was performed.

---

## 2026-12-03 — Reject embedded-IPv4 NFS ACL forms and close the XY-C1 trigger gap

- NFS IPv6 export ACL formatting now rejects IPv4-mapped and deprecated IPv4-compatible addresses before applying the firmware's /48–/64 LAN prefix. Accepting these address forms and applying a broad IPv6 prefix could authorize clients outside the represented IPv4 endpoint.
- Regression cases cover dotted-decimal and hexadecimal spellings for mapped and deprecated-compatible addresses and verify rejected calls leave the output ACL empty. Source/test commits: `d4a568c7c81bf99c22a045b5d3601284dcb3d2ed` and `e485c34248c9b5d35cffe6f45bc4a624164558d0`.
- The exact NFS lifecycle workflow #47040152414 passed on `e485c34248c9b5d35cffe6f45bc4a624164558d0`, including compilation/execution of the IPv4/IPv6 export ACL policy regression. The same NFS lifecycle workflow #47040874238 passed on trigger-fix SHA `37845ef252721770416ad72d5d6acd4abd740fd4`.
- Review found that XY-C1 production-input filtering omitted the NFS policy header and test. Commit `37845ef252721770416ad72d5d6acd4abd740fd4` adds both exact paths; `11e9c6c89b8d84aa206e0531e0f46a95b1ef84cd` adds an NFS workflow assertion to prevent regression. Commit `0231381ce7c0e4c3869dcac1a5b89df05e4598b5` extends the same source-filter contract to `services.c` and the CPU-watchdog policy/test.
- XY-C1 run #47040727386 on `37845ef252721770416ad72d5d6acd4abd740fd4` passed host regressions and production-input detection; Build XY-C1 remained IN_PROGRESS and TRX/artifact steps PENDING at the last poll. Firmware L3 is NOT VERIFIED until Build, TRX verification and artifact upload all succeed on the same run.
- Current main before the next documentation checkpoint was `0231381ce7c0e4c3869dcac1a5b89df05e4598b5`. Exact-main watchdog signal lifecycle #47041216501, AI handoff #47041216511 and workflow-size guard #47041216560 all passed. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; no physical-router L4 validation was performed.

---

## 2026-12-02 — Fence daemon process identity across procfs generations

- SmartDNS's process identity now brackets `/proc/PID/exe` and NUL-delimited argv reads with matching `/proc/PID/stat` start-time observations. A PID recycled between those reads returns UNKNOWN instead of combining old executable metadata with the replacement argv. The regression forces PID reuse mid-read and verifies no signal is emitted. Follow-ups restored the confirmed-absence helper, made the race marker filesystem-backed so it survives command substitution, fixed the SmartDNS checker function boundary, and moved the DNSMasq checker assertion to the extracted start-time reader.
- AliDDNS keeper identity now uses the same pre/post start-time fence around argv inspection. Its race fixture changes the procfs generation while the NUL-to-LF conversion runs in command substitution; the helper returns UNKNOWN. A later slice tightens the task-state whitelist and rejects an invalid `Q` state.
- ZeroTier process identity now rejects non-kernel task-state bytes and treats malformed procfs identity as UNKNOWN; the test asserts stop emits no signal and does not wait. The earlier start-time fencing and checker escape correction are in the parent chain.
- Corrected exact-head evidence: SmartDNS DNSMasq #47023739377, Process lifecycle #47023739421, Process inventory #47023739358 and USB storage #47023739468 PASS on `f1b1a9c1b408c9126262e7592ce9914e2fb2326e`; AliDDNS #47023647999, HTTPD #47023647960 and Process inventory #47023647891 PASS on `dbc04c149662169880d99fdbc42302e750e32c00`; ZeroTier #47023880578, Process inventory #47023880512 and WAN route #47023880590 PASS on `4f73126b98def515f9731ab1190f65f69bdcf6d1`.
- Exact latest production-source XY-C1 #47023880707 on `4f73126b98def515f9731ab1190f65f69bdcf6d1` remained IN_PROGRESS during setup/ccache, before Build XY-C1; TRX verification and artifact upload were PENDING. No firmware L3 or hardware L4 claim. No local cross-build or physical-router test was performed.
- Main before this checkpoint commit: `4f73126b98def515f9731ab1190f65f69bdcf6d1`; backup remained `72f4f157a084f8184b9597ca5bf334b8080e5807`. Earlier checker/fixture failures were corrected on descendant commits; the PASS entries above identify the exact successful SHAs.

---

## 2026-12-02 — RC notification queue hardening and validation

- Added bounded EINTR retry wrappers for privileged queue open/openat/fstat/fchmod/unlinkat operations and set O_CLOEXEC on queue directory/marker descriptors.
- Changed marker validation to expose a separate known-unsafe flag; transient EPERM/EINTR/EIO probe failures remain UNKNOWN and must not cause queue or completion marker deletion.
- Hardened PID 1 dequeue, pending-tail cleanup, completion-marker cleanup and notifier rollback; preserved incomplete markers on uncertain probes and scheduled retries.
- Added regressions for interrupted syscalls/sleeps, openat EPERM, known-unsafe symlink/mode entries, retry exhaustion, batch-tail stale marker removal, and rollback cleanup.
- Updated HTTPD, Process Lifecycle, RC queue and XY-C1 workflow contracts/path filters. Queue PASS recorded on 8eef29..., 366adf..., f496ee...; HTTPD PASS recorded on 43a798...; Process Lifecycle PASS recorded on bb017... and 1b2...; see SESSION_HANDOFF.md for exact run IDs and the latest re-check status.
- Lifecycle checker fix: bb017ae9c77a86dc16a73df563c143a80d2886ad.
- Main checkpoint entering this doc update: d4a568c7c81bf99c22a045b5d3601284dcb3d2ed; backup/pre-plugin-overhaul-2026-11-14 remained 72f4f157a084f8184b9597ca5bf334b8080e5807.
- No-op SHA 189f1552bef6dd122e885cd6421de430600ec071 had the same tree as its parent; actual CLOEXEC implementation is a6f3b31a4ec24fc9e842b3e76eaf30f7fe825f82.
- Physical XY-C1/L4 testing was not performed. The console retry wait was reviewed but left unchanged because PID 1 blocks main event signals during the backoff; no defect was demonstrated.

## 2026-12-02 — Gate MiniUPnP startup and keep restart under one lifecycle lock

- Closed a WAN/firewall prerequisite defect: a failed WAN interface setup or firewall rebuild could still call `update_upnp()`; if miniupnpd was absent, that refresh path would launch it despite the prerequisite failure. `update_upnp_no_start()` now refreshes/signals an already-running daemon but skips an absent daemon; successful WAN/firewall startup retains the normal update/start behavior. GNU89 policy coverage checks absent/running/unknown states and invalid start-policy values.
- Closed a lifecycle-lock ownership defect in `restart_upnp()`: its firewall callback formerly entered public `restart_firewall()`, which called a public MiniUPnP update API. POSIX fcntl record locks are process-associated, so the nested API's unlock could release the outer restart lock prematurely. The callback now uses `restart_firewall_rules()` and the already-locked `start_upnp_locked()`; it never recursively acquires or releases the lock. Host tests cover success, firewall failure, AP mode and invalid policy.
- The restart wrapper also stopped claiming every failure meant miniupnpd was still active; `bde13f9e4266128dc0c1c04560878fb140af005a` now logs a neutral restart-sequence failure and pins that contract in the standalone and workflow checkers.
- Production source commits: `a51c7de2c17246a33695621439bb9208d76197f4` and `b8a6b34d70fe41712040b5cb928d868ab459dee0`. Checker/log follow-ups: `7df55bf48b828743b50abdd0b4d70c3b55c4461b`, `b205a57ad1c3c1d2676249f002281859a2acfbaa`, `fe024725ce7d10c28d0c857079282aec0e3790dd`, `f87386c7319c8407844f42a46b06ff37f9c19f41`, `ce62b6d23963c05a64aea47248189470fa5fddad`, `17a8628050a4acf01bd5f89bec960344f16f7774` and `bde13f9e4266128dc0c1c04560878fb140af005a`.
- Exact production SHA `b8a6b34`: MiniUPnP #47011425471, Firewall Startup #47011425578 (compiled restart-result regression included), WAN route #47011425445, WAN DHCP #47011425823 and Process inventory #47011426247 passed. Its Process integration run #47011425755 exposed a stale mode-lookup assertion; checker-only descendant #17a8628 passed #47011919454. Production-source SHA `bde13f9`: MiniUPnP #47012487434, Process #47012487463, WAN route #47012487405, AI docs #47012487600 and workflow size #47012487432 passed.
- Current-source XY-C1 #47012487464 / job 143933601541 on exact `bde13f9`: setup passed; Build in progress; TRX and artifact upload pending. No firmware L3 or hardware L4 claim. No local firmware build or physical-router test was run. Root log remains at 102 records; no rotation.
- Documentation follow-up: the missing `## Active task` / `## Verification boundary` headings were restored in `5964e13d4ce9533ea753255192fef3700fbe8a91`; exact handoff validation #47013159504 PASS, then latest-main contract #47013273661 PASS on `256f7e6e34aea530c77a1ff8b87382990f47c177`.

---


## 2026-12-02 — Protect watchdog singleton lock in sticky /tmp

- Security review found that the watchdog's root-owned mode-0600 singleton file was still replaceable when placed directly in `/var/run`: that directory is intentionally 0777 and non-sticky, so an unprivileged user can unlink or rename entries. A private child directory below the same non-sticky parent remains vulnerable through its parent entry.
- Final source commit `e7508d81dded9677065e7b2e1b95ca409ce9a7cb` moves `WD_LOCK_FILE` to `/tmp/watchdog.lock`. PID 1 provisions `/tmp` as a sticky mode-1777 tmpfs; `dev_init.sh` now exclusively pre-creates the root-owned mode-0600 lock before `mdev -s`. The watchdog retains no-follow, owner, mode, link-count and flock validation. Shell and source-contract regressions bind the lock path and creation ordering.
- Intermediate same-slice commits `2d69c0070e9b949af04e4d3616699a3aaba23576` (direct `/var/run`) and `7a1f7e8b09a8128f8f36b263df64cec5442d2e43` (private `/var/run/.watchdog`) were superseded after review showed the parent directory remained non-sticky. The final correction was a separate atomic commit; no force push or backup mutation.
- Exact SHA `e7508d81dded9677065e7b2e1b95ca409ce9a7cb`: Watchdog signal lifecycle #46998827473 PASS; PID 1 mdev security #46998827546 PASS; Process lifecycle #46998827435 PASS; USB storage #46998827549 PASS; Process inventory #46998827543 PASS (artifact #15668548633); NVRAM boundary #46998827385 PASS; AI handoff docs #46998827395 PASS on the pre-documentation tree.
- Exact-head XY-C1 #46998827581 / job 143885518293 remained IN_PROGRESS at `Build XY-C1`; TRX verification and artifact upload were PENDING at the last poll. Do not claim firmware L3 until Build, TRX and artifact all succeed on this exact source SHA. No local firmware build or physical-router test was run; L4 remains NOT VERIFIED. Root log had 100 complete records before this entry and now has 101, so no rotation is required.

---

## 2026-12-02 — Fail closed on WISP association and required USB RAS underlay failures

- `start_wan()` had a status-domain bug: `launch_wanx()` mixed AP-client association timeout with physical IPv4 setup status, while PPPoE intentionally tolerates a missing physical lease. As a result, PPPoE could continue without a ready WISP/AP-client link. Added `wan_apcli_wait_status_if_needed()` and explicit gates for USB RAS PPP, ordinary PPPoE/PPTP/L2TP and IPoE; a WISP wait error now sets WAN error state, restores WAN runtime identity and skips protocol activation. The physical `launch_wanx()` helper no longer owns the AP-client wait.
- USB modem RAS previously continued into firewall/RAS launch after required physical setup failure. PPTP/L2TP now abort and restore WAN identity; PPPoE retains best-effort handling for a missing physical IPv4 lease. Both regular PPP and USB RAS use the shared `modem_wan_start_ppp_physical_failure_is_fatal()` policy.
- Regression coverage: AP-client caller contract checks all three WISP gates; modem policy C test verifies the four-case PPPoE/non-PPPoE truth table and RAS abort/best-effort outcomes. Updated WAN route, firewall and DHCP callback source contracts to bind to the new helper.
- Source commits: `427906e304a6cf47a8f42b74e8c03728f7f2d3b6`, `72c5a66043b26f9b0557e1fd9c1af311b78f7da9`, `8bf04b2ae6cc985091d3d4312e036c063d68878a`, `5549f70fa8e28cd851aeaf4da696ea24c9bf58c1`. Checker/doc follow-ups: `5973520f53d595a02218d71e7e3f71846a5d01fc`, `63751c87f147078b5e4784d0d0be7e879afb53ca`, `cd8152a8a622042c9165d16b1eef382bd201811a`, `47d06405194af1c3ccf3921f86805a1da2f8e888`, `1521ba1643788df6874f905f920a6da29e9d7ff7`.
- Exact Actions: on `1521ba1`, WAN DHCP callback #46987433372 PASS, AI handoff docs #46987433404 PASS, and workflow size guard #46987433417 PASS. On `5973520`, WAN route status #46986755651 PASS. On source tree `47d0640`, Process lifecycle #46987342082, NVRAM boundary #46987342039, AP/router checked-consumer #46987342048 and USB WDM/NDIS #46987342049 PASS. XY-C1 #46987342145 / job 143844571769 was still building; TRX/artifact pending. No firmware L3 or physical-router L4 claim.
- Several earlier red CI results were stale source-contract/test-quality mismatches and were repaired; the final relevant WAN route and DHCP callback contracts above passed. No local firmware build or hardware test was run. Main before the handoff commit: `1521ba1643788df6874f905f920a6da29e9d7ff7`; frozen backup unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.

---

## 2026-12-03 — Roll back detached RC workers when the exec-status handshake fails

- Process-lifecycle review found a concrete startup leak: the detached launcher could exhaust its bounded parent-side exec-status pipe read retries after `execvp()` had already succeeded, then return an error while the launched worker remained active. A caller could treat the start as failed and retry, creating an untracked duplicate.
- Source commit `42ff17c4dac569d385707882d184ee6ba04dda22` adds an injectable read/signal seam, blocks SIGCHLD around fork and handshake, and kills the exact worker if the parent-side handshake fails before restoring the caller's signal mask. The regression first reads real CLOEXEC EOF and then injects more than the EINTR retry budget; it verifies the real `/bin/sleep` child is SIGKILLed and reaped with the expected signal. The Process lifecycle workflow compiles/runs it under GNU89, `-Wall -Wextra -Werror`, ASan and UBSan.
- Follow-up commit `736a911279da34c114be3a51efd8363238d0c0e7` ensures the rare SIGCHLD-unblock fallback respects a pre-existing caller mask. Its test checks both saved-mask states and invalid input. Commit `ed85ac9153943ff4c1507a852ad2a90e0b369feb` fixes positive-errno propagation from the saved-mask query.
- Exact SHA `ed85ac9153943ff4c1507a852ad2a90e0b369feb`: Process lifecycle #46983367362 SUCCESS (124/124, including detached-worker runtime regression and integration contract); Process inventory #46983367393 SUCCESS; NVRAM audit #46983367435 SUCCESS; AP/router consumer regression #46983367369 SUCCESS; PID 1 notification queue #46983367354 SUCCESS.
- Exact-head XY-C1 #46983367346 / job 143830308052 remains IN_PROGRESS at Build XY-C1; input detection succeeded, but TRX verification and artifact upload are still pending. Firmware L3 is NOT VERIFIED. No local build was performed; physical-router L4 is NOT VERIFIED.
- During follow-up review, checked the shared service-stop transaction's full preflight, identity validation, SIGTERM wait, SIGKILL re-preflight and caller behavior in several WAN, DNSMasq, Samba, storage, VPN and watchdog paths. No additional defect was proven; do not modify these paths on speculation. Continue with a distinct unreviewed caller-backed lifecycle failure case.
- Main: `ed85ac9153943ff4c1507a852ad2a90e0b369feb`. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`. No branch/PR/force push; source commits used complete Git trees and expected-SHA non-forced ref updates.

---

## 2026-12-03 05:56 CST — Retry PID 1 notification queue directory read errors

- Reviewed `handle_notifications()`: the first bounded `readdir()` loop treated an I/O error exactly like EOF because it did not clear/check `errno`. The later bounded-batch scan did log read failures, but did not preserve a retry request. Since SIGUSR1 notifications can coalesce, remaining queue items could stay on disk with no further wakeup.
- Commit `6fdce85e337f83b8769e7b5aea66d507c519c051` records open/fdopendir/dirfd/readdir failures, retries through the existing PID 1 SIGALRM path after five seconds, and preserves any earlier alarm deadline. The retry is drained in main context only when router readiness is established; it does not execute work inside a signal handler.
- Added a GNU89 policy regression for retry-state transitions and a Process lifecycle source contract for both readdir loops, error capture, retry callback and SIGALRM wiring.
- Exact SHA `6fdce85e337f83b8769e7b5aea66d507c519c051`: Process lifecycle #46979122732 PASS (including RC notification regression step 102 and source contract); Process inventory #46979123761 PASS; AI handoff #46979122673 PASS; PID 1 notification queue #46979122562 PASS. All 50 current push workflow runs had no failures at the latest scan: 49 completed successfully and XY-C1 #46979124073 remained IN_PROGRESS at Build XY-C1; TRX verification and artifact upload were still pending.
- Earlier source SHA `39b443cf123531a47d7c309074cf83b57f450e08` completed XY-C1 Build, TRX verification and artifact upload successfully, producing artifact `XY-C1-firmware-39b443cf123531a47d7c309074cf83b57f450e08` (ID `15658845841`, 12,907,129 bytes). That L3 evidence applies to SHA39 only, not the newer RC source change at SHA6fd. Physical-router L4 remains NOT VERIFIED.
- No local checkout/compiler/build tree is available in this session. GNU89 compilation and sanitizer test ran in GitHub Actions; do not claim local build or L3 for SHA6fd until its exact-SHA Build, TRX and artifact steps succeed.

---

## 2026-12-03 05:48 CST — Gate early mdev coldplug on its configuration link

- `dev_init.sh` previously ignored the status of `ln -sf /etc_ro/mdev.conf /etc/mdev.conf` and immediately ran `mdev -s`. If link creation failed, the initial coldplug scan could proceed without the intended rule set while required device initialization still appeared successful.
- Added a required symlink helper and made failure stop boot setup before `mdev -s`. The shell regression injects a failing `ln` and proves the helper returns failure; the Python source contract verifies the required call precedes coldplug. Existing Process lifecycle path filters already cover the source, test and checker.
- Restored the exact `## Active task` handoff heading after exact-SHA AI handoff run #46976961786 identified the previous docs checkpoint's heading mismatch. This is an independent PID 1 boot-prerequisite hardening slice based on `5f3417ea7c7a0872751a796dbae6d5aec1273ce1`.
- Exact source-SHA Process lifecycle #46977366813 PASS and PID 1 mdev security #46977366848 PASS; the Process workflow's dev_init shell regression and `check_dev_init_boot.py` source contract both passed.
- AI handoff #46977366939 failed because the preceding docs checkpoint had truncated the live `dev_log.md` to two entries, below the required 20. This correction restores the complete pre-truncation log plus both newer entries; exact-main AI revalidation is required.
- XY-C1 #46977366873 is still IN_PROGRESS with its Build XY-C1 job running; TRX verification and artifact upload have not completed. No firmware L3 or physical-router L4 claim.

---

## 2026-12-03 05:40 CST — Validate aggregate WAN readiness checker on exact main SHA

- Exact-SHA commit `cbc029dea7a255e81e41d6c0ce7403758390436e` corrected the remaining embedded assertion in `.github/workflows/wan-route-status.yml`, which still required the removed `switch_vlan_setup_status`. The WAN-route workflow passed in full: #46976415097 SUCCESS, including “Verify route result propagation and cleanup ordering”.
- Other exact-SHA checks completed SUCCESS: AI handoff #46976415099, workflow-size guard #46976415062, 802.1x #46976415108, MiniUPnP select #46976415090, MiniUPnP UDP #46976415098 and NFQUEUE #46976415202.
- XY-C1 workflow #46976415321 completed SUCCESS as a host-only validation run. The production-input detector found no firmware production input changes, so Build XY-C1, TRX verification and artifact upload were SKIPPED. Firmware L3 is therefore NOT VERIFIED.
- Parent exact SHA `e912ba667cec5897e4cded4acd0fc828d86a0109` had Process lifecycle, Firewall startup and Wireless radio SUCCESS. The cbc correction changed only the WAN-route workflow and handoff docs; those parent results are not current-SHA code-build evidence.
- Source audit of remaining NVRAM legacy calls found the obvious LAN `has_lan_gw4()` helper has no in-repository caller surfaced by search, and `front_led_wan` affects LED presentation only. No source change was made without a demonstrated critical call path. No local checkout/compiler was available.

---

## 2026-12-03 05:37 CST — Finish aggregate WAN readiness contract alignment

- Exact-SHA Process lifecycle #46975813491 completed SUCCESS on `e912ba667cec5897e4cded4acd0fc828d86a0109`; Firewall #46975813689, Wireless #46975813471, AI handoff #46975813580, MiniUPnP UDP/select/NFQUEUE, 802.1x and workflow-size guard also completed SUCCESS.
- The remaining WAN route workflow #46975814133 failed only at step 60, "Verify route result propagation and cleanup ordering". Its traceback is embedded Python line 86, which maps directly to its stale assertion requiring deleted `switch_vlan_setup_status` in `bridge_start`. This was the fourth duplicated stale contract missed in the previous checker synchronization; all earlier route steps, including WAN VLAN/bridge regression, passed.
- Updated the WAN route workflow's embedded source audit to require default-closed WAN status, aggregate VLAN/base/storm/link results before PHY reconciliation, publish readiness only from aggregate switch status plus PHY result, and retain the non-VLAN `ENXIO` readiness regression. No C runtime behavior changed in this checker-only correction.
- No local compiler/build tree was available. This is one atomic workflow/docs commit; exact-head WAN route Actions are the validation gate.

---

## 2026-12-03 05:34 CST — Align WAN readiness checkers with aggregate switch status

- Exact-SHA `0893f32c8b026d651916f62f896860c78fff49ce` confirmed `init_bridge()` publishes WAN readiness from aggregate `switch_config_status` (VLAN, base, storm-control and link results) plus PHY reconciliation. WAN status is initialized to `EIO` before bridge preflight.
- CI exposed stale duplicated source contracts that still required the removed VLAN-only `switch_vlan_setup_status`: `check_guest_lan_isolation_status.py` (Process and Wireless), `check_wan_vlan_setup.py` (WAN route), and the embedded assertion in Firewall Startup Stability. These were checker drift after the source fix, not compiler/runtime failures.
- All three contracts now require default-closed WAN status; aggregate each VLAN/base/storm/link result before PHY reconciliation; publish WAN readiness only from aggregate switch and PHY results; and keep a non-VLAN `ENXIO` setup failure blocking even if WAN quiesce succeeds.
- Parent `0893f32` Actions: Process #46974887053 step 55, Wireless #46974886861 step 3, WAN route #46974886998 step 41, Firewall #46974886660 step 11 failed at those stale assertions. This SHA is not validated until its own exact-head Actions complete. No local compile/build/test environment.

---

## 2026-12-03 05:29 CST — Block WAN startup after any switch configuration failure

- Source review found a fail-closed gap in the readiness handoff: `init_bridge()` aggregates VLAN, switch base, storm-control and link configuration into `switch_config_status` and deliberately powers down the WAN PHY if any of them fail. But it published WAN readiness using only `switch_vlan_setup_status` plus the status of the successful quiesce operation. Thus a base/storm/link failure with a successful PHY-off operation became status 0 and could pass PID 1's firewall/WAN-start gate.
- The readiness publisher now consumes the complete `switch_config_status`, not only the VLAN result. The policy test explicitly covers a non-VLAN setup error alongside successful quiesce; the Process lifecycle workflow now checks the aggregate status reaches WAN readiness and that the stale VLAN-only sentinel is gone.
- This is a separate follow-on fix to checked switch link NVRAM handling; it closes the downstream fail-open path that would otherwise defeat the earlier error propagation. No local compile/test result is claimed; exact-SHA Process lifecycle and firmware Actions are the validation gate.
- Parent `2bad564aa88ddb17aa4e39db1b0434b2b49a6bc8` had exact-head Actions in progress at the last check, including Process lifecycle and XY-C1. Do not transfer those parent results to this commit.

---

## 2026-12-03 05:26 CST — Preserve explicit WAN/LAN switch port status contracts

- Exact-SHA Process lifecycle run #46973726720 on parent `6b69e4c52a05f886ad93cac32da3485e6b62dc7d` failed at step 107, “Verify LAN startup error propagation through PID 1 and LAN restart.” Its embedded source audit still expects explicit `phy_set_link_port(SWAPI_PORT_WAN,...)` and `phy_set_link_port(SWAPI_PORT_LAN1+i,...)` calls with separate one-line WAN/LAN status records. The checked-NVRAM patch had hidden these behind a calculated `port_id`; this was a source-contract mismatch, not a compiler/runtime regression.
- Rebased after concurrent UDB commit `1f73772abddd9a516aafddf9999ef3c0e68bf415` (clear cached record header when record cursor changes). Restored the explicit WAN and LAN apply calls and individual status records while keeping the complete WAN/LAN NVRAM preflight before the first PHY operation. The source checker now asserts explicit port paths and ensures the last LAN selector is read before WAN PHY apply.
- Parent #46973726720: 105 preceding steps passed; only static source-contract step 107 failed. Parent process inventory #46973726843 and AI handoff #46973727279 passed; NVRAM audit #46973727233 was cancelled after 23 stages completed, not failed. Parent XY-C1 #46973726780 was still building; do not transfer to this commit.
- This corrective source/checker/handoff change is one atomic commit (THIS COMMIT). Exact-SHA process lifecycle and NVRAM checks must pass; no local build/test is claimed.

---

## 2026-12-03 — Clear cached UDB header metadata when a record cursor changes position

- The previous file-rebind fix reset position/header/data on a backing-file switch, but `UDBRecord_setPos_()` still invalidated only payload bytes. The cached header (tag, PID and size) is also tied to a physical offset; public accessors could therefore report the old row after changing the cursor, including `UDBRecord_setPosToEnd()`.
- The setter now clears cached tag/PID/size and payload when the offset changes, before storing the new position. Same-position assignments preserve the valid identity/cache. The two-row regression now asserts same-position preservation and complete header/payload invalidation on a changed position; subsequent traversal must still load the next row normally.
- Concurrent parent commit `6b69e4c52a05f886ad93cac32da3485e6b62dc7d` fixed switch link NVRAM read propagation with a checked policy and all-port preflight; preserved its source/test/checker changes in this rebase.
- Parent SHA `6558a3d21927b33fdfe83fe8c7b9a8094dcbf474`: SkipDBv2, AI handoff, Process lifecycle and 802.1x PASS; NVRAM audit CANCELLED after 23 successful stages (no failed step); XY-C1 still IN_PROGRESS at Build, with TRX/artifact pending. No local build/test result.

---

## 2026-12-03 05:22 CST — Preserve switch link-setting NVRAM failures

- `switch_config_link()` read WAN and LAN speed/flow selectors through `nvram_safe_get_int()`. That getter calls `nvram_get_int()`, which converts a failed checked read into zero; the range helper can then treat zero as a valid AUTO mode or silently apply the fallback. Unlike the adjacent switch base/storm setup, these NVRAM backend errors never reached bridge startup status or the WAN PHY fail-closed reconciliation.
- Added a checked legacy-integer range helper: successful/missing values retain the prior `atoi()` numeric-prefix and range-fallback behavior, while an NVRAM open/read/close error is returned unchanged. `switch_config_link()` now snapshots all WAN/LAN link and flow selectors before applying any PHY setting, so a late LAN NVRAM failure cannot leave a partially applied port configuration.
- Regression coverage checks present numeric-prefix values, missing-key fallback for both zero/nonzero minima, out-of-range and integer-overflow fallback, backend errno preservation, invalid API results and output stability. The PID 1 integration checker pins checked reads and the all-ports-before-hardware ordering.
- Parent `6558a3d21927b33fdfe83fe8c7b9a8094dcbf474`: the source's exact-head Actions were still running at investigation time (SkipDBv2 #46973354662, process lifecycle #46973354734, NVRAM #46973354741, 802.1x #46973354755, MiniUPnP UDP #46973354509/select #46973354666/NFQUEUE #46973354858, AI docs #46973354914 and XY-C1 #46973354870). Do not transfer those parent runs to this new source SHA.
- This is one atomic source/policy/test/checker/handoff commit (THIS COMMIT). No local compiler/build/test is available; exact-SHA Actions are the validation gate. Firmware L3 and physical-router L4 are not claimed.

---

## 2026-12-02 — Reset UDB record position and header when rebinding its backing file

- The prior `UDBRecord_setJFile_()` fix invalidated payload bytes on a different JFile but retained `pos` and cached header metadata. The public `UDBRecord_pos()`, `UDBRecord_pid()`, `UDBRecord_size()` and `UDBRecord_isEmpty()` accessors could therefore report the old file's row after rebinding, before any new header read.
- On a changed backing JFile the setter now resets position to zero, marks the header empty, clears PID/size and invalidates payload bytes before storing the new file pointer. Same-file assignment remains a no-op for the record cursor.
- Extended `test_file_rebind_invalidates_payload_cache()` to prime position, NORMAL tag, PID, declared size and payload, then assert all old identity state is cleared after rebinding. The static source checker now requires the full reset ordering.
- Parent `dccf7d24734ce68057f1ae99e269cd9107a51313`: SkipDBv2 #46972212521, AI handoff #46972212632, Process #46972212680 and NVRAM #46972212574 all SUCCESS; XY-C1 #46972212579 remains IN_PROGRESS at Build XY-C1 (42 preceding steps passed; TRX/artifact pending). No local compiler/test result.

---

## 2026-12-02 — Treat exact EOF as a normal UDB record-iteration boundary

- Parent `a73f5b562bb6ba9f510b51bbbfb54cd8115ac13b` passed exact-SHA SkipDBv2 #46970935039 (60/60), AI handoff #46970935337, Process inventory #46970934965 and NVRAM audit #46970935063; XY-C1 #46970935012 was still in Build XY-C1 with TRX/artifact pending.
- Parent `91cff54e30e2cc14ad98a975094846f673cdb48d` added a distinct record-read correction: unavailable streams now clear payload bytes without destroying the last known cached header metadata. Its exact-SHA CI was still IN_PROGRESS at this checkpoint (SkipDBv2 #46971882378, AI docs #46971882408, Process #46971882363, NVRAM #46971882449, XY #46971882479); do not conflate these pending checks with a pass.
- Compaction audit found `UDBRecords_nextPosition_()` attempted a row-header read when the cursor was exactly at EOF after a trailing tombstone was truncated. That path then treated a normal end-of-chain as corruption and closed the healthy data/journal pair. Exact EOF can also be a cursor value produced by `UDBRecords_newRecord()`.
- The iterator now recognizes exact EOF before attempting a header read, clears stale header and payload cache, and returns a normal no-record result. The new regression removes the only row, compacts the trailing tombstone so `maxPos == sizeof(PID_TYPE)`, then verifies `UDBRecords_nextRecord()` returns NULL while UDB and both streams remain open.
- No local compiler/test is available; exact-SHA SkipDBv2 and AI docs Actions are the validation gate for this slice.

---

## 2026-12-03 05:12 CST — Preserve UDB header metadata when record streams are unavailable

- The public `UDBRecord_readDatum()` path treated a closed or incomplete data/journal pair as a corrupt record: it cleared the payload cache, then overwrote the last known header with EMPTY/PID 0/size 0. This contradicted the adjacent `UDBRecord_readHeader()` contract and the trusted payload reader, both of which distinguish unavailable storage from corrupt on-disk metadata.
- An unavailable stream now clears stale payload bytes but preserves the cached header; genuine physical-boundary or persisted-header failures still invalidate the header. Extended the closed-stream regression to assert an empty Datum, cleared payload cache, unchanged tag/PID/size/position and unchanged JFile cursor bounds before verifying the header-read behavior too.
- The SkipDBv2 source checker now enforces that the unavailable-stream branch clears payload bytes without resetting cached header metadata. Parent `a73f5b562bb6ba9f510b51bbbfb54cd8115ac13b`: SkipDBv2 #46970935039 SUCCESS (integration contracts, Configure, all targets and regression tests); AI handoff #46970935337 and Process inventory #46970934965 SUCCESS; NVRAM #46970935063 and XY-C1 #46970935012 were IN_PROGRESS at the last check. Those parent results do not validate this new source slice.
- This source/test/checker/docs change is one atomic main commit (THIS COMMIT). No local compiler/build/test was available; exact-head Actions are PENDING at commit creation. No firmware L3 or physical-router L4 claim.

---

## 2026-12-02 — Reset UDB record cursors when reopening or switching database paths

- Reopening a UDB through the same object can switch to another on-disk path without changing the embedded `JFile *`. The record and first-empty cursors therefore retained old position/header/data caches; after opening a different database whose first row occupied the same offset, `UDBRecords_firstRecord()` could expose the previous file's payload.
- Added `UDBRecords_resetCursor_()` and invoke it for both reusable cursors at the start of `UDBRecords_finishOpening()`, clearing position, header and cached payload before physical-chain/free-list scanning. Also reset `firstEmptyPos`.
- New regression uses one UDB instance and two distinct paths: cache a row from A, open/populate B, cache B's row at the same offset, then reopen A. It asserts the B cache is empty before re-reading A and verifies A's original payload. The checker pins the reset helper and its placement before startup scanning.
- Parent `9b1bc25666999044236b9ee012d394f97af906a3`: SkipDBv2 #46970123064, AI docs #46970122978, Process inventory #46970122949, NVRAM audit #46970122964, MiniUPnP NFQUEUE/select/UDP and 802.1x all SUCCESS. Parent XY-C1 #46970123042 remained IN_PROGRESS; no L3. No local compiler/test result.

---

## 2026-12-02 — Invalidate UDB payload cache when rebinding the record to another JFile

- Continued the record identity audit: `UDBRecord_setJFile_()` changes the backing persistence object but previously retained a cached UArray from the old file. This is observable without any disk operation through the public `UDBRecord_data()` accessor.
- The setter now clears cached payload bytes only when the backing `JFile *` changes, leaving same-file rebinding untouched. Added `test_file_rebind_invalidates_payload_cache()`, which creates a cached record buffer, switches the record to a different JFile, and asserts the previous payload is gone. Static checker pins the invalidation before replacing the file pointer.
- Parent `b9d0f1ddc97a53fd59f4dd0ea2cfd10b2fc612f8`: SkipDBv2 #46969395413 SUCCESS / CTest 60/60; AI handoff #46969395518 and Process inventory #46969395383 SUCCESS; MiniUPnP UDP/NFQUEUE, select bounds and 802.1x SUCCESS.
- Parent NVRAM #46969395419 (raw ioctl/kernel audit) and XY-C1 #46969395357 (Build XY-C1; TRX/artifact pending) remained IN_PROGRESS. Current source slice has no local compiler/test result and awaits exact-SHA Actions.

---

## 2026-12-02 — Invalidate cached payload whenever the UDB record cursor changes rows

- The prior EOF-only invalidation exposed a general shared-cursor invariant: `UDBRecords_nextRecord()` reuses the same `UDBRecord` object and changes its position with `UDBRecord_setPos_()`. The old payload UArray therefore remained available after the header had moved to another normal row. Callers reading `UDBRecord_data()` before the next explicit payload read could receive the previous row's bytes.
- `UDBRecord_setPos_()` now clears the cached payload only when the position actually changes; `UDBRecord_setPosToEnd()` delegates to this common setter. Added a two-row regression that primes the first row's payload, advances the shared cursor, asserts the cache is empty before reading the second row, and checks the second payload still round-trips.
- Parent `470caa226e96e2def72e209834b778bcadac77eb`. That SHA's SkipDBv2/AI handoff Actions had not yet become visible at last poll; no local toolchain/test is available. Earlier exact-SHA SkipDB #46968251464 on `269315055fc...` passed CTest 60/60; AI handoff #46968251178 and Process inventory #46968251508 passed.
- NVRAM #46968251314 and XY-C1 #46968251633 remained pending on parent `269315...`; no L3 claim.

---

## 2026-12-02 — Invalidate the UDB payload cache as soon as the cursor moves to EOF

- `UDBRecords_newRecord()` reuses the shared `UDBRecord` cursor and calls `UDBRecord_setPosToEnd()`. The latter previously changed `self->pos` without invalidating `self->data`; a caller could observe the previous row's cached payload while the record cursor already pointed at EOF, before any append was attempted.
- `UDBRecord_setPosToEnd()` now clears the cached UArray only after a valid non-negative EOF position is obtained. The existing append cache regression explicitly repositions with `UDBRecords_newRecord()` and asserts the prior payload cache is empty before invoking `UDB_put_()`. The source-contract checker verifies the successful-position guard and ordering.
- Parent main `269315055fc010b7d53de69cdf4dfb2d746efd15`: SkipDBv2 #46968251464 SUCCESS, Configure/build PASS and CTest 60/60; AI handoff #46968251178, Process inventory #46968251508, MiniUPnP UDP/NFQUEUE, select bounds and 802.1x audits SUCCESS.
- Parent NVRAM #46968251314 remained in the raw ioctl/kernel caller audit; XY-C1 #46968251633 remained in Build XY-C1 with TRX/artifact pending. No result is transferred to the current source SHA. No local build/test claim.

---

## 2026-12-02 — Clear stale UDB cursor cache after a failed record append

- Follow-up audit found a second stale-cache boundary in the public `UDBRecord_saveWithDatum_()` API. `UDBRecords_newRecord()` moves the shared record cursor to EOF but retains its previous row cache. If the appended row's header journal write succeeds and its payload journal write fails, JFile and the outer save rollback can restore the journal while the cursor still points at EOF; returning the previous row's cached bytes from `UDBRecord_data()` is invalid.
- The failed-save path now clears `self->data` after rollback and before restoring the caller header. The injected regression primes the old payload, reuses the cursor at EOF, fails the fourth journal `fwrite` (first payload-record write after the header's three journal writes), confirms the append journal is fully rolled back and the pair remains open, then reopens and verifies the prior committed row is unchanged.
- Parent main: `8dfd8f604595c38733d794dd478998d93d7eaeba`. Its exact-SHA SkipDBv2 #46967536068 passed Configure/build/CTest 60/60; AI handoff #46967535666 and Process lifecycle #46967535621 passed. Current append-cache slice has no local compiler/test run; its exact-SHA Actions are pending.
- XY-C1 #46967535913 and NVRAM #46967536016 on parent `8dfd8f6...` were still active at last inspection; no L3 claim.

---

## 2026-12-02 — Invalidate the UDB record payload cache after failed relocation

- Targeted review of `UDBRecord_moveToPos_()` found that its scratch buffer is the caller's reusable `UArray`. After reading the full source record into that buffer, a destination journal write could fail while JFile successfully rolled the journal back; the move returned 0 with the database still open but left the cached payload replaced by raw header+payload bytes.
- The failed destination-write branch now clears the scratch-filled array before returning, matching the existing short-source-read and successful tombstone cache invalidation behavior. Added `test_move_write_failure_clears_source_cache()`: first journal `fwrite` is injected to fail, the test checks the journal length is restored, both streams stay open, the source header is retained and cached payload is empty, then close/reopen proves the committed source payload and destination hole are unchanged. The source-contract checker requires this ordering and regression.
- Parent main `9ff32b675a12f4c0d9a500c0e5d35cb73d0e8996`. No local compiler/test is available; exact-SHA SkipDBv2 and AI handoff Actions remain PENDING for THIS COMMIT.
- Docs checkpoint #46966346624 on parent `9ff32b...` failed only because `SESSION_HANDOFF.md` lacked mandatory section `## Active task`. This checkpoint restores required headings and records the failure for exact-SHA rerun. No CI pass is inferred from older SHA `0d3cefd...`.

---

## 2026-12-03 — Resolve staged PID-index EOF and validate UDB stream-pair begin

- Exact source checkpoint `0d3cefdc6244ca5df8dee48407631077c80e2c42` resolves a three-test SkipDBv2 regression on parent `ab86fcff5950ebd380c59c7e641d3dc262f6c46d`. The parent workflow #46964598429 had Configure/build PASS but CTest failed `udb_record_storage_test`, `skipdb_core_layers_test`, and `skipdb_prefix_test` (57/60).
- The root cause was a staged PID mapping: journaling extends the logical index extent before the base data file receives the new slot. `UDBIndex_posForPid_()` now preserves the expected zero-byte EOF only when the PID is reserved/pending inside an active transaction; partial physical slots and EOF for committed mappings remain fail-closed. A follow-up hardens `UDBIndex_begin()` to validate the complete index stream pair before enabling transaction state. Regression coverage includes the existing uncommitted-PID lookup test and the direct begin/incomplete-pair case.
- Exact-head SkipDBv2 #46965847305: SUCCESS; Configure PASS, all-target build PASS, CTest 60/60 PASS. Process lifecycle inventory #46965847386: SUCCESS on the same SHA. The earlier failure is retained as historical evidence; it is not described as a passing run.
- Exact-head XY-C1 #46965847344 and NVRAM audit #46965847376 were still running at checkpoint time. XY-C1 host stages through input detection passed; firmware Build/TRX/artifact remained pending. NVRAM raw ioctl caller audit remained pending. No L3/L4 claim. No local toolchain/build claim.
- PR #1 was reviewed: its maintainer comment identifies the CA trust-store/HMAC helper work as already superseded by main commit `74b66ff960457379518d13c723c44a3515e6a228`; branch comparison confirms a diverged legacy head. No unmerged code was ported.
- This is a documentation checkpoint only; source commits are `6a7d1acb65707b1e580cff6d72a76f784f6bbc7b` and `0d3cefdc6244ca5df8dee48407631077c80e2c42`.

---

## 2026-12-02 — Declare errno for UDB record rollback closure

- The source/test commit `19332feb...` correctly routed `UDBRecord_rollbackSave()` and `UDB_rollbackJournalAppend()` failures through the shared two-stream close helper and added a public record-save rollback regression.
- Static review found `UDBRecordWrite.c` passed `errno` without explicitly including `<errno.h>`. Added the standard header and made `check_skipdbv2_regression.py` require it.
- Parent `7cdfa46be42c45334df4bc7476e97241f9626a37`. No local compiler/test or exact-head SkipDBv2 run is available; this correction awaits exact-SHA CI.

---
## 2026-12-02 — Close UDB persistence pair after failed record rollback

- `UDBRecord_rollbackSave()` and `UDB_rollbackJournalAppend()` previously closed only the data or journal FILE on failed rollback. They now use `JFile_closeAfterPersistenceFailure_()` to close both streams while preserving the failure errno.
- Added a direct `UDBRecord_saveWithDatum_()` regression in `udb_record_storage_test`: fail the payload transaction's journal write, let its local rollback succeed, then inject failure into the outer record rollback truncate. The test checks both streams are closed and the previous committed row survives reopen while the rejected PID remains absent.
- CMake enables fwrite/ftruncate wrappers only for Linux/GNU; the source checker verifies the fail-closed path, runtime test and linker configuration. Commit `19332feb1739a76e9ad0ac210c7914fa35571f43`.
- Exact-SHA Actions were not exposed and no local compile/CTest was available. This regression is committed but not yet verified as executed.

## 2026-12-02 — Close both JFile streams after low-level sync failure

- In journaling mode, a failed data-file or journal durability barrier now closes the whole persistence pair. Non-journaling behavior still closes only the affected stream.
- Added injected fflush regressions for both sync entry points, checking closed pointers, preserved EIO and committed-data survival after reopen. Added static source-contract checks.
- Commit `4377edb04ac30660ef054dd088c5ce9926019e80`; a follow-up test-only commit `32305b017ced5eeaa3dc41e6e87994707257916d` corrected C newline escapes in the diagnostics.
- No exact-SHA Actions or local build/test evidence was available; status remains PENDING.

## 2026-12-02 — Restore the JFile transaction payload write

- Review of `2a742cc...` immediately found a transcription error in the rollback rewrite: the data payload append had been dropped and the length-header write compared against `nobjs`. Restored the original two-header + payload + end-marker order.
- Extended the static source contract to require the length header (`count == 1`) and payload append (`count == nobjs`) in order before the rollback flush. This guards the exact regression that code review caught.
- Parent `2a742cc93a6340448db5b8e45157a181b1c0acfb`. No local compiler/test or exact-head Actions are available; the correction must pass the next SkipDBv2 run.

---
## 2026-12-02 — Fail closed when journaled JFile write rollback fails

- `JFile_fwrite()` previously closed only the journal FILE when a failed record write could not be flushed or rolled back by truncate/reposition, leaving the data FILE open despite an ambiguous journaled transaction.
- All three rollback failure points now call the shared pair-close helper, retaining the original write error or the rollback error when no earlier errno was set. Added linker-wrapped regressions for flush and rollback-seek failures; they require both streams closed with EIO and the old committed payload intact after reopen, with rejected bytes absent.
- Parent `3c05c85192eb67e38f55b45da92a5b8f1f510940`. No local compile/test available and no exact-head Actions visible for recent commits; firmware L3 remains tied only to `840c1ca...`.

---
## 2026-12-02 — Close the full persistence pair on maintenance I/O failure

- `JFile_clipLog()` previously closed only the log FILE when flush/truncate failed, and `JFile_truncate_()` closed only the data FILE after a failed flush/truncate/hard-sync. Both could return with one half of a journaled persistence unit still open.
- Exported the common `JFile_closeAfterPersistenceFailure_()` from the internal header and use it in both error paths to close the pair and preserve the error. Added wrapped flush-failure regressions for both APIs; they require EIO, both FILE pointers NULL, and the previously committed payload/journal state intact after reopen.
- Parent `acb9185d6081bc347960eb914bfa2c1bf6c785c2`. No local compiler/test available; exact-head Actions remain unavailable for recent commits. Do not infer L3 from the older `840c1ca...` XY-C1 pass.

---

## 2026-12-02 — Fail closed in remaining journal inspection and maintenance APIs

- Extended the shared stream-pair validation to `JFile_lastCommitPosition()`, `JFile_verifyLog()`, `JFile_clipLogToLastCompletedTransaction()`, `JFile_clipLog()` and `JFile_truncate_()`. Before this, these helpers could inspect or mutate a surviving journal while its data FILE was absent, or silently return while a live FILE remained orphaned.
- `JFile_clipLog()` validates before opening a standalone journal, preserving its startup case where both FILE pointers begin NULL. Added ten regression combinations (5 APIs × missing data/journal), checking EIO, both FILEs closed and committed data/journal state unchanged after reopen. Source checker pins each validator call and test integration.
- Parent `bf1205ee73072bca064bd94eb17519cf84f9ddde`. No local compilation/test is available and exact-head Actions remain unverified; firmware L3 cannot be inferred from the older `840c1ca...` XY-C1 run.

---

## 2026-12-02 — Validate JFile stream pairs before reads and writes

- Found that `JFile_fwrite()` in journal mode checked only the journal FILE: if the data FILE had been closed after an I/O failure it could append a new journal record without a data stream. The inverse state also remained partial: write returned on a missing journal but left data FILE open; read could return data with its journal missing.
- Exported the shared internal `JFile_validateStreamPair_()` and call it from both `JFile_fread()` and `JFile_fwrite()` before either stream is used. Added four regression combinations (read/write × missing data/journal), requiring failure, both streams closed with `EIO`, and durable payload/log state unchanged after reopen. The Python source contract requires both guards, the internal declaration and all four test registrations.
- Parent `7ed3565a676467471b5296788bb1d8e779ac0d1f`. No local compiler/test available; exact-head Actions pending. Current production source includes `1446e14...`, so the earlier XY-C1 PASS on `840c1ca...` does not validate this production state.

---

## 2026-12-02 — Record exact XY-C1 result and production-SHA boundary

- XY-C1 run #46942055847 completed SUCCESS on exact production SHA `840c1ca448be2d52d9640c4c5084cce0fd550c64`. Build XY-C1, TRX verification and artifact upload all passed; L3 is verified on that source SHA.
- Later production commit `1446e14e2a0034432d46bf9115efc8935ca8c4c3` changed `JFileJournal.c`, so the inherited firmware result cannot validate current main. Current production SHA still needs its own Build/TRX/artifact result.
- Parent for this documentation update: `252b2a42ae5034e1ed682e503731feca65b59c80`. Exact-head checks for the more recent test/checker descendants were not visible at the last poll.

---

## 2026-12-02 — Remove stray indentation from JFile source checker

- Follow-up review of the C89 declaration-order commit found a stray indented `raise SystemExit` line after a new source-order assertion in `check_skipdbv2_regression.py`. It would make the Python checker fail to parse.
- Removed the duplicate line; the helper-definition order assertion and existing stream-pair assertions remain.
- Parent `3a512020e3e7d5d9a11e5d4b235aa1ca1944edf1`. No local Python/test toolchain was used, and exact-head Actions were not yet visible. The next SkipDBv2 run must validate the checker before any build result is trusted.

---

## 2026-12-02 — Keep the inverse JFile test helper C89-visible

- Static review found the new `test_missing_data_commit_fails_closed_()` helper appeared after `test_missing_journal_commit_methods_fail_closed()`, its first caller. In GNU89/C89 this risks an implicit non-static declaration followed by a conflicting static definition.
- Moved the helper before its wrapper and added a source-contract ordering assertion so future refactors keep the definition visible before use.
- Parent `4ba8ba9bdf2b5947642625f8b59f571d22b3037b`; no local compilation was available. Exact-head Actions for the preceding test commit were not visible at the last poll; do not claim compile success until the current SHA's SkipDBv2 workflow completes.

---

## 2026-12-02 — Exercise commit APIs with a missing data stream

- Extended the stream-pair regression to complement the existing missing-journal path: detach/close the data FILE while the journal remains open, invoke each public commit API independently, require both streams closed with `EIO`, then reopen and verify the prior committed payload remains intact.
- The existing missing-data query/replay regression is retained. The source-contract checker now requires both commit API calls and their recovery assertion. Corrected a double-escaped newline in the pre-existing journal-loss diagnostic.
- Parent `1446e14e2a0034432d46bf9115efc8935ca8c4c3`; exact-head Actions for this test-only extension are pending. The preceding SHA `840c1ca...` passed SkipDBv2, NVRAM, inventory, handoff, bounds, signal/FD_SET, NFQUEUE and UDP checks; its XY-C1 run was still in progress. No local build/test is claimed.

---

## 2026-12-02 — Detect either missing half of an active JFile stream pair

- `JFile_truncate_()` and `JFile_syncFileWritesToDisk()` can close the data FILE while leaving its journal FILE open. In journaling mode an empty journal then looked clean and had size zero, and replay-if-needed could no-op.
- Added a pure symmetric stream-pair consistency predicate. `JFile_needsSync()` reports dirty / `EIO`; `JFile_logSize()` returns `(size_t)-1` / `EIO`; replay-if-needed closes the remaining stream. Regression manually injects the missing-data state after a durable commit and verifies recovery preserves the committed record.
- Parent `840c1ca448be2d52d9640c4c5084cce0fd550c64`; exact SkipDBv2 #46942055794 passed all targets and CTest 60/60. Exact-head XY-C1 #46942055847 was still building; no new L3 is claimed. New exact-head Actions pending.

---

## 2026-12-02 — Fail closed when JFile commit APIs see a broken journal pair

- `JFile_commitToFile()` and `JFile_commitToLog()` previously returned without closing anything when journaling was enabled and exactly one managed stream remained open. The state is reproducible via the existing rollback-flush injection, where the journal FILE is closed but the data FILE survives.
- Both APIs now share a stream-pair validator; a partial pair is closed with `EIO`. Regression invokes each API independently after inducing journal loss, then reopens and verifies the previously committed record remains intact. The static contract checks the shared validator and both call sites.
- Parent `3456ae0466ef2522cf554b32317b6c04e16cee62`; exact SkipDBv2 #46941115482 passed all targets and CTest 60/60. New exact-head Actions pending; no local compile is claimed.

---

## 2026-12-02 — Align SkipDBv2 checker with fail-closed missing-journal handling

- Exact SkipDBv2 #46940570855 on `9f531918cfca90a305ed33465a26f7ea1a8af42e` failed at step 4 before Configure/build/CTest. The source-contract script still pinned the old one-line `JFile_needsSync()` return and the pre-change rollback-failure diagnostic.
- Updated the static contract to require the missing-journal branch (`journalingOn` plus live data stream), `EIO` dirty result, and the new regression diagnostics for dirty status, log-size sentinel and closing the remaining data stream. The implementation/test commit is unchanged.
- Parent `9f531918cfca90a305ed33465a26f7ea1a8af42e`; exact-head rerun pending. No local build/test is claimed.

---

## 2026-12-02 — Keep a missing journal from appearing clean

- The rollback-flush fault test proves an open JFile can retain its data FILE after the journal FILE has been closed. With journaling still enabled, the old `JFile_needsSync()` returned clean, `JFile_logSize()` returned zero and the replay-if-needed helper no-oped.
- Missing journal on an open journaling-enabled JFile now yields dirty / `(size_t)-1` with `EIO`; the replay helper closes the remaining data stream. Regression asserts all three states before reopen and verifies the previously committed record remains intact.
- Parent `d6d36775b8568fc0864bfd11019470ef450750b8`; exact SkipDBv2 #46939385486 passed the full target build and CTest 60/60. New exact-head Actions pending; no local compile is claimed.

---

## 2026-12-02 — Fail closed when JFile's replay helper cannot query journal position

- `JFile_writeLogToFileIfNeeded()` previously used a direct `ftell() > 0` condition; `ftell() == -1` silently bypassed replay and left the coordinated file/journal streams open. It now checks the return value and closes both streams with normalized `EIO` on an unknown journal position.
- Added an internal prototype and a wrapped-`ftell` regression that starts from a durable committed journal, verifies the helper closes both streams after the injected position-query failure, then reopens and confirms startup replays the committed value. The SkipDBv2 checker pins the failure gate and regression.
- Parent `0014aa73729a40cd2be5972e245a3a0431ac259f`. Prior exact-head SkipDBv2 #46938307540 for `0014aa7` is IN_PROGRESS at last observation; this follow-up's exact-head Actions are pending. No local compile is claimed.

---

## 2026-12-02 — Distinguish JFile journal-position errors from an empty log

- `JFile_logSize()` previously converted an `ftell()` failure into zero, which could make callers mistake an unknown journal position for an empty journal. It now returns `(size_t)-1` on position-query failure, sets `EIO` if the platform leaves errno unset, and keeps the existing zero result for a null/closed log.
- Extended the wrapped-`ftell` regression to inject and verify the sentinel and errno independently of the existing `JFile_needsSync()` fault case. The SkipDBv2 static checker now pins the implementation, API comment and regression.
- Parent `403c7fbc1ed9590214e92e52548c1eb53daddf02`; exact-head SkipDBv2 #46936226845 (Configure, all targets, CTest), Process #46936226610 and AI handoff #46936226616 passed on the parent test slice. The newest parent commit changes only handoff/devlog. XY-C1 #46936226885 was host-only (firmware Build/TRX/artifact skipped). Exact-head SkipDBv2 #46938307540 is IN_PROGRESS on this SHA; no local compile is claimed.

---

## 2026-12-02 — Align inline workflow contracts with switch WAN readiness API

- The production switch readiness change is `4b109ad4e0f9735a41235686ad194a3846218088`: `init_bridge()` reports a fail-closed `switch_wan_status` only after VLAN setup and WAN PHY reconciliation. Commit `cb5b1c52c001805dc638ca66816394ebc8e7429a` corrected the firewall workflow's stale source-contract token; `230c65a1bcc3e5e8f6749fa61c9b32077fb9c4b5` updated the external checkers; `b76746b7d687e23894e24c16b4c172d9c9e29cb6` aligned the process-lifecycle and WAN-route inline assertions and their ordering checks.
- Exact Actions/status for b767: no exact-head workflow runs returned; combined status: empty. CI remains **PENDING** without exact-head evidence.
- No local checkout, compiler, firmware or hardware result is claimed. SkipDBv2/JFile review found no confirmed new defect in this pass; continue from a concrete, reproducible invariant.

---

## 2026-12-02 — Cover UDB index and records journal FILE error reconciliation

- Extended `udb_index_read_fail_closed.c` with a shared regression helper that closes the underlying descriptor while retaining each journal `FILE *`, triggers a stdio read error, verifies `UDB_isOpen()` closes all five persistence streams, and then reopens the DB and validates the committed record.
- Injected separately into `db->index->file->log` and `db->records->file->log`. Updated `check_skipdbv2_regression.py` so both call sites and the `ferror(stream)` guard are required by CI.
- Corrected newline escaping in the helper diagnostics before CI compile. This closes a test gap for two streams already protected by `UDB_streamsOpen_()`; production code is unchanged. Exact-head SkipDBv2 #46936226845 passed Configure, full target build and CTest on `7659b0c`; no local compile is claimed.
- Exact checker-only head `70c11390...`: process lifecycle, WAN route, handoff and workflow-size checks PASS. L3 remains verified only on production SHA `4b109ad4...`; hardware L4 unverified.

---

## 2026-12-02 — Normalize wrapped PHY-quiesce source contracts

- Exact main `b76746b7d687e23894e24c16b4c172d9c9e29cb6`: handoff #46935317273 and workflow-size #46935317321 PASS. Process lifecycle #46935317393 completed the preceding host regressions, then failed one inline assertion because the PHY-quiesce `rc_bridge_init_record()` call is split over multiple C lines. WAN route #46935317277 passed standalone checker and host regression steps, then failed the same literal-in-raw-body assertion.
- Corrected both workflow assertions to search their already whitespace-compacted function bodies. No production C changed; exact-head rerun pending.
- Exact production source SHA `4b109ad4e0f9735a41235686ad194a3846218088`: XY-C1 #46934381965 passed host regressions, Build XY-C1, TRX verification and artifact upload. L3 verified on that SHA; physical hardware L4 unverified.

---

## 2026-12-02 — Finish switch WAN-readiness consumer checker migration

- On main SHA `2e09f659ba1bdc86788d73c5f6293160a09cb59a`, Wireless radio #46934863318, WAN DHCP callback #46934863278, HTTPD security #46934863299, AI handoff #46934863294 and workflow-size #46934863296 passed. Process lifecycle #46934863303 failed only when its inline source checker still expected `init_bridge(is_ap_mode, &switch_vlan_status)`; prior host policy/regression steps completed successfully.
- WAN route #46934381972 on production SHA `4b109ad4e0f9735a41235686ad194a3846218088` failed its first source-contract step because `check_wan_vlan_setup.py` still used the old function signature. This checkpoint updates that script and process-lifecycle's stale `init_bridge()` caller check, and strengthens readiness publication ordering assertions.
- The `2e09f65` XY-C1 host/integration job #46934863315 passed host validation; Build XY-C1, TRX verification and artifact upload were SKIPPED because no firmware production inputs changed. Exact production-SHA #46934381965 was still in progress at last poll. No L3 or physical-router L4 claim.
- This atomic commit is checker/docs only. No local compiler run is available; exact-head WAN-route/process/handoff/size Actions remain pending.

---

## 2026-12-02 — Align Wireless, WAN DHCP and HTTPD consumers with switch readiness

- Production SHA `4b109ad4e0f9735a41235686ad194a3846218088` renamed the `init_bridge()` out-parameter and firewall policy value from VLAN-only `switch_vlan_status` to `switch_wan_status`, published after VLAN setup and switch-PHY reconciliation. Wireless radio #46934381983 and WAN DHCP callback #46934381980 failed at old signature assertions; HTTPD security #46934381815 retained the old firewall policy gate/argument. The firewall workflow's stale policy argument was already fixed by `cb5b1c52c001805dc638ca66816394ebc8e7429a`.
- Updated guest-isolation checking to assert the fail-closed default, VLAN status capture, PHY-reconciliation ordering and final readiness publication. Updated the WAN DHCP checker signature and both HTTPD firewall gate/argument assertions. Runtime logic and existing C regressions are unchanged.
- Parent `cb5b1c52c001805dc638ca66816394ebc8e7429a`. Exact-head Actions reruns pending. No local compile, firmware L3 or router hardware L4 is claimed.

---

## 2026-12-02 — Gate WAN startup on complete switch PHY readiness

- `init_bridge()` previously reported only the VLAN configuration result to `init_router()`; its `rc_bridge_init_switch_phy_reconcile()` result was recorded in bridge diagnostics but not propagated to the firewall's WAN-startup gate. The exported status also started at zero, so failures during bridge preflight could return without blocking WAN startup.
- Renamed the out-parameter to `switch_wan_status`, defaulted it to `EIO`, and publish readiness only after the VLAN result and switch PHY reconciliation are both known. The pure readiness helper keeps the first nonzero result; PHY-quiesce failures now also enter bridge error accounting. A confirmed WAN-PHY quiesce after other topology errors retains the existing safe degraded behavior.
- Added bridge-policy tests for VLAN failure/unverified state, PHY errors, first-error precedence and success; firewall tests verify disabled firewall/NAT cannot bypass a switch WAN-readiness error. The focused workflow compiles the bridge test with GNU89, `-Werror`, ASan and UBSan, and checks publication ordering plus push/PR path coverage.
- Atomic 8-file source/test/workflow commit: `4b109ad4e0f9735a41235686ad194a3846218088` (parent `78d0485044d9bc2e689be2e4806ff52b846ee8d9`). Exact push query and combined status returned empty at checkpoint: CI **PENDING**, not PASS. No local compiler or router result is claimed.

---

## 2026-12-02 — Preserve raw mdev retry diagnostic while normalizing source ordering

- Exact-head mdev run #46934120462 on `71d611d5156cc41a21bb31dd7752cc5b10c7b269` passed all eight GNU89/ASan/UBSan PID 1/mdev policy binaries and the boot status contract. The final inline source assertion failed at line 121 because the alarm block had been whitespace-compacted before checking the human-readable message `dev_init.sh already completed mdev -s`; this was a checker-only false negative.
- The alarm block is now sliced from the raw `init_main_loop()` body, preserving the diagnostic text assertion, with a separate compact copy used only to compare deferred mdev result-recording order against `on_deferred_hotplug_dev`.
- AI handoff #46934120489, workflow-size #46934120493, MiniUPnP select/NFQUEUE/UDP #46934120552/#46934120488/#46934120537 and 802.1x #46934120507 PASS on this exact SHA. XY-C1 #46934120643 succeeded as host-only validation and skipped firmware Build/TRX/artifact; L3 not verified. No production source change or L4 claim.

---

## 2026-12-02 — Complete duplicated PID 1 mdev inline contract and handoff heading repair

- Exact-head mdev run #46934008951 on `27803f9ea9b7b7403759c109e288cbfb85b7aebd` still failed at inline checker line 294: a second copy of the PID 1 assertions retained raw multiline main_loop token/order checks after the first copy was corrected. The inline checker now compacts the function body and tests both chronological first-error merges plus their position before router initialization. Signal/alarm ordering and deferred-retry block extraction also use the compact view.
- AI handoff run #46934008837 failed because the validator requires the literal heading `## Active task`; the concurrent handoff update had renamed it to `## Active first actions`. Restored the required heading while retaining its task sequence.
- On `27803f9ea9b7b7403759c109e288cbfb85b7aebd`, MiniUPnP NFQUEUE #46934008880, select bounds #46934008858, UDP #46934008802 and 802.1x #46934008819 PASS. XY-C1 #46934008843 was still building at last poll; no new L3 claim. AI and mdev exact-head rerun pending.
- Checker/workflow/handoff-only correction; no production source change or local test execution is claimed.

---

## 2026-12-02 — Align mdev workflow contract with PID 1 first-error merge

- On main SHA `020d59b632ec791758adce98d3cc807fe7dff9ab`, Process lifecycle #46933811871 and AI handoff validation #46933811904 PASS. The mdev security job #46933811875 passed its GNU89/ASan/UBSan policy binaries and the shared boot initialization contract, then failed only in the workflow's final inline Python assertion.
- The stale assertion still required `if (sysctl_status == 0) sysctl_status = optional_node_status;`, which was correctly removed when `init_main_loop()` adopted `init_router_result_first_error()`. The inline contract now checks both clock/optional-node and early-sysctl merges after whitespace compaction, and verifies they precede `init_router()`.
- This follow-up updates the workflow and current handoff/evidence atomically. Exact-head workflow rerun is pending; no new source test or firmware L3 result is claimed.

---

## 2026-12-02 — Normalize PID 1 source-contract ordering and restore roadmap CI headroom

- Process lifecycle runs #46931586542 (PID 1 source SHA `c25c40deedf068de323c571fbf23ec87bf7a891b`) and #46932423180 (production descendant `9a8aae2685c3c53b8079b61e5f82465c29774187`) failed at the same raw `loop.index()` expression. The C calls span multiple lines; existing presence checks already normalized whitespace, but the later order checks did not. The preceding PID 1 clock-policy and boot-script regressions passed. Both duplicated blocks now build and use `loop_compact` for ordering and slicing.
- AI handoff #46932280223, #46932423179 and #46933520111 failed because `REFACTOR_ROADMAP.md` was 131300 bytes, above the 131072-byte hard limit. The active queue is now concise while the full whole-repository module dashboard remains. Historical snapshots were not changed.
- DDNSTO #46932280595 and Process inventory #46932280364 PASS on `fee39ff8f081722e317936b261590cf8ac056039`; XY-C1 #46932280182 completed Build/TRX/artifact. Wireless radio #46932423089 PASS and XY-C1 #46932423106 completed Build/TRX/artifact on `9a8aae2685c3c53b8079b61e5f82465c29774187`. Physical L4 is not verified.
- Atomic checker/handoff/roadmap repair parent: `1e9b0b8d12cca5e8b6d119e4d8a39b4c261497fb`. Exact-head Actions for this commit are pending; no local test run is claimed.

---

## 2026-12-02 — Preserve checked peer-band schedule state during DBDC restart

- In `restart_wifi_wl()` and `restart_wifi_rt()`, the peer radio was first read through checked `*_radio_x` NVRAM access but then passed through legacy boolean `is_radio_allowed_wl/rt()`. Those wrappers could collapse a schedule backend error into “radio disabled”, allowing a partial-band restart even though the peer target was unknown.
- Both directions now use `wireless_radio_restart_target_status()` with explicit band mapping (0 = 2.4GHz / `rt_radio_x`, 1 = 5GHz / `wl_radio_x`). Any NVRAM, schedule or clock failure aborts before peer startup, attempts rollback of both radios and returns the checked error.
- The wireless workflow's DBDC contract now verifies the checked helper, correct band mapping, abort-before-start ordering, rollback, and absence of lossy `is_radio_allowed_*` calls in those branches.
- Atomic source/workflow commit: `9a8aae2685c3c53b8079b61e5f82465c29774187` (parent `fee39ff8f081722e317936b261590cf8ac056039`). Exact-head Actions and combined status returned no result at documentation checkpoint; CI is **PENDING**. No local compile/test or hardware validation is claimed.

---

## 2026-12-02 — Revalidate DDNSTO after a process appears during procfs scan

- DDNSTO lifecycle #46927548321 failed on exact SHA `1f6cd6528cc4ad8d73a9b4b0d21d702dd188a7f2`, attempt 2. The available job log failed at the initial detached start with `initial start did not confirm daemon presence`, after all preceding lock/stop safety cases passed.
- Root cause was a tri-state mismatch: `pl_process_state()` returned 0 when a process appeared between its procfs snapshot and post-scan recheck, but `ddnsto_confirm_absent()` translated that presence into UNKNOWN. Startup then aborted rather than resampling PID and running DDNSTO's strict UID/executable-inode checks.
- The launcher now performs one bounded fresh identity-validated sample when this race is observed; repeated ambiguity remains UNKNOWN. The new test injects appearance exactly on the shared helper's third pidof call and checks the validated PID list. Lock ordering and safety assertions are unchanged.
- Source/test/handoff/dev-log are staged as one atomic commit from parent `0a43da46a9c1bd76b88296de39a730609eb89f81`. Exact-head Actions are PENDING; no local test PASS is claimed.

---

## 2026-12-02 — Preserve chronological PID 1 boot initialization errors

- `init_main_loop()` executes `init_time()`, optional boot-node preparation via `init_nodes()`, and then `init_sysctl()`. The previous merge order applied the later sysctl result before `optional_node_status`, so an early device-node failure could be hidden by a later sysctl failure. The new `init_router_result_first_error()` preserves the first nonzero status in operation order while retaining the existing degraded-boot and fatal-prerequisite boundaries.
- Added GNU89 policy cases for clean status, first/next errors, negative statuses, an optional-node `ENOENT` surviving later `EIO`, and an earlier clock error surviving subsequent failures. Updated both duplicated PID 1 source-contract sections and the mdev workflow's inline source/test contract.
- Atomic source/test/checker/workflow commit: `c25c40deedf068de323c571fbf23ec87bf7a891b` (parent `09f6ac68db231352982949f39fc7711bea029645`). Exact-head Actions had not appeared at the documentation checkpoint; CI is **PENDING**. No local checkout, firmware build or physical test is claimed.
- DDNSTO concurrent stop/start run #46927548321 remains queued without jobs/logs; it was not modified or re-labelled as diagnosed.

---

## 2026-12-02 — Fix extracted WAN status contracts and close CHNRoute/boot-launch validation

- CHNRoute updater source commit `15a0c9e1f8e45ea896d035658b36302f5d155e55` corrected the inverted custom-URL/APNIC fallback branch and added a separately tested downloader helper. Follow-up test commits `840bdcad`, `576c761` and `099572f` corrected fixture escaping, checked production-script/ROMFS integration and reset injected curl failure state between cases. Exact CHNRoute workflow #46927792868 PASS on `099572fbc44a1223fa78d40012624f546f75ee18`.
- Detached update-worker exec-status handshake commit `49f466fbcdaedb349a00eceade64894e4c3ee903`; PID 1 notification workflow #46925346453 PASS on that exact SHA. PID 1 boot-script detached launch was committed in `1f6cd6528cc4ad8d73a9b4b0d21d702dd188a7f2`; duplicate stale source contracts were corrected through `63ea4e3` and `6c9e55a`. On `6c9e55a`, PID 1 mdev #46929150296 and AliyunDrive WebDAV #46929150235 PASS.
- Checked WAN modem config-read errors were preserved in `6fd1e0a`; source-contract fixes followed in `a4105ff`, `f2e28fa` and `b057d3a`. USB modem WDM/NDIS workflow #46929685726 PASS on `f2e28fa141cf02fa9ba7f14a144c08459870b10e`. The f2 WAN route checker still failed because action-selection logic had moved into `queue_internet_lost_action_from_policy()`; b057 updated that contract and the Process AP-mode source contract to the same helper boundary. Exact b057 Process #46929995228 and WAN route #46929994212 both PASS.
- Frozen backup remained `72f4f157a084f8184b9597ca5bf334b8080e5807`. No local checkout/firmware build or hardware test was available. XY-C1 L3 and physical L4 are not claimed.
- DDNSTO concurrent stop/start run #46927548321 on `1f6cd65` remains queued after a rerun request; no usable new job logs were returned. Retain as an unresolved task.
- Documentation checkpoint parent/code tip: `b057d3a8fa9c3e30a8a81c8c460d3cd3e2a58821`; verify the new docs commit's exact-head AI handoff and size-guard workflows before treating this checkpoint as complete.

---

## 2026-12-02 — Repair duplicate PID 1 boot-script source contract

- The PID 1 mdev security workflow on descendant SHA `63ea4e31782b4e4bdfc67914b349c942aa0bc4bf` passed its mdev staging, retry, node-policy, child-reap, console-recovery and boot-result host tests, then failed in `scripts/check_dev_init_boot.py` at a second, stale assertion expecting `system("... &")` for the user and firmware startup scripts.
- The earlier assertion block in the same checker already required `start_detached_script()`; this follow-up makes the later duplicate use the same source contract and explicitly rejects both removed background-shell forms. No production code changed.
- Exact-head rerun is pending; no local test is claimed.

---

## 2026-12-02 — Preserve USB modem config-read errors across WAN selection and reconnect

- `select_usb_modem_to_wan()` used `get_modem_devnum()`, whose legacy zero sentinel collapses a failed checked NVRAM snapshot into “no modem”; this could proceed to clear selected WAN ownership. It now calls `get_modem_wan_start_config_status()` directly and aborts without mutating selection on failure.
- The automatic `di_lost_action == 3` reconnect path had the same lossy sentinel and could report success without queueing reconnect. It now propagates the checked configuration error so `detect_internet` can retry the one-shot action.
- The USB modem identity workflow now asserts both production call sites use the status-bearing snapshot and reject the legacy wrapper. Commit: `6fd1e0aea828cc7e36f8d7384d0e656fa480ac65`. Exact-head Actions were not returned at checkpoint; no local firmware build or hardware test is claimed.

## 2026-12-02 — Repair detect-link LED notification regression assertion

- The exact `6c1748e` detect-link workflow failure was caused by checking for the bare-call substring inside a valid returned expression. Replaced the overbroad assertion with a check for the actual bare statement while retaining the assertion that the callback returns the notification status.
- Commit: `3b3a06b6510f2d62b04ce8b8ca72047947a86662`. Exact-SHA Actions were not returned at checkpoint; this is a CI-checker fix, not a production-code change.

---

## 2026-12-02 — Report detached PID 1 boot-script exec failures

- `init_router()` used `system("script &")` for the optional persistent user startup script and packaged `autostart.sh`; the returned status belongs to the intermediary shell and cannot report a failed target `exec`.
- Both launches now use the existing close-on-exec error-pipe handshake. The helper uses `execvp()` on the absolute script path to retain the legacy `/bin/sh` fallback for executable text files without a shebang. Regression coverage checks that fallback, while the PID 1 workflow contract requires both boot call sites to use the helper and forbids the old background-shell form.
- Source/test/workflow and this record are one atomic commit (parent `576c761813e3da7d14477ba612c609c615ba32e8`). Exact-head Actions and firmware validation: PENDING at commit creation; no local checkout or local test execution was available. L3/L4 are not claimed.

---

## 2026-12-02 — Keep PID 1 notification batch failures sticky

- handle_notifications() processes up to ten notification markers in one batch and uses a single action_result to decide whether failed markers remain retryable. The storage unplug, NFS restart and ADSC/infosvr restart branches directly assigned their operation result, so a later successful event could overwrite an earlier failure and allow its marker to be consumed. All three now use rc_notify_merge_action_result(), preserving the batch's sticky failure state.
- Added a GNU89 regression for failure → success → success and extended the notification workflow's inline source contract to require the merged call at all three production sites and reject direct assignment.
- Source/test/workflow atomic commit: 72c2d60f4139d95f19a70217f2cdc7bb48948b34 (parent 963a6b790027c39778596574c290f96040f6a7e1).
- No local checkout was available. Exact-head Actions for the final push tip, including PID 1 notification queue stability, Process, NVRAM, SkipDBv2 and XY-C1, must establish the validation result; no local compile or firmware L3/L4 claim is made.

---
## 2026-12-02 — Reject stdio-error streams in UDB parent health checks

- UDB_streamsOpen_ previously treated any non-NULL FILE pointer as healthy. A failed stdio operation can leave a live FILE pointer with ferror set, so parent status could still report the database open. The predicate now rejects ferror on the commit marker, both data streams and both journal streams.
- The regression forces EBADF on the records FILE while preserving its FILE object, verifies ferror is set, then requires UDB_isOpen() to close every sibling stream and the commit marker before UDB_open() recovers the committed value.
- Exact source SHA 47087f16e4ea0e57f997126e5d5be0ecbfaf0cd1: Process inventory #46896899994 PASS; SkipDBv2 Regression #46896899962 PASS; SkipDBv2 Build and Scheduler Restore #46896899780 PASS; NVRAM transaction boundary audit #46896899739 PASS; XY-C1 Firmware Validation #46896899996 remained IN_PROGRESS at last observation.

---
## 2026-12-02 — Include commit marker in UDB parent health checks

- UDB_streamsOpen_ now requires the commit-marker FILE to remain open in addition to the index and records data/journal pairs. A missing marker stream can no longer leave UDB_isOpen() reporting a false healthy state.
- Regression coverage closes the marker FILE while both JFile pairs remain healthy, checks that UDB_isOpen() closes the parent and all sibling streams, then verifies UDB_open() recovers the committed value.
- Exact source SHA 55ee006c5f369f2e45b530d6e765f235b8ae657b: Build and Scheduler Restore #46896435518 PASS; Process inventory #46896435506 PASS; SkipDBv2 Regression #46896435521 and XY-C1 #46896435427 IN_PROGRESS at last observation; NVRAM #46896435507 CANCELLED. The next source SHA extends this guard with stdio error-indicator checks.

---
## 2026-12-02 — Reconcile stale UDB parent state before direct reopen

- UDB_open previously returned on the cached self->isOpen flag without checking whether a child JFile had already closed after an I/O error. It now validates the paired index/records streams through UDB_isOpen before taking the idempotent fast path; an inconsistent parent is closed and then follows the normal coordinated recovery/open sequence.
- Added a fault-injection regression that closes the records JFile on post-read ftell, calls UDB_open directly while the parent flag is still stale, and verifies the committed record survives. The SkipDBv2 source contract now binds both the guard and regression.
- Validation: source/test/checker changes are THIS COMMIT. Exact-head Actions on source SHA 3f12d36db6cec0d591e5d7160239f64174f8227e: SkipDBv2 Regression #46896173636 PASS; SkipDBv2 Build and Scheduler Restore #46896173285 PASS; Process inventory #46896173151 PASS; MiniUPnP UDP #46896173104, NFQUEUE #46896173149 and select #46896173139 PASS; 802.1x #46896173450 PASS. NVRAM audit #46896173251 was CANCELLED, not PASS, and XY-C1 #46896173215 remained IN_PROGRESS. AI handoff documentation run #46896173090 failed because the handoff lacked the exact required heading '## Active task'; the follow-up handoff update restores that section. No local checkout was available for a local build. This production-source commit requires its own exact-SHA firmware Build, TRX and artifact checks before L3; hardware L4 remains unverified.

---
## 2026-12-02 — Fail closed on incomplete automount mount-owner inventories

- Source change: `mount_from_device()` retains the final record terminator across command substitution via a sentinel; empty inventories and unterminated final rows return UNKNOWN (3), not a safe-to-unmount/foreign-owner result.
- Added shell regression for an empty `/proc/mounts` snapshot and a complete-looking six-column final row lacking LF. Static source contracts were synchronized after the first USB workflow attempt exposed an obsolete assertion expecting the previous direct `cat` capture.
- Main before this handoff checkpoint: `20c8b3bc3b210e971dd874960f695f62bc40b74b`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- CI: USB run #46881909088 completed/success; Verify disk spindown fails closed when mount inventory is unavailable=success; Verify automount mount-owner inventory fails closed=success; Verify filesystem-check NVRAM reads fail closed=success; Verify whole storage caller graph, operation locks and failure propagation=success; Verify checked storage eject and firmware persistence gates=success. Firmware: XY-C1 #46881073145 on 5d42cd6 completed/success; Build XY-C1=skipped; Verify TRX output=skipped; Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9=skipped; no L3 claim unless Build, TRX verification and artifact upload passed on one production SHA. Hardware L4 remains unverified.

---

## 2026-12-02 — Protect parent disks from nested mounted and swap partitions

- The spindown matcher previously rejected the hierarchical suffix `1p2`, so `/dev/sda1p2` did not protect parent disk `sda` from being treated as idle. The source now validates positive decimal partition components separated by `p`, and shares the rule between direct mount and block-alias candidate matching.
- The regression covers direct nested mounts, a by-UUID symlink to a nested partition, parent and immediate-parent protection, unrelated-disk non-matches, nested active-swap aliases, and invalid/leading-zero components. The first fixture attempt used a double-escaped newline and correctly triggered UNKNOWN; the fixture was corrected before the passing run.
- Production source commit: `634e00c7607df36779fa475c7ba30dd695622364`. Exact-main USB storage #46880115317 and Process inventory #46880115221 PASS on `1d924867f8bdbf9e4774edb8499706300fd8c88b`. Focused local POSIX-shell matcher regression PASS.
- Exact XY-C1 #46879635744 targets the production source SHA and was IN_PROGRESS at Build; TRX/artifact pending. No L3 or L4 claim until the exact evidence completes.

---

## 2026-12-02 — Canonical removable block-device aliases in safe-eject inventory

- Production SHA `014f40fbf216ac80a1cb5211c993aa7b2e868aab` now applies the shared canonical sd/mmcblk name validator to physical-eject disk/partition and raw-swap matching. Zero and leading-zero partition aliases are rejected; regression coverage includes both naming families.
- Exact USB storage #46873198377, AP/router mode #46873198354, HTTPD #46873198627, Process inventory #46873198412 and NVRAM audit #46873198669 PASS. Exact XY-C1 #46873198596 remains IN_PROGRESS at Build; TRX/artifact pending, so L3 is not claimed. Physical L4 remains unverified.

---

## 2026-12-02 — Reject malformed automatic filesystem-check selectors and repair exact-source CI

- Parent main: `905ef015d05bb808f44ea6f0fb15c6b320d5b762`; strict selector source commit: `ef020e0795cbde25533244ed0aa7249f182e03f7`.
- `storage_fsck_read_achk_enable()` now accepts only the legacy missing/empty value and explicit `0` or `1`. Any other successful NVRAM payload returns 22; the automount caller's checked-status gate aborts before fsck or mount. Backend read failures still preserve their original nonzero status.
- Extended the shell mock/regression for `2`, `-1`, `yes` and `01`; local mocked shell validation passed. Static contracts now pin the accepted value domain and the storage workflow push/PR filters both watch the helper and regression files. HTTPD's inline source contract now checks the common early preflight instead of requiring policy sourcing inside the ext-only branch.
- Atomic CI corrections: `b418c52` corrected escaped newlines in the shell fixture after HTTPD #46870036297 exposed the fixture mismatch; `99603d9` isolated test state in a private temporary directory; `76220d1` updated the umbrella checker's expected PASS marker after USB #46870431589 failed at that stale marker (the FSCK runtime step itself had passed).
- Exact verification: USB storage #46870809478 PASS on `76220d1` (FSCK step 47 and storage/eject gate step 49 PASS); HTTPD #46870431705 and Process inventory #46870431601 PASS on `99603d9`; AI handoff contract #46870221403 PASS on `b418c52`. XY-C1 #46870809316 on `76220d1` reported success but skipped Build/TRX/artifact, so no L3 claim.
- Latest production SHA is `a893a1e`, which adds the separate JFile first-journal-position fail-closed fix. Exact-head SkipDBv2 #46871224267, NVRAM audit #46871224217, Process inventory #46871224299 and XY-C1 #46871224292 were in progress at this checkpoint. Hardware/runtime L4 is not verified.

---

## 2026-12-02 follow-up — Current-source state after filesystem-check NVRAM guard

- Current source head before this documentation refresh: `c206fcfaad6f0675a0735fd5304c0151a14feb09`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- The `achk_enable` guard and regression are present: checked NVRAM reader is wired into automount; private test temp: not verified.
- Exact-head CI: #46869726757 XY-C1 Firmware Validation: in_progress; #46869726745 NVRAM transaction boundary audit: in_progress; #46869726771 SkipDBv2 Regression: in_progress; #46869726925 Process lifecycle inventory - c206fcfaad6f0675a0735fd5304c0151a14feb09: completed/success. Do not label pending as PASS. Recent source history: `c206fcfa` Reject JFile path changes while streams are open; `3fc2c543` Refresh handoff for filesystem-checker NVRAM hardening; `0d0437f1` Fail closed when JFile stream position becomes unknown; `96f184b7` Fail closed on filesystem-checker NVRAM read errors.

---

## 2026-12-02 — Prevent NVRAM errors from enabling automatic filesystem repair

- Found `automount.sh` used unchecked `nvram get achk_enable`. Empty output is the historical default-on state, so a backend read failure could silently run `fsck.fat -a`, `chkntfs -a` or `e2fsck -p`, despite an explicit setting being unavailable.
- Added `storage_fsck_read_achk_enable()` using `nvram get_checked`. The caller only reads it when the filesystem type has a corresponding executable checker; a missing key remains empty for compatibility, while a nonzero backend result releases the prepared mountpoint and lock fd 8 and aborts before any repair or mount. Existing repeated policy sourcing was moved to the common preflight.
- Added regression for explicit disabled/enabled values, missing-key empty success, backend error status preservation and invalid arguments. Added static source-order checks and storage/XY-C1 workflow paths and execution step.
- Source commit: `96f184b70f9b8b175aa3bec899d672d3d2bfd835`; source head before this documentation refresh: `0d0437f1efe3787a6be70efe4b0397df8e767f7a`. Exact-head Actions: XY-C1 Firmware Validation #46869002145: in_progress; Process lifecycle inventory - 0d0437f1efe3787a6be70efe4b0397df8e767f7a #46869002023: completed/success; SkipDBv2 Regression #46869001974: completed/success; NVRAM transaction boundary audit #46869002052: completed/success. Do not claim pass unless the recorded run conclusion is `success`.

---

## 2026-12-02 — Validate Entware feeds and propagate Optware startup failures

- Parent before the feed-policy slice: `fc7ada4b461d407b14ec23ac79bf387aa3a57491`; source commit: `3cf281caa84937e2d28302166e77d513290101a8`.
- `opt-opkg-upd.sh` originally trusted an installed `/opt/bin/opkg` and returned success without validating `/opt/etc/opkg.conf`. Added a fail-closed shared parser: HTTPS and local `file:/` feeds are supported; HTTP/FTP, malformed/unknown source directives, empty/no-source configs and symlinked config files are rejected. Regression cases and static source contracts were added.
- `opt-start.sh` had two caller-side bypasses: mode 2 discarded updater failure, and an existing-opkg file check skipped the validator. Added `optware_lifecycle_run_package_updater()` to close lock fd 9 and preserve exit status; both package managers use it, and Entware startup now invokes the updater for an existing opkg so its validation-only path runs.
- Atomic follow-ups: `d84e2f3eaaf3ab4b227a0dcdd3e7b7bde85292dc` (failure propagation/helper/tests), `d1a673f8cefe781ed2c4696ccf3fb8fe91db451e` (correct `/proc/self/fd/9` test fixture), `fba275629359f0a1e2886b3f31ef7719f881dc9e` (remove existing-opkg bypass). Current main includes concurrent procps follow-ups `6f8ebc8` and `0296d72`.
- Exact test evidence on `fba2756`: Optware startup test printed `Optware package updater preserves failure status and closes lifecycle fd: PASS`; USB storage hotplug #46861056588 PASS, including BusyBox ash lifecycle tests. Overall Process #46861056533 failed later at the concurrent procps checker; `6f8ebc8` corrected the matcher/path parity and `0296d72` completed the scan-errno state. Current Process #46861709557 is in progress; Process inventory #46861709436 PASS. XY-C1 #46861709420 is building; L3 not claimed.
- Related MTD checker mismatch on `fc7ada4` was corrected by `39bb3f2`; exact MTD #46859992265 PASS. Frozen backup unchanged; hardware L4 NOT VERIFIED.

---

## 2026-12-02 — Correct MTD retry helper declaration order

- Parent main SHA: `8e2ecea9ed525e8f637db3f54ce24c0bcc7b9fa9`; source commit: `9116efbd00991230de1f3341e2339c08439ebb0f`.
- Exact MTD workflow #46856944587 on parent `a8250d5` failed compiling the first image-read test: `mtd_io_open_with_retry()` called `mtd_io_should_retry()` before its static definition, triggering an implicit declaration and conflicting static declaration under `-Werror`.
- Moved the open adapter below the retry primitive in `trunk/user/mtd_write/src/mtd_io_retry_policy.h`; no behavior/API change beyond fixing declaration order.
- Exact current MTD workflow #46857374639 PASS with all MTD host regressions and source contracts. Process Inventory #46857374745 PASS and NVRAM audit #46857374788 PASS on this SHA. XY-C1 #46857374852 was still at Build XY-C1 when checkpointed; TRX/artifact pending. L3 not yet claimed; hardware L4 NOT VERIFIED.

---

## 2026-12-02 — Reject non-regular JFFS2 source files

- Parent main SHA: `a8250d51c76b5d281247a9b2ca56ff2ce31a89d1`; source commit: `8e2ecea9ed525e8f637db3f54ce24c0bcc7b9fa9`.
- JFFS2 source ingestion opened paths read-only but could block indefinitely when a supplied path resolved to a FIFO. A later fstat did not help because open itself could wait for a writer.
- Opened the source with `O_RDONLY | O_NONBLOCK`, then required `S_ISREG(st_mode)` before accepting the source size. Added an injected FIFO-mode regression and updated the source contract.
- This commit's changes are included in descendant `9116efb`, whose MTD workflow #46857374639 passed. Exact 8e2-specific run was not separately used as validation. No L3/L4 claim for this individual source SHA.

---

## 2026-12-02 — Bound interrupted MTD device opens

- Parent main SHA: `d07cc258e836f6ea4aba5dfa264d9d70b02df8e0`; source commit: `a8250d51c76b5d281247a9b2ca56ff2ce31a89d1`.
- `mtd_open()` had raw opens for both `/proc/mtd`-resolved paths and the direct fallback. Persistent EINTR could make a firmware update fail on a transient signal rather than retrying safely.
- Added shared `mtd_io_open_with_retry()`, used it for both resolved paths and the fallback, preserved the final open errno across `fclose()`, and routed JFFS2 source open through the same adapter. Tests cover EINTR→success, bounded persistent EINTR, non-EINTR errors and invalid callbacks.
- Exact MTD workflow #46856944587 FAILED at compile due to the adapter being placed above the retry primitive declaration. This real CI failure is corrected by descendant `9116efb`; exact descendant MTD workflow #46857374639 PASS. No firmware L3 claim for this failed SHA.

---

## 2026-12-02 — Bound legacy procps process-file opens

- Parent main SHA: `051d0df436be152fb8e1bd6b50bbd7c8e63d3a21`; source commit: `d07cc258e836f6ea4aba5dfa264d9d70b02df8e0`.
- Legacy `read_to_buf()` in `trunk/user/shared/src/pids.c` already used bounded retry for the subsequent read, but still called raw `open()`. An EINTR on the open path could prematurely end legacy procfs scanning.
- Reused `process_io_open_with_retry()` and `process_io_system_open`; added a source-contract assertion scoped to `read_to_buf()`.
- Exact Process inventory/lifecycle regression #46856396883 PASS. XY-C1 #46856396914 was still running at Build when superseded by later source commits; no L3 claim for this SHA.

---

## 2026-12-02 — Complete short and interrupted JFFS2 partition reads

- Parent main SHA: `638609e3d0d38db951cf0aced6abdee112f68a1b`; source commit: `051d0df436be152fb8e1bd6b50bbd7c8e63d3a21`.
- `mtd_write_jffs2()` treated one short `read(outfd, ..., erasesize)` as end-of-space. POSIX permits short reads without EOF, and EINTR could be misclassified as a partial block.
- Added `mtd_jffs2_read_eraseblock()` to complete each eraseblock across short reads, retry consecutive EINTR within the shared eight-interruption budget and reset the budget after positive progress. It distinguishes a full block, clean partial EOF and hard read failure. Added short-read, EINTR, partial EOF, EIO and persistent EINTR regressions.
- Exact MTD #46855227621 PASS; Process Inventory #46855227536 and NVRAM audit #46855227558 PASS. Exact product-source XY-C1 #46855227589 PASS including Build XY-C1, TRX verification and artifact upload. This SHA is L3 VERIFIED; hardware L4 NOT VERIFIED.

---

## 2026-12-02 — Preserve firewall staging errno across rollback

- Parent main SHA: `61944d317bd40e93b66036a8a70d7e0f720421f9`; source commit: `638609e3d0d38db951cf0aced6abdee112f68a1b`.
- Core firewall restore staging failure invoked rollback and snapshot cleanup callbacks that could overwrite the primary operation's errno.
- Added `firewall_restore_transaction_abort_preserving_errno()` and used it in the staging-failure cleanup path. Regressions simulate rollback and unlink callbacks changing errno; the primary ENOSPC remains observable and errno-less failure is normalized to EIO. Workflow source contract binds the actual call site.
- Exact Firewall Startup Stability regression #46854640515 PASS. NVRAM boundary #46854640801, WAN DHCP #46854640620, Process #46854640527, AP/router mode #46854640467, AI handoff #46854640464, IPv6 service #46854640388, WAN route #46854640353, Fullcone NAT #46854640349 and HTTPD Security #46854640683 also PASS. XY-C1 #46854640346 was still in progress at last observation; no L3 claim. Hardware L4 NOT VERIFIED.

---

## 2026-12-02 — Bound MTD rollover tail-write interruptions

- Parent main SHA: `eee9dc2f3aa2959c3380d75935754d62e5598cb0`; source commit: `61944d317bd40e93b66036a8a70d7e0f720421f9`.
- MTD partition rollover tail writes retried EINTR indefinitely, allowing an update operation to spin without observable progress.
- Reused the shared bounded MTD retry budget, reset it only after positive write progress, and added persistent-EINTR/descriptor-cleanup and interruption-progress-reset regressions plus source-contract assertions.
- Exact MTD storage workflow #46853771634 PASS. No exact product-source Build/TRX/artifact result was established for this SHA; L3/L4 not claimed.

---

## 2026-12-02 — Exact-head verification of bounded JFile durability retries

- Production source SHA: `6cf878cd9397ff5111d9d52af92868dfa7bce5ea`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- SkipDBv2 Regression #46850284803 PASS: Configure/build succeeded and CTest reported 59/59, including the persistent-fsync-EINTR bound and eight-interruptions-then-success regression.
- Scheduler Restore #46850284781 PASS; Process inventory #46850284639, MiniUPnP UDP/NFQUEUE/select #46850284581/#46850284800/#46850284980, and 802.1x #46850284545 PASS. NVRAM audit #46850284636 and XY-C1 #46850284864 were still in progress at the latest poll.
- AI handoff #46850285046 initially failed because the roadmap was 1,024 bytes above its 128 KiB ceiling. Documentation-only follow-up #46851220961 PASS on `f0a1f13bdaee9819e5a88121030e91f0708eb37f`; roadmap is now 126,667 bytes. No firmware or hardware claim is inferred from the docs-only run.

---

## 2026-12-02 — Bound repeated EINTR during JFile durability barriers

- Parent main SHA: 6f05cc73d6d3f9ed795623997f68e6350893da72.
- JFile_hardSyncFileDescriptor_ previously retried fsync/F_FULLFSYNC on EINTR without a bound. Persistent interruption could keep a database commit inside its durability barrier indefinitely.
- Added a shared eight-retry policy used by both platform branches. The ninth consecutive EINTR remains a hard failure; existing callers close the failed stream, causing the coordinated UDB transaction to abort rather than claim durability.
- The Linux journal regression wraps the real fsync() at the public hard-sync entry point. It covers persistent EINTR (bounded failure after nine calls) and eight EINTR followed by a successful real sync.
- No local checkout/build was available. Exact-head SkipDBv2 Configure/build/CTest, AI handoff and XY-C1 Build/TRX/artifact checks are pending; no L3/L4 claim is made.

---
## 2026-12-02 — Reject duplicate unindexed live UDB PIDs during startup

- Parent main SHA: `cffbf9ff50a29522f96ad1cf7a4677055467f2a5`.
- Startup intentionally accepts low-level physical records whose caller-assigned PIDs have no index mapping, but two live unindexed rows may not claim the same PID. Existing index-position checks reject duplicate indexed rows; they did not detect duplicate rows when both mappings were absent or zero.
- Startup now gathers only unindexed live PIDs, uses overflow-checked allocation and sorts once to reject duplicates. Existing indexed mapping validation and O(1) runtime lookups are unchanged; O(n log n) sorting applies only to the unindexed startup set.
- Added close/reopen regressions for duplicate PID 64 beyond index EOF and duplicate PID 1 in a released index hole. Both fixtures require startup to fail closed.
- No local checkout/build was available in this environment. Exact-head SkipDBv2 build/CTest and AI handoff validation are pending; no L3/L4 claim is made.

---

## 2026-12-02 — Reject malformed and negative MTD numeric options

- Parent main SHA: `ac0214c0dfbb5675dc430b5cd37565edbcf33857`.
- MTD CLI options `-s/-p/-l/-o/-c` used `strtoul(optarg, 0, 0)` without an end pointer. Inputs such as `12junk` were accepted as 12, and negative values such as `-1` could wrap to a large unsigned value; `-s` could also truncate when stored in int.
- Added strict base-0 parsing with complete-string validation, negative rejection, size_t round-trip bounds and an explicit INT_MAX check for `-s`. Existing decimal/octal/hex syntax and leading whitespace/plus compatibility remain.
- Added a standalone boundary regression for valid bases, suffixes, negative values, malformed octal/hex, overflow and int truncation. MTD host and XY-C1 workflow path filters now watch the production parser header.
- Exact predecessor `ac0214c`: MTD writer regression and AI handoff PASS; XY-C1 cross-build still in progress at last poll. This parser slice has no result yet; no L3/L4 claim.

---

## 2026-12-02 — Bound consecutive MTD writer I/O interruptions

- Parent main SHA: `e464780daaf866a986ee084da9bc9933f89e6bd9`.
- Image input, NAND dump, image verification, JFFS2 source open/read and MTD write-all paths retried persistent EINTR indefinitely; image input also retried persistent EAGAIN. These synchronous firmware update/dump operations could spin forever without progress.
- Added a shared eight-retry budget, reset only after positive I/O progress. The ninth consecutive interruption fails with its original errno; legacy EAGAIN retry remains opt-in for image input only.
- Regressions cover persistent EINTR/EAGAIN, progress resets, and the affected image/dump/verify/JFFS2/write paths. MTD host and XY-C1 path filters include the new production policy header.
- Exact predecessor `e464780`: SkipDBv2, AI handoff, Process inventory, MiniUPnP and 802.1x checks PASS; NVRAM audit and XY-C1 Build/TRX/artifact were pending at last poll. This slice has no result yet; no L3/L4 claim.

---

## 2026-12-02 — Reserve unindexed physical UDB PIDs during startup allocation

- Parent main SHA: `0c0d030a94383a56ebf155961e5f53fb749b6c4e`.
- Confirmed allocator defect: startup accepts valid low-level physical records whose caller-assigned PID has no index mapping, but index reconstruction can still leave that PID allocatable. A PID above index EOF was not included in the allocator high-water mark; an unindexed row whose PID occupied a zero-mapping slot could leave that free-list hole reusable. Either case could allow a later managed insert to reuse a live physical PID and make the next startup reject the duplicate row/index binding.
- Startup reconciliation now raises `index->maxPid` for every higher live physical PID and removes the PID from the reusable-hole list when its existing index mapping is zero. This is startup-only; indexed runtime PID lookups remain O(1).
- Added close/reopen regressions for both cases. Each appends a low-level raw row with PID 1, verifies the next managed allocation uses PID 2, reopens again, and checks the raw physical payload remains intact.
- Exact predecessor `85700d4`: SkipDBv2 #46842657650 PASS (Configure, full build, CTest 59/59); MiniUPnP select/NFQUEUE/UDP #46842657618/#46842657732/#46842657785 and 802.1x #46842657731 PASS. AI handoff #46842657768 failed on an earlier missing historical checkpoint; #46842994099 on `0c0d030` then failed only because the root log had 122 records. This commit rotates the oldest 103 complete records into part-052, retaining exactly 20 root records.
- No local checkout/build was available. Exact-head SkipDBv2 and AI handoff validation pending. XY-C1 #46842338000 still needs an exact outcome for production SHA `4db6a9d`; no L3 claim. Hardware L4 NOT VERIFIED.

---

## 2026-12-02 — Restore mandatory AI handoff accuracy checkpoint

- Parent main SHA: `85700d4f96bc4485d862fe41a34eb264a55599f4`.
- Exact-SHA SkipDBv2 #46842657650 PASS: Configure, full build and CTest 59/59, including the append-cache storage regression.
- Exact-SHA 802.1x #46842657731 and MiniUPnP select/NFQUEUE/UDP #46842657618/#46842657732/#46842657785 PASS.
- Exact-SHA AI handoff #46842657768 FAILED because the prior handoff refresh had truncated the archived `## Verification boundary` and `## Mandatory handoff checkpoint` sections, including the required sentence `The checkpoint is mandatory; a document edit is conditional.`.
- Restored the complete historical handoff section from the pre-truncation revision and reinstated the required end-of-session accuracy checkpoint. No production source/test changes in this repair.
- Exact `85700d4` has no NVRAM or XY-C1 run in the Actions list; do not claim L3 for it. Exact-head AI documentation revalidation pending.

---

## 2026-12-02 — Repair append-cache checker and handoff contract

- Parent main SHA: `4db6a9dd6af4f6a0bf63bf8bbb545c1e1ffa3ebf`.
- Exact-SHA SkipDBv2 #46842337802 FAILED in the source-contract preflight because the new append checker searched for a literal backslash-n marker instead of the actual newline before `failed:`; Configure/build/CTest did not run.
- Exact-SHA AI handoff #46842337792 FAILED because the refreshed final mandate omitted the required literal phrase `Before context exhaustion`. The handoff validator identified this exact missing rule.
- Other completed checks on `4db6a9d`: Process #46842337773, 802.1x #46842337847, MiniUPnP select/NFQUEUE/UDP #46842337789/#46842337871/#46842337813 PASS. NVRAM #46842337803 and XY-C1 #46842338000 were still IN_PROGRESS at last poll.
- Fixed the Python newline search and restored the literal handoff checkpoint phrase while keeping a single final cross-session mandate. Production source/test changes from `4db6a9d` are unchanged; exact-head rerun pending.

---

## 2026-12-02 — Clear stale UDB record cache after successful append

- Parent main SHA: `54e82d352d80353a4e26d832126012d33370b5b0`.
- Exact-SHA `54e82d3`: SkipDBv2 #46840986771, NVRAM #46840986226, AI handoff #46840986288, Process #46840986808, 802.1x #46840986244, MiniUPnP select/NFQUEUE/UDP #46840986188/#46840986396/#46840986266 PASS. XY-C1 #46840986723 remained at Build XY-C1; TRX/artifact were pending at last poll. No L3 claim for this SHA.
- `UDBRecords_newRecord()` reuses the shared record cursor at EOF. If that object previously loaded a different row, `UDBRecord_saveWithDatum_()` overwrote its header and appended the new payload but left its old non-empty `data` cache intact.
- Clear the cache only after the new payload has been fully written. Failed writes retain the old cache/rollback state. The regression loads row A, appends row B through the same cursor, checks the cache is empty, commits, and verifies row B can be read back.
- Exact-head checker, build and CTest pending.

---

## 2026-12-02 — Preserve caller-owned payload snapshots during UDB relative cursor traversal

- Parent main SHA: `04915486952a71ad2d4e58600513b30c4b42b45f`.
- `UDBRecords_recordAfter_()` shallow-copied a caller-supplied record, then its private relative-position probe called `UDBRecord_readHeaderAtKnownPosition_()` on that copy. If the supplied row had since become EMPTY, tombstone invalidation cleared the aliased caller-owned `UArray` even though the traversal only needed persisted PID/extent metadata.
- Set the private `persisted_record.data` pointer to NULL before probing. Added a storage regression that clones and loads a live row, removes that same persisted row, traverses to the next live row, and verifies the caller's detached snapshot bytes/metadata were not mutated. Added checker expectations for both the source guard and regression call.
- Exact predecessor host SkipDBv2 #46839734314 passed CTest 59/59; exact-fit follow-up base `0491548` SkipDBv2 #46840666983 was still running at dependency setup, and XY-C1 #46840667029 was still in pre-build setup. AI handoff #46840667038 passed. No local build result; this commit's exact-head Actions pending.
- L3/L4 are not claimed for this change.

---

## 2026-12-02 — Synchronize the exact-fit compaction tombstone cursor

- Parent main SHA: `123df21eb0eeca67143a3e9725a27ac9adeb62fb`.
- Exact-SHA `123df21` SkipDBv2 #46839734314 PASS (integration contract, Configure, full build and CTest); NVRAM #46839734746 PASS; AI handoff #46839734415, Process #46839734316, 802.1x #46839734328, and MiniUPnP select/NFQUEUE/UDP #46839734674/#46839734513/#46839734780 PASS.
- XY-C1 #46839734349 remained in `Build XY-C1` at the last poll; TRX verification and artifact upload were pending. No L3 claim for `123df21`; hardware L4 remains unverified.
- Exact-fit compaction writes the source tombstone through `firstEmptyRecord`, but `UDBRecords.record` still points to the source `record` object. After the PID-map update, its cached header was still NORMAL and its data buffer still contained the moved row's bytes, even though that source position is now EMPTY on disk.
- After the PID-map update, synchronize the reusable source cursor header from `firstEmptyRecord` and clear its cached bytes. A same-sized two-row regression checks tag/PID/extent/cache and verifies the moved PID still reads correctly. Exact-head Actions pending.

---

## 2026-12-02 — Invalidate tombstone payloads in every successful header-write path

- Parent main SHA: `c956feaa9add5b511feb849750f032e2c27b8d40`.
- Exact-SHA SkipDBv2 run #46839031526 passed integration contracts and entered CMake Configure; build/CTest were pending at last poll. Same-SHA AI handoff, 802.1x and MiniUPnP select/NFQUEUE/UDP passed.
- Audit found compaction writes a source row's EMPTY header through `UDBRecord_saveHeaderAtKnownPosition_()` directly, bypassing the cache clear in `UDBRecord_remove()`. Public `UDBRecord_saveHeader()` uses the same helper and had the same gap.
- Centralized invalidation in the successful known-position header writer: after header persistence succeeds, clear cached bytes when the new tag is EMPTY. This covers removal, public header saves and compaction tombstones; failed writes preserve cache.
- Added regression checks for the retained compaction cursor after a larger-hole move and public header-only tombstoning using an intentionally aborted transaction. Exact-head CI pending.

---

## 2026-12-02 — Update UDB tombstone integration contract for split C statements

- Parent main SHA: `afbef6a77558de87de39a2c2a6f589876fdedc7a`.
- Exact-SHA SkipDBv2 run #46838694014 failed in the workflow's pre-build integration contract check: it expected the removal cache clear to appear on one C source line, but `UDBRecordWrite.c` intentionally uses a two-line NULL guard and buffer-clear call.
- Updated the integration source contract to require both actual statements independently. The source-level ordered contract introduced in the preceding checker repair still verifies that persistence succeeds before the cache clear and success return.
- Configure/build/CTest were skipped on that failed run. Exact-head rerun pending; same-SHA AI handoff, 802.1x and MiniUPnP select/NFQUEUE/UDP passed. No L3/L4 claim.

---

## 2026-12-02 — Correct escaped newline in UDB removal source contract

- Parent main SHA: `32811557803941e20eb2ed4a4001d9ac51ced069`.
- Exact-SHA SkipDBv2 run #46838404586 failed before Configure. The previous static-contract repair still searched for the literal two-character sequence `\\n` because its Python source contained a double-escaped newline marker; consequently the remove-function range was empty.
- Corrected the Python literal to `"\n// save"` (one source backslash, interpreted as a newline) while retaining ordered checks for persisted header write → data NULL guard → buffer clear → success return.
- No production or regression-test files changed in this checker-only repair. Exact-head CI pending; no L3/L4 claim.

---

## 2026-12-02 — Align tombstone-removal checker with C formatting

- Parent main SHA: `2e93e0d4e12682e5c72cb7ea0bc0df3e94c314e7`; tombstone cache invalidation source and runtime regression are committed in `65298a00ef4b505fa7d10ea0fab160e40e80a43b`.
- Exact-SHA SkipDBv2 run #46837426046 failed during the Python source-contract precheck, before Configure/build/tests. The contract expected a one-line `if (self->data != NULL) UArray_setSize_(...)`, while the C source uses separate guard and call lines.
- Replaced the formatting-sensitive substring with ordered structural checks: removal write precedes the NULL guard, clear call and success return. Runtime regression remains responsible for payload invalidation behavior.
- Exact-head rerun pending. Host documentation and MiniUPnP/802.1x actions passed on `2e93e0d`; no L3/L4 claim.

---

## 2026-12-02 — Repair SkipDBv2 tombstone-cache regression contract

- Parent main SHA: `65298a00ef4b505fa7d10ea0fab160e40e80a43b`; source cache invalidation slice committed as `65298a00ef4b505fa7d10ea0fab160e40e80a43b`.
- Exact-SHA SkipDBv2 run #46837057640 failed before Configure because Python reported an unterminated string literal at checker line 935. The job log identified the malformed `UDBRecord_setPosToEnd(NULL);` assertion.
- Repaired checker syntax, aligned the tombstone diagnostic matcher with the updated regression, and corrected expected clear-helper counts for successful EMPTY-header paths (known-position reader 3, public reader 2).
- Exact-SHA revalidation pending. Same-SHA AI handoff, Process, 802.1x, and MiniUPnP select/NFQUEUE/UDP passed; NVRAM and XY-C1 remained in progress at last poll. XY-C1 had not reached Build.
- No production source change in this repair; no L3/L4 claim.

---

## 2026-12-02 — Invalidate UDB payload caches when rows become tombstones

- Parent main SHA: `213d15b68b091e595e2835c22d65af77cf357d77`; rejected-header cache invalidation is committed there.
- A valid EMPTY/tombstone header still left a previous NORMAL row's bytes in `UDBRecord.data` when callers used either header-only reader. Successful `UDBRecord_remove()` also retained its prior payload in the same object.
- Clear cached payload bytes after a successful tombstone write and whenever public or trusted header reads accept an EMPTY header. Failed writes preserve the old cache; closed streams remain non-mutating.
- Extended the low-level storage regression using deep clones: removal clears the live object's buffer, public and trusted header reads clear cloned stale payloads, and persisted PID/extent metadata remains unchanged.
- Exact-head CI is pending; prior exact `4bccb49` XY-C1 Build/TRX/artifact passed (artifact #15582102022, 12,900,220 bytes). No L4 claim.

---

## 2026-12-02 — Clear stale UDB metadata on rejected header reads

- Parent main SHA: `4bccb49bd1c5660bcdddbbfa0b6d04a16e75276d`; failed payload-buffer clearing landed in that parent.
- Public `UDBRecord_readHeader()` and the trusted known-position header reader reset invalid headers without clearing an earlier payload retained in the caller-owned buffer. The public `UDBRecord_readDatum()` boundary-rejection path also retained stale cached PID/size metadata.
- Clear payload bytes on readable header-extent/boundary failures and invalidate public metadata on an externally supplied non-boundary position. Closed/unavailable streams still return before mutation.
- Regression repopulates a real payload before each failed public data/header and trusted truncated-header read; it requires empty bytes and invalid metadata. PID-index internal lookups remain O(1).
- Exact-head validation is pending. No L3/L4 claim.

---

## 2026-12-02 — Clear stale payload buffers after failed record reads

- Parent main SHA: `2cd215de301b1e098eb07576af613d14e5ef4134`; tombstoned-source relocation guard committed as `2cd215de301b1e098eb07576af613d14e5ef4134`.
- Public `UDBRecord_readDatum()` returned an empty Datum for an invalid physical offset but left an earlier successful payload in the caller-owned `UDBRecord.data` buffer. The known-position payload reader also retained old bytes on malformed-header/extent failures.
- Added a shared buffer-clear helper and clear cached bytes on failed boundary/header/payload reads and tombstones. Closed or unavailable streams return before mutation, preserving the existing closed-stream contract.
- Added a regression that clones a record with a populated payload buffer, points the clone into the owning payload, calls the public reader, and requires an empty Datum plus an empty cached buffer.
- Exact `2cd215d`: SkipDBv2 build + CTest 59/59 PASS; NVRAM, AI handoff, Process, 802.1x and MiniUPnP select/NFQUEUE/UDP PASS. XY-C1 firmware build was still in progress; TRX/artifact pending.
- Exact-head validation of this failed-read-buffer fix is pending. L3/L4 are not claimed.

---

## 2026-12-02 — Reject relocation from a tombstoned UDB record

- Parent main SHA: `971571138f88a9ebafcbe0540ab49ca37a3a3e50`; geometry-before-journal ordering committed as `971571138f88a9ebafcbe0540ab49ca37a3a3e50`.
- The low-level compaction copy stage validated source boundary and destination hole capacity, but did not require the source header tag to be NORMAL. A direct caller with a pending journal could copy an EMPTY tombstone over another hole.
- Added a live-source requirement after destination geometry validation and before the journal gate/buffer read. Compaction already skips empty rows and remains compatible.
- Added a regression with a larger destination hole and a later tombstoned source. It prepares metadata in the journal, confirms the helper rejects without extra journal bytes or physical changes, then closes/reopens to verify the uncommitted metadata is discarded and both PIDs remain absent.
- Exact `9715711` SkipDBv2 #46833090118 PASS (source integration, Configure, full build, CTest 59/59); NVRAM #46833090151 PASS; AI handoff #46833090050, Process #46833090267, 802.1x #46833090071 and MiniUPnP select/NFQUEUE/UDP #46833090261/#46833090159/#46833090062 PASS. XY-C1 #46833090041 was still cross-building; TRX/artifact steps pending.
- This source guard requires exact-head revalidation. L3/L4 are not claimed.

---

## 2026-12-02 — Preserve UDB relocation geometry checks before journal gating

- Parent main SHA: `28c757b862409ef3a341a64ed9804a77b108a09d`; readiness-count checker fix committed as `28c757b862409ef3a341a64ed9804a77b108a09d`.
- Exact #46832613312 on `90157f2` failed before Configure because the checker expected 8 readiness-helper occurrences while the truncation helper brought the source count to 9. The checker was corrected, and exact #46832793330 on `28c757b` then passed the source contracts, Configure, full build and CTest 59/59.
- Review of the relocation guard found that checking `JFile_needsSync()` in the initial argument condition caused invalid-destination tests to short-circuit before the physical boundary/extent checks. The guard is now after source/destination geometry validation and before buffer acquisition or journal I/O.
- Added a static source-order assertion for destination validation < journal guard < buffer mutation. The existing valid clean-journal regression still verifies rejection without appending a journal record.
- This ordering adjustment requires new exact-head source/build/CTest validation. L3/L4 remain NOT VERIFIED.

---

## 2026-12-02 — Correct the SkipDBv2 readiness-call checker count

- Parent main SHA: `90157f253a998c5e072a1c7b2d1995ea9172de95`; UDB truncation and relocation guards are in `948f2e60f402971bf5d001ff634f2701144a2292` and `90157f253a998c5e072a1c7b2d1995ea9172de95`.
- Exact SkipDBv2 run #46832003969 on `948f2e6` failed in the Python source-contract step with `UDB record and journal stream readiness is not centralized`. The source now has 9 matches: one helper definition plus eight call sites; the checker still expected 8.
- Updated the centralized-readiness contract to the actual count of 9. The failure occurred before Configure, compilation or CTest; it was not a C implementation/test failure.
- On exact `90157f2`, SkipDBv2 #46832613312 was still installing dependencies/source validation had not started at last poll. AI handoff #46832613462, Process #46832613415, 802.1x #46832613221 and MiniUPnP select/NFQUEUE/UDP #46832613222/#46832613469/#46832613372 passed; NVRAM #46832613262 and XY-C1 #46832613243 were running.
- New exact-head SkipDBv2, NVRAM and XY-C1 checks are required. No L3/L4 claim.

---

## 2026-12-02 — Require a prepared journal before UDB record relocation

- Parent main SHA: `948f2e60f402971bf5d001ff634f2701144a2292`; UDB truncation safety guard committed as `948f2e60f402971bf5d001ff634f2701144a2292`.
- `UDBRecord_moveToPos_()` is a compaction copy stage: it only writes the destination; the caller must manage source tombstoning and PID-index relocation. The helper was exposed in the record header but could append a copy to the journal without any prepared transaction state.
- The helper now refuses relocation unless the JFile journal is dirty/prepared. Compaction already journals the new first-empty pointer before invoking it, so the production path retains its ordering.
- A regression builds a large empty hole plus a smaller live source, commits/removes to create a clean-journal fixture, then proves an unjournaled copy is rejected with no new journal bytes, no source change and no destination change.
- Exact `948f2e6` runs at last poll: AI handoff #46832004048, Process #46832003931, 802.1x #46832004573, MiniUPnP select/NFQUEUE/UDP #46832004052/#46832004105/#46832003973 PASS; SkipDBv2 #46832003969, NVRAM #46832004024 and XY-C1 #46832004311 IN_PROGRESS.
- This move-guard slice requires exact-head SkipDBv2, NVRAM and XY-C1 validation. L3/L4 are not claimed.

---

## 2026-12-02 — Restrict UDB truncation to unreferenced empty tails

- Parent main SHA: `a071c0b22b2df9d8c5803ebe29ac79033e419563`; tombstone-read guard committed as `a071c0b22b2df9d8c5803ebe29ac79033e419563`.
- Public `UDBRecords_truncate_()` accepted any nonnegative size, including offsets inside records or the start of a live tail row, and could discard the persisted first-empty pointer or race an uncommitted journal.
- The truncation path now verifies the metadata header, walks the full physical chain, requires an exact record boundary, rejects live rows in the discarded suffix, rejects a persisted free-list pointer in that suffix, and refuses a dirty journal. Compaction's clear-pointer/commit-then-truncate tail path remains supported.
- Regression covers live-tail rejection, interior-offset rejection, dangling free-list pointer rejection, uncommitted-metadata rejection, successful cleared-empty-tail truncation, and reopen integrity.
- On parent `a071c0b`, AI handoff #46831096876 and Process #46831096826, 802.1x #46831096729, MiniUPnP select/NFQUEUE/UDP #46831096557/#46831096721/#46831096791 passed; SkipDBv2 #46831096753, NVRAM #46831096799 and XY-C1 #46831096717 were still running at last poll.
- Exact-head SkipDBv2, NVRAM and XY-C1 validation for this slice is pending. L3/L4 are not claimed.

---

## 2026-12-02 — Reject payload reads from tombstoned UDB records

- Parent main SHA: `1cd7433ea07dbe8b3ef12328714ce076075b1fd8`; free-list-cache/compaction work is committed in `f32f4f4` and `1cd7433`.
- API audit found both public `UDBRecord_readDatum()` and its private known-position reader could return old payload bytes after a row was marked `RECORD_TAG_EMPTY`.
- Both readers now reject tombstones and clear a retained payload buffer. The public path also refreshes the cached header from persisted metadata before returning.
- Regression retains a record object and populated buffer across removal, then requires an empty Datum, EMPTY cached header, zero cached-buffer length, and an open DB.
- Exact predecessor `1cd7433`: SkipDBv2 #46830461260 PASS (full build, CTest 59/59); AI handoff #46830460511 PASS; NVRAM #46830461303 PASS; Process #46830460504 PASS; 802.1x #46830460520 PASS; MiniUPnP select/NFQUEUE/UDP #46830460497/#46830460488/#46830460459 PASS. XY-C1 #46830460537 was host-only PASS; firmware build, TRX verification and artifact upload were skipped, so L3 is NOT VERIFIED. Hardware L4 is NOT VERIFIED.
- This tombstone fix requires new exact-head SkipDBv2 and documentation validation.

---


## 2026-12-02 — Cross-daemon process identity and PID-reuse hardening

- DNS Forwarder: executable identity is checked against the configured firmware binary; stop operations use captured PID/start-time identities and revalidate before signalling. Privileged helper and daemon paths are fixed in the production script. The workflow fixture was adjusted for BusyBox's disabled `readlink` applet and corrected sed continuation quoting. Dedicated lifecycle run #47018519388 passed on `c946bdc3a8f7a7f626a57c1107ecf76c2c78491d`; later source changes still require exact-tip validation.
- Aria2: process identity and PID-reuse checks landed in `6c3278ab47594ec8f1c2fa351b3bd394eeb14d3d` / `a1c92a3a52be74938db1484e9c03cf2c88c36a5e`; lifecycle run #47017714592 passed.
- Transmission: PID/executable revalidation landed in `fe7f52b8041ba08458b7e2022af960d23840e12e`; lifecycle run #47017864326 passed.
- iperf3: identity revalidation landed in `a81514f94839632cdf7519c81880cd9ffd2656ac`; the stat fixture and race-case assertions were corrected in `ce094cb7139d61ae1a512bf460651e65695bb3cc` / `bef4ac1d8ebb55ae6cbba6a6e9a521ebd2d4272f`. Runs #47018722089 and #47018722099 passed.
- Ralink IAPPD: signal-time PID reuse revalidation and its fixture follow-up are in `22f25961763e80d85adb3639f1760227aa8d82bb` / `9b86fbc1999a1a025c3599497a33322ec7c021fd`; lifecycle run #47018998200 passed.
- The main tip immediately before this log append was `3aaae3afd3b80756eb256aa42b0e29fa274989e6` (`test(adguardhome): assert pre/post PID identity sampling`). The protected backup ref was `72f4f157a084f8184b9597ca5bf334b8080e5807` and remained untouched.
- Firmware build/artifact and physical-router validation must be reported only from their exact same-SHA steps; host lifecycle passes are not hardware validation.
