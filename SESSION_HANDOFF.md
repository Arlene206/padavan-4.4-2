# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: 1b76d6f5f4707d3ad2d1467e7f391c9e0a092838 (`test(miniupnpd): align compact close helper contract`). Always fetch live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Build one complete Git tree/commit and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it immutable.
- PR #1 is closed; its CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- WAN teardown callback lifetime fix on `44abbd0bd864418255310cb25947d364d825b57a`: `auth.c::start_auth_eapol()` launches `wpa_cli` with `-a SCRIPT_WPACLI_WAN`; `stop_wan_locked()` may preserve authenticators if interface ifdown or the EAPOL pair stop is unconfirmed. Callback cleanup now retains the WPACLI action link until both conditions are confirmed, while still removing unrelated links. Added a GNU89 policy truth table and source contracts. The first exact-SHA Actions exposed stale dependent checker expectations, now corrected in this checker-only follow-up.

- Process inventory P1 race fix on `fcf1d29a7b6bdb6f3891a9d408ad45d96998c26e`: negative identity outcomes now re-read cmdline byte-for-byte and revalidate the final `/proc/PID/stat` start-time/comm generation before returning ABSENT. Exact-head Process inventory/lifecycle #52587430553 completed SUCCESS, including the GNU89/ASAN/UBSAN scanner, allocation/procfs fault injection, identity-revalidation and full lifecycle regression steps. Companion Shared procps scan #52587430043 and lifecycle inventory #52587430202 also completed SUCCESS. This is host L2 PASS; same-source XY-C1 #52587430543 and Wireless DBDC #52587429954 were still IN_PROGRESS at last inspection, so L3 remains unverified.

- USB storage hotplug source contract is corrected in `9823442a1264e0d03648da6246a27fa7fc704b62`: it now checks the actual `close_status` identifier, both `fclose`/descriptor-close branches, normalized close and unlink errors, three first-error merges, staged unlink, and restoration of the first persistence errno. Exact-head USB storage #52588303438 was IN_PROGRESS in the BusyBox 1.24.2/Optware ash step at the last inspection; its first 23 regression steps passed. The earlier #52587866020 run on `cf0e0bf...` was cancelled when this checker correction superseded it.

- PID1 fallback WNOHANG liveness fix on `ceb3f5584b0ca68e3a7ad46b461e317989289532`: emergency-shutdown grace wait #52584780632 passed exact-head GNU89/ASAN/UBSAN and source-contract checks.

- PID1 recovery-shell fallback defect: when queued-work signal-mask construction fails, SIGCHLD handler installation has also failed (so normal-context WNOHANG polling is active), and recovery-shell `fork()` fails, the fallback branch previously slept and unconditionally continued its inner wait loop. That skipped the outer loop's child reaper indefinitely while fork continued failing. The current source slice adds a policy gate that breaks to the bounded WNOHANG reaper only when polling is active and no console child was published, plus a GNU89 policy regression and source-order contract. Exact-head PID 1 emergency shutdown grace-wait run #52584780632 completed SUCCESS on `ceb3f558...`.

- VPN server callback error paths have been hardened: `ipup_vpns_main()` checks lifecycle-lock release after peer validation, malformed lease identity, callback-mode snapshot and lease-lock acquisition errors; release errors are normalized/logged while preserving the primary errno. Firewall-add and lease-append cleanup also check lease/lifecycle lock releases.
- VPN lease inventory cleanup now checks close/unlock failures in `clear_vpns_lease_file()` and append/rollback cleanup in `append_vpns_lease_record()`/`rollback_vpns_lease_append()`. The current commit extends the same rule to `vpns_prune_lease_file()`, including source/output stream closes, source/temp descriptor closes and staged temporary-file unlink. Cleanup-only failure is returned; a prior parse/I/O failure remains authoritative.
- Added regressions for first-error precedence through callback lock release, lease clear, append/rollback and prune cleanup. `scripts/check_vpn_server_lifecycle.py` enforces cleanup status, diagnostic and restore ordering.
- AP bridge startup was also fixed on SHA `0b40663a79dc7a9135ffa850110e8ef97a653436`: five 5GHz/2.4GHz main/guest/iNIC guest-VLAN paths now preserve concrete bridge-membership negative status through startup rollback rather than returning aggregate `-EIO` or discarding the result.
- WAN macro link fix on SHA `fe50eccfbd578ce81cc625a5f50e1a46731ebc3c`: moved `RC_WAN_LOGMESSAGE` to unconditional file scope before the GMAC2-only guard, addressing XY-C1's earlier undefined-symbol failure.
- Pre-unit WAN startup aborts now save the first errno before `wan0_err` NVRAM publication and restore it after marker write/logging; the source checker and `service_start_status.c` regression cover this ordering.
- `launch_wan_pppd_locked()` now checks the stream-close result when rejecting unsafe/oversized PPP options, reports a secondary close error, continues deleting the invalid credential-bearing options file and restores the original parser errno. `ppp_options_file_abort_close()` has an injected-EBADF unit regression and an Actions source contract.
- `write_pppd_ras_conf()` also checks the stream close when rejecting unsafe USB-modem credentials; it logs secondary close failure and preserves the validation errno before retrying peer-file removal. Its call site is checked by the PPP options source-contract workflow.
- `launch_wan_modem_ras()` now uses the bounded EINTR-retrying peer-file removal helper for failed pppd launch, node-metadata error and stale-peer cleanup. The PPP source contract requires the shared helper at all three call sites.
- `fill_static_ethers()` now reports failed closes of staged DHCP-host, ethers and static-host streams on preparation failure while preserving the original staging/publish error. Its cleanup errno policy has focused C regression coverage and the DNSMasq lifecycle source checker enforces the checked close and diagnostic. It now also receives and logs close failures for any still-unprocessed staged stream that the set publisher must close after a different member fails publication; the original publication errno remains primary. `start_xupnpd_locked()` now uses the pair cleanup-status companion for its two-file Lua publication and logs the secondary close errno without replacing the primary publication errno.
- `storage_save_time()` now checks temporary stream/descriptor close and staged unlink after write/sync/rename failure, logs secondary cleanup errors and restores the original persistence errno. Its first-error policy regression is extended and the timezone workflow compiles/runs the GNU89/ASAN/UBSAN storage-time test.
- `miniupnpd_lan_interface_check_live()` now checks the probe socket close after both ioctl failures, non-IPv4 validation and a normal readiness read. It logs secondary close failures, preserves primary ioctl/family errno, and downgrades an otherwise READY interface to UNAVAILABLE if close fails; daemon policy tests and the MiniUPnP source checker cover it.
- The first exact-head DNSMasq lifecycle run #52577014143 failed only at the new Python source checker because its function/failure-label delimiters were over-escaped. The checker fix is now anchored on the unique function signature and uses the proper newline literal; rerun required.
- Process lifecycle fail-closed #52584781035 on `ceb3f5584b0ca68e3a7ad46b461e317989289532` failed only in `scripts/check_process_lifecycle_integration.py`: its XUPnP assertion still required the legacy `dnsmasq_file_publish_pair()` call after `start_xupnpd_locked()` correctly moved to the cleanup-status companion. This checker-only correction is the current slice; exact-head rerun is pending.
- PPP options file stability #52577394107 completed SUCCESS on `a456c3c19ebc91ca01d5fc685893eb750f476dfc`; USB modem WDM/NDIS identity #52578603471 completed SUCCESS on `1aa9ef0fc880c9d9fbd61f950422052cc7f507e8`. XY-C1 #52578603630 remained in progress on `1aa9ef...` at last inspection; successor XY-C1 run #52579716220 is queued on `0906ce43be48faea84d1b8e3e6c2f80233413ea2`. The earlier USB/XY contract failures on `e239d26...` and `3c53717...` were stale raw-unlink assertions fixed by the checker update.

- The timezone workflow's push path filter included `storage_time_file_policy.h` and `tests/storage_time_file_policy.c`, but its pull-request filter omitted both. The current checker/workflow slice closes this PR-only test-trigger gap.

- DNSMasq lifecycle #52580664329 on `cd94b828...` passed the staged-file C regression under ASAN/UBSAN and the XUPnP config-pair checker, then failed at the stale inline static-host publisher assertion. This was the next checker updated in the current commit; exact-head rerun is required.


- MiniUPnP LAN probe close checker had a whitespace-normalization defect: it compared a compacted C helper body against an expected token that still contained argument spaces. The production close-error helper and policy regression are already correct; this checker-only slice normalizes the expected token to the same compact form. Exact-head MiniUPnP/HTTPD Actions on the current SHA must confirm the correction.
## Verification boundary

- Exact WAN source SHA `44abbd0bd864418255310cb25947d364d825b57a`: callback-lifetime implementation was followed by checker-only SHA `b0997cf8f87ab53bfa4122cfb964fd976081c10d`, which corrects stale startup/teardown callback signatures and handoff contracts. The exact b099 Actions currently include WAN teardown #52590843560, WAN DHCP #52590843480, WAN route #52590843576, Firewall startup #52590843633, USB modem identity #52590843491, HTTPD security #52590843527, Process lifecycle #52590843628 and XY-C1 validation #52590843453; these were queued or in progress at the latest inspection. No PASS is claimed for them yet.
- Exact source SHA `44abbd0...`: Process lifecycle inventory #52589773163 completed SUCCESS, but Process inventory and lifecycle #52589773150 failed at the RC boot service status aggregation C regression after earlier process scanning/fault-injection checks passed. This unresolved test failure is separate from the WAN checker-contract repairs and should be inspected on logs.
- Exact source SHA `44abbd0...`: XY-C1 firmware validation #52589772890 failed in its cross-build job; inspect first compiler error before attributing cause. Wireless DBDC #52589773953 was in progress at the previous inspection; its successor on b099 was not returned in the latest push-run list.
- Exact source SHA `44abbd0...`: WAN teardown #52589773859, Firewall #52589773751, WAN DNS #52589773152, WAN DHCP #52589773204, USB modem #52589772823 and HTTPD #52589773088 failures were caused by stale source-contract expectations; commit `b0997cf8f87ab53bfa4122cfb964fd976081c10d` corrected those checks. MiniUPnP atomic config publication #52589773060 also failed because its checker compared a compacted source body to a spaced expected token; the current slice fixes that expectation.
- Older source SHA `fcf1d29a7b6bdb6f3891a9d408ad45d96998c26e`: Process inventory host L2, XY-C1 and DBDC checks eventually completed SUCCESS. These results do not validate later WAN changes.
- No local checkout/cross-toolchain is available. Do not claim local GNU89/ASAN, MIPS firmware Build/TRX/artifact, or physical-router L4 until corresponding exact-SHA CI/artifacts or hardware evidence exists.

## Exact first action for the next GPT

1. Inspect exact-head MiniUPnP/HTTPD validation on the checker correction commit; confirm the compact helper-token assertion passes and the LAN probe close regression still compiles/runs under the workflow's GNU89/ASAN settings.
2. Reconcile all in-progress/queued Actions on the WAN source and checker correction SHAs, including WAN teardown, WAN DHCP, WAN route, Firewall, USB modem, HTTPD, Process lifecycle and XY-C1.
3. Diagnose Process inventory/lifecycle #52589773150 on SHA `44abbd0...`: the C test step `Compile and run RC boot service status aggregation regression` failed after preceding process scanner/fault-injection checks passed. Read the exact job log and repair the underlying regression or test defect.
4. Inspect XY-C1 cross-build failure #52589772890 on `44abbd0...` from the first compiler error; inspect a successor exact-SHA DBDC result if one is created. Continue the next P1 source defect once these gates are reconciled.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
