# SESSION HANDOFF — Padavan 4.4 maintenance
Updated: 2026-12-24

## Latest checkpoint — 2026-12-24 — exact argv0 identity and CI contract repair

- Current `main` at checkpoint: `9ddaf2bfdb7e130b8182181e9057ba2eb1eb8e57`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- This session's atomic main commits:
  - `7dff919773a920f4be01d314f14f47fcf96cc01f` — align the process lifecycle static checker with the shared helper's exact NUL-delimited argv[0] hex parser.
  - `6104a5abd73c9a413b9b72ec7103d105af8c0b16` — align the Optware mountpoint checker with the source's quoted `${disk_path}` awk argument; the production exact-field mount check was already correct.
  - `324b65ff2b871b955d9085f72a9ff3e496ebf78a` — reject an empty first argv[0] as UNKNOWN (rather than a confirmed non-match) and add a regression proving process state/stop fail closed without signalling.
  - `9ddaf2bfdb7e130b8182181e9057ba2eb1eb8e57` — correct the firmware-update printer snapshot workflow checker to search for actual newline characters in the C source signature. The earlier checker double-escaped `\\n`, raised Python `IndexError`, and stopped the umbrella suite after its production C regression had passed.
- Exact-SHA verification:
  - On `324b65ff2b871b955d9085f72a9ff3e496ebf78a`, Process lifecycle inventory, DDNSTO lifecycle, FRP startup lifecycle, DNS Forwarder launch, iperf3 lifecycle all completed SUCCESS. The umbrella's shared shell process lifecycle regression, Optware lifecycle lock/startup/teardown, Adbyby stop postcondition, and Adbyby detached startup/readiness steps completed SUCCESS.
  - The same SHA's Process inventory umbrella failed only in the subsequent firmware-update static checker: its C snapshot/rollback regression printed PASS, then the Python source contract crashed at the printer-snapshot delimiter lookup. This was corrected in `9ddaf2b`; the exact-head umbrella run `51648346831` is IN_PROGRESS at this checkpoint, not yet a PASS.
  - On `9ddaf2bfdb7e130b8182181e9057ba2eb1eb8e57`: HTTPD Authentication/Security `51648346840` PASS; workflow-size guard `51648346786` PASS; Process inventory/lifecycle umbrella `51648346831` IN_PROGRESS; AI handoff contract `51648346758` FAIL because this file lacked the required literal cross-session rule `one atomic main commit`. This checkpoint now adds the missing contract text; re-run/inspect the documentation workflow on the resulting commit.
  - XY-C1 firmware run `51647740632` is still IN_PROGRESS on source SHA `324b65f` (Build was in progress, TRX/artifact steps pending at last poll). Do not claim L3 until one exact production SHA completes Build, TRX verification and artifact validation. No physical-router L4 validation.
- Local full firmware build, router execution and hardware tests were not performed or claimed. GitHub Actions results above are the only execution evidence for this hosted-only session.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Current repository state

- Main checkpoint parent: `9ddaf2bfdb7e130b8182181e9057ba2eb1eb8e57`; re-read live `main` before any further write because the rotator may advance it.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Shared process lifecycle now parses the first NUL-delimited argv[0] as exact bytes and rejects empty argv[0] as UNKNOWN. Optware K95 scripts require exact mounted-volume field matches and use serialized lifecycle/readiness checks.
- The `9ddaf2b` workflow change only corrects a static-checker's newline delimiter; it does not change production firmware inputs.

## Active task

Close the exact-head Process inventory/lifecycle umbrella run `51648346831` for `9ddaf2b`. Its predecessor `324b65f` had already passed the shared shell lifecycle, Optware and Adbyby steps before the unrelated firmware-update source checker crashed; inspect any new failure by first failing log line. Independently continue source-backed lifecycle review outside the already completed Adbyby/Optware slices; do not manufacture a change if no concrete defect is demonstrated.

## Verification boundary

A host-side C/shell regression or source checker is not a firmware build. Mark L3 only after Build, TRX verification and artifact upload all pass for the same exact production-input SHA. Mark L4 only after supported physical router hardware is actually exercised. Do not infer either from a parent SHA or a workflow-only descendant.

## Exact first action for the next GPT

1. Fetch live `main` and the frozen backup ref; preserve all intervening rotator commits.
2. Poll exact-head Actions for that live SHA, especially Process inventory/lifecycle and AI handoff documentation. Read the failing job log and fix its first causal defect; PENDING does not block independent work.
3. Re-check XY-C1 run `51647740632` on `324b65f`; report Build/TRX/artifact separately and do not claim current-SHA L3 unless the production inputs match exactly.
4. Continue one independent, source-backed defect with regression coverage; don't repeat closed tests or re-audit completed work.

## Commit and verification discipline

For each logical task, create all changed blobs, one complete Git tree, and one commit with the exact parent. Re-read `main`, then update only with `force=false` and `expected_sha`. Never force-push, never create per-file partial commits, and never report an unverified result.

# Cross-session execution mandate

Across GPT conversations, continue as the same autonomous developer. Each logical source/test task is **one atomic main commit**. Before context exhaustion, finish a safe slice, run its available regression checks, inspect the exact-SHA Actions status, and leave the next concrete task and evidence here. Do not ask the user what to do next.

---


Updated: 2026-12-24

## Latest checkpoint — bounded post-launch process-inventory retries

- Main code head before this handoff update: `fcd07be4d603aa08f77453077a2e6cb7b0e18832`. Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- This session's production slices:
  - `e51e7be8eb46e0dbc3ef630901c0fce43a1b8c2c`: networkmap startup now retries only transient `PROCESS_PRESENCE_UNKNOWN/EAGAIN` inside the existing bounded probe window; permanent UNKNOWN and invalid states remain fail-closed. Added decision-policy regressions and source checker coverage.
  - `93ee0f35683960e463c310db9d0a7515335c5aff`: infosvr and Crond received the same bounded transient-inventory retry decision, with policy regression coverage. Follow-up checker/source adjustments from the active rotator remain preserved on main.
  - `a78ff5ff895d028b7bfe781dc22d2a4dc5106e4f` plus compile follow-up `ae179af0684f0bccf52250c06e3575e31455f40b`: syslogd, klogd, telnetd, post-launch SSH and SkipDBv2 now retry UNKNOWN/EAGAIN inside existing bounded probes. The follow-up declares the SSH errno local used by its failure path.
  - `da045318157ab483c9218bf2d807972e7b40d176`: DNSMasq, Inadyn and MiniUPnP post-launch probes use the shared `process_presence_start_retryable_unknown()` helper; permanent errors still fail or roll back. Static source contracts were extended.
  - `71f23b9272fb21ae74103f3bc62b2ce4905080a2`: MiniUPnP preserves the final UNKNOWN scan errno after exhausting retries instead of converting it to ESRCH.
  - `6d0575aba0589694107868aab9c2736232cfe3fc`: removed Crond's now-unused local `status` (the retry decision superseded its last use) and added a checker guard so GNU89 `-Werror` builds do not regress.
- Policy rule is narrow: only UNKNOWN with errno EAGAIN is retryable; ABSENT continues through the pre-existing bounded wait; EACCES/EIO/zero-errno/invalid enum remain fail-closed. SSH's pre-launch inventory gate is unchanged. No unbounded wait or process-identity bypass was added.
- Exact-head Actions for this checkpoint SHA:
  - SSH detached daemon startup rollback regression: QUEUED — run 51630891095 (https://github.com/Arlene206/padavan-4.4-2/actions/runs/51630891095)
- At the last job poll for the preceding source SHA `71f23b9`, DNSMasq `51630555034`, Inadyn `51630555204`, and MiniUPnP daemon `51630555197` were IN_PROGRESS; Process inventory `51630555138` and process inventory audit `51630555090` were QUEUED; XY-C1 `51630555164` was IN_PROGRESS. These are older SHAs, not validation of the latest checkpoint.
- Local firmware build, router execution, and hardware L4 validation were not performed or claimed. GitHub Actions remains the validation authority for this hosted-only session.
- First next action: fetch live main and poll exact-head Actions for the current SHA, especially Process inventory / lifecycle, Crond, logger, telnetd, SSH, DNSMasq, Inadyn, MiniUPnP, infosvr, SkipDBv2, networkmap and XY-C1. Diagnose any FAIL from the first causal log line. PENDING must not block independent work. Then continue a distinct source-backed startup/lifecycle defect outside the callers fixed above; do not repeat closed Adbyby, wireless or DHCPv6 work.

---

## Latest checkpoint — startup identity retry coverage and storage readiness

Updated: 2026-12-24

- Main at handoff preparation: `238b5ca8edd09bf270e6f1ef8f820ef91eaa67be`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Backup was read only.
- This session extended the bounded `PROCESS_PRESENCE_UNKNOWN/EAGAIN` retry rule to further post-launch probes. Only EAGAIN is retryable; permanent UNKNOWN, permission errors, zero errno and invalid states remain fail-closed. No pre-launch identity gate was weakened.
- Production slices preserved on main:
  - `5621de062d46380dda3bfc6a98729669eb3ffd14` — PPTP server readiness retries transient process-inventory EAGAIN in the existing bounded probe.
  - `0d9a021ec51c9d0e81836c6fe5646be99c11134e` — Samba stability sampling retries transient EAGAIN without treating UNKNOWN as ABSENT.
  - `500b566e11424009a0d4642b1e2513cbd80d1c21` — PPPD client startup uses bounded EAGAIN-only identity retries.
  - `19056ecfd959359741754eb3e743eab6d7e79f58` — xl2tpd startup uses bounded EAGAIN-only identity retries.
  - `0477445234823d4213d03cf0329036d905371d33` — udhcpc post-launch child identity checks retry transient EAGAIN; the process lifecycle push/PR filter mismatch was corrected in `e90c94571e7da7db4c146bee6dfd1c6912751d9e`.
  - `064580c01e0f3ac961ade48785d27f1e0d628741` — restored Crond's required `status` local used by timezone preflight; checker now asserts it.
  - Samba delay-test follow-up commits were adjusted after observing the bounded loop's sleep behavior. The exhaustion case should account for one 100ms sleep per configured attempt; verify the latest test commit and exact workflow before marking it closed.
  - Transmission/Aria2 storage startup wrappers were given stable, bounded process-presence confirmation after successful launch, reusing the shared daemon wait policy. The adapter maps exhausted timeout to ABSENT and preserves non-timeout inventory failures as UNKNOWN. Their focused checkers require this call path.
- Earlier compile/check corrections remain important:
  - Crond's `status` local was mistakenly removed in `6d0575aba0589694107868aab9c2736232cfe3fc`; XY-C1 caught the real use in `crond_prepare_timezone_unlocked()`. The correction is `064580c01e0f3ac961ade48785d27f1e0d628741`.
  - SSH's checker-only string-matcher failure was fixed by rotator commit `fcd07be4d603aa08f77453077a2e6cb7b0e18832`; exact workflow later passed.
  - Samba test sleep accounting and DHCP workflow path symmetry had follow-up corrections. Do not treat earlier failed SHAs as validation of their corrections.
- Exact Actions snapshots gathered during this session:
- `5621de062d46380dda3bfc6a98729669eb3ffd14`:
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51631665536
  - VPN server lifecycle stability regression: COMPLETED (success) — run 51631665899
  - Process lifecycle inventory - 5621de062d46380dda3bfc6a98729669eb3ffd14: COMPLETED (success) — run 51631665592
  - Process inventory and lifecycle fail-closed regression: COMPLETED (cancelled) — run 51631665556
- `0d9a021ec51c9d0e81836c6fe5646be99c11134e`:
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51632072805
  - Samba share configuration stability regression: COMPLETED (failure) — run 51632072881
  - Process lifecycle inventory - 0d9a021ec51c9d0e81836c6fe5646be99c11134e: COMPLETED (success) — run 51632072863
- `500b566e11424009a0d4642b1e2513cbd80d1c21`:
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51632573766
  - VPN server lifecycle stability regression: COMPLETED (success) — run 51632573785
  - Process lifecycle inventory - 500b566e11424009a0d4642b1e2513cbd80d1c21: COMPLETED (cancelled) — run 51632573669
- `19056ecfd959359741754eb3e743eab6d7e79f58`:
  - Process lifecycle inventory - 19056ecfd959359741754eb3e743eab6d7e79f58: COMPLETED (success) — run 51632805332
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51632805265
  - VPN server lifecycle stability regression: COMPLETED (success) — run 51632805223
- `0477445234823d4213d03cf0329036d905371d33`:
  - Process lifecycle inventory - 0477445234823d4213d03cf0329036d905371d33: COMPLETED (cancelled) — run 51633282450
  - Process inventory and lifecycle fail-closed regression: COMPLETED (cancelled) — run 51633282427
  - XY-C1 Firmware Validation: COMPLETED (failure) — run 51633282463
- `064580c01e0f3ac961ade48785d27f1e0d628741`:
  - Telnetd lifecycle serialization regression: COMPLETED (success) — run 51633458359
  - SSH detached daemon startup rollback regression: COMPLETED (success) — run 51633458274
  - SkipDBv2 Regression: COMPLETED (success) — run 51633457871
  - DNSMasq lifecycle stability regression: COMPLETED (success) — run 51633458154
  - Crond daemon lifecycle stability regression: COMPLETED (success) — run 51633458340
  - infosvr packet and signal lifecycle stability regression: COMPLETED (success) — run 51633458238
  - Logger daemon lifecycle serialization regression: COMPLETED (success) — run 51633458170
  - XY-C1 Firmware Validation: IN_PROGRESS — run 51633457863
  - Process lifecycle inventory - 064580c01e0f3ac961ade48785d27f1e0d628741: COMPLETED (cancelled) — run 51633457936
  - networkmap signal lifecycle stability regression: COMPLETED (success) — run 51633458072
  - VPN server lifecycle stability regression: COMPLETED (success) — run 51633458281
  - Process inventory and lifecycle fail-closed regression: COMPLETED (cancelled) — run 51633458376
- `3c24df83dd09ecf3934b8f04ce3ea6814bf1c110`:
  - Process lifecycle inventory - 3c24df83dd09ecf3934b8f04ce3ea6814bf1c110: COMPLETED (success) — run 51635010002
  - Samba share configuration stability regression: COMPLETED (failure) — run 51635010047
  - XY-C1 Firmware Validation: IN_PROGRESS — run 51635009970
- No local full firmware build, router execution, or hardware L4 test was performed. Only GitHub Actions and source-level checks may be claimed.
- First next task: refresh main and the frozen backup, then poll exact-head/commit SHA Actions for the latest Samba test and Transmission/Aria2 changes. Fetch the failing job's actual job ID from the run before reading steps/logs; do not guess job IDs. Fix any FAIL causally, and treat PENDING as non-blocking. Then continue on other source-backed readiness gaps outside the callers listed above.

---

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and exact-head Actions before ending. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit. Do not create a no-op commit.

## Latest checkpoint — Adbyby full procfs inventory and memory-helper cleanup

- Active slice: Adbyby process lifecycle. Main daemon discovery treats `pidof` as a non-authoritative hint; pidof status 0 and 1 both require two complete procfs inventories. `adbyby_procfs_process_snapshot()` stages `adbyby_scan_records`; `adbyby_validate_process_candidates()` alone publishes fully revalidated PID/start_time pairs. Exact executable inode, task stat and per-signal generation checks remain mandatory.
- New source follow-up `452ea79cb37e4dac00cb9543935ca0d5617abe51` hardened optional memory-helper discovery too: `adbyby_mem_process_snapshot_once()` validates the stat record for every numeric task, including non-candidates; an empty first scan requires a second complete scan before treating the helper as ABSENT. Tests reject malformed non-helper metadata and an empty procfs root.
- Parent Adbyby run `51622605105` on `c816617` executed every shell regression successfully, including pidof omission, full scan generation revalidation, malformed/incomplete inventory, decoy identity, PID reuse, stop and cleanup. It failed only in `scripts/check_adbyby_hosts_config.py`: the checker retained the obsolete expectation that `adbyby_candidate_records` lived in `adbyby_process_snapshot()`. THIS COMMIT now checks that the procfs scanner assembles `adbyby_scan_records` and passes that complete list to the validation/publish helper, without relaxing the generation checks.
- Exact parent-SHA Process inventory `51622605094`, HTTPD `51622605189`, AI handoff `51622605130`, seven MiniUPnP suites and 802.1x `51622605109` passed. Process umbrella `51622605055` was pending at last poll. Recheck Adbyby, Process umbrella/inventory, AI handoff and XY-C1 for THIS COMMIT's exact SHA.
- Historical XY-C1 `51619818876` passed Build/TRX/artifact for production SHA `53b46c9`, artifact `17783360487` (13,012,488 bytes; uploaded digest `a28635357e1111169cefebf9436eb4def54270c411ee2082e4e3d31136a02e47`). It does not verify the later main-daemon or memory-helper changes. No local full checkout or physical-router L4 validation is claimed.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only.
- First next action: fetch live main and inspect exact-head Adbyby, Process umbrella/inventory, AI handoff and XY-C1 Actions for THIS COMMIT. Fix any causal failure from the first failing log line. Then resume a distinct caller-backed P1 service-lifecycle or RC/PID 1 startup-result defect; do not repeat the closed Adbyby, wireless, or DHCPv6 PID-file work.

## Previous checkpoint — wireless manual radio OFF fail-safe

- Active slice: Adbyby process lifecycle. `pidof` is treated only as a hint; both successful and status-1 results require two complete procfs scans. Candidate identity uses strict procfs stat parsing, exact executable identity and start-time checks; incomplete metadata returns UNKNOWN and blocks signal/cleanup.
- Production source history: `223759b6e28816bf3e84fef0e1d9e6381975135c` introduced the pidof-miss scan; `53b46c9cdd660871fc07d111b93de09bc9ca729a` corrected procfs-root expansion; `b54eb44f7ecb79438a8fd7d370bcf59cc53b039e` extended complete scans to both pidof outcomes; `3156ff7` fixed the successful-pidof newline; `0483f18b96e235521855e32810e66afcfc65d276` made stat filtering consume a captured record so the PID/start-time race is handled by the identity reader itself.
- Exact-head Adbyby regression `51622291529` on `0483f18` passed the pidof-miss / successful-but-incomplete-pidof cases, incomplete inventory, full-scan PID-generation validation, same-name decoy rejection, malformed metadata, and PID-replacement-during-identity checks. It then failed because the test manually set fake pidof state to ABSENT while leaving the prior synthetic PID 123 in procfs. THIS COMMIT clears the old PIDs before ABSENT, then recreates PID 123 for each later RUNNING case; this is a fixture-only correction, not a production bypass.
- No local full checkout is available; no local test result is claimed. Exact-head push Actions for THIS COMMIT are the validation authority.
- Prior XY-C1 run `51619818876` passed Build, TRX verification and artifact upload for source SHA `53b46c9`, artifact `17783360487` (13,012,488 bytes; uploaded ZIP digest `a28635357e1111169cefebf9436eb4def54270c411ee2082e4e3d31136a02e47`). This does not validate the newer source SHA `0483f18` or THIS COMMIT; an exact-head build is required.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`, unchanged/read-only. No physical-router L4 claim.
- First action next session: fetch live main and inspect Adbyby, Process lifecycle umbrella, Process inventory, HTTPD, AI handoff and XY-C1 Actions for THIS COMMIT's exact SHA. Diagnose any failure from its first causal log line; PENDING must not block independent work. Then continue the next distinct P1 service-lifecycle/rollback caller in the roadmap.

## Previous checkpoint — wireless manual radio OFF fail-safe

- `3a8b9456c2c2b8b6656c29cc0697b71b20c141e5` fixed the manual-radio control gap: an unreadable checked `radio_x` flag no longer blocks explicit OFF or toggle-from-ON, while ON remains fail-closed and normal readable enable/disable gating is preserved.
- Exact Wireless radio state `51617546363`, Process inventory `51617546284`, Process lifecycle `51617546336`, HTTPD `51617546282`, NVRAM audit `51617546304`, XY-C1 `51617546235` and DBDC `51617546326` subsequently completed successfully on the relevant exact SHA. These results do not validate the current Adbyby source.

## Previous checkpoint — synchronous _eval() child cancellation after repeated wait interruption

- Source/test/checker checkpoint: `019e87075f685c05f6b420f10b555e5d2166590c`. The bounded-cleanup behavior was added at `46ebc82ee0f9c4d75d8209b58b67bace2fda2b4b`; `019e870` corrects the policy comment to match the bounded fallback.
- Frozen backup remains `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- Defect: `shutils_sync_waitpid_with_retry()` deliberately bounds interrupted `waitpid()` retries. When that budget was exhausted, synchronous `_eval()` returned `EINTR` while its command child could continue executing; a caller could proceed as if that command had stopped.
- Fix: before restoring SIGCHLD, the `_eval()` EINTR path queries the child's process group. It sends SIGKILL to the group only when `getpgid(child_pid) == child_pid`; otherwise it targets only the exact child. It then tries to reap that exact child. Successful cleanup accepts `ECHILD` as already collected and preserves the prior errno.
- Follow-up: the cleanup wait itself now uses the shared bounded `PROCESS_IO_MAX_INTERRUPTS` retry budget. If another signal storm exhausts that budget after SIGKILL was sent, it returns `EINTR` rather than keeping PID 1 in an unbounded cleanup loop; `_eval()` restores SIGCHLD so the central reaper can finish collecting the child. This fallback is an error, not a claimed synchronous reap.
- Regression: injected tests cover private-group versus exact-child targeting, group lookup failure, ESRCH/ECHILD, kill failure, bounded EINTR during exact-child reaping, and invalid arguments. Two real fork tests exercise the actual getpgid/kill/waitpid callbacks with SIGCHLD blocked: one isolated session leader and one non-leader child.
- Focused workflow compiles both shared _eval regressions as GNU89 with `-Wall -Wextra -Werror`, ASan and UBSan, then runs the production source contract checker.
- Atomic commit chain:
  1. `5a3fae8f78464b4af18e28c74b64c6e18cd63b84` — production cancellation helper and _eval integration, callback-policy cases, workflow filters, static wiring checks.
  2. `02b5d68c019977bb2dd70d98ba6803f9f3f5101a` — scope the source-order checker to the EINTR cleanup branch, rather than the earlier fork-error mask restore.
  3. `5f351eaedbe18196ec38344efb575d537fefbe8a` — add real-process cancellation tests.
  4. `f9b9d7dd849b3ae46516703b95300879256be48c` — correct the test's escaped NUL readiness-byte initializer after strict GNU89 compilation caught an embedded NUL byte.
  5. `46ebc82ee0f9c4d75d8209b58b67bace2fda2b4b` — bound cleanup wait EINTR retries and add the exhaustion regression.
  6. `019e87075f685c05f6b420f10b555e5d2166590c` — clarify the fallback ownership contract in the policy comment.
- Verification corrections: the first `5a3fae8` focused run failed only at the source checker because its ordering assertion matched an earlier fork-error restore; the corrected checker passed on `02b5d68`. Run `51602831169` caught an embedded-NUL test initializer at strict compilation; it was corrected in `f9b9d7d`.
- On exact SHA `019e87075f685c05f6b420f10b555e5d2166590c`: Shared _eval regression `51604964191`, AP/router checked-consumer `51604964213`, process lifecycle inventory `51604964117`, process inventory/fail-closed `51604964190`, HTTPD security `51604964217`, and NVRAM transaction-boundary audit `51604964214` all **PASS**. The Shared _eval job's C compile/run and source-checker steps all passed.
- XY-C1 Firmware Validation `51604964199` is **PENDING** on the same SHA; its active step is `Build XY-C1`. Do not claim a firmware artifact until that run completes and the artifact is confirmed.
- No physical-router execution or hardware L4 test is claimed.

## Current repository state

- Checkpoint parent SHA: `0294eaafd9d8b39c9160771cac662800068200eb`.
- Frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Main includes executable-bound process checks, bounded transient inventory retry, the USB printer lifecycle transaction lock, and lock-protected printer group snapshot/restore.
- Re-read the live main SHA before every write. Rotator may advance the branch during this session.

## Active task

The next source review is Optware service lifecycle serialization in `K95aria2` and `K95transmission`. Confirm exact shared helper API and test coverage before changing scripts. In parallel, repair any concrete current-SHA CI failure and keep checking XY-C1 artifacts.

## Verification boundary

Host-side policy C tests and static caller checks are useful but do not replace a full firmware build. Mark L3 only after the exact current SHA passes Build, TRX generation, and artifact validation. Mark L4 only after supported physical hardware is tested.

## Exact first action for the next GPT

Fetch current `refs/heads/main`, then list Actions runs for that exact SHA. Inspect failures and cancellations in USB printer, process lifecycle, storage hotplug, firmware-update snapshot, process inventory and XY-C1. Read failing job logs before editing. Continue independent tasks while jobs are pending.

## Commit and verification discipline

For each logical fix, fetch all current source/test/workflow files, create all changed blobs, create one complete tree against the exact parent, create one atomic commit, re-read main, then update with `force=false` and `expected_sha`. Never force-push or publish partial per-file commits.

## Cross-session execution mandate

Restore this checkpoint once at session start. Preserve completed work and avoid repeating audits. Continue implementation, regression testing and exact-SHA CI verification. Refresh this handoff and the dated dev log before ending a substantial session.
