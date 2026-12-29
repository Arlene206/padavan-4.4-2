# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Live `main` at this checkpoint: `dae66f413ed6cf434cbea507d7ecd56263d4d485`; always fetch its live ref before every write.
- Main is the only development branch. Build one complete Git tree/commit and advance with `force:false` plus the freshly fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Re-confirmed unchanged; keep immutable.
- PR #1 is closed and unmerged; its CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Latest live `main` before this follow-up: `dae66f413ed6cf434cbea507d7ecd56263d4d485`.
- Immediate P1 CI repair: Wireless run #52619808068 failed at step 9, Python line 235, with `NameError: name 'rc' is not defined`. That heredoc defines `root = Path("trunk/user/rc/src")`; the M2U test-fixture read used an undefined `rc`. Replace only that reference with `root`. The earlier fixture and invocation corrections now match `wireless_radio_policy.c`: the test function is defined and is called in `main()` via the short-circuit `||` chain.
- Exact base-SHA evidence: on `dae66f413ed6cf434cbea507d7ecd56263d4d485`, Wireless #52619808068 FAIL solely at the above checker NameError. AI handoff #52619808157 and workflow-size #52619808198 PASS; MiniUPnP network/lease #52619808461, UDP #52619808016, NFQUEUE #52619808094, SSDP M-SEARCH #52619807995 and select bounds #52619808066 PASS. HTTPD #52619808002, 802.1x #52619808043, MiniUPnP options #52619808062 and XY-C1 #52619808046 were IN_PROGRESS at last poll; inspect their terminal result as needed. The checker-only follow-up needs its own exact-head Actions.
- A separate IPv6 runtime review identified a new uncommitted P1 ordering defect in `trunk/user/rc/src/net6.c`: the enabled branch calls `clear_all_addr6()` (global flush) before `reset_lan6_vars()` reads the coherent LAN configuration snapshot. If that snapshot fails, `reset_lan6_vars()` returns without publication and `reload_lan_addr6()` is skipped, leaving the existing live LAN bridge IPv6 address removed. Fix caller sequencing so the snapshot/reset succeeds before the destructive global flush; a failed snapshot must prevent that flush. Preserve the separate clear error and still attempt LAN address reload after a successful reset even if the flush itself reports failure.
- Add a small testable orchestration helper to `ipv6_restart_policy.h` and GNU89/ASan/UBSan cases to `tests/ipv6_restart_policy.c`; extend `scripts/check_ipv6_service_type_status.py` to pin production call order and ensure reload is not gated on clear success. `.github/workflows/ipv6-service-type-stability.yml` already includes these files in push and pull_request path filters.
- Prior reviewed/closed scopes: WAN start/stop, DHCPv6 callback generation fence, SIT rollback, and LAN6 snapshot/reset internals. The new issue is the unreviewed caller-level destructive ordering; don't repeat those helper audits.
- IPv6 workflow trigger parity is fixed on main: SHA `9fa7420972f41ca8ccd648e7114ae58209f098f3`, IPv6 service-type #52615461191, AI handoff #52615461205 and workflow-size #52615461344 PASS. The checker pins the dependency set, disallows duplicates, and enforces push/pull_request parity.
- Firmware L3 remains verified only on product-source SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c` (XY-C1 Build/TRX/artifact and Wireless DBDC cross-build passed there). Newer product changes are not covered; physical-router L4 is NOT VERIFIED.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`. PR #1 remains closed/unmerged.

## Verification boundary

- Exact SHA `d1c964b33067945276113782f555a11eeeb75ed0`: Process lifecycle #52605478179 PASS; Service lifecycle ESRCH #52605477910 PASS; AI handoff docs #52605478064 PASS; MiniUPnP UDP #52605477810 PASS, NFQUEUE #52605477818, 802.1x #52605477667, HTTPD security #52605478476, MiniUPnP select bounds #52605477982, SSDP header bounds #52605477983, parser whitespace/pointer safety #52605478136, network/lease text safety #52605477688, LLTD lifecycle #52605477850 PASS. All reported runs were completed successfully on this exact SHA.
- Firmware L3 on exact product-source SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`: XY-C1 run #52604381696 passed Build, TRX verification and artifact upload (artifact `18180182751`, `firmware-XY-C1-20261229.1`); DBDC run #52604381789 passed both production cross-build jobs. Router hardware L4 has not been performed.

- Exact SHA `7bb2ee397edac3554db862dfe7c6e0232d008a42`: Service lifecycle ESRCH #52605111539 PASS; AI handoff docs #52605111336 PASS; Process lifecycle regression #52605111569 IN_PROGRESS at checkpoint. This SHA contains the first trigger-parity checker iteration, which is corrected in the next commit.
- Exact SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`: Service lifecycle ESRCH #52604381778 PASS; Process source inventory #52604381740 PASS; AI handoff docs #52604381730 PASS; watchdog #52604381610 PASS; NVRAM audit #52604381702 PASS; HTTPD security #52604381855 PASS. Full Process lifecycle #52604381870 failed only at the final Python integration checker due to the undefined `process_pidfile_test` fixture variable; preceding process/service GNU89/ASan/UBSan and integration steps passed. XY-C1 firmware #52604381696 and Wireless DBDC #52604381789 were IN_PROGRESS at last inspection.

- Exact SHA `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`: Service lifecycle ESRCH #52604381778 PASS; Process lifecycle source inventory #52604381740 PASS; AI handoff docs #52604381730 PASS; watchdog signal lifecycle #52604381610 PASS; NVRAM transaction audit #52604381702 PASS; HTTPD security #52604381855 PASS. Full Process lifecycle #52604381870, XY-C1 firmware #52604381696 and wireless DBDC #52604381789 were IN_PROGRESS at checkpoint. These statuses apply only to this SHA.

- Exact SHA `b1dea87e60ee3f4159f1f40cda53425ebd2cc13f`: Process lifecycle inventory #52603986392 PASS; AI handoff #52603986469 PASS; MiniUPnP options #52603986468, UDP #52603986293, select descriptor #52603986246, NFQUEUE #52603986067, network input #52603986135, SSDP header #52603986128, 802.1x #52603986138 and AP/router #52603986163 PASS. Service lifecycle ESRCH #52603986276 failed under ASan in the new PID-file-only callback precondition (see fix above); Watchdog #52603986222 failed in a separate workflow and remains independently diagnosed if still present. XY-C1 #52603986154 and NVRAM audit #52603986332 were IN_PROGRESS.
- Exact SHA `d5cb01891eeb72921882a9dbcd07aeb3861411de`: Process lifecycle #52604164190 was PENDING, Service lifecycle #52604164351 QUEUED, AI handoff #52604164149 QUEUED. The PID1 absolute-path checker correction is in this SHA; the overflow-order fix is the next source change and must be validated on its own SHA.

- Exact SHA `c76ab15335774600ac536203ec82867a5bbffd26`: Process inventory #52603137715 PASS; NVRAM audit #52603137674 PASS; HTTPD #52603137787 PASS; 802.1x #52603137729 PASS; MiniUPnP NFQUEUE #52603137703, UDP #52603137682, text input #52603137685, options #52603137633, SSDP #52603137836 and select descriptor #52603137819 PASS; AI handoff #52603137627 PASS. The larger Process lifecycle regression #52603137670 failed only at `check_process_lifecycle_integration.py` because two assertions still expected bare `dev_init.sh`; all preceding compile/injected process and service tests in that workflow passed, including PID-file identity tests. Both assertions are corrected here.
- Exact SHA `19f772a3d92a6b3c1eff23ccbb9b43462c1e1ca7`: Process lifecycle inventory #52603701711 PASS, proving the direct PID-file writer identity path; Service lifecycle ESRCH #52603700284 failed only because the new notification regression omitted `&context`, fixed in `b1dea87e60ee3f4159f1f40cda53425ebd2cc13f`. That compile-fix SHA's exact Service/Process workflows were still IN_PROGRESS at last poll.

- The first Service lifecycle ESRCH workflow for the PID-file-only target change (#52603700284, SHA `19f772a3d92a6b3c1eff23ccbb9b43462c1e1ca7`) stopped at GNU89 compilation: the new notification test omitted the required `&context` callback argument, so the signal number was passed in the context slot. Corrected the test invocation; production policy callback validation compiled through syntax parsing but the test suite had not yet executed.

- Exact SHA `9b79e91f040b931244a9a5ddcaf31097dcc61284`: Process lifecycle inventory #52602945039 PASS; shared procps PID scan fail-closed #52602945015 PASS; Service lifecycle ESRCH race #52602945174 PASS; VPN server lifecycle stability #52602945393 PASS. XY-C1 firmware #52602945315 and DBDC cross-build #52602944968 remained IN_PROGRESS at last inspection.
- Exact SHA `c76ab15335774600ac536203ec82867a5bbffd26`: Process inventory upload #52603137715 PASS; Process lifecycle regression #52603137670 was still IN_PROGRESS (checkout complete; process-consumer inventory step active); AI handoff #52603137627 and NVRAM audit #52603137674 were still IN_PROGRESS. 802.1x #52603137729, MiniUPnP NFQUEUE #52603137703, UDP #52603137682, select descriptor #52603137819 and AP/router checked-consumer #52603137585 PASS. New callback-regression commit must be checked on its own SHA.

- Process lifecycle #52601651810 on SHA `31423e25771273a81967816387bc03323ba30c8a` failed at the root-run PID-file regression. `process_pidfile_write()` invoked a full procfs scan and got UNKNOWN/EAGAIN for PID 111 (`pidfile-test`) before it could publish its own record. The implementation now uses a targeted single-PID identity read; the next exact-SHA Process workflow must prove the fix.

- Exact SHA `31423e25771273a81967816387bc03323ba30c8a`:
  - PASS: Process lifecycle inventory #52601651671; 802.1x #52601651816; MiniUPnP NFQUEUE #52601652207, SSDP header #52601651856, UDP datagram #52601651809, network input #52601651778, options parser #52601651773, select descriptor #52601651762; HTTPD #52601651691; IAPP #52601651689.
  - FAIL (stale source contract): PID 1 mdev #52601651823 and AliyunDrive WebDAV #52601651780. Both invoked `check_dev_init_boot.py`; the first stale assertion expected the pre-absolute `dev_init.sh` command. The full seven remaining bare-path checks are corrected in this checkpoint.
  - FAIL (documentation size): AI handoff #52601651836 measured `REFACTOR_ROADMAP.md` at 132465 bytes against a 131072-byte hard cap. The three PID 1 headings added at the start of this session have been removed.
  - FAIL (separate process test): Process lifecycle #52601651810 reached the root-run PID-file identity regression, where `process_pidfile_write(stale_path, "pidfile-test")` failed after procfs scan UNKNOWN/EAGAIN for PID 111. Preserve this as an open investigation; the earlier inventory workflow is not a replacement for this regression.
  - IN_PROGRESS at last poll: XY-C1 #52601651803 and USB storage #52601651769. No firmware L3 claim.

- Exact SHA `6125bd356d18d4d6ba253b094bf7bef6a057e4e1` added the trusted PATH prologue but accidentally changed `dev_init.sh` from executable Git mode `100755` to `100644`. The current follow-up restores `100755` and adds an executable-mode source-checker assertion. Treat SHA 6125 as superseded; validate the repaired follow-up SHA only.

- Exact SHA `d291635901ff6861ca68c826c0e9c1071a5c26f3` triggered 23 push workflows after the PID 1 absolute-entry-path fix. At first inspection, Process lifecycle inventory #52601030655, Process lifecycle regression #52601030715, PID 1 emergency shutdown #52601030654, PID 1 notification queue #52601030644, XY-C1 #52601030793 and dependent host/DBDC workflows were QUEUED or PENDING; no PASS is claimed. The present PATH-prologue follow-up supersedes that source SHA and requires exact-head reruns.

- Exact SHA `ae96669c8465de9ed7be508e37e8b727cda7d6de` added VPN lifecycle-lock release error injection and ASAN/UBSAN coverage. At the last poll, VPN server lifecycle #52600875037, Process inventory #52600875012, XY-C1 #52600874990 and the linked MiniUPnP/DBDC/802.1x/NVRAM/HTTPD/AP-router checks were IN_PROGRESS or QUEUED; no PASS is claimed yet.

- Exact SHA `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a`: WAN route #52595970290, WAN DHCP #52595970161, Firewall Startup #52595970260, Process inventory/lifecycle #52595970153 and AI handoff #52595970191 completed SUCCESS.
- Exact SHA `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a`: HTTPD Authentication/Security #52595970090 FAILED at the storage safe-eject timer contract because it still expected raw `alarm(5);` in three helpers now using PID 1's earliest-deadline API. The current workflow-only correction checks `init_schedule_alarm_earliest(5U)` and rejects the old raw call in each path.
- Exact SHA `3d4b4f58d8f6cd45d137cda8e95a`: USB modem WDM/NDIS identity #52595970169 FAILED only in its source-contract step: the checker omitted the leading `!` in the preferred-field guard and still expected raw `alarm(5);` in deferred hotplug. Both stale assertions are corrected in the current checker-only follow-up.
- Exact SHA `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a`: XY-C1 firmware validation #52595970175 was IN_PROGRESS at the last inspection. No current-SHA Build/TRX/artifact conclusion is claimed.
- Earlier exact SHA `286c8fe3a8b74af304801fea301de11782069bec`: Firewall startup was blocked by the obsolete alarm assertion before the checker-only correction in `3d4b4f58d8f6cd45d137cda8e95a5fedabee342a`; no separate runtime failure was reported in that step.
- Earlier exact SHA `c3167265e5332f29249b0862d6a2e807fc6cd5f4`: Watchdog signal lifecycle and process inventory host regressions completed SUCCESS.
- Earlier exact SHA `b0997cf8f87ab53bfa4122cfb964fd976081c10d`: XY-C1 Build/TRX/artifact completed SUCCESS with a 13,070,026-byte artifact; it predates the later watchdog and PID 1 source changes and does not validate them.
- No physical-router L4 test was run.

- Exact SHA `d604a7786cee02d817e910340aefeafb386699be`: storage workflow syntax #52595063629 and Process inventory #52595063620 completed SUCCESS; NVRAM audit #52595063621 completed SUCCESS. XY-C1 #52595063698 failed at a stale modem/WAN source assertion requiring raw `alarm(5);` in the deferred hotplug function; compile/build/TRX were skipped, not failed. USB storage #52595064009 was cancelled when the follow-up commit superseded it.
- No physical-router L4 test was run.

## Exact first action for the next GPT

1. Inspect every push-triggered Action for the latest main SHA. Require Wireless radio state to pass after the checker root-variable correction; record the exact failure cause if it does not. Finish checking the pending `dae66...` runs separately, especially XY-C1, but do not treat a checker-only SHA as a production firmware validation.
2. Implement the IPv6 enable-branch ordering repair described above: snapshot/reset LAN state first, flush addresses only after the snapshot succeeds, then attempt LAN reload after a successful snapshot even when clear status is nonzero. Add deterministic regression and source-order checks; commit the complete tree atomically.
3. Keep L3 evidence scoped to `c86ccbbe267760d2a9b9b84407f810a07dcacc8c`; current combined product-source L3 and physical-router L4 are not verified. Preserve the frozen backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
