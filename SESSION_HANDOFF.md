# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Main head at this checkpoint: `6c1a9fcba0f420f3e485000d890efd1c6a5ab0d5`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not modify this branch.
- Root `dev_log.md`: 88 existing entries before this checkpoint; retain the 120-entry ceiling.
- `REFACTOR_ROADMAP.md` must stay below 131072 bytes.
- All repository changes in this session are remote GitHub API commits. No local checkout/compiler was available; local compilation, sanitizer runs and shell execution were NOT RUN.

## Active task

- Reconcile exact-SHA CI after the latest lifecycle fixes and continue the next independent, source-backed defect.
- Most recent XY-C1 check: Run #47725613590, source SHA 6c1a9fcba0f420f3e485000d890efd1c6a5ab0d5, status in_progress/pending. Build XY-C1: pending; TRX verification: pending; artifact upload: pending; non-empty unexpired artifact: no.
- The recent FRP lifecycle failure on an earlier SHA was traced to the regression fixture/checker path, then corrected in the later main commit. Confirm the latest exact-head FRP workflow before declaring it green.
- BusyBox `test -ef` is present in BusyBox 1.24.x `coreutils/test.c`; the ash shell builtin routes through the same test implementation. BusyBox `stat` includes the symlink-dereference option needed by the new stat-based process identity checks. Do not revert the readlink compatibility fixes.

## Completed engineering slices

1. WAN6 SIT route-record validation compile fix: `047c577624445491598709c9f8470250e8a3a3d8`.
2. DHCPv6 detached-launch readiness/rollback: `fed9ca408edae62aa60c668694d2e03575e739a6`, with checker repairs `8cdaabed5c223d40479e3ff009cc991d15df10c9`, `0c0cfa05e3bc6c48a45795d18468f75bb2dc27a6`, `8255d69ed0783caf140a25181df9d32eaed1e7cd`, `baf322733249633ea8a4bbd8c54e575ce6062b22`.
3. Bridge hotplug teardown race fix: `6f83d50a800c923b39ce81a0ac938210164e7d37`.
4. WAN teardown / IRQ / docs contract follow-ups: `78abf152542f485e5deec9236d80ecb773c5bb9a`, `3d5c3d68962995197cedbcddacb9263830b2c61d`, `ba908e959e0839ddc1c611194c7c34eb797c52b1`, `5bd1449e68ec919045f9a33c32e62e7667b5497b`.
5. DNS Forwarder strict NVRAM enable-selector validation and regression coverage: `2b0542f4d756e164471fd3f23ea1fe2ffa42ad95`, checker-scope correction `e4258f8cae4199a32542783b2d24ba60a3b914d4`, and exact loop-assertion correction `b5d12a981eca7bbd97d4d7227f9109464cbf9a2c`.
6. Mediatek Ethernet DMA teardown safety: `6d3a61eccd09ec14fa7de6752cbcc21d6f64032d`; if reset plus quiescence cannot be proven, DMA backing memory is not freed. The matching workflow checker count was corrected in `719a405616e7c81428e1646136d9de92ddae8982`.
7. SmartDNS process identity no longer depends on the unavailable BusyBox readlink applet: `9763c70a65dd931711924a06b63fa01506e1e2c9`, followed by checker/test updates `183a64805a75f935da56150b9b00df82a4d6bc4b`.
8. Wing/ipt2socks process identity now uses BusyBox-compatible stat-based executable identity rather than readlink: `fe39854e6c992ac0f53568e67eeaea7f331f7a85`.
9. FRP lifecycle implementation and regression follow-up: inspect the latest exact-head workflow for commit `bbd1df33c914244100ed18558ce606beaea2eb6c`; its subsequent fixture repair is `0b57b01ea7d12dc95955787e848ccc731490cf54`.

## Verification boundary

- Previously observed exact-SHA PASS: WAN DHCP callback and process-inventory workflows on `6f83d50a800c923b39ce81a0ac938210164e7d37`; Interface IRQ, HTTPD, file-size and AI handoff contract checks on `78abf152542f485e5deec9236d80ecb773c5bb9a` or descendants; MiniUPnP UDP/select/NFQUEUE/802.1x lifecycle checks on `3d5c3d68962995197cedbcddacb9263830b2c61d`.
- Confirm exact latest statuses before relying on any inherited PASS. The recent FRP failure on an earlier commit was a workflow regression test failure; later main contains a fixture correction.
- XY-C1 L3 is only VERIFIED when Build XY-C1, TRX verification and non-empty artifact upload all succeed on one firmware-source SHA. Current check is summarized above; do not infer a newer L3 result from an older build.
- Physical router validation L4 remains NOT VERIFIED.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice. For a multi-file change, create every blob, one complete Git tree and one commit, then update main with `force:false` and `expected_sha` equal to the fetched parent. Never force-push, never modify the frozen backup, and never split one logical change into partial file commits. On PASS continue; on FAIL inspect logs and repair; on PENDING continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the frozen backup, current production-source baseline, active task, exact-SHA Actions, validation boundaries and blockers. If the current facts and exact first action are already accurate, explicitly conclude the check with no file change and do not create a no-op commit.

## Exact first action for the next GPT

1. Fetch main and the frozen backup ref; confirm no unexpected branch movement.
2. Check the XY-C1 run and exact SHA above; inspect Build, TRX and artifact stages. If pending, do not wait idle.
3. Re-check exact-head FRP, DNS Forwarder, MTK, SmartDNS/Wing and relevant lifecycle workflows.
4. Select a distinct confirmed code defect, implement a bounded fix plus regression coverage, commit one complete tree with a lease-protected main update, and inspect Actions for the exact resulting SHA.
5. Update `SESSION_HANDOFF.md` and `dev_log.md` before context exhaustion. L4 remains unverified until tested on physical hardware.

## Recent main-branch Actions

#47725613630 Process lifecycle inventory - 6c1a9fcba0f420f3e485000d890efd1c6a5ab0d5: in_progress/pending (6c1a9fcba0f4)
#47725613729 FRP asynchronous startup lifecycle regression: in_progress/pending (6c1a9fcba0f4)
#47725613590 XY-C1 Firmware Validation: in_progress/pending (6c1a9fcba0f4)
#47725613645 HTTPD Authentication and Security Regression: in_progress/pending (6c1a9fcba0f4)
#47725280695 FRP asynchronous startup lifecycle regression: completed/failure (0b57b01ea7d1)
#47725280868 Process lifecycle inventory - 0b57b01ea7d12dc95955787e848ccc731490cf54: completed/success (0b57b01ea7d1)
#47725139202 FRP asynchronous startup lifecycle regression: completed/failure (bbd1df33c914)
#47725139174 XY-C1 Firmware Validation: in_progress/pending (bbd1df33c914)
#47725139219 Process lifecycle inventory - bbd1df33c914244100ed18558ce606beaea2eb6c: completed/success (bbd1df33c914)
#47725139189 HTTPD Authentication and Security Regression: completed/success (bbd1df33c914)
#47724960932 XY-C1 Firmware Validation: in_progress/pending (fe39854e6c99)
#47724960959 DNSMasq lifecycle stability regression: completed/success (fe39854e6c99)
#47724960907 GitHub Actions Workflow File Size Guard: completed/success (fe39854e6c99)
#47724960902 HTTPD Authentication and Security Regression: completed/success (fe39854e6c99)
#47724960951 AI handoff documentation contract: completed/success (fe39854e6c99)
#47724960931 Process lifecycle inventory - fe39854e6c992ac0f53568e67eeaea7f331f7a85: completed/success (fe39854e6c99)
#47724542632 DNSMasq lifecycle stability regression: completed/success (183a64805a75)
#47724542564 HTTPD Authentication and Security Regression: completed/success (183a64805a75)

 
## 2026-12-06 Autonomous continuation

Current main at handoff preparation: `07478b0a94acb35525f8318a3cfdabb1d6108acf` (`fix(adbyby): avoid unavailable BusyBox readlink in process checks`).
Backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only; unchanged by this work).

### Completed source/test slices
- DNS Forwarder: strict enable-state parsing (legacy empty remains disabled; malformed values fail closed before stop), regression coverage and CI checker updates. Relevant commits include `2b0542f`, `e4258fc`, `b5d12a9`; DNS Forwarder workflow for `b5d12a9` passed.
- SmartDNS: process executable identity no longer uses BusyBox `readlink` (disabled in target config); uses validated executable identity and includes missing-applet/PID-reuse regression. Commit `9763c70`; second checker was aligned in `183a648`. Exact DNSMasq stability run #47724542632 passed.
- Wing: procfs executable snapshots changed to BusyBox `stat -L -c '%d:%i'` identity; checker and test updated; DNSMasq workflow now watches the BusyBox config. Commit `fe39854`; exact DNSMasq stability run #47724960959 passed.
- FRP: process executable verification now uses inode comparison instead of unavailable `readlink`; tests include no-readlink fixture and PID-reuse checks. Follow-up commits: `bbd1df3`, `0b57b01`, `6c1a9fc`, `969689a`, `73dd05a`. Exact Actions state for `73dd05a`: FRP asynchronous startup lifecycle regression: completed/success (#47725875102); Process lifecycle inventory - 73dd05aa42be5cfed19d34f868133d5130c4c9eb: completed/success (#47725875087).
- Adbyby source/test/checker readlink removal: the three changes are present on main; daemon and memory-helper executable/cwd checks use validated device:inode data; tests stub readlink with a persistent call counter and inject PID reuse at the identity-read boundary.

### Exact-SHA Actions state
Current main push workflows: XY-C1 Firmware Validation: in_progress (#47727177599); Adbyby download and dnsmasq configuration stability regression: completed/failure (#47727177538); HTTPD Authentication and Security Regression: completed/success (#47727177588); Process inventory and lifecycle fail-closed regression: completed/failure (#47727177507); Process lifecycle inventory - 07478b0a94acb35525f8318a3cfdabb1d6108acf: completed/success (#47727177683); DNSMasq lifecycle stability regression: completed/success (#47727177547).
Do not infer hardware validation from CI firmware builds; no physical router result is claimed here. No local firmware build or local shell regression was claimed; rely on the repository Actions jobs and inspect their logs.

### First task for the next session
Poll all still-pending/failing Actions on the current main SHA, especially the Adbyby process-stop regression and the FRP process lifecycle regression. Fix any deterministic regression before proceeding. Then inspect the remaining ZeroTier `/proc/PID/exe` `readlink` dependency (the target BusyBox config disables the applet): migrate its process identity to the already-validated device:inode approach, update the ZeroTier race tests/checker/workflow path filters, and check Actions for the resulting SHA. Keep the backup branch untouched and continue using complete Git trees plus expected-SHA non-force main updates.

 
## 2026-12-06 Autonomous continuation update

### Branch state
- `main` before this handoff commit: `9808a8f696ca0a1533510f0681705cf50cea179d`.
- `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (left unchanged).

### Work completed in this continuation
- DNS Forwarder: validated the NVRAM enable selector as a binary UI value; malformed values fail closed before a restart can stop the current daemon. Regression coverage and checker were updated. Commits: `2b0542f4`, `e4258f8c`, `b5d12a98`.
- SmartDNS: removed runtime dependency on the disabled BusyBox `readlink` applet; executable identity is compared by device/inode, with PID-reuse and missing-applet test coverage. Commits: `9763c70a`, `183a6480`.
- Wing: migrated procfs executable identity to BusyBox `stat -L -c '%d:%i'`; tests/checker updated and the DNSMasq workflow now watches BusyBox config. Commit: `fe39854e`.
- FRP: migrated executable checks from `readlink` to inode comparison and retained PID-reuse protection; adjusted test fixtures/counter and CI checker. Commits: `bbd1df33`, `0b57b01e`, `6c1a9fcb`, `969689a1`, `73dd05aa`.
- Adbyby: migrated daemon executable and memory-helper shell/cwd identity checks to validated device:inode values; test adds a missing-readlink shim and PID-reuse injections. The latest follow-up commits corrected the race trigger variable and retained initialized variables across the test cases. Current content checks: source=updated, test=updated, checker=updated, two race cases=present.

### Recent main history
- `9808a8f696ca` fix(zerotier): identify daemon executable without readlink
- `a0593c77ff02` test(adbyby): keep race hook variables initialized between cases
- `16c58c36ecfb` test(adbyby): fix stale process reuse trigger names
- `e663300d4b86` docs: refresh continuous development handoff
- `07478b0a94ac` fix(adbyby): avoid unavailable BusyBox readlink in process checks
- `73dd05aa42be` test(frp): persist PID reuse counter across subshell snapshots
- `969689a1907f` test(frp): scope PID reuse injection to matching process
- `3ed319f3fc1f` docs: refresh lifecycle CI and development handoff

### Actions on current main SHA
- XY-C1 Firmware Validation: **in_progress** (run `47728160325`)
- ZeroTier lifecycle stability regression: **completed / failure** (run `47728160229`)
- WAN route operation status regression: **completed / success** (run `47728160230`)
- Process lifecycle inventory - 9808a8f696ca0a1533510f0681705cf50cea179d: **completed / success** (run `47728160314`)
- HTTPD Authentication and Security Regression: **completed / success** (run `47728160348`)

### FRP Actions on executable-identity fix SHA `73dd05aa42be5cfed19d34f868133d5130c4c9eb`
- FRP asynchronous startup lifecycle regression: **completed / success** (run `47725875102`)
- Process lifecycle inventory - 73dd05aa42be5cfed19d34f868133d5130c4c9eb: **completed / success** (run `47725875087`)

### Next task
1. Poll the exact-SHA Adbyby and FRP Actions above; inspect failed job logs and repair deterministic regressions before broadening work. Do not infer a PASS from a queued or absent run.
2. Then migrate the remaining ZeroTier `/proc/PID/exe` `readlink` dependency in `trunk/user/zerotier/zerotier.sh` to validated device:inode identity using the already enabled BusyBox `stat -L -c '%d:%i'`. Adapt its PID-reuse tests, checker, and workflow path filters; preserve tri-state unknown/mismatch semantics and before/after process start-time validation.
3. Keep the backup branch read-only. Use complete Git trees and expected-SHA non-force updates for every multi-file atomic commit.

No local firmware build or physical-router validation is claimed in this continuation.

## 2026-12-06 — autonomous continuation checkpoint

### Mainline checkpoint
- Main immediately before this documentation commit: `ce644da404972e6d53eaf636238c6d2d935fade2`.
- Backup branch remains separate and was last verified at `72f4f157a084f8184b9597ca5bf334b8080e5807` (`backup/pre-plugin-overhaul-2026-11-14`). Do not move it.
- Use the current `main` ref and expected-SHA update for every subsequent atomic commit. Parallel ChatGPT sessions continue to advance this branch; refresh files and tree whenever the parent changes.

### Source fixes completed in this continuation
- `16c58c36ecfb14435042236da5b0fe76c577d17b`: corrected stale Adbyby process-reuse test trigger names. Follow-up test-harness initialization repair is `4cba102a2721809368f0d031928d54d03cc90980`.
- `9808a8f696ca0a1533510f0681705cf50cea179d` plus checker correction `c2f9848dc379924b1ac4cc71e26a1f81d54ef9f2`: removed ZeroTier's dependency on disabled BusyBox `readlink`; process identity is checked using `stat -L -c '%d:%i'`, argv/config, and stable procfs start time. Added old-executable and PID/exec race regressions.
- `c2e24c38526845258387e5facf40b07e0cc091a5` plus checker correction `08001e8b5144a40c1653925b612f542db7edd63e`: fsync the DHCP route ownership manifest's containing directory after atomic rename, in addition to syncing the file. Regression covers directory-fsync failure propagation and successful persistence.
- `67bd22017b09facc3bad2ca870576d71cc160cfe` plus fixture correction `10e4809e7f5538cf368f2f08e8544b7c5bf73552`: reject foreign-owned AdGuardHome secret-bearing configuration before chmod; test verifies content and mode remain unchanged.
- `f119121bce094162fd1580d8f23471640b5a853e` was an intermediate SCUTClient attempt with shell-escaping/function-boundary defects and is superseded. The corrected implementation is `3fb5e802f9db82fdb8102e74a133daaa67bf0b53`: watchdog PID validation now brackets cmdline inspection with parsed `/proc/PID/stat` start time, and a test recycles the PID after argv is read to ensure the replacement is not accepted. The test uses a controlled `tr` wrapper and valid proc-stat fixtures.
- Other sessions also advanced mainline during this work (including WebDAV/readlink, AliyunDrive/Adbyby, and SQM-QoS changes). Review their current commits rather than assuming this checkpoint SHA is still the head.

### Validation record
- ZeroTier lifecycle regression: PASS on `c2f9848dc379924b1ac4cc71e26a1f81d54ef9f2` (Actions run `47728364491`).
- WAN route-status / DHCP ownership regression: PASS on `08001e8b5144a40c1653925b612f542db7edd63e` (run `47728906829`).
- HTTPD authentication/security regression: PASS on `08001e8b5144a40c1653925b612f542db7edd63e` (run `47728906855`).
- Adbyby download/config and process-lifecycle inventory workflows: PASS on the follow-up branch head `4cba102a2721809368f0d031928d54d03cc90980` (runs `47728487362` and `47728487348`).
- SCUTClient watchdog safety workflow passed for corrected commit `3fb5e802f9db82fdb8102e74a133daaa67bf0b53`; process-lifecycle inventory and HTTPD checks were also observed passing on that continuation head. XY-C1 firmware build was still PENDING at the last observation; do not treat it as PASS or wait idly—poll its run and continue independent work.
- An earlier DHCP checker run at `f89df8b3329e8b7bb2adf58f7f75e904d6962918` and an early SCUTClient run at `f119121bce094162fd1580d8f23471640b5a853e` were superseded by the corrections above; do not count those failed/intermediate SHAs as validated.
- AdGuardHome config ownership fix has the corrected numeric-UID fixture in `10e4809e7f5538cf368f2f08e8544b7c5bf73552`; re-check the exact Actions conclusion before claiming it passed.

### First action for the next continuation
1. Read the current `main` ref (it may have moved since this checkpoint), then poll Actions for the latest head, especially XY-C1 and the AdGuardHome owner-validation run.
2. Continue from the current roadmap and process-lifecycle inventory without re-auditing the completed fixes above. Prioritize a new source-backed defect, add a focused regression, run the relevant checks, and commit one complete tree per logical task.
3. Keep `SESSION_HANDOFF.md` current with the exact resulting SHA and truthful PASS/FAIL/PENDING state.
