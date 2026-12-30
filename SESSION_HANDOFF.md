## Latest checkpoint — 2026-12-30

- Parent main SHA for this atomic Process workflow contract fix: `3469044774c2b58d6d6b8c7c16d2dcac4cc123af`; the resulting main commit is updated by full Git tree and non-forced expected-SHA CAS. Frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.
- Wireless 802.1X rollback C implementation baseline remains `4fcff551104595d6761800b858e8c8f13cf1a4c5` plus retry errno preservation `02115b8593417f4b33e65717e7db540c8c3408d0`. Checker commit `aa2baccfc2140a430fe4a0b8327b296eb6847fac` fixed eight stale markers across Crond, Process integration, AliyunDrive WebDAV, GPIO and WireGuard; those five workflows PASS on exact aa2.
- Exact aa2 Process lifecycle #52840539976 FAILED only at its final embedded LAN/PID 1 error-propagation check. The standalone source checker and 150+ preceding process/lifecycle regressions passed; Python raised a missing-substring ValueError because `.github/workflows/process-lifecycle-regression.yml:3530` retained one old two-argument `start_services_once()` extraction. This commit fixes that last embedded marker; exact-head Process rerun is pending.
- The separate PPPoE-MWAN source slice `0c18150731cf2af3e609943fa987d40320aa8be4` has XY-C1 #52825454867 Build/TRX/artifact PASS; artifact #18271049400 (13,074,628 bytes, SHA-256 `bcb0e5e58c93aadab6806c2107dfe01277cc725f0356f00039b3d91f8d864624`). L3 VERIFIED for PPPoE-MWAN only; the wireless rollback slice is still awaiting matching XY-C1/DBDC builds.
- No local compiler or physical-router test was run here. L4 remains NOT VERIFIED.

### Next first action

Inspect the exact push Process lifecycle run triggered by this workflow-marker change. Require the full 157-step job to pass; if another exact assertion fails, inspect its traceback and repair the next concrete mismatch. Reconcile exact-source XY-C1 Build/TRX/artifact and both DBDC board results for the wireless rollback production SHA before claiming L3.

# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; parent main is `3469044774c2b58d6d6b8c7c16d2dcac4cc123af`. Current checkpoint changes one workflow source-contract marker plus dev log and handoff; publish as one Git tree/commit with non-forced expected-SHA CAS.
- Wireless rollback production chain remains `4fcff551104595d6761800b858e8c8f13cf1a4c5` + `02115b8593417f4b33e65717e7db540c8c3408d0`; production C has not changed since those commits. The exact aa2 Process workflow #52840539976 reached its final LAN/PID 1 validation and failed because the inline workflow still used the old two-argument function marker. This checkpoint changes it to the current three-argument form.
- All five targeted checker workflows corrected in aa2 passed; the Process job's preceding 150+ regression steps passed before the final workflow marker error. The current commit's exact Process rerun must complete before calling the slice green.
- PPPoE-MWAN route/rule cleanup is separately L3 VERIFIED on exact source SHA `0c18150731cf2af3e609943fa987d40320aa8be4`: XY-C1 #52825454867 Build/TRX/artifact PASS (artifact #18271049400, 13,074,628 bytes, SHA-256 `bcb0e5e58c93aadab6806c2107dfe01277cc725f0356f00039b3d91f8d864624`). Do not attribute that evidence to wireless rollback.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`, immutable/read-only. Startup recovery and branch audit completed once; do not repeat.
- Preserve GNU89, MIPS/uClibc ABI, board compatibility, startup ordering and fail-closed semantics. Physical-router L4 remains NOT VERIFIED.


## Active task

### Correct the final Process workflow LAN/PID 1 marker

- Exact aa2 Process lifecycle #52840539976 failed after all preceding regression steps, at the final embedded `Verify LAN startup error propagation through PID 1 and LAN restart` checker. Traceback is a `ValueError: substring not found` at workflow line 3530: it still calls `body(services, "start_services_once(int is_ap_mode, int *fatal_rollback_status)")`.
- The 3-argument standalone checker updates and all 8 markers across the five scripts were already applied in aa2; only the inline workflow retained the old signature. This checkpoint updates the one marker and does not modify C or tests.

### Complete exact-head Process lifecycle validation for wireless rollback checker migration

- Commit `aa2baccfc2140a430fe4a0b8327b296eb6847fac` updates eight stale `start_services_once()` markers across Crond, Process integration, AliyunDrive WebDAV, GPIO and WireGuard checkers. Targeted workflows passed on exact aa2; Process lifecycle #52840539976 remains IN_PROGRESS after 94/157 steps.
- The dedicated 802.1X boot rollback fail-closed test passed on parent ccb4; aa2 modifies checkers/docs only and leaves production C unchanged. Require complete Process lifecycle PASS before closing checker migration.
- Separate PPPoE-MWAN route/rule cleanup has exact XY-C1 L3 evidence on source SHA `0c18150731cf2af3e609943fa987d40320aa8be4` (Build/TRX/artifact PASS); L4 remains NOT VERIFIED.

### Finish the three-argument startup API checker migration

- Production `start_services_once(int is_ap_mode, int *fatal_rollback_status, int *fatal_rollback_errno)` is already implemented and validated by the dedicated rollback policy regression on ccb4.
- Exact ccb4 Crond #52839764499, GPIO #52839764550 and AliyunDrive WebDAV #52839764099 failed only because their Python source checkers searched the removed two-argument signature. Static targeted scan also found three stale markers in `check_process_lifecycle_integration.py` and one in `check_wireguard_boot_start.py`.
- This checkpoint changes exactly eight markers across five checkers; all downstream service lifecycle assertions and production code are unchanged. Validate the exact new push runs; if they fail after extraction, repair the specific next contract revealed by its traceback.

### Firewall Startup Stability and optional-app lifecycle source-contract alignment

- The production `start_services_once()` API is now three-argument: `fatal_rollback_status` plus `fatal_rollback_errno`, propagated through PID 1.
- The RC module-load embedded workflow marker was fixed in `9256b03e8ffeaee263ee0c95333a02dc57d532f7`; exact run #52839048636 PASS. The firewall workflow's stale header assertion was fixed on 9256, and its stale PID 1 call-site assertion was fixed in `5bd070443968ea989b53cb74e2b8ec26d15153a7`; the same firewall run on 5bd then exposed one remaining stale body-extraction marker. This checkpoint fixes that last known two-argument firewall marker.
- The optional-app checker had four stale body markers for DNS Forwarder, Ralink IAPPD, SCUT/MentoHUST and ttyd. They were corrected in `d3161fde1e6272a54d7be126ef68d4329cf53109`; Process lifecycle #52839488739 is the exact-head run and was IN_PROGRESS at last observation. Its full test sequence may surface further failures; inspect each actual failed step/log.
- This checkpoint changes the firewall workflow marker and updates handoff/log only. It does not modify production C.

### PPP WAN custom-option policy ownership — HOST ACTIONS PASS; TARGET BUILDS PENDING

- Confirmed single-WAN PPP option-order bypass: user-controlled `ppp_pppd` text is parsed by pppd at the same priority as generated options and could replace checked IPv6CP policy, `linkname` and the callback-generation `ipparam` identity.
- Commit `e25249e838509d183f277b4eb98d14a0a8cecbd9` moves the checked final IPv6CP setting after custom text and always emits `+ipv6` or `noipv6`. Regression tests cover both values and invalid selectors.
- Commit `985235d2ea926ffbc0ae8de53e10a0ad283e03e7` generalizes the pppd-token scanner to reject custom `ipparam` and `linkname`, including quoted token fragments, and writes the canonical RC-selected `linkname wanN` after custom text. This protects the `LINKNAME` environment used by pppd link PID files and RC ip-up/down/IPv6 callback-to-WAN mapping.
- GNU89 `-Wall -Wextra -Werror` plus ASan/UBSan PPP token regression and focused source contract PASS on exact corrected workflow #52830079605. Broad HTTPD PPP confidentiality/source contract PASS on exact current-main run #52830297926. The checker corrections are commits `1d4b4b9656d9442b081db092929e54b7c026fc59` and `1923756b9d393aa23e37479c61475bb232f66b3e`; they do not alter production source.
- Exact production-source SHA 985 firmware validation is not complete: XY-C1 run #52829856415 is still building; both DBDC board builds #52829856508 are still running. No firmware L3 or physical-router L4 claim until those exact-head jobs pass. No local compile/build was run.

### PPPoE-MWAN rollback and numeric route/rule inventory — CLOSED; SOURCE L3 VERIFIED

- Confirmed failure mode: a per-peer private route could remain when route replacement succeeded, adding its policy rule failed, and rollback's table flush also failed; old cleanup only walked fwmark rules.
- Commits `071050683167d9d4673d1ed08ec4b0e4b07eec9f`, `9e60b50d7082fb38deac802aaeb61c9f00d3c1f5`, `d0a9a4525f385703c0510497a663bfbe08cae3b1`, `0c18150731cf2af3e609943fa987d40320aa8be4` handle orphan tables, numeric table aliases, IPv4-only route inventory and numeric rule inventory. Inventory/flush errors fail closed.
- Exact host regressions on SHA 0c: PPPoE-MWAN #52825454952, WAN route #52825454951, HTTPD #52825454829, WAN DHCP #52825454812 and Process inventory #52825454825 PASS.
- Exact XY-C1 run #52825454867 is now COMPLETED SUCCESS. Job steps `Build XY-C1`, `Verify TRX output` and artifact upload all PASS. L3 is VERIFIED for this source chain; no router L4 claim. Do not re-run this closed task absent a new defect.

### Next first action

Poll the two exact production-source builds for `985235d2ea926ffbc0ae8de53e10a0ad283e03e7`: XY-C1 #52829856415 must pass `Build XY-C1`, `Verify TRX output` and artifact upload; DBDC #52829856508 must pass both JCG-836PRO/MT7615 and JCG-Q10Pro/MT7915 build, TRX and artifact jobs. Inspect logs and repair any failure. Host verification of the PPP custom-option source contract (#52830079605), broad HTTPD contract (#52830297926), AI docs (#52830297940) and workflow-size guard (#52830297904) is already PASS. While firmware remains pending, continue an independent concrete source/test slice; do not repeat completed audits or touch the frozen backup.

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

- Exact aa2 Process lifecycle #52840539976: FAILED at step 134, `Verify LAN startup error propagation through PID 1 and LAN restart`. The exception is in the embedded Python checker, not a C compile or runtime failure: line 3530 extracted `start_services_once()` using the old two-argument signature and raised `ValueError: substring not found`.
- The workflow log shows preceding checks PASS, including RC logger/WAN startup aggregation, PPP/WAN teardown, LAN DHCP tri-state, many service lifecycle checks, BusyBox procps GNU89/ASan/UBSan regressions, and the other 150+ job steps. The failure is isolated to one final source-contract marker. This commit updates that exact marker to the 3-argument API; exact new Process run is pending.
- PPPoE-MWAN source SHA `0c18150731cf2af3e609943fa987d40320aa8be4`: XY-C1 #52825454867 Build/TRX/artifact PASS (artifact #18271049400, 13,074,628 bytes; SHA-256 `bcb0e5e58c93aadab6806c2107dfe01277cc725f0356f00039b3d91f8d864624`). This validates PPPoE-MWAN, not wireless rollback.
- Wireless 802.1X source still has no matching L3 record until XY-C1 Build/TRX/artifact and both DBDC board jobs complete. No local firmware build or physical router test in this pass; L4 is NOT VERIFIED.


### Historical verification records

## Exact first action for the next GPT

1. Inspect the exact push Process lifecycle run triggered by this workflow update. Require all 157 steps to PASS; if a later source contract is exposed, fix the concrete mismatch and repeat.
2. Reconcile XY-C1 and Wireless DBDC jobs for wireless rollback source `02115b8593417f4b33e65717e7db540c8c3408d0`/its matching current source head. Require XY Build/TRX/artifact and both DBDC board builds before L3.
3. Continue independent source-backed P1 service lifecycle/rollback work while unrelated Actions are pending; preserve atomic Git commits and expected-SHA non-force updates.
4. Frozen backup `72f4f157a084f8184b9597ca5bf334b8080e5807` remains read-only; physical-router L4 remains NOT VERIFIED.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile any relevant PENDING-to-PASS/FAIL transition and keep the first action accurate. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first next action are already accurate.
