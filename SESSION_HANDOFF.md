# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main: `071050683167d9d4673d1ed08ec4b0e4b07eec9f` — `fix(pppoe): recover orphaned multi-wan route tables`. Exact-SHA PPPoE-MWAN lifecycle #52824064258 PASS; WAN route/source-contract #52824064329 PASS; WAN DHCP callback #52824064294 PASS; HTTPD #52824064405 PASS; Process inventory #52824064315 PASS. XY-C1 firmware #52824068828 remains IN_PROGRESS at `Build XY-C1`; TRX verification and artifact upload have not started, so firmware L3 is NOT VERIFIED. No local compiler/build was run. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains read-only; physical-router L4 NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read-only; never update.
- Startup protocol, relay records and branch recovery were completed once in this development stream. Do not repeat broad startup recovery.
- PR #1 remains closed/unmerged and stale. Do not advance or delete legacy `work/*` refs.
- Preserve GNU89, MIPS/uClibc ABI, board compatibility, startup ordering, fail-closed behavior and rollback semantics.
- Product SHA `3e6074e...` has exact-source GitHub Actions PASS, including XY-C1 Build/TRX/artifact and both Wireless DBDC board builds (L3 verified). No local cross-build was run; physical-router L4 remains NOT VERIFIED.
## Active task

### PPPoE-MWAN orphan private-table recovery — HOST/ACTIONS PASS; XY-C1 PENDING

- Defect: if a per-peer `ip route replace ... table 210` succeeded but the matching `ip rule add` failed, and rollback's table flush also failed, the next WAN event could not discover the orphan table because cleanup enumerated only policy rules.
- Commit `071050683167d9d4673d1ed08ec4b0e4b07eec9f` adds strict reserved-table ID parsing and inventories `ip route show table all` before selector cleanup, both on ordinary reconciliation and rollback. Inventory/flush errors remain fail closed.
- Regression injects rule-add and rollback-flush failures, verifies the orphan route remains without a selector, then verifies the next reconciliation discovers and flushes it before replacing the gateway. It also injects route-inventory failure and verifies no new firewall policy is published.
- Exact SHA host Actions: PPPoE-MWAN lifecycle #52824064258 PASS; WAN route/source contract #52824064329 PASS; WAN DHCP callback #52824064294 PASS; HTTPD #52824064405 PASS; Process inventory #52824064315 PASS. XY-C1 #52824068828 is still building at `Build XY-C1`; no TRX/artifact/L3 claim yet.
- Changed paths: `trunk/user/pppoe/detect.sh`, `trunk/user/pppoe/tests/detect_status.sh`, `scripts/check_pppoe_mwan_status.py`. No local test or MIPS build was run. Physical-router L4 NOT VERIFIED.

### Next first action

Poll exact XY-C1 run #52824068828 for SHA `071050683167d9d4673d1ed08ec4b0e4b07eec9f`; verify Build, TRX and uploaded artifact. If any step fails, inspect its job log and repair before claiming firmware L3. Continue with an independent source/test task while the run is pending.

### Dynamic DHCP remote-listener readiness — CLOSED

- Dynamic IPoE starts `udhcpc` in the background before a lease. The startup path previously left `remote_service_status_ready` unset, allowing aggregate best-effort WAN diagnostics (IPTV/NAT/resolver/conntrack/IGMP/monitor) to suppress VPN/UPnP boot authorization despite successful interface/firewall/EAPOL prerequisites and DHCP-client launch.
- Source commit `3e6074e83d41649f91c2826cdaa26cf3843b9a2e` adds `route_status_dynamic_wan_remote_service_status()`, connects it after the DHCP launch, and adds C regression plus the production source-contract assertion. Missing interface, WAN error marker and DHCP launch failure remain fail closed.
- Local GNU89/Werror/ASan/UBSan helper harness PASS. All 29 Actions runs attached to this exact source SHA completed successfully, including WAN DHCP callback, WAN route/sanitizer, firewall, VPN server, USB modem, WAN IPv4, HTTPD, process inventory and network-daemon startup-wait.
- XY-C1 firmware validation #52782236367 passed Build, TRX verification and artifact upload; Wireless DBDC #52782235361 passed both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 jobs. Firmware L3 is VERIFIED on this exact source SHA. Physical-router L4 is NOT VERIFIED.

### Current P1 work: service lifecycle / rollback status propagation

- Rechecked PID 1 session/signal/reaper and shared PID-file inventory contracts, plus `rc.c:init_router()`, `services.c:start_services_once()`, shutdown and firmware-update background-service restoration. No additional concrete defect was established; no speculative change was made.
- FRP explicit full stop no longer depends on role-enable selector reads: commit `a167b832...` continues exact-identity daemon cleanup even if selector reads fail; the username read remains a reported watchdog-cleanup failure. Malformed shell assertions were repaired in `312a484...`; `a9a38f9...` fixed the saved-status log variable. Exact FRP #52786383442 and Process lifecycle #52786383446 PASS on `a9a38f9...`.
- Commit `22f9a760...` makes the lifecycle-lock contention backoff fail closed, returning the exact failed sleep status after closing FD 9. Exact FRP #52786896207 and Process lifecycle #52786895904 PASS; XY-C1 #52786896175 was still IN_PROGRESS at the last poll.
- Commit `8626052...` also makes the asynchronous daemon-readiness wait fail closed: a failed backoff status is preserved and partially launched roles are rolled back before watchdog publication. Its FRP shell suite passed, including the injected sleep-failure rollback regression; however FRP #52787754256 failed in the Python checker because it still sliced against the old `if ! frp_wait_started` syntax. The checker boundary is corrected in this checkpoint. Process #52787754328 and HTTPD #52787754310 PASS; XY-C1 #52787754325 was IN_PROGRESS.
- FRP checker correction `1e9dcac...` passed FRP #52788475069; AI handoff #52788475060's roadmap-size issue was repaired by docs commit `1afc174...`, AI docs #52789154818 PASS. On `d3c3f8c...`, AliDDNS #52788986681 PASS, Process #52788986669 PASS, HTTPD #52788986938 PASS; Process fail-closed #52788986620 was CANCELLED and XY-C1 #52788986608 was pending at last poll. `a669e2c...` fixes keeper TERM-grace initialization. Exact source SHA `83f4177...`: all AliDDNS shell/test steps PASS; AliDDNS #52790174918 failed only on a stale unquoted Python checker predicate, corrected in `36fef837...`. Exact `36fef837...`: AliDDNS #52790799572 PASS, AI docs #52790799555 PASS, and all eight other triggered workflows PASS. Process fail-closed #52790174851 on `83f4177...` subsequently PASS; XY-C1 #52790174975 on `83f4177...` remains IN_PROGRESS. No L3 claim until that firmware run/artifact is verified.

- Documentation checkpoint `9d0a1df...` on top of `36fef837...` completed all 8 exact-head push workflows successfully; no product source changed. XY-C1 #52790174975 on earlier AliDDNS source SHA `83f4177...` remains IN_PROGRESS, so do not claim L3 for that slice.
- AdGuardHome lifecycle-lock backoff fix is source commit `2fb35a7...`: a failed `sleep 1` now returns its exact status after closing FD 9; the held-lock regression injects status 73 and proves one wait, no protected action and descriptor closure. Exact config-security #52792265391, process identity #52792265600 and AI docs #52792265485 PASS. Twelve of thirteen push workflows on the SHA are green; XY-C1 #52792265357 remains IN_PROGRESS at last poll. No local shell run or firmware L3/L4 claim.
- USB printer deferred-marker trace found a concrete coalesced-event bug: after an unplug action fails, a successful full replug restart can stop the partial old group and reconstruct the current `/dev/usb/lp*` inventory, but the old unplug marker remained queued and could stop the rebuilt group on the next timer. The source fix acknowledges that marker only when the unplug action failed, both markers were coalesced, and a full replug transaction actually completed in this same dispatch. Ack-only retries are excluded. A GNU89 policy decision-table regression and the USB modem source checker enforce the gate; exact-SHA Actions are pending at publication and local compilation was unavailable.

### PPP custom-option tokenization — CLOSED

- The RC-owned PPP `ipparam` scanner now matches PPPD quote-segment tokenization: quotes may begin mid-word, closing quotes do not end the word, and adjacent fragments concatenate. Regressions reject `ip"param"`, `i"pparam"` and `"ip"param`; non-exact concatenated words remain accepted.
- On main SHA `07db6a50ae28cd20e635a513cc6cb1185fe3c89b`, PPP option-value policy #52797879453 PASS. XY-C1 #52797879238 and Wireless DBDC #52797879221 were still IN_PROGRESS at the last poll; do not make a firmware L3 claim until both exact builds/artifacts pass.

### Aria2 DHT state identity — CLOSED FOR SOURCE AND CROSS-CALLER FIXTURE

- Production identity requires exactly one IPv4 and one IPv6 DHT state argument beneath inherited fd 7. Commit `5200e7ab4fc8f4ad499839c83289eaef1f10addb` fixed byte-aligned hex argv counting; `82dabc8a99e77cbc0039ed5f975536e8ad3d0a72` corrected the source-checker extraction range; `fffa63ab278d89fe6fc526b756c7911b69758f7c` aligned the secondary storage-app fake-procfs argv and added positive combined-count=2 / IPv6-count=1 assertions.
- On exact SHA `fffa63a...`, dedicated Aria2 identity #52801749216 and USB storage #52801749241 PASS. Process fail-closed #52801749355 failed only because the shared Python checker imposed a 10-second limit on the full Aria2 fixture; `c68890b...` raises only that invocation to 30 seconds, but its exact-head rerun had not appeared at the last poll. Aria2 package path-confinement #52801749191 remained IN_PROGRESS. XY-C1 #52801749346 skipped Build/TRX/artifact because no production firmware input changed. No local MIPS build or router L4 claim.

### USB printer locked group-stop rollback — TARGET COMPILE RECHECK PENDING


- Commit `7ce34409c4eb052917bfb575c57179c4f48e5f14` shares one lock-held pre-stop snapshot → group stop → conditional restore helper between firmware shutdown and hotplug/explicit reconfigure. Rollback occurs only after a complete tri-state inventory and a nonzero stop result; only captured RUNNING members are restarted, and primary stop errno wins. Physical unplug keeps its independent plain stop/marker-ack retry path.
- The duplicate `int` before the new `static int` helper was removed in source commit `c2869c68703d04ac5c09415d3356b5ab65b12be6` after XY-C1 #52804270278 caught the compile error on prior SHA 642. The c286 XY-C1 target build #52805986286 is now active and storage #52805986190 / Process fail-closed #52805986407 PASS. Recheck exact-SHA target Build/TRX/artifact before calling firmware L3 verified. No physical-router L4 claim.

- Commit `7ce34409c4eb052917bfb575c57179c4f48e5f14` shares one lock-held pre-stop snapshot → group stop → conditional restore helper between firmware shutdown and hotplug/explicit reconfigure. Rollback occurs only after a complete tri-state inventory and a nonzero stop result; only captured RUNNING members are restarted, and primary stop errno wins. Physical unplug keeps its independent plain stop/marker-ack retry path.
- Production build #52804270278 for source SHA `642545b547a13aace14018bfec1c7b04a1a905f5` exposed a compile error in `services_usb.c:1343`: a legacy standalone `int` remained before the new `static int` helper declaration. This follow-up removes that duplicate type and adds an exact declaration-shape assertion to `check_usb_printer_firmware_stop.py`.
- The checker-only follow-up SHA `84aadcd7e44f6d577a90487c62b0d349f42fe617` had USB storage #52804857777 PASS and AI docs #52804857883 PASS; XY-C1 #52804857840 was host-only with Build/TRX/artifact SKIPPED. The source correction now needs a new exact-head XY-C1 build plus storage/Process source-contract validation. No physical-router L4 claim.

### NFS startup kernel-prerequisite preflight — HOST/ACTIONS PASS

- Production commit `1ea57e35e931abbf29615ee7f6f33e0b7a0edeb9` moves `/proc/filesystems` / `modprobe nfsd` verification before `/etc/exports` creation and resets of `etab`, `rmtab` and `xtab`.
- The two fixture defects were corrected: sentinel printf now writes a real newline, and the unreadable-proc directory is injected after fixture initialization then removed/restored after the service invocation.
- Exact NFS start/reload #52809635196 and the embedded storage-hotplug NFS regression #52809635309 both PASS on parent `05c3523439ce4a150bc9b66d23abf696dde23e77`. The negative cases verify fail-closed behavior without modifying exports/recovery state or proceeding to mounts/exportfs. This is host Actions coverage, not physical NFS runtime or firmware L3/L4 validation.

### Dogcom DHCP/PPPoE config parser bounds and token validation — HOST/ACTIONS PASS; FIRMWARE L3 PENDING

- The package patch adds capacity-checked copies for fixed-size string fields, strict one-/two-byte hexadecimal parsing, exact `0x` + 12-hex-digit MAC validation, and error propagation for malformed recognized values. Blank/key-only lines and valid DHCP/PPPoE input remain supported.
- Exact Dogcom workflow #52809468272 PASS on the dispatch-fix tree: the package build, C harness, valid config tests and malformed AUTH_VERSION/MAC/oversized-server/empty-PPPoE-hex cases under ASan/UBSan succeeded.
- New source defect: `config_parse()` used `while (fgets(...))` and returned success after the loop without checking `ferror(ptr_file)`. A read I/O failure was therefore indistinguishable from clean EOF, allowing a partial DHCP/PPPoE file to be accepted. The patch now clears errno before reading, checks the stream error indicator, preserves the read errno (falling back to EIO) across fclose and returns failure. The ASan/UBSan workflow now opens a directory as a config stream and requires both DHCP and PPPoE modes to reject the resulting EISDIR read error.
- Exact current-source Dogcom #52816534145 PASS: package patch applied/build completed, CLI rejection cases passed, and the ASan/UBSan parser harness rejected the directory/EISDIR stream-read error in both DHCP and PPPoE modes. Process inventory #52816534176, workflow-size guard #52816534171, HTTPD #52816534177, 802.1x #52816534198, AI docs #52816534175 and all five triggered MiniUPnP tests also PASS. XY-C1 #52816534105 and Wireless DBDC #52816534157 remain IN_PROGRESS; firmware L3 and router L4 are not yet verified.
- No local compiler run or MIPS firmware L3 / router L4 claim.

### USB modeswitch transfer correctness — HOST/ACTIONS PASS; EXACT FIRMWARE BUILD STILL PENDING

- `43868f2...` fixes synchronous PIPE handling: clear `ResponseEndpoint` and retry only the current CSW read, never replay earlier UFI command writes. Exact USB workflow #52810539229 PASS.
- `a7caefb...` requires every bulk write to return exactly the requested byte count; `3221776...` requires all 13 CSW bytes before reading `ByteString[12]`.
- On parent `3221776b23b4752623ce7c8086c56fbcb4c18274`, USB modeswitch #52811481078 PASS, Process inventory #52811481127 PASS, NVRAM audit #52811481098 PASS, XY-C1 firmware #52811481341 was IN_PROGRESS. The failure-propagation change was committed as `424c753f49edc43a2358bc8f14c4b269c0e1eac3`; exact USB #52812583805, XY-C1 #52812583344, and NVRAM #52812583425 were IN_PROGRESS at the last poll; Process inventory #52812583334 and triggered MiniUPnP/HTTPD/802.1x/AI docs workflows PASS.
- Failure-propagation change distinguishes status 2 only for actual `LIBUSB_ERROR_NO_DEVICE` from generic local/protocol failures (-1), captures all five main call sites and exits before configuration or success detection. It adds NULL-handle guards to configuration/AltSetting and main cleanup.
- Additional concrete false-success path: `main()` ignored `switchConfiguration()` and `switchAltSetting()` return values. A failed configuration set or alternate setting could still reach `checkSuccess()`; when the device handle was closed as part of the configuration path, the no-target-ID heuristic could report success. `switchAltSetting()` also ignored `libusb_release_interface()` failure.
- Commit `724d620479ae9c5f6e5b0ea6211bf41867b42df7` adds a post-switch status gate: verify the requested configuration after setting, propagate failure before AltSetting/reset/success detection, propagate AltSetting failure, and require interface release to succeed. Exact USB #52812940699 PASS and Process #52812940889 PASS; XY-C1 #52812940748 and NVRAM #52812940840 were IN_PROGRESS at the last poll. No local compiler/router test or current firmware L3 / physical L4 claim.
- New caller-order defect: when `currentConfigVal == Configuration`, `main()` exited immediately even if the same invocation requested AltSetting, ResetUSB or CheckSuccess. Commit `3ad51d4049e9d67880d7efe2530b914eff092ecb` adds a policy gate so this early exit is allowed only when all three dependent actions are absent; the C ASan/UBSan decision-table regression passed.
- New reset-result defect: `resetUSB()` treated `LIBUSB_ERROR_NOT_SUPPORTED` and retry exhaustion as terminal but returned no status; `main()` continued and could report success although a requested reset never occurred. It now treats only libusb success or actual device disappearance/re-enumeration (`NOT_FOUND` / `NO_DEVICE`) as acceptable, returns failure for unsupported/other errors, and gates success detection on that result.
- Exact run #52814530657 exposed an integration omission in that change: the implementation's return type changed to `int`, but the shared public header retained `void resetUSB();`. The compiler stopped at that conflicting declaration. This correction synchronizes the header and uses an explicit `(void)` prototype/definition; the checker now protects the declaration contract too. The 84942 exact run then passed production compile, ASan/UBSan and shell syntax, but the Python checker failed because its older gate assertion still looked for `if (ResetUSB)`; update it to the status-returning main guard and verify the failure return precedes `checkSuccess()`. The subsequent d41 exact run passed the reset-gate ordering assertion, then failed later because the MBIM section boundary still searched for `void resetUSB`; update this final stale reference to `int resetUSB(void)`.
- Exact USB #52813321805 on `3ad51d4049e9d67880d7efe2530b914eff092ecb` failed only in the Python source contract due a double-escaped whitespace regex. Checker correction commit `bd189ae1cfb983ea4c5922d9a8f1b25ef7c5452c` passed exact USB #52813736152; GNU89/libusb production compile, ASan/UBSan decision table, wrapper syntax and source contract all PASS. All triggered MiniUPnP, 802.1x, HTTPD and AI docs workflows on bd189 PASS.

## Verification boundary

- Parent `3221776b23b4752623ce7c8086c56fbcb4c18274`: USB #52811481078 PASS, Process #52811481127 PASS, NVRAM #52811481098 PASS; XY-C1 #52811481341 IN_PROGRESS.
- Message-failure propagation commit `424c753f49edc43a2358bc8f14c4b269c0e1eac3`: USB #52812583805 PASS, Process #52812583334 PASS, NVRAM #52812583425 CANCELLED, XY-C1 #52812583344 IN_PROGRESS at last poll.
- Configuration/AltSetting status commit `724d620479ae9c5f6e5b0ea6211bf41867b42df7`: USB #52812940699 PASS, Process #52812940889 PASS, NVRAM #52812940840 and XY-C1 #52812940748 IN_PROGRESS at last poll.
- Already-active action-gate commit `3ad51d4049e9d67880d7efe2530b914eff092ecb`: USB #52813321805 FAIL (checker-only failure after GNU89 compile, ASan/UBSan and shell syntax PASS), Process #52813321725 PASS, AI docs #52813321740 PASS; XY-C1 #52813321773 and NVRAM #52813321849 IN_PROGRESS.
- Checker correction commit `bd189ae1cfb983ea4c5922d9a8f1b25ef7c5452c`: USB #52813736152 PASS; AI docs #52813735817, HTTPD #52813735738, 802.1x #52813735933 and all seven triggered MiniUPnP checks PASS. Parent 3ad XY-C1 #52813321773 still IN_PROGRESS at last poll; firmware L3 not verified.
- Reset-result implementation commit `76d516c8f6b2187e3e3e0ae26c859638b331a15c`: USB #52814530657 FAIL at GNU89 production compile because `usb_modeswitch.h` still exposed the old `void resetUSB()` declaration. Dispatcher compile passed; ASan/UBSan and later checker steps were skipped. Process #52814530730, AI docs #52814530667, 802.1x #52814530607, HTTPD #52814530612 and all six MiniUPnP checks PASS; XY-C1 #52814530595 and NVRAM #52814530718 were in progress.
- Header declaration fix commit `84942db5edc3de83d849e811c6cc327537bfae09`: USB #52815012034 FAIL only in the final Python source contract. Production GNU89 compile PASS, ASan/UBSan suite PASS, POSIX wrapper syntax PASS; failure was a stale checker search for `if (ResetUSB)` instead of `if (ResetUSB && resetUSB() != 0)`. AI docs #52815012382 PASS; Process #52815011999, XY-C1 #52815012144, NVRAM #52815011967 and 802.1x #52815012051 still IN_PROGRESS at last poll.
- Gate-order checker correction `d41dcfbf35266205aa411a6a3ba8dbdfccebc7ab`: USB #52815304672 passed dispatcher compile, GNU89 production compile, ASan/UBSan suite and POSIX shell syntax, then failed in the final Python contract at line 723 because the MBIM scan still used the old `void resetUSB` boundary. AI docs #52815304691, 802.1x #52815304685, HTTPD #52815304682 and triggered MiniUPnP regressions PASS.
- MBIM boundary checker fix is commit `a48a7bf46a55d45d9750022ec57897acfefe62c4`; exact USB #52815718172 PASS, with AI docs #52815718300, HTTPD #52815718126, 802.1x #52815718185 and all triggered MiniUPnP regressions PASS. The USB source/checker slice is host-verified; current f7 firmware Build/TRX artifact remains pending under XY-C1 #52816534105 and DBDC #52816534157. No router L4 claim.
- MBIM boundary checker SHA `a48a7bf46a55d45d9750022ec57897acfefe62c4`: USB #52815718172 PASS; AI docs #52815718300, HTTPD #52815718126, 802.1x #52815718185 and triggered MiniUPnP regressions PASS.
- Dogcom stream-read-error SHA `f7a0ae739c14c51fa98e7756864013acbc72ceff`: Dogcom #52816534145 PASS (package build + parser ASan/UBSan including both EISDIR cases), Process inventory #52816534176 PASS, workflow guard #52816534171 PASS, HTTPD #52816534177 PASS, 802.1x #52816534198 PASS, AI docs #52816534175 PASS, all five MiniUPnP workflows PASS; XY-C1 #52816534105 and Wireless DBDC #52816534157 IN_PROGRESS at last poll. Firmware L3 awaits exact XY Build/TRX/artifact and both board builds.


## Exact first action for the next GPT

1. Poll exact source SHA `f7a0ae739c14c51fa98e7756864013acbc72ceff`: XY-C1 firmware #52816534105 and Wireless DBDC #52816534157 were IN_PROGRESS. Require XY Build + TRX verification + artifact upload and both supported DBDC board jobs to PASS before L3.
2. Dogcom exact workflow #52816534145 PASS: package patch/build and ASan/UBSan parser regressions, including DHCP and PPPoE EISDIR read-error cases. Process #52816534176, workflow-size guard #52816534171, HTTPD #52816534177, 802.1x #52816534198, AI docs #52816534175 and all five triggered MiniUPnP checks PASS.
3. USB MBIM/reset checker fix exact SHA `a48a7bf46a55d45d9750022ec57897acfefe62c4`: USB #52815718172 PASS; AI docs, HTTPD, 802.1x and triggered MiniUPnP checks PASS. Host verification complete; firmware L3 depends on exact f7 build/artifacts.
4. Continue an independent caller-backed source defect while any workflows remain PENDING. Use atomic complete-tree commits and CAS (`force:false`, `expected_sha`); never modify frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807`.
5. No physical router L4 claim without hardware execution.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile any relevant PENDING-to-PASS/FAIL transition and keep the first action accurate. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first next action are already accurate.
