# Cross-session execution mandate

Continue development on `main`, using one atomic main commit per logical source/test/checker slice. Recover once, then execute. Before context exhaustion, finish the current safe slice and leave an accurate handoff checkpoint. The frozen backup branch is archival and immutable.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Parent of this checkpoint: `fcf1d29a7b6bdb6f3891a9d408ad45d96998c26e` (`fix(process): revalidate negative proc identity results`). Always fetch live `main`; never assume this parent is still HEAD.
- Main is the only development branch. Build one complete Git tree/commit and advance with `force:false` plus the fetched SHA as `expected_sha`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep it immutable.
- PR #1 is closed; its CA trust-store change is present in main at `74b66ff960457379518d13c723c44a3515e6a228`.

## Active task

- Process inventory P1 race implementation: negative identity outcomes (`cmdline_length == 0`, `argv0_length == 0`, or `!matched`) now re-read cmdline byte-for-byte and then revalidate `/proc/PID/stat` generation before returning ABSENT. A changed command line or changed start-time/comm generation returns UNKNOWN/EAGAIN. Added deterministic empty-cmdline, empty-argv0, normal non-match, truncated-comm PID-reuse and cmdline-change regressions; exact-head GNU89/ASAN/UBSAN Actions are still required.

- USB storage hotplug #52586559863 on exact SHA `ca48bb78e62b057a740d769077749d35f6e95838` completed FAIL at the final checker. The local declaration token was corrected, but the checker still expected an inline `cleanup_errno = errno ? errno : EIO` assignment; production routes cleanup status through `rc_storage_time_restore_operation_status()` and first-error precedence through `rc_storage_time_restore_first_error()`. This commit aligns the checker with the current helper-backed implementation; exact-head rerun required.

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
- A P1 process inventory race remains to be fixed: negative identity results (`cmdline_length == 0`, `argv0_length == 0`, or `!matched`) can return ABSENT without confirming that `/proc/PID/stat` still names the same process generation. PID reuse between the first stat read and cmdline read can therefore hide a newly started target. Add final stat identity confirmation, and cmdline stability confirmation for ambiguous truncated comm, with deterministic fake-proc regressions.
- PPP options file stability #52577394107 completed SUCCESS on `a456c3c19ebc91ca01d5fc685893eb750f476dfc`; USB modem WDM/NDIS identity #52578603471 completed SUCCESS on `1aa9ef0fc880c9d9fbd61f950422052cc7f507e8`. XY-C1 #52578603630 remained in progress on `1aa9ef...` at last inspection; successor XY-C1 run #52579716220 is queued on `0906ce43be48faea84d1b8e3e6c2f80233413ea2`. The earlier USB/XY contract failures on `e239d26...` and `3c53717...` were stale raw-unlink assertions fixed by the checker update.

- The timezone workflow's push path filter included `storage_time_file_policy.h` and `tests/storage_time_file_policy.c`, but its pull-request filter omitted both. The current checker/workflow slice closes this PR-only test-trigger gap.

- DNSMasq lifecycle #52580664329 on `cd94b828...` passed the staged-file C regression under ASAN/UBSAN and the XUPnP config-pair checker, then failed at the stale inline static-host publisher assertion. This was the next checker updated in the current commit; exact-head rerun is required.

## Verification boundary

- Exact SHA `fcf1d29a7b6bdb6f3891a9d408ad45d96998c26e`: Process lifecycle inventory #52587430202 completed SUCCESS, including its GNU89/ASAN/UBSAN scanner job. Full Process lifecycle fail-closed #52587430553 was IN_PROGRESS in the service-lifecycle all-target preflight compile at the last poll; it must be checked through completion.
- Exact SHA `ca48bb78e62b057a740d769077749d35f6e95838`: USB storage hotplug #52586559863 completed FAIL at `scripts/check_storage_safe_remove.py` after preceding tests passed. The failure was a stale expectation for inline cleanup errno rather than the current cleanup-status and first-error helpers. This checker update requires a fresh exact-head run.
- Same SHA `fcf1d29...`: Wireless DBDC #52587429954 was still cross-building both boards at last poll; XY-C1 also had a separate queued validation run.

- Exact SHA `650511bc9e8cd14c9a17fe40a962457d60d24b1a`: Process inventory/lifecycle fail-closed #52585992723 completed SUCCESS, including the inventory scanner GNU89/ASAN/UBSAN/fault-injection steps and the full process-lifecycle regression job.
- Exact SHA `ca48bb78e62b057a740d769077749d35f6e95838`: USB storage hotplug #52586559863 was IN_PROGRESS at last poll in the BusyBox/Optware ash regression step; the earlier #52584780636 failure on `ceb3f558...` was a stale checker declaration token, now corrected but still awaiting this exact-head confirmation.
- Process inventory negative-result fix `fcf1d29a7b6bdb6f3891a9d408ad45d96998c26e`: its standalone inventory scanner workflow #52587430202 completed SUCCESS (GNU89/ASAN/UBSAN and inventory checks). The full Process lifecycle regression #52587430553 was still IN_PROGRESS at last poll in the service-lifecycle preflight compile. The exact-head suite must finish before counting the production fix as fully validated.

- Exact SHA `650511bc9e8cd14c9a17fe40a962457d60d24b1a`: Process inventory/lifecycle fail-closed #52585992723 completed SUCCESS. The process scanner GNU89/ASAN/UBSAN, procfs fault-injection, service-lifecycle and remaining workflow regression steps all completed without failed steps.
- USB storage hotplug #52584780636 on `ceb3f5584b0ca68e3a7ad46b461e317989289532` failed only at the final `check_storage_safe_remove.py` source assertion because the checker expected `intsaved_errno,cleanup_errno;` instead of the current `intsaved_errno,cleanup_errno,closestatus;`. All earlier C and integration steps completed successfully. The present checker update must be rerun on its own exact SHA.
- PID1 emergency shutdown #52584780632, DNSMasq #52584780675, HTTPD #52584780638, AI handoff #52584780593, AP/router checked-consumer #52584780702 and PID1 notification #52584780640 passed on exact SHA `ceb3f558...`.

- On exact workflow SHA `22eb819298009718e4d689ac3b43ccae4bee6aad`, DNSMasq #52582817635, HTTPD security #52582817666, AI handoff docs #52582817695 and workflow file-size guard #52582817705 all completed SUCCESS. The same exact-SHA push set also passed MiniUPnP select/SSDP/NFQUEUE/UDP regressions, the 802.1x event-loop/RADIUS regression and MiniUPnP parser/text-input checks.
- Production SHA `01dc717ced77ef65b647f67593d04caaac979add` has XY-C1 #52581674841 SUCCESS including Build, TRX and artifact upload. Wireless DBDC #52581674856 has both JCG-836PRO and JCG-Q10Pro jobs SUCCESS, each including Build, TRX and artifact upload.

- The previous system-time cleanup commit had a file-path mapping error in its Git tree: its `rc.c` production fix is intact, but the policy header, C test, checker, workflow, handoff and dev log were displaced one path each. This recovery commit restores each file to its correct path and corrects the checker newline literal. No test result is inferred from the displaced tree.

- Prune commit `035a64291377dd7db19af981971991903ea2ac55` had its VPN checker fail with a literal-newline delimiter `ValueError`; commit `0273ff06753904f886ee64b545ebb17752dd1211` corrected all three newline slicers. Exact-head VPN lifecycle #52573987518 then completed SUCCESS (including all C policy and Python integration checks).
- Parent `b10b58f32f761c044009cbd23b8b2a7bfdebf009`: 15 Actions passed; XY-C1 #52573066202 and DBDC #52573066117 were still building; NVRAM #52573066156 and Process fail-closed #52573066165 were cancelled after child commits superseded the run. This firmware result predates AP bridge and later VPN source updates, so it is not a current same-SHA firmware PASS.
- On `c6b0497d7b35d8d91851a4a8d47cdf0b33b1338b`, VPN lifecycle #52572337153 and Process inventory #52572337149 passed. The AP bridge follow-up exact run #52573386311 was still running at last poll; subsequent child commits queued fresh workflows.
- No local checkout or cross-toolchain is available. Do not claim local GNU89/ASAN, firmware Build/TRX/artifact, physical-router L3 or hardware L4 results until exact-SHA jobs/artifacts prove them. Earlier WDS L3 evidence applies only to `722edf694c34b7af28f232c0923a3ffe37c58e18`.

## Exact first action for the next GPT

1. Inspect USB storage hotplug Action on this checker-alignment commit's exact SHA. Verify the helper-backed system-time cleanup status contract and inspect any remaining failure.
2. Poll Process lifecycle fail-closed #52587430553 on source SHA `fcf1d29a7b6bdb6f3891a9d408ad45d96998c26e`; its service-lifecycle all-target preflight compile was still running. The separate Process lifecycle inventory run #52587430202 on the same SHA completed SUCCESS.
3. Inspect same-SHA firmware Build/TRX/artifact Actions as required: XY-C1 #525874301? (find exact run IDs under the commit's push runs) and Wireless DBDC #52587429954 were still building at last poll; do not infer PASS while in progress.
4. Continue with exact-head logs and independent work while checks run. Preserve the frozen backup and use a non-forced expected-SHA update for every commit.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. At each session end inspect the live repository state, exact-head Actions, blockers, and first actionable next step. A documentation edit is conditional on a material state change.

## Required execution rules

- Every logical fix is one atomic main commit assembled from a complete Git tree and advanced with a non-forced expected-SHA update.
- Modify source, add a meaningful regression, test, commit atomically, and inspect Actions attached to that exact SHA. PENDING does not block independent work.
- Never force-push, create a development branch/PR, or write the frozen backup branch.
- Do not claim tests, commits, builds, firmware artifacts, or hardware checks that were not actually completed.
