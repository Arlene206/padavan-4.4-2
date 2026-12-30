# Session Handoff

# Cross-session execution mandate

This repository is one continuing development stream across GPT conversations. Resume from live Git history and this checkpoint; do not repeat completed audits or ask the user to choose the next task. Use one atomic main commit per logical source/test slice. For multi-file work, create all blobs, one complete Git tree and one commit, then move main with a non-forced expected-SHA compare-and-swap. Before context exhaustion, finish the current safe slice, validate its exact SHA as far as Actions permit, and leave an accurate handoff.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main before this USB modeswitch CSW-length follow-up: a7caefb0d7c6e6af311164077e2d94c376bb9aee. Response-only retry host workflow #52810539229 PASS on 43868f2. Complete-write commit a7caefb: USB #52811088511, XY-C1 #52811088652, Process #52811088774 and NVRAM #52811088803 were pending/in progress at last poll. NFS/storage/Dogcom prior exact host checks PASS; frozen backup remains read-only. No L3/L4 claim.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Read-only; never update.
- Startup protocol, relay records and branch recovery were completed once in this development stream. Do not repeat broad startup recovery.
- PR #1 remains closed/unmerged and stale. Do not advance or delete legacy `work/*` refs.
- Preserve GNU89, MIPS/uClibc ABI, board compatibility, startup ordering, fail-closed behavior and rollback semantics.
- Product SHA `3e6074e...` has exact-source GitHub Actions PASS, including XY-C1 Build/TRX/artifact and both Wireless DBDC board builds (L3 verified). No local cross-build was run; physical-router L4 remains NOT VERIFIED.
## Active task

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

### Dogcom DHCP/PPPoE config parser bounds and token validation — HOST/ACTIONS PASS

- The package patch adds capacity-checked copies for fixed-size string fields, strict one-/two-byte hexadecimal parsing, exact `0x` + 12-hex-digit MAC validation, and error propagation for malformed recognized values. Blank/key-only lines and valid DHCP/PPPoE input remain supported.
- Exact Dogcom workflow #52809468272 PASS on the dispatch-fix tree: the package build, C harness, valid config tests and malformed AUTH_VERSION/MAC/oversized-server/empty-PPPoE-hex cases under ASan/UBSan succeeded.
- No local compiler run or MIPS firmware L3 / router L4 claim.

### USB modeswitch transfer correctness — RESPONSE-ONLY RETRY HOST PASS; SHORT-CSW FIX PENDING

- usb_bulk_io() wraps synchronous libusb_bulk_transfer(); endpoint halt is LIBUSB_ERROR_PIPE (-9), not async LIBUSB_TRANSFER_STALL (4). Commit 43868f2 scopes a one-time PIPE retry to the current response read: clear ResponseEndpoint, then re-read only that response. It never restarts the outer message loop and replays prior UFI writes.
- Complete-write follow-up a7caefb requires the returned write byte count to equal the requested message length, and rejects negative or short results. Its exact USB #52811088511, XY-C1 #52811088652, Process #52811088774 and NVRAM #52811088803 were in progress at last poll.
- A further concrete defect: the 13-byte UFI CSW path accessed ByteString[12] after any nonnegative read, so a short timeout/read could expose a stale status byte. This follow-up performs PIPE recovery first, then requires exactly 13 bytes before reading the status field. Short, empty, overlong or negative results abort through common cleanup. New ASan/UBSan policy cases and the Python source checker enforce this order.
- Exact Actions for the short-CSW follow-up are pending; no local compiler/router test or current firmware L3 / physical L4 claim.

## Verification boundary

- Latest previous exact host checks: response-only retry workflow #52810539229 PASS on 43868f2; NFS #52809635196, embedded storage #52809635309 and Dogcom #52809468272 PASS. Complete-write tree a7caefb triggered USB #52811088511, XY-C1 #52811088652, Process #52811088774 and NVRAM #52811088803; they were still pending/in progress at last poll. The short-CSW guard is a subsequent source change and needs its own exact-SHA Actions.


- Latest exact-source host state on parent `43868f2fcccd8924c372c9faeceadbce86dc1468`: USB modeswitch argument-bounds #52810539229 PASS (all 11 steps), Process inventory #52810539121 PASS, AI docs #52810539167 PASS, MiniUPnP/HTTPD/802.1x checks PASS. XY-C1 Build #52810539110 and NVRAM audit #52810539104 were still running. The write-completion change below is a later independent source slice and requires its own exact-SHA Actions.


- Latest complete host verification before the current USB modeswitch source change: NFS #52809635196 PASS, USB storage #52809635309 PASS, AI docs #52809635236 PASS, Dogcom CLI/parser #52809468272 PASS. These all ran on the parent/test tree at or before `05c3523439ce4a150bc9b66d23abf696dde23e77`; none exercises the new response-only retry code being prepared in this commit.
- Current USB response-only retry change has not yet been committed or run through Actions. Do not claim its host PASS, nor current-tree firmware L3. Exact-source XY-C1 Build/TRX/artifact and both DBDC board builds must complete on one commit SHA before making any firmware L3 claim.

- NFS startup preflight source is `1ea57e35e931abbf29615ee7f6f33e0b7a0edeb9`. NFS #52807790865 and storage #52807790939 both FAILED only at the new sentinel comparison because the fixture used a double-escaped printf newline; this commit corrects the fixture. The corrected exact-parent reruns are now NFS #52808325224 and USB storage #52808325314, both IN_PROGRESS on `99a2bec...`; AI docs #52808325269 is also IN_PROGRESS and Process inventory #52808325202 is queued. All preceding NFS process/state-reset checks passed. XY-C1 #52807790800 remains IN_PROGRESS on production SHA `1ea57e3...` before Build/TRX/artifact; no L3 claim.
- USB printer source: c286 fixes the duplicate declaration caught by the previous XY-C1 build #52804270278 on SHA 642. Exact c286 storage #52805986190 and Process fail-closed #52805986407 PASS; XY-C1 #52805986286 and Wireless DBDC #52805986254 remain IN_PROGRESS at last poll. No L3 claim until same-SHA Build/TRX/artifact succeeds.
- USB-printer rollback: exact source SHA `642545b547a13aace14018bfec1c7b04a1a905f5` XY-C1 #52804270278 FAILED in RC compilation at `services_usb.c:1343:8` because a standalone `int` preceded the new `static int` helper. This commit fixes the syntax and adds a checker assertion. TRX and artifact steps were skipped after build failure.
- Checker-only SHA `84aadcd7e44f6d577a90487c62b0d349f42fe617`: USB storage #52804857777 PASS; AI docs #52804857883, HTTPD #52804857717, 802.1x #52804857791 and six MiniUPnP workflows PASS. XY-C1 #52804857840 was host-only (Build/TRX/artifact SKIPPED), so it is not production firmware validation.
- USB modeswitch host/source checks #52804270092 PASS on SHA 642; the combined target build remained blocked by the independent USB-printer C declaration error above.
- Aria2 DHT identity/cross-caller: exact SHA `fffa63ab278d89fe6fc526b756c7911b69758f7c` dedicated Aria2 #52801749216 and USB storage #52801749241 PASS. Process fail-closed #52801749355 failed due the 10-second wrapper timeout; c688 commit `c68890bb40d9d8bb984750f1a986c2cc0db71ac6` extended only the full Aria2 fixture call to 30 seconds. That timeout path passed as later 7ce Process execution advanced past the Aria2 checks. XY-C1 #52801749346 skipped Build/TRX/artifact; no firmware L3 evidence for fffa/c688.
- USB printer rollback source SHA `7ce34409c4eb052917bfb575c57179c4f48e5f14`: storage rollback policy C test and firmware-stop source contract PASS; Process inventory #52802954449 PASS; AI docs #52802954331, HTTPD #52802954526, AP/router #52802954502, 802.1x #52802954580, MiniUPnP checks and ESRCH #52802954286 PASS. Process fail-closed #52802954509 and USB storage #52802954306 failed only at downstream stale source contracts for the new helper; addressed by this commit. USB modem checker follow-up #52803407351 PASS on exact SHA `6c1dae0...`. XY-C1 #52802954411 and DBDC #52802954402 were still running on production SHA 7ce.
- Source commit `3e6074e83d41649f91c2826cdaa26cf3843b9a2e` (`fix(wan): preserve dynamic DHCP remote readiness`): local GNU89/`-Wall -Wextra -Werror` ASan/UBSan helper harness PASS. All 29 push workflow runs associated with this exact SHA completed with conclusion `success`; no exact-source workflow remains pending or failed.
- Focused exact-SHA checks: WAN DHCP callback #52782235485 PASS; WAN route status #52782236297 PASS (including sanitized route-policy regression); USB modem identity #52782235334 PASS; firewall startup #52782236314 PASS; VPN server lifecycle #52782235627 PASS; WAN IPv4 #52782235344 PASS; HTTPD #52782235913 PASS; process lifecycle inventory #52782236177 and fail-closed inventory #52782236197 PASS; network daemon startup-wait #52782235493 PASS.
- XY-C1 firmware validation #52782236367 PASS on the same source SHA: Build, TRX verification and artifact upload all succeeded. Artifact #18255161405, `XY-C1-firmware-3e6074e83d41649f91c2826cdaa26cf3843b9a2e`, 13,072,494 bytes, SHA-256 `98b6f8e868178ecb08cf1ba9dc24c69d89bbefb02a31f22e40714f305cb45d17`.
- Wireless DBDC cross-build #52782235361 PASS on that same source SHA: JCG-Q10Pro / `BOARD_MT7915_DBDC` and JCG-836PRO / `BOARD_MT7615_DBDC` both built successfully.
- Documentation checkpoint `9ab79439a003f8fe3d413c2a35e6178e401f2e1f`: AI handoff documentation contract #52783400192 PASS; all eight push workflows associated with that docs SHA completed successfully. This handoff correction is a new checkpoint because the exact-source XY-C1 and DBDC runs completed after the previous checkpoint and the prior status was stale.
- Firmware L3 is VERIFIED for XY-C1 on source SHA `3e6074e...`; Wireless DBDC cross-builds also PASS. No local manual MIPS/uClibc cross-build or target runtime test was performed. Physical-router L4 remains NOT VERIFIED.
- FRP and Process lifecycle verification: FRP #52786383442 PASS and Process lifecycle #52786383446 PASS on exact source SHA `a9a38f9b6658ba9f26436b388e5cb4f3927b61b5`. XY-C1 firmware run #52786383460 remained IN_PROGRESS at this checkpoint. The first FRP run #52785900197 on `a167b832...` failed only because of the malformed test syntax, later repaired at `312a484...`; do not count that superseded run as a pass.
- FRP exact-SHA boundary: `22f9a760...` FRP #52786896207 and Process #52786895904 PASS; XY-C1 #52786896175 PASS. On `8626052...`, FRP #52787754256 failed only in the Python source checker (obsolete readiness-branch delimiter); all FRP shell regressions passed. Process #52787754328 and HTTPD #52787754310 PASS; XY-C1 #52787754325 was pending. Checker follow-up `1e9dcac...`: FRP #52788475069 PASS and eight other non-documentation workflows PASS; AI docs #52788475060 failed only on roadmap size, repaired in `1afc174...`; AI docs #52789154818 PASS. AliDDNS `d3c3f8c...` #52788986681, Process #52788986669 and HTTPD #52788986938 PASS; Process fail-closed #52788986620 CANCELLED; XY-C1 #52788986608 was pending. On `83f4177...`, AliDDNS shell/test steps all PASS but workflow #52790174918 failed only on the stale unquoted Python source-check predicate; AI docs #52790174895, HTTPD #52790174785, MiniUPnP safety checks, 802.1x #52790175008 and Process inventory #52790174949 PASS. Process fail-closed #52790174851 and XY-C1 #52790174975 were pending. No firmware L3 claim is made for this FRP/AliDDNS series.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
## Exact first action for the next GPT

1. Inspect exact-head USB modeswitch Actions for the 13-byte CSW completeness change. Require GNU89/libusb syntax, source checker and ASan/UBSan full/short/error response cases to PASS; inspect job logs and repair failures.
2. Poll the complete-write parent a7caefb: USB #52811088511, XY-C1 #52811088652, Process #52811088774 and NVRAM #52811088803. These runs predate the CSW-length guard, so do not treat them as validation of the newer source.
3. On the current SHA, require XY-C1 Build + TRX verification + artifact upload before claiming firmware L3; physical-router L4 remains NOT VERIFIED.
4. Preserve exact-byte write validation and response-only PIPE retry. Do not accept partial writes, stale CSW status bytes or outer-loop replay of earlier UFI commands.
5. Continue another independent source/test slice while Actions are pending. Keep commits atomic and use force:false with expected_sha; frozen backup 72f4f157a084f8184b9597ca5bf334b8080e5807 remains read-only.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before ending a session, inspect the live repository/branch state and poll Actions for the latest relevant source SHA. Reconcile any relevant PENDING-to-PASS/FAIL transition and keep the first action accurate. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no no-op commit.

## Execution rules

- One logical source/test task per atomic commit. For multi-file work, create all blobs, one complete tree and one commit, then update main using `force:false` and `expected_sha`.
- Never force-push or alter the frozen backup. Never create multi-file half-commits.
- Never fabricate tests, commits, builds, firmware artifacts or hardware results.
- Continue safe, independent work while CI is PENDING; a pending check is not a stop condition.
- Do not create no-op commits or documentation-only churn when the live state, verification boundary and first next action are already accurate.
