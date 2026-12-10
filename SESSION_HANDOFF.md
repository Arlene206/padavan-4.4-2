# Current session handoff — 2026-12-10 (latest)

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main`: `952b810d7dc198716ebd985ccdffaa73c46fd2f6`.
- The current main descends from the MLME radio-control source fix `39907bb2d0fdf8df8e20d1b27dff7d65758b1261`, through the independent guest LAN isolation commits `b5a46e455dcab32ef51f008b3d08f1aef67dc008` and `802a014c359909180fbd59d2b1313284da603c7b), then the checker-only correction `952b810d7dc198716ebd985ccdffaa73c46fd2f6). The follow-up C89 declaration-order commit is `f25d56bc5cc30fdad55d4e5f6e19c92302202d1c`.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not move or rewrite it. Startup protocol and the one-time branch verification were already completed; do not repeat broad audits.
- Keep GNU89 compatibility, security boundaries, all-board coverage and regression gates. For every logical task, create all blobs, one complete Git tree, one atomic commit, then update `main` only with `force=false` and `expected_sha`. Never force-push.
- Physical-router L4 validation has not been performed.

## Active task

- The MLME radio-control fix is on current `main`: when scheduled-off startup leaves every VIF administratively DOWN, private MLME `RadioOn` control now selects a registered WLAN VIF as a fallback. It still prefers any UP VIF, and RT3352 MII iNIC keeps the strict UP-only path. The existing public `find_wlan_if_up()` behavior is unchanged.
- The router-mode guest LAN isolation work advanced independently on `main`: isolated guest ingress is marked at the bridge, marked packets cannot be forwarded back out through the LAN bridge, and router INPUT permits only the required DHCP/DNS and IPv6 neighbor-discovery services before dropping other marked guest traffic.
- Current exact-main validation: Wireless radio state regression #48626349468 PASS; HTTPD #48626349256 and process inventory/fail-closed #48626349201 were IN_PROGRESS at this checkpoint. Exact-source XY-C1 builds remain pending as listed below. Do not claim L3 until Build, TRX verification and artifact upload succeed for the relevant production-source SHA.
- The bounded WDS/APCLI startup-cleanup and DBDC restoration review found no new reproducible defect. Existing code keeps an APCLI bridge attachment when interface shutdown is unconfirmed, normalizes ENODEV as already stopped, and retains teardown errors. Do not reopen those completed slices without a new reproduction.

## Completed work in this continuation

### MLME radio control after scheduled-off restart

- `39907bb2d0fdf8df8e20d1b27dff7d65758b1261` — `fix(wifi): wake MLME radios after scheduled-off restart`. Added `wlan_ifname_find_for_radio_control()` and shared `find_wlan_if_for_radio_control()`: prefer an UP VIF, otherwise choose the first registered/present VIF, and fail closed if none exists. Routed 5GHz MLME and non-iNIC 2.4GHz MLME control through this selector; preserved the RT3352 MII iNIC UP-only selector. Added five host regression cases and exact workflow source contracts.
- `f25d56bc5cc30fdad55d4e5f6e19c92302202d1c` — `style(wifi): keep radio context declarations GNU89 ordered`. Kept the 2.4GHz MLME context declarations ahead of all executable statements.
- Local regression command: `cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -I trunk/user/shared/src trunk/user/shared/src/tests/wlan_ifname_lookup_policy.c -o /tmp/wlan-ifname-lookup-policy && /tmp/wlan-ifname-lookup-policy`; result: `WLAN interface lookup policy regression: PASS`.
- Targeted APCLI/WDS review: no additional defect found; no speculative change was made.

### Router-mode guest LAN isolation follow-up (independent main commits)

- `b5a46e455dcab32ef51f008b3d08f1aef67dc008` — `fix(wifi): enforce router-mode guest LAN isolation`. Marks ingress from isolated guest bridge ports and drops marked traffic if it is routed back out via the LAN bridge.
- `802a014c359909180fbd59d2b1313284da603c7b` — `fix(wifi): block isolated guests from router LAN services`. Adds marked-guest INPUT allow-rules for the required DHCP/DNS and IPv6 RS/NS/NA paths, then drops other marked traffic to router services.
- The first exact-`802a` Wireless radio workflow #48626196592 failed in checker step 6 due to an invalid escaped-quote Python f-string in `scripts/check_guest_lan_isolation_status.py`; this was a checker syntax error, not a firmware C compilation or runtime failure. `952b810d7dc198716ebd985ccdffaa73c46fd2f6` corrected the checker quoting. Exact-`952b` Wireless radio run #48626349468 then passed.

## Verification boundary

### Exact-SHA verification

#### Current main: `952b810d7dc198716ebd985ccdffaa73c46fd2f6`

- Wireless radio state regression #48626349468: PASS.
- HTTPD Authentication and Security Regression #48626349256: IN_PROGRESS at checkpoint.
- Process inventory and lifecycle fail-closed regression #48626349201: IN_PROGRESS at checkpoint.
- The `952b` commit changes only the guest-isolation source checker; no XY-C1 run was created for that checker-only commit.

#### MLME source SHA: `f25d56bc5cc30fdad55d4e5f6e19c92302202d1c`

- Wireless radio state #48625523000: PASS.
- AP/router checked-consumer #48625523527: PASS.
- USB modem WDM/NDIS #48625523084: PASS.
- HTTPD #48625523224: PASS.
- iNIC lifecycle #48625523030: PASS.
- Wireless restart NVRAM marker #48625523043: PASS.
- Watchdog lifecycle #48625523060: PASS.
- Process lifecycle inventory #48625523032: PASS.
- Process inventory/fail-closed #48625523247: PASS.
- NVRAM transaction audit #48625522972: PASS.
- XY-C1 Firmware Validation #48625522924: IN_PROGRESS; job #149435066589 was still executing `Build XY-C1`; TRX verification and artifact upload were pending. This is not an L3 pass.

#### Guest router isolation source SHA: `802a014c359909180fbd59d2b1313284da603c7b`

- Wireless radio state #48626196592: initial FAIL was solely the malformed Python checker string; corrected by `952b810`, with exact-`952b` radio regression #48626349468 PASS.
- HTTPD #48626196849: PASS; process lifecycle inventory #48626196621: PASS; WAN DHCP #48626196737: PASS; FULLCONENAT #48626196865: PASS; IPv6 service-type #48626196671: PASS; AP/router checked-consumer #48626196780: PASS; Firewall Startup #48626196640 and WAN route #48626196686: PASS.
- Process inventory/fail-closed #48626196637 and NVRAM audit #48626196658 were IN_PROGRESS at last poll.
- XY-C1 Firmware Validation #48626196566: IN_PROGRESS; job #149437458205 was still executing `Build XY-C1`; TRX verification and artifact upload were pending. This is not an L3 pass.

### Verification limits

- Exact host regression evidence exists for the MLME policy and the guest isolation checker. The radio workflow PASS does not establish physical radio behavior on a router.
- No current source SHA above has a confirmed complete Build + TRX verification + artifact-upload result in this checkpoint. Do not claim a new firmware artifact or L3 verification.
- Physical-router L4 has not been performed.

## Exact first action for the next GPT

1. Poll latest-main runs #48626349256 (HTTPD) and #48626349201 (process inventory/fail-closed), then record their actual conclusions.
2. Poll exact-source XY-C1 runs #48625522924 (`f25d56b`) and #48626196566 (`802a014`). Inspect the Build, Verify TRX output and artifact-upload steps; capture artifact ID and SHA-256 values only if actually present. Diagnose and fix a real failure if one appears.
3. Continue independent P1 source review only where a concrete defect can be reproduced. Do not reopen APCLI bridge ownership, WDS interface count, DBDC peer-interface recovery, 802.1X stop-postcondition, or the guest isolation paths without new evidence.
4. Re-fetch live `main` before any write. Pending workflows do not block independent work.

## Mandatory handoff checkpoint

Before ending a session, compare live `main`, exact-SHA Actions, verification limits and blockers with this snapshot. PENDING is not PASS. Record exact commit SHAs and the first concrete next action. If every fact remains accurate, do not create a no-op handoff commit.

## Cross-session execution mandate

Continue the same development line across conversations. Implement reproducible defects with production source changes, targeted regressions and necessary validation. Use one complete Git tree and one atomic commit per logical task, then non-forced compare-and-swap update. Finish or accurately record the bounded slice before context exhaustion; do not ask the user what to do next.

### 802.1x receive-path hardening


### 802.1x receive-path hardening

- `5cfe7c365fde2ee889bc0baf5a3c74582f83dda4` — validate EAP packet length and EAPOL-Start/Logoff payload shape before station allocation.
- `0df1522610c6c1e162141c5ad08fb6a51d49f68e` — move type-specific payload preflight ahead of both existing-station lookup and station allocation; a malformed frame cannot reach either path.
- `538984017a44053f07f70c90ec026627cd2d196d` — require supplicant EAP-Response code and its Type byte, as well as a complete declared EAP length; Ethernet padding remains accepted.
- Added regression cases in `trunk/user/802.1x/src/tests/rtdot1x_frame_bounds.c` and tightened `scripts/check_rtdot1x_eloop_safety.py`. Exact EAPOL receive-hardening #48590882168 PASS on `5389840`; process lifecycle #48590881981 PASS. The preceding ordering correction #48590609433 also passed on `0df1522`.

### XY-C1 TRX verification workflow correction

- `a025e2a35b449b9a6f91c1afe009a3bd7dbe0203` — corrected `.github/workflows/xy-c1-firmware-validation.yml` to run `trunk/tools/mkimage/mkimage -l`, the path where the staged build actually installs the executable.
- Exact-head XY-C1 run #48591459707 completed SUCCESS on `a025e2a`; Build XY-C1, Verify TRX output and artifact upload all succeeded. Artifact #16426854539, `XY-C1-firmware-a025e2a35b449b9a6f91c1afe009a3bd7dbe0203`, 12,994,067 bytes, expires 2026-12-17. L3 verified for this SHA only; physical-router L4 remains unverified.
- Exact-main checks: process lifecycle #48591459446 PASS; HTTPD security #48591459118 PASS; AI handoff #48591459184 PASS; workflow size guard #48591459338 PASS.

### Bounded DHCP classless-route review — closed with no new defect

- Reviewed `control_dhcp_routes()`, normal `udhcpc_bound()`, IPTV `udhcpc_viptv_bound()`, route-owner snapshot cleanup/restore, and BusyBox `udhcpc` callback handling.
- The route parser preflights the whole legacy/classless input before mutation; RFC3442 option 121 takes precedence over option 249, and classless options suppress legacy option 33. Individual add failures are accumulated and returned; successful installs remain owner-manifest tracked, and WAN/IPTV callback route errors flow into retry-marker publication.
- BusyBox treats a failed RENEW callback as a retryable renewal/rebind rather than deconfiguring the active lease; a failed initial BOUND callback follows its normal deconfig path. No additional reproducible defect was found in this bounded slice, so no speculative route rollback was added.
- Relevant source is on `main` at the checkpoint above. The existing WAN DHCP route/ownership and retry-intent workflows are the regression gates for any follow-up changes.

### Historical next-action note (superseded by the current snapshot)

1. Continue the P1 wireless rollback review in `trunk/user/rc/src/net_wifi.c`, focusing on WDS/APCLI startup cleanup and per-interface DBDC restoration. Trace `start_wifi_wds_wl()/start_wifi_wds_rt()`, `start_wifi_apcli_wl()/start_wifi_apcli_rt()`, `wireless_apcli_start_fail()` and callers. Implement only a reproducible state/ownership mismatch; keep the two wireless workflows as regression gates.
2. Do not repeat the already-completed one-time startup branch audit, EAP receive-path review, or bounded DHCP classless-route review. A pending workflow never blocks independent work.
3. Keep physical-router L4 explicitly unverified. Do not invent a synchronous ZeroConf callback contract or add an arbitrary timeout.

## Mandatory handoff checkpoint

Every session MUST inspect live `main`, compare it with this handoff, record the exact SHA, relevant exact-SHA Actions, verification boundary, blockers, and the first next action before context exhaustion. If all facts are current, do not create a no-op commit.

## Cross-session execution mandate

Continue the same development line across conversations. Implement reproducible defects with source changes, regressions and necessary validation; use one complete Git tree and one atomic commit per logical slice, then non-forced compare-and-swap update. Finish or accurately record the bounded slice before context exhaustion.

## Completed production work

#### WAN IPv6/SIT recovery and ZeroConf callback safety

- `986e36395c9b2dabc2cb0e9831c2facbde1be5b5`: preserve `ifname6=sit1` recovery identity if failed SIT tunnel removal leaves the tunnel behind.
- `1d96cc963b20d1a1b451042b648233f66afcfecf`: align native/SIT recovery source contracts with the shared identity helper.
- `1e346e230748894048fea6108ee0be0d888f7dc2`: add a forward declaration for `wan6_identity_set_value()` before `start_sit_tunnel()`, fixing an actual XY-C1 compile error; checker pins declaration-before-use.
- `b130e8f33dfb71f2d9f7b623c3853fbf193d1715`: execute the SIT identity integration checker from the WAN6 route rollback workflow.
- `ed86414d5cd29fc3c73aeada149b3189d1474492`: when BusyBox zcip's config callback rejects, do not call generic `deconfig`. WAN/IPTV callbacks may reject a previous-route preflight before changing interface state; generic deconfig would erase a valid previous address/routes/lease metadata. Callback-local rollback owns partial changes; ARP-conflict teardown remains explicit and fail-closed.
- `20bb2f2a8036a7c6506d189a7fe5b2ad33b409f2` and `95091bb4e449f759e87c0f97ae892005fdbde79b`: source contract and embedded checker corrections; add zcip source to XY-C1 firmware path filters.

#### WAN/IPTV ZeroConf process separation

- `d01d195d160431e0c6f93203c06a643a66bff51b` and `a5bddb7c3ea1c71b054132cfd6fcd88873c09865`: distinguish IPTV ZeroConf as `zcip-viptv` in both Linux `comm` and proc cmdline argv0; update argv0 in place with a buffer-length check. IPTV startup passes `-i`; its dynamic rollback stops only `zcip-viptv`; normal WAN continues to use `zcip`. BusyBox callback commands use a private argv array so callback setup does not overwrite the process command line.
- Process inventory matches either argv0 basename or `comm`; changing only one field would leave cross-kill possible. The C regression fixture proves WAN `zcip` and IPTV `zcip-viptv` scans select only their own fake PID.
- `1c708d22388dfe7e44cdfe57f06b0e27152c0ac2`: full WAN teardown includes both process identities in its tracked service inventory, so WAN stop cannot leave the IPTV client orphaned.
- `f38d2e89fcef8c5347327bd5912066f89c8cc272`, `9050dcb58873876652879829b2a82f069c9e15c5`, `dcfc752bfef8d56b020de2a82c6ebfff2103c439`, `0a4856c9d179cdc83a1b1cc2bd94128a2701069e`: checker boundary/identity corrections. They do not revert the production process isolation.
- One-shot IPTV zcip uses `eval()` with `-q`. `eval()` waits for the exec'd zcip parent; zcip daemonizes before ARP negotiation and runs the callback in the child. The caller therefore knows daemon-launch status, not later callback status. This resembles other asynchronous client start patterns and is not yet proven to violate the intended lifecycle contract. Do not add a random foreground timeout; interruption could cut through an interface/NVRAM transaction. Revisit only with a concrete, tested synchronous/IPC contract.

#### BusyBox start-stop-daemon exact executable matching

- `609dace69505c19829329da8b2ed863c31039b5d`: replace the `-x` cmdline fallback's synthetic terminator + `strcmp` with `start_stop_daemon_exec_cmdline_snapshot_result()`. The helper accepts a match only when the NUL is exactly at the expected argv[0] boundary; a full bounded prefix without NUL is a definite longer-argv0 nonmatch, while an unexpectedly short unterminated read returns `EAGAIN` (unknown/fail closed). Adds exact, longer-prefix, shorter, empty, truncated and invalid-argument GNU89 regressions plus production source assertions.
- `f03e014356fb5c9ac0bce596e6a559defc5ca8ff`: correct four NUL escapes in the C fixtures after run #48563971470 exposed that the initial test source contained literal backslash characters. Production logic is unchanged from `609dace`.
- `ad8f6839c3f403ebea21447f374cc896a398af3d`: separate test-only WAN teardown source contract now explicitly requires both `zcip-viptv` and `zcip`; production WAN source unchanged.

## Verification boundary

### Exact-SHA Actions

- On `f03e014356fb5c9ac0bce596e6a559defc5ca8ff`: start-stop-daemon executable-path regression #48564103136 PASS (GNU89/ASan/UBSan policy test and production `-x` source check); BusyBox procps #48564103022 PASS; process lifecycle inventory #48564103085 PASS; HTTPD security #48564103203 PASS; NVRAM transaction audit #48564103209 PASS; USB hotplug #48564103307 PASS.
- XY-C1 firmware run #48563971694 on production source SHA `609dace69505c19829329da8b2ed863c31039b5d` completed PASS: 56 steps, zero failures; Build XY-C1, TRX output verification and artifact upload all succeeded. Artifact #16414279354, `XY-C1-firmware-609dace69505c19829329da8b2ed863c31039b5d`, 12,994,579 bytes, SHA-256 `c31a03c8672e2525f2f4e9601cb2517ddb184d846e6cefc71ce542e38d29e44d`, expires 2026-12-17. L3 VERIFIED for `609dace`; physical-router L4 NOT VERIFIED.
- Exact `ad8f6839c3f403ebea21447f374cc896a398af3d`: WAN interface teardown #48565233919 PASS; AI handoff #48565233775 PASS; HTTPD security #48565233800 PASS; associated MiniUPnP/802.1x checks PASS.
- AdGuardHome private-snapshot checker correction `845f4bca508b7b6d4791b69ad8395317d7c32a11`: exact config-security #48239307895 PASS. Earlier #48238984700 failed on stale checker SHA at `c78c480`, which incorrectly expected direct public PID-list appends rather than the implemented private staging and complete-generation revalidation.
- AI handoff documentation contract #48567666632 PASS on exact parent main `340d43948dde49acd0a6acd139835a3e10d5307b`; the roadmap dashboard retains the required `AUDITING` marker while recording completed XY-C1 L3 verification and the unperformed router L4 check.
- Exact `ce848e55437a229112e9a79b7cf4c6b4c664bb92`: BusyBox procps stat/parser workflow #48568942686 PASS (all 43 steps, including fuser GNU89/`-Werror`/ASan/UBSan policy execution and production source contract); process lifecycle inventory #48568942456 PASS; AI handoff #48568942480 PASS; associated HTTPD, MiniUPnP, NVRAM, USB, 802.1x and procps checks completed successfully.
- Exact killall5 source commit `a202b14f2840366d923a4e6e9563eee7688bd934`: initial BusyBox procps run #48571282603 FAIL only in the Python source checker (`SyntaxError` from a C-style comment); the new GNU89/`-Werror`/ASan/UBSan killall5 policy compile and execution had already passed. Checker-only follow-up `3b45e82100a817b4382fe099bab80be6b53ee893`: BusyBox procps rerun #48571557314 PASS (45/45 steps); HTTPD #48571557461 PASS. Process lifecycle inventory #48571282498, AI handoff #48571282587, NVRAM transaction audit #48571282668, USB hotplug #48571282524, 802.1x #48571282557 and the listed MiniUPnP regressions PASS. XY-C1 firmware run #48571282517 was still running `Build XY-C1` at this checkpoint; build/TRX/artifact verification remains pending.
- Exact deferred-reap production SHA `0a35476eb4c1fb316a7047bb0d7611999faf7f0d`: PID1 run #48580659853 initially failed only at a brittle checker assertion; checker-only follow-up `0d9358aaf49f338098fe1fbf188664366bcbe67c` corrected the fork-call match and PID1 run #48580861288 PASS (9/9 steps).
- PID1 delayed-KILL cancellation hardening in this commit adds a typed exact-child wait helper, urgent-event service after EINTR, and fail-closed SIGTSTP mask plus direct queue-drain ordering. Exact-SHA Actions pending after commit.
- PID1 timer-cancellation production SHA `7ed866c91cd8e4841ccbaf91db77bdf2f281f16f`: local GNU89/`-Werror`/ASan/UBSan waitpid-injection fixture PASS; first exact PID1 run #48581472574 failed at a stale checker assertion only; checker follow-up `9f77e8c24df74ec610d63c286dddac7660b8eabe`, exact PID1 #48581801064 PASS.
- Process inventory #48581472776: inventory: success. AI handoff #48581472690: validate-handoff-records: success. BusyBox tar #48581801335: host-regression: success.
- HTTPD #48581801191: HTTPD authentication and disclosure policy: success. XY-C1 firmware #48581472880: Cross-build XY-C1 firmware: in_progress.
- Physical-router L4 has not been performed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, record the exact current main SHA, first next action, relevant exact-SHA CI status, and any unresolved blocker before context exhaustion. If those facts are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit merely to refresh timestamps or synchronize a documented SHA.

# Cross-session execution mandate

Continue the same development line across conversations. Use Git data APIs to create all blobs, one tree, one atomic main commit for each logical slice; use a non-forced compare-and-swap update. Before context exhaustion, finish or record the bounded slice, exact SHA, tests, CI results and next action. Do not ask the user what to do next.

## Source commits completed in this session

- `b0013cc31e22584e8a49c5613c32e6e03aad3699` — `fix(wifi): stop partial 802.1X daemons during DBDC rollback`; exact wireless marker/radio-state, AI handoff and related regression workflows PASS. XY-C1/process matrix still pending at last poll.
- `c53a6da83684a164457c52ed8dc91970f1d66a49` — `fix(wifi): keep DBDC radios down when auth stop is unconfirmed`; exact wireless marker and radio-state workflows PASS.
- `538984017a44053f07f70c90ec026627cd2d196d` — `fix(802.1x): require valid supplicant EAP responses`; final EAP code/length gate and response-Type regression.
- `0df1522610c6c1e162141c5ad08fb6a51d49f68e` — `fix(802.1x): validate frames before existing-station routing`; preflight before station lookup and allocation.
- `5cfe7c365fde2ee889bc0baf5a3c74582f83dda4` — `fix(802.1x): validate EAP payloads before station allocation`; initial payload validation and regression scaffolding.
- `a025e2a35b449b9a6f91c1afe009a3bd7dbe0203` — `fix(ci): use the staged mkimage path for TRX verification`; exact XY-C1 build, TRX verification and artifact upload passed in #48591459707.


- `9a3a8d216228c6438b21c9d2040477485c6e80f0` — `fix(mkimage): fail listing corrupted firmware images`; `mkimage -l` returns nonzero for header or payload CRC corruption, with a host-generated valid/corrupt-image regression and XY-C1 workflow integration. Exact XY-C1 #48586987191 passed the new checksum test (step 45); its build/real-image verification/artifact stages were still pending at checkpoint.
- `b22e4439fa8f23587b5731e910ab8f5e70a5be12` — `fix(ci): resolve sestatus contract paths from repository root`; corrected the new sestatus source-contract checker after the first workflow failed with `NameError: BUSYBOX is not defined`. Exact procps run #48585107644 PASS.
- `55d39d1c202b9d4295f983ce19b52afc9aa819db` — `fix(busybox): handle sestatus without a controlling tty`; avoid `puts(NULL)`, print `(none)`, and guard/free tty-dependent state. Its C regression compile/exercise passed; initial source checker failed before the b22 correction.
- `8e2ea476d313160e2df5990a39e61fb34f122d7b` — `fix(busybox): preserve timeout countdown across signals`; use a remainder-aware full-interval sleep helper in the timeout grandchild. Exact timeout test #48583339644 PASS; its XY-C1 build #48583339613 later completed PASS and produced the artifact recorded above.

- `8e2ea476d313160e2df5990a39e61fb34f122d7b` — `fix(busybox): preserve timeout countdown across signals`; use a remainder-aware full-interval sleep helper in the timeout grandchild, with injected repeated-interruption tests and production source assertions. Exact BusyBox timeout #48583339644 PASS; process inventory #48583339583, procps stat #48583339496, HTTPD #48583339623, NVRAM #48583339711 and USB hotplug #48583339791 PASS. XY-C1 #48583339613 remained in `Build XY-C1` at checkpoint; TRX and artifact steps pending.

- `bc5303290c419731e724f3b76837ac29e4bd6fe5` — `fix(busybox): cancel stale init kill timers on reload`; track the delayed SIGKILL timer child in PID 1, cancel/reap it before the next inittab parse, clear tracking on every reaped child, and add GNU89/`-Werror`/ASan/UBSan policy tests plus production source contracts.
- `8135f6a0deaa7b7739993452fd9857b3a7571552` — `fix(ci): use Python comments in init timer contract`; checker-only correction after exact-SHA run #48577405402 exposed a Python syntax error.
- `89fca5df89caa4f8b0d1c6d76df0b19127dbfa72` — `fix(ci): match wrapped init timer PID assignment`; checker-only whitespace-tolerant assertion correction; exact PID1 run #48577752470 PASS (7/7 steps).
- `609dace69505c19829329da8b2ed863c31039b5d` — `fix(busybox): reject truncated start-stop-daemon argv matches`; production bounded cmdline parser, helper policy, GNU89 regression and source contract.
- `f03e014356fb5c9ac0bce596e6a559defc5ca8ff` — `test(busybox): fix cmdline NUL fixtures`; four C test literal corrections after exact CI caught the fixture issue.
- `ad8f6839c3f403ebea21447f374cc896a398af3d` — `test(wan): require both zeroconf identities in full teardown`; checker-only follow-up, WAN teardown run #48565233919 PASS.
- `ce848e55437a229112e9a79b7cf4c6b4c664bb92` — `fix(busybox): resolve fuser network targets via lowercase procfs paths`; mapped TCP/UDP/TCP6/UDP6 enum values to lowercase procfs table names, added a four-protocol regression and integration source contract; exact BusyBox procps run #48568942686 PASS.
- `a202b14f2840366d923a4e6e9563eee7688bd934` — `fix(busybox): resume killall5 cohort only after successful stop`; gated recovery SIGCONT on a successful invocation-local SIGSTOP and added policy/source-contract coverage. The first checker run exposed a Python comment-marker typo after the C regression passed.
- `3b45e82100a817b4382fe099bab80be6b53ee893` — `fix(ci): correct Python comment in killall5 source contract`; checker-only `//` → `#` correction. Exact BusyBox procps rerun #48571557314 PASS (45/45 steps); HTTPD #48571557461 PASS.











- 27b048e74717d1934ea313a72e332d4608771191 — fix(wan): retain MAN route tuple on incomplete snapshots. MAN teardown now requires a valid persisted address/netmask alongside a non-direct unicast gateway before considering legacy host/DNS route cleanup complete. Incomplete tuples fail closed, metadata is retained for retry, and independent safe cleanup remains attempted. Exact-SHA callback #48549292012 PASS; route operation #48549291819 PASS; HTTPD #48549291913 PASS; WAN interface teardown #48549291776 PASS. XY-C1 #48549291907 still IN_PROGRESS at last inspection.
- 61ecb1d59d6691c3095cf35de2e22f1e474f2f11 — test(wan): normalize gateway preflight source checks. Finalized the multiline C call checker using whitespace normalization. Exact-SHA callback #48548630077 PASS and HTTPD #48548629959 PASS.
- 35c7c53dc3fa2f94df6b2fbaa0b9e88ed7397d07 — test(wan): match multiline gateway preflight calls. Intermediate checker-only correction; callback #48548547569 FAIL and HTTPD #48548547538 CANCELLED. Superseded by 61ecb1d.
- 9b9869547e2c676816b12499e4a490bbf2b2a440 — fix(network): reject malformed persisted DHCP gateways before cleanup. Validates saved MAN/WAN/IPTV gateways before BOUND, DECONFIG or teardown route operations. Exact-SHA route operation #48548192787 PASS, HTTPD #48548192676 PASS and WAN interface teardown #48548192695 PASS; callback #48548192792 failed only at a stale one-line assertion for a wrapped C call and was resolved by 61ecb1d.


- `e42ccf683be6d156b58f75d81e810865c2c96f3f` — `test(network): fix LAN rollback checker extraction`. Corrected the HTTPD inline LAN gateway checker to extract the exact function body without relying on a nonexistent helper. HTTPD #48545917465 PASS; handoff validator #48545917455 PASS; workflow-size guard #48545917457 PASS.
- `b7c33b526b1a2df71cc7f0e602444df73250b3b1` — `test(network): align DHCP rollback source contracts`. Updated the HTTPD and WAN DHCP callback source assertions to require raw delete status and confirmed-removal flags. Callback #48545669065 PASS. The HTTPD job #48545669156 exposed a checker-only NameError in the first HTTPD assertion edit; fixed in `e42ccf6`.
- `cae648b6babd3656cd458b8bb1958be50c51f471` — `fix(network): restore only deleted WAN gateway routes`. Added host/default route removed flags; rollback restores legacy route tuples only when the exact raw delete returned 0, while restoring manifest entries from the locked ownership snapshot. Exact-SHA WAN route operation #48545119842 PASS; callback #48545120353 first stopped at a stale inline assertion, then callback #48545669065 PASS after checker alignment.
- `d0e6915b154047913ba7ba6d713170fddca319f8` — `fix(network): preserve absent LAN gateway during rollback`. The LAN gateway delete adapter now preserves raw `ESRCH`, preventing publication rollback from recreating an old gateway that was already absent. GNU89 fixture covers `ESRCH` followed by resolver publication `ENOSPC`. Callback #48544481606 and route status #48544481668 PASS; the legacy HTTPD assertion was corrected later and passed in #48545917465.
- `4935e862533634138a9fefa0e785bdcdc5f5f4bc` — `docs: record verified DHCP rollback checks and next audit`. Updated the session handoff after the LAN manifest rollback checks passed.
- `be6285147155d4925021b64d6308469263df90bc` — `docs: checkpoint DHCP route ownership rollback progress`. Updated the live handoff and development log after exact-head LAN rollback Actions were verified; AI handoff documentation contract #48543153016 PASS.
- `0dcfc53949d2d632c8ef00fb403beca2b13eb1b6` — `fix(network): restore LAN DHCP routes from ownership snapshot`. Replaced LAN BOUND rollback of old option strings with exact `lanv_` owner-manifest capture/restore for partial route cleanup and NVRAM publication errors; added API declarations/implementation and updated the embedded callback workflow source contract. Exact-SHA WAN DHCP callback #48542574361 PASS; WAN route status #48542574451 PASS, including the owner-manifest GNU89/Werror/ASan/UBSan fixture.
- `14fa2f180672202a84c44f5a380e874492f50d3a` — `fix(network): exclude absent DHCP routes from rollback snapshot`. A manifest row whose delete returned `ESRCH`/`ENOENT` was removed from cleanup state but remained in the rollback image, so a later delete failure could resurrect a previously absent route. The snapshot now excludes that row and the C fixture covers ENOENT followed by EIO. Exact-SHA WAN route status #48541967257 PASS and WAN DHCP callback #48541966864 PASS.
- `366f93df270a473897e5afc03dc486b38a96f751` — `fix(wan): restore DHCP routes from owner manifest snapshot`. Added a lock-protected owner-manifest snapshot API; WAN/IPTV rollback now restores only routes previously recorded for that owner. Added a direct-default capture/delete/re-add C regression and callback workflow/source-checker updates. Exact child CI exposed two stale Python source assertions, being corrected in the follow-up.
- `6fac5c4073162b6d3e3f066c34171469b292dd93` — `fix(wan): validate previous DHCP gateway before route rollback`. Normal WAN saved host/default route cleanup and rollback now require a usable unicast gateway. Added invalid/malformed gateway regression cases.
- `071abab623eb38260ec791b7f9c033c8939523a5` — `fix(wan): validate persisted IPTV DHCP gateways`. Extended strict saved-gateway checks to IPTV BOUND old-default cleanup and IPTV deconfig.
- `16c9de608373164192b1b79b6fa221ade82c05d7` — `fix(wan): validate stored MAN gateway before route cleanup`. MAN teardown validates the persisted gateway before deleting routes.
- `8a1ed24b52a72ee305f8436adf5ced091af8c7a6` — `fix(network): reject unusable static route gateways`. Static routes accept exact `0.0.0.0` as direct/on-link or canonical usable unicast; reject malformed, loopback, multicast, class-E/reserved, limited broadcast and abbreviated aliases. Regression and workflow source contracts were added.
- `2b21b1912383f37f6fc7ecce495cc3aa2e45970a` — `test(network): align gateway regression contracts`. Reconciled the WAN/firewall checkers with the new strict configured/fallback gateway predicate.
- `0d9d70931ea03231e5de1bb1163a92ba332989c0` — `fix(wan): clean up IPTV direct default routes`. Found and fixed a concrete RFC3442 lifecycle bug: IPTV BOUND can install a direct default route with next hop `0.0.0.0`, but strict saved-gateway validation had blocked its later deconfig and failed-transition rollback. Added `dhcp_wan_route_transition_old_gateway_is_valid_or_direct()` and an explicit `allow_direct_gateway` route-context flag. The exception is enabled only in IPTV; normal WAN sets the flag to zero.
- `168482c8d2d2cb48b990e4e0821887d81058850e` — `test(wan): cover IPTV direct gateway cleanup contract`. Checker-only correction: require the direct-aware helper in IPTV BOUND. This fixed the stale source assertion that had failed the preceding commit's WAN DHCP workflow.
- `64838d143f361fc8c39194da3ece41131677dcab` — `fix(wan): preserve MAN classless direct default gateway`. On dynamic MAN, the validated classless route list is installed under the `wanx_` manifest before the separate gateway helper. RFC3442 permits the exact direct next hop `0.0.0.0` for /0; the old helper subsequently rejected that valid snapshot as non-unicast and made BOUND/renew route status fail. Added a checked gateway-route-required policy that skips only the separate unicast gateway/host/DNS route for empty or exact zero, while rejecting malformed/non-unicast non-empty values. Added a GNU89/Werror/ASan/UBSan regression, workflow step and ordering source contract.

- `d7b24bac9353c4cb091b14eec0b41e3c09440167` — `fix(ci): correct WAN gateway test shell continuations`. Corrected escaped shell continuations in the WAN route regression compile step after its first exact-SHA run exposed the malformed command.
- `7685e420f3df58805a35a6b2700940bea4efb8ff` — `test(wan): fix MAN gateway checker function lookup`. Corrected MAN gateway checker function extraction; a subsequent exact-SHA run identified a separate compaction-helper invocation issue, fixed in the following checker alignment.
- `79677b62d731601f40472c2f9a756e511a3ddebf` — `fix(wan): restore old DHCP routes after snapshot failure`. Captured old normal-WAN and IPTV route-option strings in the transition context and replayed them using `control_dhcp_routes()` after incomplete NVRAM rollback. Added a route snapshot restore policy and C regression.
- `8af2ae053bbb130a548058651f083dba91487271` — `test(wan): align DHCP rollback and MAN gateway contracts`. Fixed the MAN gateway checker normalization and extended callback integration assertions for immutable route restoration and normal-WAN/IPTV snapshot wiring.
- `2aaa55a627be0641bb190a1a6303018ecd4b3965` — `fix(lan): restore DHCP routes from pre-transition snapshot`. Added `add_dhcp_routes_from_snapshot()` and changed LAN cleanup/publication failure recovery to replay the captured previous route tuple even when NVRAM rollback was incomplete. Extended the callback integration contract.
- `393b724bfc0f65c3fbf6637b9efdf08f0a27efcb` — `fix(wan): keep IPTV direct defaults with DHCP route owner`. During IPTV rollback, skip the legacy metric-10 default restore if the captured RFC3442/option-249 list already contains direct `0.0.0.0/0`; replay it once through the `manv_` route owner manifest. Added precedence, invalid-input and direct-default regressions plus source integration checks.
- `b4543e49148ee4090267151dc885ec4d51fc6e0c` — `fix(wan): keep classless defaults under shared route ownership`. Retained fix for shared DHCP classless routes: cleanup follows owner manifests and must not remove routes still referenced by another owner. Exact-SHA WAN DHCP callback, WAN route operation and WAN IPv4 tests passed; its XY-C1 job failed before build at ccache package installation (apt could not locate ccache).
- `66b91c82230dc302aaaa31e30114363f06c7fde2` — `fix(wan): restore DHCP routes despite live feature toggle`. Reverted by `816e0e4`: its snapshot-only bypass ignored `dr_enable_x` and could install saved DHCP route strings that had never been installed while the setting was disabled. This is not an accepted source fix.
- `2db4434da559ecf096d262526f7eb341dbe1fa16` and `f404c90c2420cd45e32cd416a33b02eb4a194245` — checker/workflow adaptations to the temporary internal-function split; reverted together with that split.
- `816e0e46d231be42c65367a18b942e93a39fa959` — `revert(wan): preserve DHCP dynamic-route disable semantics`. One atomic eight-file restore to the exact `b4543e4` versions of the WAN source, DHCP policy/test and dependent checker/workflow files. This retains the shared-route-ownership fix while removing the force-replay bypass and its dependent test contracts.
- `313a5a3c1c260081aedba5889b8c62852d3195fa` — `fix(ci): refresh apt index before ccache setup`. Set `update-package-index: true` on the XY-C1 ccache action after exact b454 Actions showed package installation failing before firmware compilation because apt could not locate ccache.
- `f94f2d9b8280156df26ce98ca8e9178ece0d9ded` — `fix(wan): retain unicast classless gateway route lifecycle`. Tightened the helper so only a direct `0.0.0.0/0 via 0.0.0.0` suppresses the separate legacy gateway route. Unicast classless defaults can coexist with metric-1/2/10 gateway routes alongside the metric-0 DHCP manifest route; WAN/IPTV rollback and IPTV deconfig must continue deleting/restoring the distinct legacy route. Added C coverage for matching unicast vs direct defaults.
- `0be2a2b5f781159d5c6470084056df2ce654778a` — `fix(ci): correct direct default helper source boundary`. Removed a stale broad comment and corrected a Python source-checker newline boundary; no route behavior changed.
- `877adb1b08c60159737b2fb8352609092c09d8d2` — `fix(ci): assert direct IPTV default ownership guard`. Updated the stale IPTV deconfig assertion to require the direct-only manifest guard while retaining cleanup of separate unicast defaults.
- `422a360f23afd079f8fdb1dcb7366cbcefc0f679` — `fix(lan): preserve shared direct DHCP default on deconfig`. After `del_dhcp_routes_by_prefix("lanv_", ...)` cleans the owner manifest, skip the second legacy raw `route_del()` only for the exact direct `0.0.0.0` gateway sentinel. This prevents LAN deconfig from bypassing shared-owner accounting while retaining legacy cleanup for valid unicast and upgrade-compatible gateway values. Added policy C regression and checker assertion.


## Verification boundary

### Exact-SHA Actions

- On `f03e014356fb5c9ac0bce596e6a559defc5ca8ff`: start-stop-daemon executable-path regression #48564103136 PASS (GNU89/ASan/UBSan policy test and production `-x` source check); BusyBox procps #48564103022 PASS; process lifecycle inventory #48564103085 PASS; HTTPD security #48564103203 PASS; NVRAM transaction audit #48564103209 PASS; USB hotplug #48564103307 PASS.
- XY-C1 firmware run #48563971694 on production source SHA `609dace69505c19829329da8b2ed863c31039b5d` completed PASS: 56 steps, zero failures; Build XY-C1, TRX output verification and artifact upload all succeeded. Artifact #16414279354, `XY-C1-firmware-609dace69505c19829329da8b2ed863c31039b5d`, 12,994,579 bytes, SHA-256 `c31a03c8672e2525f2f4e9601cb2517ddb184d846e6cefc71ce542e38d29e44d`, expires 2026-12-17. L3 VERIFIED for `609dace`; physical-router L4 NOT VERIFIED.
- Exact `ad8f6839c3f403ebea21447f374cc896a398af3d`: WAN interface teardown #48565233919 PASS; AI handoff #48565233775 PASS; HTTPD security #48565233800 PASS; associated MiniUPnP/802.1x checks PASS.
- AdGuardHome private-snapshot checker correction `845f4bca508b7b6d4791b69ad8395317d7c32a11`: exact config-security #48239307895 PASS. Earlier #48238984700 failed on stale checker SHA at `c78c480`, which incorrectly expected direct public PID-list appends rather than the implemented private staging and complete-generation revalidation.
- AI handoff documentation contract #48567666632 PASS on exact parent main `340d43948dde49acd0a6acd139835a3e10d5307b`; the roadmap dashboard retains the required `AUDITING` marker while recording completed XY-C1 L3 verification and the unperformed router L4 check.
- Exact `ce848e55437a229112e9a79b7cf4c6b4c664bb92`: BusyBox procps stat/parser workflow #48568942686 PASS (all 43 steps, including fuser GNU89/`-Werror`/ASan/UBSan policy execution and production source contract); process lifecycle inventory #48568942456 PASS; AI handoff #48568942480 PASS; associated HTTPD, MiniUPnP, NVRAM, USB, 802.1x and procps checks completed successfully.
- Exact killall5 source commit `a202b14f2840366d923a4e6e9563eee7688bd934`: initial BusyBox procps run #48571282603 FAIL only in the Python source checker (`SyntaxError` from a C-style comment); the new GNU89/`-Werror`/ASan/UBSan killall5 policy compile and execution had already passed. Checker-only follow-up `3b45e82100a817b4382fe099bab80be6b53ee893`: BusyBox procps rerun #48571557314 PASS (45/45 steps); HTTPD #48571557461 PASS. Process lifecycle inventory #48571282498, AI handoff #48571282587, NVRAM transaction audit #48571282668, USB hotplug #48571282524, 802.1x #48571282557 and the listed MiniUPnP regressions PASS. XY-C1 firmware run #48571282517 was still running `Build XY-C1` at this checkpoint; build/TRX/artifact verification remains pending.
- Physical-router L4 has not been performed.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: The checkpoint is mandatory; a document edit is conditional.

Every session MUST inspect the live repository state and compare it with this handoff before ending. Record any material change in the active task, source baseline, relevant exact-head Actions, verification boundary, blockers, or exact first action. A PENDING run is not a gate on independent work. Re-fetch live `main` and validate the exact SHA; do not infer success from an earlier commit. If every checkpoint fact and the first action are already accurate, conclude the check with no file change and no commit; do not create a no-op commit.
