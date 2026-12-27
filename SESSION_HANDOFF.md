# Cross-session execution mandate

Recover once, then execute. An audit is a means, not the default endpoint. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance main with a non-forced compare-and-swap using the expected parent SHA. Do not create development branches or PRs, and never alter the immutable backup. Before context exhaustion, finish a safe slice and leave this record accurate.

## Current repository state

- Repository: Arlene206/padavan-4.4-2.
- Parent main SHA: eaa9fdf3c76a5f9c9ab8a8067f2119cb8c8f4276.
- Immutable backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- PR #1 remains closed/unmerged.
- No full local checkout is available. Do not claim local build/ASan, MIPS/uClibc, TRX, firmware artifact or hardware validation.

## Active task

The previous Process inventory integration checker defect is resolved and exact-head CI is green:

- Exact run #52136120486 on 6f98381226c7032a3053fc65ae8a168f95c2afc0 failed only at step 130 because the broad integration checker expected the old logger_lifecycle_lock_finish() in stop_syslogd() / stop_klogd(). Production already uses logger_lifecycle_stop_lock_finish() and the dedicated Logger test covered its errno capture/normalization contract.
- The checker-only correction landed in eaa9fdf3c76a5f9c9ab8a8067f2119cb8c8f4276. Exact Process inventory run #52136705140 on eaa is PASS. All 12 push workflows returned for eaa completed SUCCESS; there are no failed or pending runs.
- Exact PID 1 notification #52136381304 and AI handoff docs #52136381220 passed on 38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb.
- Exact Logger #52134666163 passed on 0e7d03bc0afa14eabf61b68f34bd5c69781c0f1c; exact Crond #52135355028 passed on d20f33020451f6d255e9b90d9b6d2f92f8ed086c.
- Earlier obsolete checker expectations for Crond, SSH, telnetd and logger stop-specific finishers were corrected in d20, 6f983, 38bf and eaa respectively. No production C change was needed for eaa. Do not repeat those repairs or count another SHA's pass as current-main proof.

## Next source task

Continue the P1 wireless/network startup review at trunk/user/rc/src/net_wifi.c, focusing specifically on the DBDC restart transaction in restart_wifi_wl() and restart_wifi_rt(). Compare the actual operations and rollback ordering against wireless_restart_policy.h and the existing tests/wireless_restart_policy.c. Look for a concrete caller/policy mismatch affecting restoration, authenticator state, guest isolation, AP-client WAN or marker publication. Implement a source fix plus targeted regression only when the mismatch is demonstrated; otherwise move to the next independent roadmap task without rewriting already covered tests.

### Previously reviewed; do not repeat without new evidence

- PID 1 session identity, SIGCHLD reaping, synchronous recovery-shell wait and shutdown signal-mask recovery.
- start_services_once() service status aggregation, 802.1X rollback fatal gate, LAN-bound and firewall-protected listener gates.
- RC stop aggregation, RECORD_SERVICE_STOP, RStats/LLTD stop wrappers, HTTPD and storage/Samba/daemon stop errno paths.
- common_ex.c process-stop and pidfile-stop error preservation.
- Wireless guest/WISP policy helpers and 802.1X start rollback policy. The DBDC restart implementation itself remains the next focused comparison.

## Recent production milestones

- 72b37795680d438c34eb1693f4e3d89ff60a54bb: infosvr stop errno normalized.
- 39da8551762facc026f8d2f8119c73b715595afa: networkmap stop errno normalized.
- 9ed39602b2c1d699b7d28d0120e501ef519f7421: syslogd/klogd stop errno normalized.
- 100e9cb1bd913348ea9040ce9bab6e0d912d1898: crond stop errno normalized.
- 8536ab10583fb8533e174a17742288022f2c0f4e: public SSH stop errno normalized.
- 91c034391e91fb1821d6610ccebc4249d9c70876: public telnetd stop errno normalized.
- d20f33020451f6d255e9b90d9b6d2f92f8ed086c: Crond checker corrected.
- ef0302af9ccb179d702a08b0ac94be4cb44d44a3: PID 1 SSH checker corrected.
- 44178d60a90f15cda21acff5467558701a97799f: mandatory handoff checkpoint restored.
- 6f98381226c7032a3053fc65ae8a168f95c2afc0: SSH stop checker corrected for Process inventory.
- 38bf9960aa09ee6367a3f4dcc10ab2a52bd82beb: PID 1 telnetd stop checker corrected.
- eaa9fdf3c76a5f9c9ab8a8067f2119cb8c8f4276: Process inventory logger stop checker corrected; exact-head 12/12 Actions PASS.
- Older storage and Samba errno fixes remain in main; details are in newest-first dev_log.md.

## Exact first action for the next GPT

1. Fetch live main, then inspect complete restart_wifi_wl() and restart_wifi_rt() bodies from net_wifi.c, along with their direct helpers in the same file.
2. Compare stop/restart/restore/guest-isolation/APCLI-WAN transition ordering with the policy functions and existing wireless restart regression cases. Identify any untested concrete mismatch before editing.
3. If a defect is found, modify source and targeted regression together, test, make one atomic commit, and inspect exact-SHA Actions. Root dev_log.md currently has 119 date records after this checkpoint; consult the protocol and rotate before adding a 120th record.
4. Poll exact-head Actions for each new commit. Pending is not PASS. Continue independent work while queued.
5. Keep the backup untouched and preserve firmware/hardware verification boundaries.

## Verification boundary

- Production firmware L3 is NOT VERIFIED; physical router L4 is NOT VERIFIED.
- No full local checkout or local test execution is claimed. Only completed exact-SHA GitHub Actions are counted.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending and record the current task, resulting commit SHA, tests, exact-SHA CI states and the exact first action for the next GPT. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.
