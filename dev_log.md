## 2026-12-07 — Preserve the first errno across service-stop aggregation

- Firmware preparation explicitly clears errno, calls `stop_services(0)`, then captures errno as the first service-stop failure. However, `record_service_stop_status()` only preserved the first status code: later stop calls and its own `logmessage()` could overwrite the original errno. Thus the firmware abort log could pair the first failure status with a later operation's errno.
- Added a first-errno accumulator to `record_service_stop_status()` and all `stop_services()` / `stop_services_lan_wan()` call sites. `stop_misc()` now snapshots errno from its initial grouped stop before running its optional SkipDBv2 stop. Missing errno on a failed stop is normalized to EIO. The Process workflow integration checker pins first-failure capture, subsequent log/stop restoration, and public return ordering.
- Parent main: `0d89221b6c1dbed5faa98bbb4c70bf8ad42dba01`. Exact-head Process/AI/XY-C1 checks pending; no local compiler or hardware L4 is claimed.

---

## 2026-12-07 — AliDDNS exact keeper argv and same-PID execve verification

- Re-read current main at `40a73d556c5dcc846d64587b10303583b353e063` and kept the protected backup branch unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Audited the AliDDNS keeper matcher and its regression/checker state: {"bytewise":false,"finalRead":false,"finalCompare":false,"trailingEmptyTest":false,"malformedTest":false,"execveTest":false,"checkerFinal":false,"checkerExecve":false}.
- Exact-head CI: XY-C1 Firmware Validation #47748397325: in_progress/pending; AI handoff documentation contract #47748397382: completed/success; Process lifecycle inventory - 40a73d556c5dcc846d64587b10303583b353e063 #47748397315: completed/success.
- Hardware L4 is not verified; no local shell/build or physical-router test is claimed.

---

## 2026-12-07 — Preserve primary errno through service-stop diagnostics

- A caller-backed review found that `kill_services()` retained the stop result but then performed a second procfs inventory scan for logging. That diagnostic scan and snapshot release could overwrite the errno from the actual stop transaction, so callers such as FTP stop could report the wrong cause. `kill_services_with_pidfiles()` likewise logged and freed target snapshots before returning without restoring the stop errno.
- Both wrappers now snapshot errno immediately after the lifecycle stop operation and restore it after all diagnostics and cleanup. Added the Process workflow source regression to pin call → errno snapshot → diagnostic/log/release → errno restore → return ordering. Exact-head Process/AI/XY-C1 checks pending for the production source SHA.
- Parent main: `3f6dacbe1931f81a3d9bf97f875ff563ea95034d`. No local C build or physical-router L4 is claimed.

---

## 2026-12-07 — Fix process identity source-checker function boundary

- On exact SHA `676158f07f64c09472e335691104244f6ae8586e`, the GNU89/ASan/UBSan production scanner compiled and its full injected regression executable passed, including both new empty-cmdline/empty-argv UNKNOWN cases. The Process inventory workflow and AI handoff contract also passed.
- The broader Process lifecycle regression then failed in its Python source contract before later dependent checks: a newly added substring boundary searched for the two literal characters `\\n` instead of a newline, raising `ValueError: substring not found`. The production code and C runtime test were not the failure.
- Reuse the source-checker's existing brace/function-boundary approach to isolate `proc_read_identity`; keep both exact guard and test-name assertions. Parent main: `676158f07f64c09472e335691104244f6ae8586e`. Re-run the exact-head Process regression, Process inventory, AI contract and XY-C1. No local test or firmware result is claimed.

---

## 2026-12-07 — Keep incomplete shared process argv metadata UNKNOWN

- A source-backed review of `process_inventory.c` found that an empty `/proc/PID/cmdline` (including an empty first argv record) could still be classified RUNNING through an exact, short `comm` match. Empty cmdline is also exposed by kernel threads, and `comm` alone cannot establish a userspace service identity.
- Treat matching-comm empty cmdline and empty argv[0] as UNKNOWN/EPROTO before snapshot publication. Empty metadata with a nonmatching comm remains ABSENT. Add separate injected C regressions for both ambiguous cases and pin the production guards/test names in the Process workflow.
- Parent main: `a832177c57532bed2a44c047866f58573b944dbb`; production source/test/checker/docs are in THIS COMMIT. Exact-head Process/AI/XY-C1 checks are pending after push. No local compile, firmware build, artifact or hardware result is claimed.

---

## 2026-12-07 — Correct literal NUL escapes in Shadowsocks cmdline completeness guard

- Exact SHA `3c8c67b9b8a855c3268b2484f336a6ca39db0132` passed shell syntax and earlier lifecycle regressions, then failed the all-NUL test: the fixture used two-backslash text and the source `tr` command likewise contained doubled backslashes. The guard therefore did not observe actual NUL bytes.
- Replaced generated literals with single-backslash POSIX escapes: `tr '\000' '\n'` and `printf '\000\000'`. Extended `check_shadowsocks_lifecycle.py` to assert this exact conversion contract as well as nonempty cmdline/argv[0] and UNKNOWN regression markers.
- Parent main: `3c8c67b9b8a855c3268b2484f336a6ca39db0132`. Exact-head lifecycle, AI docs, inventory and XY-C1 checks are required; no local or hardware test is claimed.

---

## 2026-12-07 — Keep empty Shadowsocks procfs argv metadata UNKNOWN

- A process-lifecycle inventory review found `ss_cmdline_has_no_embedded_newline()` in `trunk/user/shadowsocks/scripts/shadowsocks_process_lifecycle.sh` only checked file existence/readability and embedded LF. Its callers then convert NUL to LF and use command substitution. An empty cmdline or all-NUL cmdline therefore produces an empty parsed string and is returned as a definite non-match, even when `/proc/PID/exe` already matches the installed daemon. This can incorrectly turn an executable-backed candidate into ABSENT.
- Tightened the shared preflight for both monitor-script and named-role argv matching: cmdline must be non-empty, and the first argv record must contain at least one byte before NUL conversion. Empty and all-NUL fixtures are expected to remain UNKNOWN (2); normal exact/nonmatching argv semantics are unchanged. Added a source-checker assertion and two bounded regression cases.
- Parent main: `74331e5ae2cb4652ad4486fd48d739e2e0ac6a2d`. Exact-head Shadowsocks lifecycle/AI/inventory/XY-C1 checks are required. The preceding ZeroTier exact-head lifecycle, AI and process-inventory Actions pass; XY-C1 Build was still in progress at handoff update. No local/hardware test claimed.

---

## 2026-12-07 — Retarget ZeroTier execve race injection to exact-byte argv snapshots

- Exact SHA `71842acccd2dbe6c154c5968a026f76ee4b5151b` proved the new bytewise matcher rejects both embedded-newline spoofing and an extra trailing empty argv. The lifecycle suite then failed at the later post-snapshot execve race because its old fixture intercepted `sed()`/`tr()`; the production path no longer calls those text-parser commands, so no mutation was injected.
- Moved the host-only race injection into the test hexdump adapter at the fourth procfs cmdline file observation, after the second matcher’s first snapshot. This preserves three adversarial paths: argv+image replacement, argv-only replacement, and executable-only replacement with unchanged argv; the last must still reach the final executable inode check.
- Also retained the old UNKNOWN semantics for empty cmdline and added an all-NUL cmdline test. Empty data returns UNKNOWN before hexdump; an all-zero byte dump returns UNKNOWN instead of false ABSENT. Parent main: `71842ac...`; exact-head lifecycle/AI/inventory/XY retesting required.

---

## 2026-12-07 — Preserve every ZeroTier argv slot during process identity checks

- The existing ZeroTier matcher first counted literal newlines, then converted NUL separators to newlines and extracted argv[0]/argv[1] through command substitution. A third empty argument (`$PROG\0$config_path\0\0`) becomes a converted trailing blank line that command substitution strips, so the current matcher can accept an extra argument even though the daemon is launched with exactly two.
- Replaced the initial and final procfs command-line observations with exact bytewise hexdump comparisons using BusyBox `CONFIG_HEXDUMP=y`; this preserves embedded LF and trailing NUL slots and rejects any extra argument without relying on text splitting. Added a host hexdump adapter and a dedicated trailing-empty-argv regression. The existing PID/start_time and executable identity brackets remain intact.
- Parent main: `5e54be9c130747c9cc52e8e55f7a460e03eba595`. Exact-head ZeroTier lifecycle, AI docs, process inventory and XY-C1 verification are required; no local shell or hardware test is claimed.

---

## 2026-12-07 — Repair AdGuardHome argv test fixtures and preserve roadmap dashboard contract

- Exact SHA `3392a3e591ffe01ca667721b8949826d312b9b85` host jobs found two test fixture errors: a broad `od()` replacement had changed two `chmod()` test stubs to `chmhexdump()`, and the standalone identity fixture stored the full binary path in argv[0] although the production launcher executes the `AdGuardHome` basename. Restore the chmod stubs and use the real argv[0] value in all identity fixture resets.
- AI handoff validation also requires both the `## Whole-repository module status` dashboard and the `AUDITING` marker. Preserve that status marker in the AdGuardHome row rather than replacing it with a non-dashboard status label.
- Parent main SHA: `3392a3e...`. Exact-head config-security, process-identity, AI handoff and XY-C1 checks remain required. No local or hardware tests are claimed.

---

## 2026-12-07 — Use target-available hexdump for exact AdGuardHome argv identity

- Exact-head AdGuardHome checks on parent `407a55cec225193bfa74810bd4a13aefe8415220` exposed two defects in the NUL-boundary implementation: `CONFIG_OD` is disabled on the target board, and doubled `\\000` escapes made the expected argv contain literal backslash text instead of NUL bytes. Config-security #47743219607 and process identity #47743219509 failed because valid managed processes were rejected; AI docs #47743219603 failed its mandatory atomic-commit phrase check.
- Switched production encoding to the already-enabled BusyBox `hexdump -v -e '1/1 "%02x"'`, which emits every byte including NUL and embedded newlines without newline-based tokenization. Restored single-backslash `printf` octal escapes; corrected the newline-in-argv fixture; adapted host tests to emulate the target applet and assert `CONFIG_HEXDUMP=y` with `CONFIG_OD` disabled. The process-identity workflow now also watches the BusyBox board config.
- Exact-head config-security, process-identity, AI handoff and XY-C1 runs for this correction are required. XY-C1 #47743219586 on `407a55c` was still running when the repair was prepared. No local or hardware test is claimed.

---

## 2026-12-06 — Preserve exact NUL boundaries in AdGuardHome argv identity

- The existing procfs validator mapped NUL delimiters to newlines before parsing. A single argv value containing embedded newlines could therefore be interpreted as several separate flags/values, despite the new trailing-empty-argv sentinel.
- Replaced text splitting with hex encoding of the raw `/proc/PID/cmdline` bytes and exact comparison against the expected NUL-delimited `AdGuardHome -c CONFIG -w WORKDIR -v` tuple. Read errors still map to UNKNOWN; mismatch remains a confirmed identity rejection.
- Added a regression whose one argument embeds the entire apparent flag sequence with newlines; it must not be accepted. Updated the source checker to pin bytewise comparison.
- Parent main SHA: `3b41632fcbde7470b6108b18ed7549ea9884bd11`. Config/AI and source XY-C1 evidence for the previous hardening is recorded in SESSION_HANDOFF; this new byte-boundary slice requires exact-head CI. No local or hardware test was run.

---

## 2026-12-07 — Correct AdGuardHome source checker escaping and handoff contract

- After fixture cleanup on `cd2e3576bfaf2c1a098289b120570ff793c3be6c`, the full AdGuardHome shell regression passed. The Python source checker then failed because its new assertion expected two literal backslashes for the `tr` invocation although the production shell source correctly contains one.
- Simplified the assertion to pin the `adg_cmdline_args=$(tr ` prefix while retaining independent checks for the sentinel, captured status, error mapping and argv parser. AI docs also required the exact-case phrase `Before context exhaustion`; added it to SESSION_HANDOFF.md.
- Parent main SHA: `cd2e3576bfaf2c1a098289b120570ff793c3be6c`. Exact-head config/AI/XY-C1 reruns are required; Process inventory #47741648374 already passed. No local or hardware test was run.

---

## 2026-12-07 — Clean AdGuardHome procfs fixtures and restore roadmap size margin

- Exact SHA `56097e7a41c47b4c069c228f9c978e1153008773` passed shell syntax, the cmdline-read-error UNKNOWN case, trailing-empty-argv rejection, Process inventory and process identity. Config-security then failed at its later multi-PID assertion because three synthetic procfs PIDs remained visible after their isolated race/error tests.
- Added cleanup for PIDs 24700, 24701 and 24702 after each isolated assertion. AI docs found the roadmap at 131,196 bytes; condensed the AdGuardHome and PID-1 status rows while retaining current outcomes and reducing the file below its hard cap.
- Parent main SHA: `56097e7a41c47b4c069c228f9c978e1153008773`. Corrected config/AI exact-head reruns and same-source XY-C1 are required. No local or hardware test was run.

---

## 2026-12-07 — Preserve AdGuardHome cmdline read errors and empty argv

- The exact AdGuardHome host suite and process-identity suite passed after the previous fixture corrections; the same production source also completed XY-C1 Build/TRX/artifact on `bfb55c2fc2bc60cb75979084e3b7cdc637968b42`.
- Tightened `adg_process_cmdline_matches()`: capture `tr` status instead of hiding it in a pipeline, keep a procfs read failure UNKNOWN while the PID directory exists, and preserve trailing empty argv records with a sentinel around command substitution. Added regressions for a failed `tr` read and an extra empty trailing argument; checker now pins both.
- Parent main SHA: `bfb55c2fc2bc60cb75979084e3b7cdc637968b42`. Exact-head AdGuardHome config, Process inventory, AI and XY-C1 runs are required for this new slice; no local or hardware test was run.

---

## 2026-12-07 — Persist AdGuardHome argv-race fixture counter

- Config-security #47740511810 on `8c6323788326b60a6f797c612e47ad6996725f67` passed launcher syntax and all existing earlier regression groups, then failed because the new race shim incremented a shell variable inside the command substitution used by `stat`; the counter did not survive the subshell and the simulated argv replacement never happened.
- Replaced the counter with a temporary file updated by each stat invocation, and assert that exactly two executable samples occurred. The source logic was not changed by this correction.
- Parent main SHA: `9c7cfafa528734fea19d0727389bd2b6f04e6f1f`. Exact-head config-security and AI handoff Actions are triggered; the process-identity Actions on this parent were pending at last poll. No local or hardware test was run.

---

## 2026-12-07 — Import AdGuardHome argv validator into process identity harness

- Process-identity Actions #47740274636 on `1e6982530a17662bb8644cf871072a9a26216560` passed shell syntax but failed because the isolated test extracted `adg_process_identity()` without its new `adg_process_cmdline_matches()` dependency. The test now extracts that helper and statically asserts two invocations.
- Added a same-PID/same-start_time/same-executable-inode fixture that changes only procfs cmdline during the second executable stat; identity must reject the altered argv. This directly covers the race the production fix closes.
- Parent main SHA: `8c6323788326b60a6f797c612e47ad6996725f67`. Exact-head process-identity, config-security, AI handoff and XY-C1 validation is required; no local or hardware test was run.

---

## 2026-12-07 — Fix AdGuardHome argv-race fixture syntax

- Exact config-security run #47740274478 on `1e6982530a17662bb8644cf871072a9a26216560` passed shell syntax and the earlier config, DNS, firewall and lock regressions, then failed at test line 953 with `done` unexpected. The new execve fixture insertion had retained the existing process-case loop terminator and duplicated it.
- Removed the single stray `done` without changing production code. AI handoff #47740274547 and Process inventory #47740274479 passed on the same parent SHA; AdGuardHome process identity #47740274636 and XY-C1 #47740274452 were still pending at last poll.
- Parent main SHA: `1e6982530a17662bb8644cf871072a9a26216560`. Exact-head rerun of AdGuardHome config security is required; no local test or hardware test was run.

---

## 2026-12-07 — Revalidate AdGuardHome argv after same-inode execve

- AdGuardHome process identity already bracketed executable and argv inspection with PID start_time and rechecked the executable inode, but it did not re-read argv after that final executable observation. An `execve()` of the same executable can retain PID, start_time and inode while replacing the command-line tuple, allowing the first argv snapshot to become stale before a signal.
- Added `adg_process_cmdline_matches()` and require exact `-c/-w/-v` argv both before and after the final executable stat. Added a deterministic test that mutates only `/proc/PID/cmdline` during the second `stat -c '%N'` observation while retaining the same PID/start_time and executable target; the identity must then be rejected. The Python source checker pins both argv validations and their order.
- Also repaired the exact-source AI handoff validator failure from parent `39e156e11b775fb0d736b21f8351501f7527a382` by restoring the mandatory end-of-session checkpoint contract in `SESSION_HANDOFF.md`.
- Legacy PR #1 (17 commits, closed/unmerged) was audited: its CA staging and HMAC-stdin functionality are already represented by newer expanded current-main implementations; no stale commits were cherry-picked.
- Parent main SHA: `39e156e11b775fb0d736b21f8351501f7527a382`. No local shell test or hardware test was run; AdGuardHome, AI handoff and XY-C1 exact-head Actions are required.

---

## 2026-12-07 — Reject loopback addresses as ZeroTier Moon endpoints

- The Moon stable-endpoint validator already rejected unspecified `0/8`, multicast/reserved `224/4` and `240/4`, and host values with a zero final octet, but accepted the entire `127/8` loopback block. A Moon endpoint is published for remote peers; loopback addresses are not remotely routable and therefore cannot serve as a stable endpoint.
- Added an explicit first-octet `127` rejection and regressions for `127.0.0.1` and `127.255.255.254`, both chosen to avoid the existing final-octet-zero rejection. The Python source contract now requires the loopback guard and both test vectors.
- Parent main SHA: `859aeae2504589ecd872914542769cb08d8fd8fd`. Previous ZeroTier lifecycle run #47736900101 **PASS** on `74ba211b8511cbed766dd9cbcd87a70876182fb7`; the current change needs exact-head ZeroTier validation. No local shell test or physical-router test was run.

---

## 2026-12-07 — Reject multi-line ZeroTier Moon IPv4 endpoints

- `zerotier_moon_ipv4_is_valid()` parsed AWK records independently and checked only `NF == 4`. A single NVRAM string containing two newline-separated, individually valid IPv4 addresses therefore passed a function whose contract is one stable endpoint; later Moon JSON generation could embed multiple records into the endpoint field.
- The validator now requires `NR == 1` as well as four octets, while preserving the existing numeric, range, leading-zero and unicast checks. Added a regression passing two valid addresses as one quoted argument and a Python source contract for both the record-count guard and fixture.
- Parent main SHA: `f15397580cc7bb6bf808d429bf7626b3f03a930e`. Exact ZeroTier lifecycle workflow validation is pending. No local shell test, MIPS build or hardware test was run; L3/L4 NOT VERIFIED.

---

## 2026-12-07 — Count empty AP process snapshots without a synthetic line

- Process lifecycle run #47735441172 on `2f42b1dab54b57c67a17f29a69c054d1c63654a2` passed the one-`ps` assertion after the fixture began invoking `ap_refresh_scan_process_counts()`, then failed `run_case none remove`: a successful `ps` returning no processes left the stale lock behind.
- Root cause: both process-count pipelines used `printf '%s\\n' "$ap_process_snapshot"`. When the captured snapshot was empty, printf manufactured one blank line and `wc -l` reported 1 for both process types, so the lock could not be classified stale. Changed both pipelines to `printf '%s'`, preserving actual `ps` records while making a truly empty snapshot count as zero. The source contract now requires both non-synthetic pipelines; the existing empty-`ps` regression validates lock removal.
- Parent main SHA: `cf651f4dc4404f7b5cdec568f0091aa16e853d99`. Exact-head Process lifecycle and XY-C1 Actions are required to validate this production fix. No local shell test or firmware build is claimed.

---

## 2026-12-07 — Correct AdGuardHome stat target checker quoting

- AdGuardHome process-identity run #47735337619 passed on `11a2231eb952c9154b3672e1481614ca31f4f04a`. Config-security run #47735566636 on `f65e79a574c3da98a0eff5c0b78d190b1a153af6` passed shell syntax and all runtime regressions but failed one final Python source-contract predicate.
- The production case pattern correctly stores BusyBox `stat -c '%N'` output as a single-quoted procfs symlink target, but the checker mistakenly searched for a double-quoted `"$ADG_EXECUTABLE"` token that is not present in that pattern. Changed the predicate to match the actual single-quoted target; separate assertions still enforce both stat samples, ordering, deleted-image support and absence of readlink.
- Parent main SHA: `6ce9b7555ec9a2ca0166cf8a29092ea004eaff91`. Exact-head AdGuardHome config-security rerun is required. No local shell execution or firmware build is claimed.

---

## 2026-12-07 — Align AdGuardHome config checker with BusyBox stat identity

- AdGuardHome process identity regression #47735337619 **PASS** on exact SHA `11a2231eb952c9154b3672e1481614ca31f4f04a`, including the `sh -n` gate, PID reuse and execve executable-path replacement cases.
- AdGuardHome config security run #47735337613 reached and passed its shell/runtime regressions, then failed in `scripts/check_adguardhome_config.py` because the source checker still searched for the old `readlink "$adg_identity_dir/exe"` expression. Replaced that stale matcher with exact two-sample `stat -c '%N'` ordering, symlink-path/target matching (including `(deleted)`), and an explicit no-readlink contract.
- Parent main SHA: `2f42b1dab54b57c67a17f29a69c054d1c63654a2`. Exact-head config-security, process identity and Process/XY Actions must validate the checker change. No local shell run or firmware build is claimed.

---

## 2026-12-07 — Invoke the extracted AP monitor helper in its lock regression

- Process lifecycle regression #47734850971 failed on `23d0e20837d5f76dc11ba98cd8648b86a0a46b05` at `AP monitor did not use exactly one ps snapshot: script_only`. The test extracted and `eval`-defined `ap_refresh_scan_process_counts()` but never called it, so the mock ps counter remained zero and none of the lock-state cases actually exercised the helper.
- Updated the fixture to invoke the extracted function after defining it, and strengthened `scripts/check_process_lifecycle_integration.py` to require this call immediately after `eval`. The production helper's one-snapshot/unknown-state logic was not changed.
- Parent main SHA: `11a2231eb952c9154b3672e1481614ca31f4f04a`. The Process lifecycle regression and XY-C1 workflow are triggered by these test/checker paths; exact-head results are required. No local shell test or firmware build is claimed.

---

## 2026-12-07 — Fix POSIX case-pattern continuation in AdGuardHome stat check

- Exact-head AdGuardHome process-identity run #47735146836 and config-security run #47735146918 both failed at the initial `sh -n` gate: the two accepted BusyBox `stat %N` patterns had been split across lines after `|` without a POSIX line continuation.
- Consolidated the two case alternatives onto one valid POSIX shell pattern line. The underlying BusyBox-stat conversion and PID-reuse/exec-race regression remain unchanged.
- Parent main SHA: `de3bd7a4c5c0395275ae10866d2f16dc8a859fb3`. Exact-head shell syntax and process-identity Actions must pass before treating the compatibility fix as verified. No local shell test or firmware build is claimed.

---

## 2026-12-07 — Remove disabled BusyBox readlink dependency from AdGuardHome identity

- The XY-C1 BusyBox configuration explicitly sets `# CONFIG_READLINK is not set`, while `CONFIG_STAT=y` and `CONFIG_FEATURE_STAT_FORMAT=y` are enabled. AdGuardHome's process-identity helper still invoked the missing external `readlink` applet twice for `/proc/PID/exe`, making a live daemon appear UNKNOWN on target firmware.
- Replaced both executable-path samples with BusyBox `stat -c '%N'` and strict matching of the procfs symlink name plus executable target, including the existing `(deleted)` image case. The second sample still rejects execve races, and start_time samples still reject PID reuse.
- Reworked the host regression to emulate BusyBox's `%N` output, assert the firmware applet configuration, fail if production calls shell `readlink`, and inject PID-reuse and executable-symlink changes between the two samples.
- Parent main SHA: `23d0e20837d5f76dc11ba98cd8648b86a0a46b05`. Exact-head AdGuardHome process-identity, Process and XY validation are required. No local shell execution or firmware build was available; L3/L4 NOT VERIFIED.

---

## 2026-12-07 — Preserve SQM recovery state across partial startup failure

- SQM previously ran `sqm_start()` before writing its stop-state snapshot. If startup partially changed qdiscs and returned failure, a failed `sqm_stop()` was ignored and the state file was still deleted, leaving residual shaping state without the metadata required by later stop/restart operations.
- State snapshots now use a bounded exclusive sibling temp file, mode 0600 and atomic rename before any qdisc mutation. A failed state write aborts before `sqm_start()`. After a failed start, the marker is deleted only when rollback succeeds; cleanup failure is logged and retains the recovery marker for a later serialized stop/restart.
- Added regressions for write-before-start ordering, failed rollback retaining IFACE/SCRIPT recovery data, serialization/rename failure preserving the previous complete snapshot, mode 0600 and temporary-name collision handling. The SQM source contract now enforces the new writer/start ordering and existing push/PR workflow paths.
- Parent main SHA: `83247cda9e3e5c32a3a9bebb4ddd5ca82d1ef362`. No local shell execution or firmware build was available; exact-head SQM, Process and XY-C1 Actions are required before claiming validation. L3/L4 NOT VERIFIED.

---

## 2026-12-06 — Reconcile lifecycle fixes and current CI

- Checkpoint main `6c1a9fcba0f420f3e485000d890efd1c6a5ab0d5`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- SmartDNS and Wing process identity checks were reviewed against bundled BusyBox 1.24.x: `test -ef` is implemented by coreutils/test and the ash builtin routes through that test command; `stat -L` is available in the bundled stat applet. The readlink compatibility change remains valid.
- FRP lifecycle regression had failed on an earlier SHA with a fake process-executable fixture mismatch; main later includes `0b57b01ea7d12dc95955787e848ccc731490cf54` as the fixture correction. Re-check exact-head Actions.
- XY-C1 evidence at checkpoint: Run #47725613590, source SHA 6c1a9fcba0f420f3e485000d890efd1c6a5ab0d5, status in_progress/pending. Build XY-C1: pending; TRX verification: pending; artifact upload: pending; non-empty unexpired artifact: no.
- No local build/test execution was performed. Firmware L3 is not claimed unless all Build/TRX/artifact stages pass on the same source SHA; physical L4 remains NOT VERIFIED.

---

## 2026-12-06 — Verify DHCPv6 detached-client startup and close bridge/IRQ CI follow-ups

- Fixed a real WAN6 startup blind spot: BusyBox dhcp6c daemonizes before its child validates configuration, DUID state and interface-bound sockets, so a successful launcher return did not prove the client remained present. Production commit `fed9ca408edae62aa60c668694d2e03575e739a6` adds a bounded, fail-closed process-inventory postcondition and generation-fenced targeted rollback; `client_started` remains owned unless a follow-up scan proves the daemon absent. WAN DHCP callback regression passed on exact descendant production SHA `6f83d50a800c923b39ce81a0ac938210164e7d37` (#47721251222); the detached-daemon generic regression also passed earlier on `baf322733249633ea8a4bbd8c54e575ce6062b22` (#47720793199).
- Fixed duplicate `static inline int` declarations introduced in WAN6 SIT route-record validation: `047c577624445491598709c9f8470250e8a3a3d8`.
- DHCPv6 checker assertions were corrected in `8cdaabed5c223d40479e3ff009cc991d15df10c9`, `0c0cfa05e3bc6c48a45795d18468f75bb2dc27a6`, `8255d69ed0783caf140a25181df9d32eaed1e7cd` and `baf322733249633ea8a4bbd8c54e575ce6062b22`; the source-backed WAN DHCP workflow ultimately passed on `6f83...`.
- Concurrent development commit `6f83d50a800c923b39ce81a0ac938210164e7d37` hardened bridge-port teardown when a hotplugged interface disappears during cleanup. Its process-inventory and WAN DHCP callback workflows passed on that exact SHA.
- Interface IRQ errno workflow initially failed because the source has six guarded `if (ret < 0)` sites, while its source checker expected five. Corrected the exact structural count (not the implementation) in `78abf152542f485e5deec9236d80ecb773c5bb9a`; exact-head Interface IRQ #47721570357, HTTPD #47721570365, workflow-size #47721570419 and AI handoff #47721570478 all passed.
- XY-C1 cross-build #47721251387 remains pending on production source SHA `6f83d50a800c923b39ce81a0ac938210164e7d37`, job `146309180266`; all setup and pre-build verification steps were green, while `Build XY-C1` was still in progress at the checkpoint. No L3 claim until Build, TRX verification and artifact upload all pass on that same production SHA. Physical router L4 remains NOT VERIFIED. No local checkout was available; local compiler, sanitizer and Python checker runs were NOT RUN.

- The handoff contract run #47722308743 on `3d5c3d68962995197cedbcddacb9263830b2c61d` found the replacement handoff omitted the required end-of-session checkpoint sentence and section headings. Restored the exact checkpoint rule plus the mandatory Current repository state / Active task sections; rerun the docs contract on the repair commit.

---

## 2026-12-06 — Validate persisted SIT route interface tokens

- The stored WAN6 SIT endpoint-route record previously accepted arbitrary interface tokens up to its buffer bound; canonical WAN readers reject slash, colon, whitespace and dot path tokens. Format/parse now share wan_ifname_copy(), and regression proves cleanup invokes neither route-delete nor record-clear for invalid tokens. Exact-head GNU89 ASan/UBSan and source contract pending.

---

## 2026-12-06 — Align storage safe-remove checks with locked stop helpers

- Storage hotplug #47717768512 passed 60 steps, including the inline stop caller graph, but `check_storage_safe_remove.py` then failed because it looked for `storage_service_stop_complete()` inside public `stop_dms()`. Final tri-state inventory correctly lives in `stop_dms_locked()`; the public wrapper serializes, delegates, unlocks and returns. Corrected the four MiniDLNA/Firefly/Transmission/Aria checker assertions to inspect locked helpers. Checker-only; exact-head rerun pending.

---

## 2026-12-06 — Normalize public storage stop return token in source checker

- The storage stop-wrapper source checker removes whitespace with `"".join(body.split())`; therefore its public wrapper assertion must search for `returnstatus;`, not the original spaced `return status;`. Corrected this remaining assertion after the earlier locked-helper token correction. No production C behavior changed. Storage workflow rerun pending; AI handoff also needs its required context-exhaustion phrase restored.

---

## 2026-12-06 — Document storage stop lock-boundary contract in production source

- Added an explicit contract comment to all four standalone MiniDLNA, Firefly, Transmission and Aria wrappers: their locked helper owns the final process inventory, so callers must not probe again after releasing `storage.lock`. This makes the race fix visible at its production call sites and ensures the storage hotplug path filter runs on the exact final source tree.
- Checker correction in `ee94873da4b1949673259d2948514d866ab64274` now compares compacted `kill_services(` → final tri-state check → `return0;`; its standalone workflow syntax validation was pending. Prior hotplug run #47717132902 failed only because the earlier checker searched for spaced `return 0;` after whitespace removal.
- New exact-head storage hotplug and XY-C1 Build/TRX/artifact validation required. Local tests NOT RUN; hardware L4 NOT VERIFIED.

---

## 2026-12-06 — Fix compacted storage helper return assertion

- Storage hotplug run #47717132902 on `15566aa672d4d9a009653f13974a069105514f1f` reached the new stop-wrapper source contract after 57 passing checks, then failed with `ValueError: substring not found`. The cause is specific: the checker strips C whitespace before checking the final helper return, but searches for the original spaced `return 0;` token. It also unnecessarily hardcodes the `command_status=` variable name.
- Match `kill_services(` independent of the local variable and the compacted `return0;` token. This retains the ordering assertion that the final ABSENT/UNKNOWN inventory occurs after kill and before the locked helper returns. Production source remains unchanged.
- Exact-head rerun pending; XY-C1 #47717423053 is building docs-head `c0ee00154371d98f135c25f6709e2e2a7e35b6d1`; Build/TRX/artifact L3 not complete. Local tests NOT RUN; L4 NOT VERIFIED.

---

## 2026-12-06 — Remove AdGuardHome runtime dependency on disabled BusyBox MKTEMP

- Firmware `busybox.config` sets `# CONFIG_MKTEMP is not set`, but AdGuardHome's first-run default YAML writer and DNSMasq redirect transaction invoked the absent applet. Replaced both with bounded exclusive sibling-directory allocation using enabled `mkdir`; mode-0700 staging preserves atomic rename and DNS rollback. Added regressions forcing `mktemp` to fail, checking allocator collision/PID/mode, default config creation, DNS enable/disable/rollback; updated source contract to enforce both caller paths. Product-source commit `8c6ddc8b3ba1b48ae57d4668733a3486c86b09f4`; exact-head Actions pending. Local execution unavailable; L4 NOT VERIFIED.

---

## 2026-12-06 — Correct storage stop contract checker indentation

- The first exact-head storage hotplug run exposed one over-indented Python print after the new stop-lock assertions. Corrected the source-contract block before accepting its result; production behavior unchanged.

---

## 2026-12-06 — Bind storage stop status to the locked transition

- The standalone MiniDLNA, Firefly, Transmission and Aria stop wrappers released the shared storage operation lock and then repeated process discovery. A concurrent restart could acquire the lock between release and the second scan, causing the earlier successful stop to return failure because a new start was observed. The locked helpers already reject UNKNOWN and verify final ABSENT before returning.
- Removed the unsynchronized post-unlock probes and return the validated locked result. Extended the storage hotplug workflow's caller-graph source contract to require lock → locked stop/final inventory → unlock → return, with no second query outside the lock.
- No local checkout is available, so local C/Python tests were NOT RUN. Exact-head storage hotplug, storage-enable and XY-C1 Build/TRX/artifact validation are pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Restore mandatory handoff checkpoint validation

- Exact-head AI handoff run #47716247428 on docs SHA `a31a29c32dd1b10af0c487e4fa2f46486c4321cf` failed because the current handoff lacked the mandatory end-of-session checkpoint heading and conditional-edit statement. Restored the required recovery sections and exact validator contract; no product source changed.
- The earlier roadmap-size failure was corrected; roadmap size is now 130893 bytes against the 131072-byte hard limit. Require AI handoff PASS on this correction SHA. Samba #47716033114 and Process #47716033171 PASS on source SHA `750e4f26885993cff254bae7bbe0588e610bdfed`; XY-C1 #47716033112 and NVRAM #47716033150 were still IN_PROGRESS. L4 NOT VERIFIED.

---

## 2026-12-06 — Restore roadmap headroom after Samba journal validation

- Exact-head AI handoff run #47716033192 exposed a blocking documentation-size defect: `REFACTOR_ROADMAP.md` was 131233 bytes, 161 bytes over its 131072-byte hard limit. Condensed the newest Samba milestone while preserving the verified source behavior and exact-SHA evidence; updated the handoff because its active validation gate changed. No product source changed.
- Samba stability run #47716033114 PASS on source SHA `750e4f26885993cff254bae7bbe0588e610bdfed`; XY-C1 Build/TRX/artifact remains pending on that same source SHA. L4 NOT VERIFIED.

---

## 2026-12-06 — Journal WINS-only Samba configuration publication

- Review of `start_wins()` found that it called `samba_config_transaction_recover()` but never began or committed a transaction around its `smb.conf` staging/rename. Unlike `run_samba()`, a power loss after the WINS config rename but before its directory-entry durability check had no PREPARED snapshot to restore the previous config on the next start.
- Added the same shared account-lock → Samba-config-lock order used by `run_samba()`, then wrapped WINS publication in the existing passdb/config journal. PREPARED snapshots are created before staging; successful durable config publication is committed; errors recover the prior pair. A WINS-only regression exercises recovery when only `smb.conf` changed, and the durability checker verifies the production lock/journal order.
- No local checkout is available, so GNU89 transaction regression and Python source checker were NOT RUN locally. Exact-head Samba Actions and XY-C1 Build/TRX/artifact are pending after this commit. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align Process lifecycle XUPnPD contract with injectable allocator

- Process lifecycle run #47714361290 on source SHA 249197242b5e74bd1f6d35b0affb9ea9b17d6826 completed its IGMPproxy, XUPnPD tempfile and XUPnPD daemon policy tests successfully, then failed at the shared-library/RC integration checker. The stale assertion still searched for literal `mkstemp(temporary)` after the helper had correctly switched to `XUPNPD_CONFIG_MKSTEMP(temporary)`.
- Updated the source contract to require the default macro mapping, actual injectable call, output-path clearing on allocation failure, and the collision-sentinel regression markers. This preserves verification of production default behavior while recognizing deterministic test injection.
- The same parent source SHA's XUPnPD dedicated workflow #47714361269 PASS. AI handoff validation for restored history #47714474411 PASS on current documentation SHA `ea0111467255fc370269c810d26abbfe817a000b`. Parent Process #47714361290 failed only at this stale assertion after its preceding XUPnPD tests passed. NVRAM #47714361311 and XY-C1 #47714361114 remained IN_PROGRESS at last poll; XY build/TRX/artifact all require same-SHA success. This checker-only correction requires exact-head Process lifecycle validation. No local checkout, so Python checker not run locally. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Clear unowned XUPnPD tempfile paths after mkstemp failure

- Source tracing found an ownership mismatch: xupnpd_config_tempfile_open() returned when mkstemp() failed but left its mutable template buffer nonempty. start_xupnpd_locked() then entered common prepare-failure cleanup and passed every nonempty common_stage/runtime_stage path to dnsmasq_file_discard(). A failed allocator must not cause callers to unlink a path it never created.
- Added an injectable XUPNPD_CONFIG_MKSTEMP seam. The helper now clears its output buffer on invalid setup/formatting and allocator failure while preserving the allocator errno. Successful allocation and later fchmod cleanup ownership are unchanged.
- Added a GNU89 regression which simulates a failed allocator mutating the output to a pre-existing sentinel pathname and returning EEXIST. It verifies the path is cleared, the caller's nonempty-path cleanup guard skips unlink, the sentinel remains unchanged, and the last-good Lua file is preserved. Extended the XUPnPD security workflow and Process lifecycle source contract.
- At parent SHA cf27828082bdc5618c3d3023416e3e30b9106cb9, Process lifecycle #47713909950 was still IN_PROGRESS at the IGMPproxy atomic publication test; later XUPnPD and integration checks were pending. AI handoff #47713909851 PASS. Parent evidence does not validate this source change. No local checkout, so GNU89/ASan/UBSan NOT RUN locally. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Fix IGMPproxy workflow source-check newline parsing

- Exact-head Process lifecycle run #47713528037 on SHA a6e40f3b52171b16f172238bfda02360586a3652 ran both miniupnpd and the new IGMPproxy GNU89 ASan/UBSan regressions successfully; the IGMP test printed "IGMP proxy atomic configuration publication: PASS". The job then failed in its static source contract because it searched for the literal backslash-n sequence before the out label, while the C source contains a real newline.
- Changed the source contract to find the unique out: label after the cleared stage path. This retains the ordering guarantee (successful/failed allocator → failure branch → clear unowned path → common cleanup) without a fragile newline escape.
- The parent run did not reach later XUPnPD/RC integration checks because the static assertion failed. Exact-head Process Actions must re-run this contract. Parent MSD Lite workflow #47713669135 PASS on SHA f927d0494acd04e504262b4ae82c7cc53e77d728, including compile, static contracts and collision sentinel regression. AI handoff #47713669083 PASS; workflow size guard #47713669134 PASS; MiniUPnP NFQUEUE #47713669105 PASS. No local checkout; no local Process test claimed. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Correct MSD Lite ownership contract after allocator seam

- Exact-head MSD Lite run #47713528052 on SHA a6e40f3b52171b16f172238bfda02360586a3652 compiled the GNU89 ASan/UBSan regression successfully, then failed in the static checker before running the binary. The checker still searched for literal mkstemp(temporary_path), while the new injectable macro was now the actual callsite; its null-byte string search also over-escaped the C token.
- Updated the static contract to order the permission check before MSD_LITE_CONFIG_MKSTEMP, and to construct the C NUL-token marker explicitly from chr(92). It now checks failed-allocation path clearing and the guarded cleanup condition without depending on fragile nested backslash escaping.
- The C compile succeeded on the parent SHA; the regression binary was SKIPPED because the static step failed. Exact-head rerun is required to validate the sentinel case. Parent Process lifecycle #47713528037 and AI handoff #47713528056 were queued at last poll; no PASS is claimed for them. No local checkout; no local test result. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Keep MSD Lite cleanup from unlinking unowned mkstemp paths

- Follow-up review found the MSD Lite publisher had the same stage-ownership defect as the IGMPproxy code just corrected: after a failed mkstemp(), it entered cleanup with the possibly mutated template and unconditionally called unlink().
- The publisher now clears the temporary path on allocator failure and only unlinks a non-empty path during error cleanup. This preserves errno/status and never attempts to remove a path that this operation did not create.
- Added an injectable mkstemp seam and a regression which rewrites the template to a pre-existing sentinel before returning EEXIST. It verifies EEXIST is preserved, the sentinel content survives, the last-good destination is unchanged, and no staged file appears. The dedicated GNU89 ASan/UBSan workflow now checks path-clear ordering before cleanup.
- Parent SHA 1b7c341c76913b23dded022cb27e31886c5dadae: exact-head Actions had started; Process lifecycle #47713360186 and XY-C1 #47713360331 were IN_PROGRESS; AI handoff #47713360294, NVRAM #47713360251 and other triggered checks had not completed at the last poll. IGMPproxy test and source contract were pending at Process job step "Compile and run IGMP proxy atomic configuration publication regression". Exact-head Actions required for the prior commit and this commit. No local checkout, so MSD Lite GNU89/ASan/UBSan NOT RUN locally; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Preserve unrelated files when IGMPproxy mkstemp fails

- igmpproxy_config_publish() passed its mutable .tmp.XXXXXX template to mkstemp() and unconditionally called the staged-file removal helper on failure. If a failed allocator mutates the template to a pre-existing colliding pathname, cleanup could unlink an unrelated file even though this invocation never created a stage.
- Added explicit path-ownership handling: when IGMPPROXY_CONFIG_MKSTEMP() fails, clear temporary_path[0] before entering common cleanup. Successful allocations retain the stage path and use the existing bounded EINTR-aware cleanup/retained-path transfer.
- Added an injected GNU89 regression in which the allocator rewrites the template to a pre-existing sentinel and returns EEXIST. It requires original errno preservation, zero cleanup unlink calls, byte-for-byte sentinel preservation, unchanged live config, and no staged files. Extended the Process lifecycle workflow's source contract.
- Parent SHA 386dd38e715750262ce430e71fa23e6a1ac02722: MSD Lite config workflow #47713091806 PASS (GNU89 compile, ASan/UBSan, unsafe source/destination mode contract); AI handoff #47713091723 PASS; Process inventory #47713091796 PASS; USB storage hotplug #47713091793 PASS; NVRAM #47713091713 IN_PROGRESS; Process lifecycle #47713091771 IN_PROGRESS; XY-C1 #47713091643 IN_PROGRESS at Build, with TRX/artifact pending. MiniUPnP UDP, NFQUEUE, select bounds, AP/router and 802.1x passed on this parent. Exact-head Process lifecycle Actions required for this commit. No local checkout, so IGMPproxy GNU89/ASan/UBSan NOT RUN locally; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Reject group/world-writable MSD Lite configuration modes

- `msd_lite_config_publish()` inherited all 0777 permission bits from an existing `/etc/storage/msd_lite.conf`, or from the ROM source when creating a new file. The configuration is consumed by the root-started MSD Lite daemon, so group/world write permission would allow unprivileged configuration changes outside the atomic publisher.
- Added a shared mode gate after selecting the destination or source mode: any `S_IWGRP`/`S_IWOTH` bit returns `EPERM` before allocating a temporary file. Secure existing modes remain preserved.
- Extended the GNU89 regression to cover a 0660 ROM source with no existing destination, an existing group-writable (0660) destination, and an existing world-writable (0606) destination. Each requires `EPERM`, no unsafe destination creation or last-good content/mode loss, and no temporary files. The dedicated workflow pins the source-mode gate and regression markers.
- Parent SHA `dc7df46a1508bf132f245f0b889fc16598586151`: XUPnPD config-security #47712728512 PASS including ASan/UBSan compile/run and startup source contract; AI handoff #47712728533 PASS; Process inventory #47712728502 PASS; NVRAM audit #47712728461 PASS. Process lifecycle integration #47712728459 remained IN_PROGRESS, with XUPnPD regressions and shared-library/RC integration checker already SUCCESS; XY-C1 #47712728538 remained IN_PROGRESS at Build, TRX/artifact pending. Exact-head MSD Lite workflow and firmware Actions are required for this commit. No local checkout, so MSD Lite GNU89/ASan/UBSan NOT RUN locally; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Reject writable XUPnPD config files and application directories

- The XUPnPD tempfile publisher preserved group/world write bits from existing Lua configs, leaving root-consumed `common.lua` or `xupnpd.lua` writable after atomic replacement. Startup also did not validate the app root, generated-config directory, or copied `plugins`/`profiles` roots before root publication.
- The tempfile helper now accepts only existing regular files, rejects group/world-writable files with `EPERM` before allocating a stage, and preserves secure existing modes. Startup validates `/etc/storage/xupnpd` and its `config` child as trusted effective-UID-owned, non-group/world-writable directories; copied `plugins` and `profiles` roots receive the same check while exact low-storage ROM symlinks remain supported.
- Added a GNU89 regression for 0660 group-writable and 0606 world-writable destinations, requiring `EPERM`, unchanged last-good contents/modes, and no stage allocation. Updated the dedicated XUPnPD security workflow, startup checker and process-lifecycle source contract.
- Parent main SHA `a6d00d3717034d2ed76d3be1fdafd906ee37313b`: AI handoff #47712423812 PASS; MiniUPnP UDP #47712423713 PASS; NFQUEUE #47712423742 PASS; 802.1x #47712423692 PASS. Process lifecycle #47712153933 on its inherited source SHA failed at stale whitespace-sensitive `/etc/storage` assertion after all earlier regression steps passed; the C call spans multiple lines, and this slice normalizes the marker and adds further trust assertions. NVRAM #47712153861 PASS on PPP parent SHA `c349bb50de0c0041917ffc9fd53bb5cd55a6f9d9`. XY-C1 #47712153749 for that PPP SHA remained IN_PROGRESS at Build, TRX/artifact pending. Exact-head Actions for this commit are required. No local checkout, so GNU89/ASan/UBSan NOT RUN locally; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Restore mandatory end-of-session handoff checkpoint

- Exact AI handoff workflow #47712153694 on main SHA `c349bb50de0c0041917ffc9fd53bb5cd55a6f9d9` failed because `SESSION_HANDOFF.md` lacked the required `## Mandatory handoff checkpoint` heading and exact sentence `The checkpoint is mandatory; a document edit is conditional.` The source checker reported only that explicit contract failure.
- Restored the required checkpoint section and reconciled the handoff with exact PPP run #47712153781 PASS, process inventory #47712153715 PASS, AI handoff #47712153694 FAIL (documentation contract), and XY-C1 #47712153749 still IN_PROGRESS (Build running; TRX/artifact pending). This is documentation-only; no product source changed.
- Root dev_log.md contained 67 dated records before this entry and remains below the 120-record rotation threshold. Physical router L4 NOT VERIFIED.

---
## 2026-12-06 — Track PPP callback staging-file ownership across mkstemp failure

- `ppp_callback_state_file_publish()` unconditionally unlinked its mutable staging template on every failed publication. If `mkstemp()` returned `-1` after rewriting the template to a colliding pre-existing name, the failure path could unlink an unrelated file.
- Added an explicit `staged_created` ownership flag, set only after successful allocation; cleanup now unlinks only a stage created by this call. An injectable GNU89 regression rewrites the template to an existing sentinel, returns `EEXIST`, and verifies the generation is unchanged, the sentinel contents survive, and no stage is left behind. The WAN/DHCP workflow source contract pins the ownership ordering.
- Exact `wan-dhcp-callback-stability` Actions required; no local checkout, so local GNU89 test NOT RUN. Exact-source XY-C1 Build/TRX/artifact required for firmware L3. Physical router L4 NOT VERIFIED.
- DNSMasq commit `3c2438ddada7f5cd8ec913ab05b212233f8d714d`: lifecycle #47711569858 PASS, including the staged-file regression and inline source contract; AI handoff #47711569936 PASS; HTTPD #47711570046 PASS. XY-C1 #47711569947 remained IN_PROGRESS with Build running; TRX/artifact pending at last poll. OpenVPN commit `1035e05c8fb500a74e35ab00af5a29cd806d0c5a`: client-secret #47710889670 PASS and XY-C1 #47710889679 later completed SUCCESS with Build/TRX/artifact (L3 for that SHA only).

---
## 2026-12-06 — Align XUPnPD trusted-root integration contract

- Exact-head Process lifecycle run #47711569986 on source SHA `3c2438ddada7f5cd8ec913ab05b212233f8d714d` failed in the final Python integration checker: it still required the old non-trusted `xupnpd_config_directory_validate("/etc/storage")` call. Production `start_xupnpd_locked()` had already been hardened to validate both `/etc` and `/etc/storage` for effective-UID ownership and absence of group/world write access before creating the storage tree. The failure is stale source-contract coverage, not a failing C regression.
- Updated the checker to inspect the trusted validator's ownership/mode checks and its regression cases, and to require both trusted-root validations before storage-directory creation. The legacy marker is now explicitly rejected.
- On the same SHA, DNSMasq lifecycle run #47711569858 passed all steps, including the staged-file cleanup regression. NVRAM transaction audit #47711570031 passed. XY-C1 firmware validation #47711569947 remained in progress at the Build XY-C1 step; TRX verification and artifact upload were pending. No local checkout, so the full Python checker was not run locally. Exact-head Actions must validate this checker-only correction; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Do not unlink collision paths after DNSMasq backup mkstemp failure

- `dnsmasq_file_backup_create()` returned on `mkstemp(backup_path) == -1` without clearing the mutable template. Its rollback publisher then called `dnsmasq_file_backup_discard(backup_path)` as cleanup; if the failed allocator left a colliding existing pathname in the template, the caller could unlink that unrelated file. Snapshot-set creation has the same shared helper exposure.
- Added a narrow allocator seam and made the helper preserve the allocator errno while clearing `backup_path` before returning failure. Added a GNU89 regression through `dnsmasq_file_publish_with_rollback_ops()`: the injected allocator changes the template to an existing sentinel and returns `EEXIST`; wrapper cleanup must leave the sentinel and original destination intact while removing its owned staged file. Extended the lifecycle workflow's static contract to require clear-before-return ordering.
- Exact `dnsmasq-lifecycle` Actions required for the resulting SHA; no local checkout, so GNU89/ASan/UBSan NOT RUN locally. Exact XY-C1 Build/TRX/artifact still required for firmware L3. Physical router L4 NOT VERIFIED.
- Parent `1035e05c8fb500a74e35ab00af5a29cd806d0c5a`: OpenVPN client-secret workflow #47710889670 PASS, including both credential-staging and atomic-config ASan/UBSan regressions plus source contract; XY-C1 #47710889679 remained IN_PROGRESS with Build running and TRX/artifact pending at last poll. AI handoff #47710889749, HTTPD #47710889698 and NVRAM #47710889639 PASS. The `_eval` SHA `d53e45cc6fe421054667e8fa42165d47957a1e2a` has separate XY-C1 #47708769279 SUCCESS (Build/TRX/artifact) only for that source SHA.

---

## 2026-12-06 — Preserve unowned paths when OpenVPN mkstemp fails

- Both OpenVPN atomic writers passed a mutable `mkstemp()` template to their common cleanup path even when allocation returned `-1`. A failed `mkstemp` does not grant ownership of the mutated candidate path; after collision exhaustion, cleanup could unlink a pre-existing file that caused the final `EEXIST`.
- On allocator failure, both writers now clear the staged path before cleanup. Added injectable GNU89 regressions for the shared config writer and client-secret writer: the fake allocator mutates the template to a pre-existing sentinel and returns `EEXIST`; tests verify the sentinel survives, errno is preserved, and no false staged-file cleanup ownership is retained.
- Updated the OpenVPN source contract. Existing `openvpn-client-secret` workflow already compiles both regressions with GNU89, ASan/UBSan and runs the checker. Local compile/test NOT RUN (no local checkout); exact Actions and XY-C1 Build/TRX/artifact are required. Physical router L4 NOT VERIFIED.
- Parent SHA `774aac11a10dc1e035dcc0a761eb4711eb3d75f2`: XUPnPD #47710500739 PASS, AI handoff #47710500713 PASS, HTTPD #47710500770 IN_PROGRESS, XY-C1 #47710500888 IN_PROGRESS, NVRAM #47710502161 IN_PROGRESS; USB storage #47710500708 IN_PROGRESS. The older `_eval` source SHA `d53e45cc6fe421054667e8fa42165d47957a1e2a` has XY-C1 #47708769279 SUCCESS including Build/TRX/artifact (L3 for that SHA only).

---
## 2026-12-06 — Enforce trusted parent directories for XUPnPD storage

- XUPnPD root startup validated that `/etc/storage` was a real directory but did not check ownership or group/world write bits on `/etc` or `/etc/storage` before creating and publishing daemon Lua configuration. A writable storage root would permit an unprivileged process to replace config entries later consumed by the daemon.
- Added a validator matching the existing Firefly trusted-directory policy (real directory, effective-UID ownership, no group/world write), and require both parent and storage root to pass before modifying the tree. Added injected metadata regressions and a dedicated GNU89 ASan/UBSan/source-contract workflow.
- Local test NOT RUN (no checkout). Exact-head XUPnPD workflow and XY-C1 Build/TRX/artifact are required; hardware L4 NOT VERIFIED.

---

## 2026-12-06 — Accept MSD Lite final line exactly at fgets buffer capacity

- `msd_lite_config_write()` used `!feof(source)` to distinguish an overlong line after `fgets()`. A 511-byte unterminated final line exactly fills its 512-byte buffer without setting EOF, so a valid complete final line was incorrectly rejected with `EOVERFLOW`.
- Probe one byte when no newline is present: accept when the probe reaches clean EOF, reject when another byte exists, and propagate a source read error. Regression covers a 511-byte valid XML comment at EOF and a 512-byte oversized line while verifying last-good config preservation and stage cleanup.
- No local execution (no checkout). Exact MSD Lite host regression and XY-C1 Build/TRX/artifact Actions are required; router L4 NOT VERIFIED.

---

## 2026-12-06 — Reject hard-linked Samba transaction lock files

- The Samba transaction lock opener verified only regular-file type and effective-UID ownership before calling `fchmod(fd, 0600)`. A pre-planted hard-link alias to another same-owner inode could therefore make lock acquisition change permissions through the other pathname; a sticky `/tmp` directory does not itself guarantee a single-link inode.
- Require `st_nlink == 1` before changing the lock mode. Added a regression that hard-links a 0644 fixture into the lock path, verifies acquisition fails with `EINVAL`, and verifies the shared inode remains 0644. The Python source contract requires the link-count guard to precede `fchmod`.
- Exact Samba workflow on the resulting commit is required; no local checkout is available, so local GNU89 test NOT RUN. No router L4 claim.
- Related WAN empty-management-name fix `822a448a0ee89b2614fefbae368eb6f7138180e0`: WAN teardown #47686180522 PASS; XY-C1 #47686180396 passed Build, TRX verification and artifact upload for that exact SHA (L3 verified, not transferable to this commit). The separate `_eval` product SHA `d53e45cc6fe421054667e8fa42165d47957a1e2a` XY-C1 #47708769279 remains IN_PROGRESS at last poll, with Build running and TRX/artifact pending.

---

## 2026-12-06 — Reconcile exact-SHA verification and current handoff

- Updated SESSION_HANDOFF.md after checking live main f222d7663171057c527d5dbe562e521c791a3caf, exact Samba #47708830235 PASS, _eval #47708969355 PASS, shared-stdio #47708769195 PASS, HTTPD #47709040610 PASS, and AI handoff #47709104629 PASS.
- XY-C1 #47708769279 remains IN_PROGRESS on product SHA d53e45cc6fe421054667e8fa42165d47957a1e2a: Build was still running; TRX and artifact upload were pending. A separate later run skipped those firmware steps, so no firmware L3 claim is made. Hardware L4 remains NOT VERIFIED.
- Documentation checkpoint only; no product source changed. Root dev-log record count remains below the 120-record rotation threshold.

---

## 2026-12-06 — Restore mandatory context-exhaustion handoff rule

- AI handoff contract failed on 991878baf6be238079f75bcf660324dc93595933 and again on 81166e721529bdf1ea547f999f2539aeb8675857 because SESSION_HANDOFF.md omitted the required 'Before context exhaustion' instruction. Restored the explicit instruction to finish and commit the active safe slice and hand off exact SHA/test/CI state; also corrected the Samba run status to PASS.
- This is a documentation-contract fix only; product source is unchanged. The next exact-head AI handoff and HTTPD/Samba checks must pass. XY-C1 Build/TRX/artifact remains a separate firmware L3 gate.

---

## 2026-12-06 — Update HTTPD workflow's Samba stream-close contract

- HTTPD run #47708769230 on `d53e45cc6fe421054667e8fa42165d47957a1e2a` passed all preceding HTTPD, NVRAM, wireless and storage checks, then failed the Samba writer source contract because it still required the old inline `fclose(fp)` branch.
- The caller now uses `samba_config_file_close_segment(&fp)` to preserve earlier `ferror()` state before the staged file is scanned/reopened. Updated the cross-cutting HTTPD workflow contract to require that checked close at the correct boundary and reject the obsolete direct-close check; detailed helper behavior remains covered by the Samba workflow.
- Workflow-only contract update; no product C source changed. Exact-head HTTPD and Samba workflows must pass; XY-C1 Build/TRX/artifact remains separately required. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Normalize whitespace in _eval close-range source contract

- Exact _eval run #47708769331 passed its GNU89 ASan/UBSan policy executable, then failed the Python source checker. The production call intentionally wrapped its argument list onto a second line, but the checker collapsed whitespace to single spaces while expecting no space after the opening parenthesis.
- Normalize the selected child-body assertion by removing whitespace before matching the complete call. This aligns the static contract with valid multiline formatting; no product C source changed.
- Exact-head _eval Actions must pass again. Shared-stdio on `d53e45cc6fe421054667e8fa42165d47957a1e2a` was SUCCESS; Samba corrected-run and XY-C1 Build/TRX/artifact remain separate gates. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Correct Samba stream-error regression C character literal

- Exact Samba run #47708626949 caught a test-only compile error: the injected stream-error regression used a multi-character '\\0' literal under -Werror=multichar. Corrected it to the single-backslash C NUL literal '\0'; production source is unchanged.
- The exact failure was at compile step 3 before source-contract checks ran. The correction is atomic with handoff status; the Samba workflow must pass again on the corrected exact SHA.

---

## 2026-12-06 — Preserve execvp failure status and avoid child stdio flush

- After execvp() failed, _eval() called perror(argv[0]) and then exit(errno). Diagnostic output could change errno before exit, and exit() ran inherited stdio flush/atexit handlers from the forked child, potentially duplicating output buffered by the parent.
- Capture execvp errno (fallback EIO), restore it for perror(), then use _exit() with a bounded errno status. Existing errno-style child status remains for normal Linux errors; the child no longer flushes inherited stdio state.
- Extended the dedicated GNU89 ASan/UBSan policy regression for ENOENT, EACCES, errno==0 and out-of-range status mapping; source contract requires saved errno plus _exit and rejects exit(errno). Exact-head host and XY-C1 Build/TRX/artifact remain required; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Restore missing regex import in stdio source checker

- Exact shared-stdio run #47708416095 on source parent 69bd3c8 passed all five GNU89 sanitizer executables and earlier stdio source checks, then failed in the request-boundary checker with NameError: name 're' is not defined.
- The checker used re.search() in extract_int_function() but did not import the standard-library re module. Add the missing import; no product C source changes.
- Require a fresh exact-head shared-stdio Action to confirm request-size policy and every existing shutils regression plus the complete checker now PASS. Exact-source XY-C1 Build/TRX/artifact is separate; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Preserve Samba share-generation stream errors across segment close

- The per-share writer closed `fp` and reopened the staged smb.conf in append mode after each generated share section. It checked `fclose()` but not the stream error indicator; a previous ignored `fprintf()` failure could therefore be forgotten when close itself succeeded.
- Added a checked segment-close helper that captures `ferror()` before closing, propagates EIO when the stream error has no errno, and clears the caller's stream pointer. The caller now fails closed and discards the candidate; the active configuration is preserved. Injected-error host regression and source-contract checks are wired into the existing Samba workflow.
- No local checkout: local GNU89 test NOT RUN. Exact-head Samba and XY-C1 Build/TRX/artifact pending; hardware L4 NOT VERIFIED.

---

## 2026-12-06 — Correct stdio request checker regex

- Follow-up verification checked the exact-head stdio request guard and found the Python source check's raw-regex escaping did not match C function signatures. Corrected the checker expression to use single regex escapes; no product source changed.
- The request-size policy regression remains a GNU89 ASan/UBSan test. Re-run exact-head shared-stdio Actions; XY-C1 product source remains unchanged by this checker-only fix.

---

## 2026-12-06 — Guard int-returning stdio helpers against invalid and overflowing requests

- `safe_fread()` and `safe_fwrite()` accept `size_t` item counts and sizes but expose an `int` item-count result. Before this change they could cast an item count above `INT_MAX` into a negative/implementation-defined result, and `ret * size` pointer offsets depended on an unchecked product. Their unconditional retry-loop entry also called `clearerr()` for zero-item requests, unexpectedly clearing an existing stream error indicator.
- Added shared request validation for NULL stream/buffer, zero-length requests, item-count representability and `size * nmemb` overflow. Both wrappers now validate before stream activity, return zero immediately for zero-item requests, and cast only a proven-int-range item count.
- Added a GNU89 `-Wall -Wextra -Werror` ASan/UBSan regression for valid/zero-length requests, invalid arguments, `INT_MAX` overflow and multiplication overflow. Extended the shared-stdio CI path filters and XY-C1 source filter. The pure policy regression passed standalone in the working container; full firmware compilation was NOT RUN. Exact-head shared-stdio L2 and XY-C1 Build/TRX/artifact are still required. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Close all inherited _eval descriptors

- _eval previously closed only descriptors 3 through 255 before exec. Any inherited descriptor numbered 256 or higher remained open in the launched command unless its creator had independently set FD_CLOEXEC, leaking unrelated control or socket descriptors across exec.
- Read the process descriptor limit with sysconf(_SC_OPEN_MAX) before fork, then close the entire non-standard range in the child. Unknown limits use a bounded 65536 fallback; limits are clamped to INT_MAX and the historical minimum 3..255 cleanup is preserved.
- Extended the injected-close GNU89 ASan/UBSan regression to assert coverage through descriptor 299 and exercise low, normal, unknown and oversized limits. The dedicated _eval source contract now pins the sysconf and full-range close loop. Exact-head host and XY-C1 Build/TRX/artifact validation required; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Avoid retrying partial multi-byte stdio elements

- `safe_fread()` and `safe_fwrite()` retried EINTR by advancing only by the number of complete elements reported by stdio. For item sizes above one byte, stdio can consume or emit part of an element without including it in that count; retrying at the old element boundary can discard input bytes or duplicate output bytes.
- Restrict transparent EINTR retry to byte-sized elements, where the returned count is an exact byte offset. Multi-byte transfers now return the partial complete-element count and leave the stdio error visible to the caller rather than corrupting stream position.
- Added a GNU89 ASan/UBSan policy regression and source-contract checks for both wrappers; wired the policy header into shared-stdio and XY-C1 path filters. No local checkout is available, so local shell/compile execution was NOT RUN. Exact-head shared-stdio and XY-C1 Build/TRX/artifact are required; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Preserve fd2str allocation failure errno

- fd2str returned NULL after realloc failed, but closed the descriptor before returning and did not save/restore the allocation errno. Cleanup could overwrite the caller-visible cause.
- Preserve the allocator errno across buffer/descriptor cleanup, falling back to ENOMEM if libc supplied no errno. Extend the existing GNU89 regression and shared stdio source contract to pin that cleanup ordering.
- Host sanitizer and exact-head shared-stdio checks are required; the full firmware build is separately tracked by XY-C1. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Fail closed when _eval redirection setup fails

- `_eval()` logged a requested redirection `open()` failure and continued to `execvp()`; it also ignored both `dup2()` results. Commands could execute without their requested stdout/stderr capture, leaking output and returning the command's status instead of the redirection error.
- Added a tested redirection policy that preserves existing `>`, `>>` and plain-path flag semantics, validates empty targets, checks open/dup2/close and preserves the first failure errno. The child now exits before exec when setup fails.
- New GNU89 ASan/UBSan regression covers append/truncate/plain paths, open failure, each dup2 failure, close failure, standard-fd reuse and invalid target. Dedicated shared-stdio workflow and XY-C1 production header trigger added. Exact-host Actions and firmware Build/TRX/artifact still required; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Reject untrusted parents for private FRP credentials

- The FRP credential script is executed by the privileged boot path. A 0700 file and single-link inode are not sufficient when group/other users can write its parent directory and replace the pathname after validation.
- Before creating, repairing or accepting the sensitive FRP script, validate both `/etc` and `/etc/storage` as real directories owned by the current privileged writer and reject group/world-writable modes. This follows the existing Firefly configuration-directory trust boundary.
- Added fault regressions for writable parent and storage-root directories, wired the complete copyscripts/CA/storage shell regression into the FRP lifecycle workflow, and extended its source contract. No local checkout is available, so local shell execution was NOT RUN; exact-head Actions are required. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Make chomp safe for empty and one-byte strings

- The public `chomp(s)` macro formed `s + strlen(s) - 1`, which is before the object for an empty string; its `c > s` guard also left a one-byte CR/LF string untrimmed.
- Replaced the statement-expression macro with a single-evaluation inline helper that treats NULL/empty input safely and removes trailing CR/LF while length is nonzero. Added GNU89 ASan/UBSan regression for empty, NULL, one-byte LF/CR, repeated suffixes, internal line breaks and ordinary strings.
- Standalone sanitizer regression passed locally. Exact-head shared-stdio and XY-C1 Build/TRX/artifact validation remain required; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Continue fd2str reads after short positive results

- `fd2str()` treated every `read(2)` result smaller than the requested chunk as EOF. POSIX permits short positive reads before EOF (for example, pipes and some special files), so `file2str()` could return truncated content.
- Changed the loop to finish only when `read(2)` returns zero. Added a small GNU89 policy and ASan/UBSan regression distinguishing short positive progress, negative errors and clean zero-byte EOF; extended the shared-stdio checker/workflow and XY-C1 production header triggers.
- Standalone GNU89 sanitizer test passed locally. Exact-head shared-stdio host Actions and XY-C1 Build/TRX/artifact are required for this product SHA; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Normalize text-comparison source-contract whitespace

- Preflight review found the new shared-stdio checker compared a compacted multiline call against a marker that omitted the space left after the opening parenthesis. The production call is valid and correctly passes the streams and buffers; the checker marker was unnecessarily formatting-sensitive.
- Normalize whitespace after opening parentheses before the call-site assertion so equivalent multiline and single-line calls satisfy the same contract. No product code or regression behavior changed.
- Exact shared-stdio run #47706185217 on parent `bd87d0d` must still be checked; the checker correction triggers a new exact-head run. XY-C1 validation remains required for the product source. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Distinguish text-file read errors from equality

- `compare_text_files()` treated two NULL `fgets()` results as equal without checking either stream's error flag. Two directories or two unreadable streams therefore produced a false “identical” result instead of an I/O failure.
- Added a bounded stream-comparison policy that returns 0 only for simultaneous clean EOF, 1 for content mismatch, and -1 with a preserved/normalized errno for read errors. The public wrapper now propagates open, read and close failures and validates null paths.
- Added GNU89 `-Wall -Wextra -Werror` ASan/UBSan regressions for equal/different files, two simultaneous directory-read errors, invalid stream arguments and buffer bounds; extended shared-stdio and XY-C1 workflow path filters. Host L2 and exact-source XY-C1 Build/TRX/artifact remain required; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Propagate early timezone mapping failures

- Follow-up review of the new status-returning `time_zone_x_mapping()` found that `nvram_convert_misc_values()` still discarded its return value. Its caller treats a nonzero setup result as fatal, but the ignored call let an NVRAM-read, NVRAM-publication or `/etc/TZ` write failure pass the early boot gate; the later timezone application path only records an incomplete-service status and continues.
- Capture the mapping status and return it immediately on failure. Extend `scripts/check_timezone_env.py` so the exact early-setup call must be assigned to `status` and returned before the function's success path.
- Exact-head timezone regression and XY-C1 Build/TRX/artifact validation are required for this source correction. No local checkout is available; local compilation was NOT RUN. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Make legacy timezone alias mapping fail closed

- Found `time_zone_x_mapping()` ran before RC and PID 1 checked-read gates but used `nvram_safe_get("time_zone")`, silently converting backend errors to empty, truncating a 32-byte source, and ignoring `nvram_set("time_zone_x")` and `/etc/TZ` mirror failures. The following checked read could validate a value the mapper had just corrupted.
- Replaced it with a checked NVRAM read, pure bounded policy preserving legacy aliases and dot/underscore normalization, checked NVRAM publication and checked `fput_string` mirroring. RC startup skips TZ/libc/kernel publication on mapping failure; the recovery shell omits TZ and skips its follow-on read on failure.
- Added GNU89 `-Wall -Wextra -Werror` ASan/UBSan tests for aliases, normalization, missing/error reads, untouched destinations and overlong values. Extended timezone and XY-C1 path filters. No local checkout; local compilation was NOT RUN. Exact-head timezone L2 and XY-C1 Build/TRX/artifact required. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Normalize chpasswd wait status into errno

- `system()` returns a waitpid-encoded child status, not an errno. `change_passwd_unix()` previously propagated values such as 256 for child exit(1) into its status and global errno; signal termination could likewise expose a non-errno value to the account transaction caller.
- Added a shared policy helper that preserves errno only when `system()` itself returns -1 and maps every nonzero child wait status to EIO. The GNU89/ASan/UBSan passwd-policy regression covers success, nonzero exit, signal termination, execution failure with errno, and errno-less execution failure; the source checker pins the caller/helper/test contract.
- This modifies firmware C source and a shared policy/test already watched by the XY-C1 workflow. Exact-head shared-lock Actions and XY-C1 Build/TRX/artifact are required; no local checkout is available, so local compilation was NOT RUN. The prior account-lock firmware L3 was verified on source SHA `783371c6`, not this new source change. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align HTTPD account validation with shared lock wrapper

- HTTPD run #47702915994 on 7b021dafe3748dad37b1f8ac7a355a95d6897191 reached the Samba and Unix account identity boundary checker, then failed because it extracted recreate_passwd_unix_snapshot() as the underlying implementation; that public wrapper now only takes the cross-process account lock and delegates to recreate_passwd_unix_snapshot_locked().
- Updated the static contract to inspect the locked implementation for account-name validation and separately verify that the public wrapper acquires the shared lock before delegation and releases it afterward.
- Process run #47703144982 on the same parent was still in progress during lifecycle inventory. Samba transaction run #47702703801 passed on ed94ff4. XY-C1 #47702114348 on product SHA 783371c6 had Build, TRX and artifact steps all SUCCESS; overall workflow conclusion was still being rechecked. No local build; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align IGMP proxy staging-cleanup integration contract

- Process lifecycle run #47702508756 on 4cff919a0368b98713095ab3bf72dfcbd0ff35fb reached the shared-library integration contract after the Unix account publisher check passed, then failed because the Process checker still expected raw unlink(temporary_path). The IGMP publisher now uses config_file_unlink_staged(path), clears the path only after successful cleanup, and retains the stage path when persistent cleanup fails.
- Updated the static contract to check the shared bounded-unlink helper, path clearing, transient EINTR retry and persistent EACCES retained-stage regression. The existing regression asserts last-good configuration preservation and the retained file remains accessible until recovery succeeds.
- This change is checker-only; no product code or regression implementation changed. The exact-head Process workflow must confirm the updated contract. Account-lock host L2 passed on source SHA 783371c62270bb90ea4db7706af0a596b83ec44b; XY-C1 Build/TRX/artifact was still pending on that source. Physical router L4 NOT VERIFIED.

---

## 2026-12-07 — Align Samba transaction durability checker with locked account helper

- Samba run #47702346514 on `b5b818031b44ee54444bf9c228293aa80683fe69` passed its inline Samba publication/lifecycle checks, passdb/ACL/account parity checks, and paired-transaction directory durability check. It then failed in the separate `scripts/check_samba_transaction_durability.py` at line 245 because that checker still searched for the old public `recreate_passwd_unix_snapshot()` wrapper, while `run_samba` correctly calls `recreate_passwd_unix_snapshot_locked()` under the shared account lock.
- Updated that one source marker. The Samba workflow already watches this checker, so the exact-head Samba rerun is automatically triggered. No production source or test implementation changed.
- HTTPD run #47702508707 on 4cff919a0368b98713095ab3bf72dfcbd0ff35fb independently failed at the trust-boundary checker because it still expected the public snapshot call. This follow-up aligns that assertion with the locked helper and verifies account-lock-before-Samba-lock ordering and reverse-order release; the workflow watches .github/workflows/**, so a new exact-head HTTPD run is triggered. No product source changed.
- On `4cff919a0368b98713095ab3bf72dfcbd0ff35fb`, AI handoff docs, workflow-size guard, MiniUPnP descriptor/UDP/NFQUEUE gates and 802.1x safety passed; Process lifecycle remained in progress and HTTPD failed on its separate security gate. XY-C1 on the account-lock product SHA `783371c62270bb90ea4db7706af0a596b83ec44b` remained in progress (Build running; TRX/artifact pending). L3 not closed yet; physical router L4 NOT VERIFIED.

---

## 2026-12-07 — Align process lifecycle account contract with the locked snapshot implementation

- Exact-head Process run #47702114383 on `783371c62270bb90ea4db7706af0a596b83ec44b` failed in its Unix account bootstrap source contract. The old checker extracted the public `recreate_passwd_unix_snapshot()` wrapper as the implementation body and therefore could not find the temporary-file, rollback and finalize operations now correctly kept in `recreate_passwd_unix_snapshot_locked()`; it also expected Samba to call the public re-locking wrapper.
- Updated the process workflow contract to inspect the locked implementation, assert boot acquires the shared account lock before NVRAM snapshotting, and verify Samba calls the locked helper while releasing its outer lock after its own transaction lock. Added explicit source paths to the workflow trigger list.
- Exact-head shared POSIX file-lock workflow #47702114355 passed both new tests; Samba workflow contract was corrected in #b5b8180 and awaits its exact-head rerun. XY-C1 for account-lock source SHA `783371c62270bb90ea4db7706af0a596b83ec44b` was still pending at last observation. XUPnPD L3 remains SUCCESS on separate product SHA `adfbb1db`. Physical hardware L4 NOT VERIFIED.

---

## 2026-12-07 — Update Samba source contract for the shared account transaction lock

- Exact-head SHA `783371c62270bb90ea4db7706af0a596b83ec44b`: shared POSIX file-lock workflow #47702114355 SUCCESS, including the GNU89/ASan passwd temporary-file regression and new account-publisher lock-order checker; AI handoff documentation run #47702114177 SUCCESS.
- Samba share config run #47702114294 compiled and passed its C config-publication regression, then failed its inline Python contract because four assertions still searched for the old public `recreate_passwd_unix_snapshot()` entry point. The Samba caller now correctly uses the explicit already-locked helper; updated all four markers and strengthened the contract to check account-lock acquisition before journal/NVRAM snapshot work and release after the Samba lock.
- Process lifecycle #47702114383 remained IN_PROGRESS at its inventory step and XY-C1 #47702114348 remained IN_PROGRESS at its cross-build step. The new Samba workflow result must be checked on the amended SHA. Physical router L4 NOT VERIFIED.

---

## 2026-12-07 — Serialize boot and Samba Unix account database publication

- Source review found two independent publishers of `/etc/passwd` and `/etc/group`: PID 1 boot provisioning (`recreate_passwd_unix(1)`) and Samba's four-file passdb/config transaction (`run_samba`). Samba's rollback journal snapshots the Unix account files before its existing snapshot-rebuild call. Without a common outer lock, concurrent boot/hotplug callbacks could interleave multi-file renames or rollback with that journal and restore a stale account generation.
- Added one shared `file_lock` tag. Boot provisioning acquires it before reading its NVRAM account generation and holds it through passwd/group/shadow publication. The public snapshot API also locks independently; Samba acquires the shared lock before its journal/snapshot and calls the documented already-locked helper, releasing only after Samba transaction recovery/commit and its own lock release.
- Extended the shared file-lock Actions gate with the passwd temporary-file regression and a brace-aware source contract checking lock acquisition order, locked call sites and release paths. The existing file-lock regression already verifies cross-process blocking.
- No local checkout is available; local compilation was NOT RUN. Exact-head Actions must validate the GNU89/ASan regression and source contract. XUPnPD L3 for source SHA `adfbb1dbad8fe14d1c4b7d36f0d6dd5666e63bef` is SUCCESS (Build, TRX and artifact); host L2 passed on source-equivalent SHA `f9735d4e39a182eaa05861103a8b98e84779bc13`. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — IGMP proxy config cleanup now exposes unreaped staging files

- Updated `igmpproxy_config_publish()` to use the shared bounded EINTR-aware staged-file unlink helper. The publisher preserves its primary write/fsync/rename error and last-good live config; if cleanup still fails it returns the allocated recovery path and a separate cleanup status instead of silently discarding the filename.
- Updated the production IGMP proxy startup caller to log the retained temporary path/status and release the returned allocation. Regression coverage injects transient unlink EINTR and persistent EACCES; it checks bounded retry, original errno, retained-file existence, and unchanged last-good config. Source commit: `651946446a6f8695ea0d9443c85ad1891bcf1327`.
- Follow-up checker fixes: `3c26e853625b6f2fca8a54c91823b978eb05dec9` and `86ea9bc22b7cef42211834814beb8c5234f2b26d` updated the IPTV/UDPXY source contracts; `da64843ea2c921f61b3700863143a7cb11ff3d81` aligned their whitespace normalization; `d27b977e0e94d42105139d67e2d759ddceb79445` corrected the Process Lifecycle integration checker to assert the new four-argument API and retained-path recovery logging. The prior Process Lifecycle run #47701071700 failed on the obsolete two-argument source assertion, not on a C test/build failure.
- Exact-head Actions for the latest main commit `d27b977e0e94d42105139d67e2d759ddceb79445` must be rechecked before claiming the checker fix passes (latest associated run observed: #47701522270). XY-C1 production build evidence for source SHA `651946446a6f8695ea0d9443c85ad1891bcf1327` / run #47700474971 was not confirmed as fully passing Build + TRX + artifact in this checkpoint; L3 remains NOT VERIFIED pending exact-run evidence. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-07 — Align XUPnPD source markers with bounded syscall wrappers

- Static preflight found that the EINTR hardening changed the policy call sites to `xupnpd_config_directory_*_with_retry()`, while the checker still expected the old raw `fstatat()` call and macro invocations with caller-local names. Replaced those stale markers with the actual compact source expressions and all wrapped call sites; the production header and C regression are unchanged.
- Product commit `adfbb1dbad8fe14d1c4b7d36f0d6dd5666e63bef` had WAN route run #47699988319 queued and XY-C1 run #47699988342 in progress when this correction was prepared. The new exact-head workflows must be checked independently; no result transfers between SHAs.
- No local checkout is available; local compilation and source-check execution were NOT RUN. This is checker-only; L3 still requires the product commit's exact XY-C1 Build/TRX/artifact result. Router L4 NOT VERIFIED.

---

## 2026-12-07 — Bound EINTR retries in the XUPnPD staged-tree durability walk

- The recursive sync helper used raw `openat`, `fstatat`, `fstat` and `readdir` calls. A transient signal interruption could abort config publication even though each operation is read-only and safe to retry. Added eight-retry bounded wrappers for all four tree-walk operations; non-EINTR errors and persistent interruptions still fail closed, so incomplete trees are never published.
- Added GNU89/ASan/UBSan regressions injecting one EINTR into each operation and requiring publication to recover, plus persistent `fstatat` EINTR proving the retry bound, staging cleanup and no-publish behavior. Updated the production source contract to require the wrappers and both regressions.
- `wan-route-status.yml` already compiles/runs this standalone policy test and watches the source header, test and checker for push and pull_request. XY-C1 explicitly watches the production helper header after commit `03e8f27fe1f9645ea40e49d5c2b1b1798ad08714`.
- No local checkout is available; local compilation was NOT RUN. Exact-head host Actions and XY-C1 Build/TRX/artifact are pending after this production-source commit. Physical router L4 NOT VERIFIED.

---

## 2026-12-07 — Ensure XY-C1 watches the XUPnPD recursive sync production header

- The compact XUPnD checker failure was fixed in parent `22b9f339d7bec00018e5b6b735df593394dade1b`: the redundant whitespace-sensitive marker loop was removed without weakening normalized source assertions. Exact WAN route push #47699213474 passed on that SHA, including the XUPnPD directory-copy C regression.
- Parent `ae9f61f7af63fdea1d4d9cead795d959f44b1ca6` adds a fault-injected FIFO case proving special files fail closed and are discarded before publication. Its exact-head WAN route #47699379486 and XY-C1 #47699379495 were in progress at the time of this checkpoint.
- `xupnpd_config_directory_copy_policy.h` is a production header included by `net.c`; a header-only change can bypass the XY-C1 trigger unless the path is listed explicitly. Added it beside the existing XUPnPD config header in the XY-C1 production-input allowlist. The WAN route workflow already covers the policy header/test for push and pull_request.
- THIS COMMIT changes only the XY-C1 workflow path filter and continuity records; no firmware source or test implementation changed. No local checkout is available, so local commands were NOT RUN. Product-source baseline remains `ba62bf6ce21629bac3913b3ca03e062c5ebed8cb`. Router hardware L4 NOT VERIFIED.

---

## 2026-12-06 — Preserve WAN6 teardown recovery identity and reconcile unknown WAN PVID state

- Native WAN6 startup cleanup retained kernel/client state when a partially-started DHCPv6 client could not be stopped, but could return before publishing `ifname6`. The next teardown could then lack a recovery handle. Commit `8119da39cb8df5a542f905008b9e11e0e49fa9b7` adds a validated best-effort identity publication before the safety-preserving early return, restores the original stop errno, and adds success/NVRAM-write-failure policy regressions. WAN IPv6 native route rollback #47694845667 and DHCP callback #47694845634 passed.
- Switch PVID behavior was further tightened in `713a66363ca1a8f833cddbc87fbe2395f266ac96`: an unreadable pre-change PVID aborts before VLAN mutation; an unreadable post-change PVID forces WAN reconciliation while preserving the sample error. Switch CLI #47695137138 and WAN route status #47695137115 passed. WAN DHCP callback #47695137216 and process inventory #47695137117 also passed.
- HTTPD's broad source-contract workflow still asserted the previous PVID behavior. The checker was updated through `ec81e066`, `2a92f6da`, and `7078147c`; the exact HTTPD run #47695700280 passed on the checker-only descendant `7078147c5547818c9e9cf09c1089ed8578c3b8d2`. AI handoff #47695700327 and workflow-size guard #47695700281 passed there too.
- XY-C1 build run #47695137098 remains in progress on production SHA `713a66363ca1a8f833cddbc87fbe2395f266ac96`: Build step active; TRX verification and artifact upload pending. L3 is NOT VERIFIED; router L4 is NOT VERIFIED.

---

## 2026-12-06 — Allow WAN teardown when the manual interface name is empty

- The WAN stop caller preserves a checked empty `ifname` as the legacy “unconfigured” value, and `wan_teardown_select_interfaces()` accepts it. The later `wan_teardown_ifdown_interfaces(man_ifname, IFNAME_WAN, usbnet_ifname, ...)` preflight nevertheless rejected the empty management name before attempting required canonical WAN and optional NDIS interface teardown.
- Relaxed only the management-name precondition; `wan_ifname` and callback remain mandatory. The existing loop skips NULL/empty names and de-duplicates non-empty targets.
- Added GNU89 regression coverage for NULL/empty management names, ensuring canonical WAN and optional USB interfaces still go down; invalid WAN names and missing callbacks remain rejected. Extended the WAN teardown workflow source contract. Exact-head Actions pending; router L4 NOT VERIFIED.

---

## 2026-12-06 — Revalidate raced FRP credential destinations before chmod

- Exact main `af4caf6da09219c3823f0df60143b0845b806e06` host/source-contract Actions passed: USB modem #47683735726, Firewall Startup #47683735819, AI handoff #47683735664, HTTPD #47683735672, Process inventory #47683735703, WAN DHCP #47683735751, WAN route #47683735722, 802.1x #47683735724, MiniUPnP select #47683735704, UDP #47683735684 and NFQUEUE #47683735717. IPv6 checker had already passed on #47683532144 at `0284445c`. XY-C1 #47683735651 was still building; TRX and artifact steps had not started, so this SHA is not L3-verified.
- P2 review found an EEXIST race in `seed_storage_file()`: after the initial absent-target check, another writer could publish a regular hard link before the exclusive `ln`; the concurrent-winner branch then called `chmod 0700` without repeating the existing owner/nlink guard. Since chmod follows hard links, this could change permissions on another inode name.
- The concurrent-winner path now repeats current-UID and single-link checks before chmod. A fault-injected shell regression covers a safe concurrent regular file (accepted/private) and a concurrent external hard link (rejected, outside inode mode/content unchanged); the AliDDNS checker enforces validation-before-chmod ordering. Exact new-head Actions pending; router L4 NOT VERIFIED.

---

## 2026-12-06 — Correct FTP checker spacing and restore mandatory handoff contract

- Exact checker-sync commit `0284445c` made the IPv6 service-type workflow PASS. USB modem and Firewall Startup advanced past the previous stale helper signature, then failed because the new FTP policy assertions omitted the source's spaces after commas and around comparison operators; the checker compacts whitespace to single spaces.
- The AI handoff workflow also caught that the replacement handoff omitted required current-state/anti-churn headings and the exact mandatory end-of-session checkpoint rule. Restored the protocol-required structure and retained live state, first action and no-fabrication boundaries.
- This is a checker/handoff correction only; FTP production code and OpenVPN staged unlink are unchanged. Exact-head reruns pending; firmware L3/L4 NOT VERIFIED.

---

## 2026-12-06 — Synchronize FTP and OpenVPN IPv6 source contracts with staged APIs

- Exact `310f17c0` `vsftpd-config` run #47683067494 passed. Firewall Startup #47683067477 and XY-C1 #47683067498 reached and passed their earlier C regressions, then failed in `scripts/check_modem_wan_start_status.py:1530`: it still expected the old one-argument FTP state helper and duplicated UNKNOWN errno handling.
- IPv6 workflow #47683067698 passed the GNU89 IPv6 service-type, WAN teardown and PPP option regressions, then failed in `scripts/check_ipv6_service_type_status.py:419` because it expected raw `unlink(tmp_ovpn_conf)`; production already uses `config_file_unlink_staged()` and includes `config_file_sync.h`.
- Updated both source contracts to require the current bounded/staged unlink and two-argument FTP errno-preserving helper, reject the obsolete raw unlink/manual errno path, and assert the new EACCES/UNKNOWN policy cases. No production behavior was weakened or changed in this checker-only repair.
- Parent `6b911ece` exact runs had USB modem, IPv6 and Firewall Startup failures plus XY-C1/storage/process work in progress; diagnose the independent USB modem failure after this checker synchronization. Host checks do not imply firmware L3; router L4 NOT VERIFIED.

---

## 2026-12-06 — Make system-time staging cleanup EINTR-safe

- `storage_save_time()` writes the time snapshot through a same-directory `mkstemp()` file and rolls back on write/fsync/close/rename failure. Its failure path still used a one-shot ignored `unlink(temp_path)`, so an interrupted cleanup could strand a stale private staging file with no diagnostic.
- Replaced that removal with `config_file_unlink_staged()` (bounded EINTR retries and idempotent ENOENT). Non-retryable cleanup failure is now logged, but the original storage/write error is restored before returning so rollback does not mask the primary failure.
- Extended `check_storage_safe_remove.py` to require helper use, no raw unlink, error reporting, and primary-errno ordering. The existing Storage hotplug workflow already watches `rc.c`, runs this source checker, and compiles/runs the shared unlink fault-injection regression under ASan/UBSan. Exact-head Actions pending; hardware L4 NOT VERIFIED.

---

## 2026-12-06 — Recheck FTP absence before aggregate storage firewall refresh

- `stop_stor_apps()` trusted the FTP absence sample taken by `stop_ftp_locked()`, then stopped other storage daemons before rebuilding global firewall/UPnP state. A respawn during that interval could let eject callers proceed on stale evidence and disturb a live FTP service during the broad refresh.
- Added a final `is_ftp_run()` sample immediately before the aggregate `restart_firewall()`; RUNNING, UNKNOWN or invalid state now blocks the refresh and fails storage stop so hotplug/safe-eject callers abort and roll back. UNKNOWN preserves the actual procfs probe errno.
- Stop-group/firewall failures retain the first observed errno. Extended the GNU89 FTP policy regression and vsftpd source contract for final-state, errno and order behavior. THIS COMMIT exact-head Actions pending; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Rotate the root development log without dropping records

- The pre-rotation root `dev_log.md` contained 121 complete dated records (blob `945c2de1f95cbaedfa94885752127e6770a01ecf`). The oldest 101 complete records were moved verbatim, oldest first, to `docs/dev-log/2026/12/part-063.md` (UTF-8 122424 bytes; Git blob `d8588f8d8f00d0e087c1a3f01d43d4d22851241d`). The newest 20 complete records remain in the root window.
- Updated `docs/dev-log/INDEX.md` with the exact shard count, byte size and Git blob SHA. The root window is now below the 120-record rotation threshold; the AI handoff documentation validator is expected to pass this governance gate.

---

## 2026-12-06 — Align QMI hotplug source contracts with retry-safe CID removal

- Exact `828e6e14` USB modem WDM/NDIS workflow #47682245504 failed only in its inline discovery/NDIS checker: line 356 still searched `unlink(QMI_CLIENT_ID)` after the WDM REMOVE path had moved to `config_file_unlink_staged(QMI_CLIENT_ID)`.
- Exact `828e6e14` storage hotplug #47682245465 independently failed at line 103 of its embedded caller-graph checker for the same stale raw-unlink token. Updated both to require the bounded helper, reject raw CID unlink, and retain the pre-existing invalid-action guard ordering. `828e6e14` NVRAM audit #47682245559 PASS; its process inventory run #47682245480 PASS; the fail-closed process workflow is still running at this point. XY-C1 build run #47682245454 was in progress, so no hardware-level claim.
- This is source-contract-only for the QMI implementation already committed as `828e6e14`; shared helper runtime/fault injection remains covered by the storage-host regression. Hardware L4 NOT VERIFIED.

---

## 2026-12-06 — Align process-lifecycle workflow with retry-safe printer PID cleanup

- Exact `99bd5df4` process-lifecycle fail-closed run #47681809629 passed the earlier inventory steps but failed in its inline `Verify USB printer daemons require confirmed post-exec readiness` contract: it still required raw `unlink(pid_file)` and ordered the fork around that obsolete token.
- Updated the inline contract to require the shared bounded unlink helper, reject raw PID unlink, preserve the process-presence gate → helper cleanup → fork order, and assert the shared EINTR fault-injection test is present. Production code unchanged; this closes the second checker drift for the same 99bd5df4 code change.
- On exact `828e6e14`, Process lifecycle inventory #47682245480 PASS, HTTPD #47682245586 PASS, WAN DHCP #47682245475 PASS, AP/router #47682245484 PASS, WAN teardown #47682245592 PASS, PPP #47682245464 PASS, detect_link #47682245478 PASS, 802.1x #47682245602 PASS, select/UDP/NFQUEUE/AI/workflow-size PASS. USB modem #47682245504 still failed and is under investigation; USB storage #47682245465, NVRAM #47682245559, process fail-closed #47682245466, XY-C1 #47682245454 were pending at this checkpoint. Hardware L4 NOT VERIFIED.

---

## 2026-12-06 — Make QMI CID marker teardown EINTR-safe

- Two QMI teardown paths still removed the same CID identity marker with raw one-shot `unlink(QMI_CLIENT_ID)`: module reload's `remove_qmi_client_id_marker()` and WDM hotplug's exact-owner REMOVE reconciliation. A transient EINTR could abort module cleanup or leave the owner tuple partially retired even though the marker could safely be removed.
- Both paths now use `config_file_unlink_staged()`. WDM's existing fail-closed owner gate, global QMI session lock, status mapping and post-unlink CID/PDH verification remain in the same order; non-retryable errors still preserve recovery state. Added source contracts for the lock/gate/helper/status/verification ordering and ensured the shared EINTR fault-injection regression is tracked.
- USB-printer stale PID retry change is in `99bd5df4`; its first exact USB modem run `#47681809733` failed only because `check_usb_printer_nvram.py` expected raw `unlink(pid_file)`. The follow-up checker fix is in `aadb2dcc`. Exact QMI CI pending at this commit. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align USB printer checker with retry-safe PID cleanup

- Exact `99bd5df4` USB modem identity workflow #47681809733 reached `check_usb_printer_nvram.py`, then failed because its launcher ordering assertion still searched for raw `unlink(pid_file)` after the production stale-PID cleanup had moved to `config_file_unlink_staged(pid_file)`.
- Updated the checker to require process-presence gate → bounded unlink helper → fork order, reject raw unlink, and ensure the shared helper retry limit plus injected unlink regression remain present. This is checker-only; production cleanup was already committed in `99bd5df4`.
- Exact `99bd5df4` storage hotplug #47681809726, NVRAM audit #47681809713, XY-C1 #47681809730, HTTPD #47681809622 and process-lifecycle jobs #47681809629/#47681809618 were still in progress at the last poll; storage workflow validation #47681809621 PASS. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Retry USB printer stale-PID cleanup after EINTR

- `start_usb_printer_daemon()` already refuses to remove a live PID marker until the process inventory is complete and ABSENT. Once that safety gate passed, it used a one-shot `unlink(pid_file)`: a transient EINTR needlessly aborted an otherwise safe printer daemon start.
- Routed stale PID removal through `config_file_unlink_staged()`. ENOENT remains idempotent; non-retryable errors still prevent the fork and preserve the original error. Added storage workflow source assertions to retain the process-inventory → safe cleanup → fork order and require no raw PID unlink.
- Storage-hotplug CI now also compiles/runs the shared injected unlink retry regression under ASan/UBSan and tracks its header/test in push and PR filters. Exact-head Actions pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Finish HTTPD embedded VPN lease cleanup contract migration

- Exact `ef127fcc` HTTPD Security #47681328385 passed its earlier lease-prune check after the first workflow correction, then reached a second legacy assertion in the same embedded Python checker: it still required raw `unlink(VPN_SERVER_LEASE_FILE)` in `clear_vpns_lease_file()`.
- Updated this second assertion to require bounded helper removal for both the OpenVPN PID marker and VPN lease snapshot, and forbid raw `unlink()` inside the locked clear function. This matches the implementation's locked marker order and prevents the source contract from regressing to one-shot cleanup.
- Exact `ef127fcc` NFQUEUE #47681328363 PASS; workflow-size guard #47681328294 PASS; AI handoff contract #47681328282 PASS. HTTPD Security failed only at this second stale assertion. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Update HTTPD workflow VPN lease-pruning contract

- Exact `3d1176ef` HTTPD Security #47680937951 failed at `Check VPN server lease pruning fails closed`, because its embedded source checker still demanded raw `unlink(temp_path)` after `vpns_prune_lease_file()` had moved to the shared bounded EINTR cleanup helper.
- Updated that embedded contract to require `config_file_unlink_staged(temp_path)`, forbid the raw unlink, and verify the shared helper's retry limit plus syscall-injected regression test. The workflow already watches all RC source and workflow paths.
- Exact `319feca0` starts fresh VPN lifecycle/OpenVPN credential runs after related checker updates; HTTPD Security was queued at last check. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align all OpenVPN cleanup source contracts with bounded unlink

- Exact `3d1176ef` Actions exposed three checker regressions from the new helper migration: OpenVPN lifecycle still expected raw hook/PID/lease/export-temp unlinks; OpenVPN credential checker evaluated `lease_clear` before defining it; and its RC clear contract likewise still referenced raw unlink.
- Updated the lifecycle checker expectations for server/client hook teardown, OpenVPN PID/lease marker clear, and previous client-export temp cleanup to `config_file_unlink_staged()`. Moved the no-raw-unlink assertions below both actual function-body extractions in the credential checker, avoiding the earlier `NameError`.
- Exact `3d1176ef`: process inventory SHA job #47680937960 PASS; VPN lifecycle #47680938038 FAIL only at stale `unlink(vpns_scr)` assertion; OpenVPN credential #47680937968 FAIL only at checker `NameError`; HTTPD auth #47680937951 also failed at an independent VPN lease-pruning checker assertion. New exact-head CI pending after these checker fixes. Router L4 NOT VERIFIED.

---

## 2026-12-06 — Complete EINTR-safe VPN temporary and marker cleanup contracts

- The exact `2d075f2e` VPN-server workflow exposed a malformed compiler continuation in the newly added shared unlink test step: the shell received a literal backslash argument. Rewrote the compile/run commands as single lines.
- The same exact SHA OpenVPN credential workflow found stale source-contract assertions expecting raw `unlink()` calls after the new helpers were adopted. Updated the client hook, OpenVPN lease clear, and RC lease clear expectations to the bounded helper; the next exact SHA will rerun both workflows.
- Also routed `vpns_prune_lease_file()` failure cleanup of its `/tmp` staged lease snapshot through `config_file_unlink_staged()`, and added an integration assertion. This retry is cleanup-only: the original lease operation errno remains restored before returning.
- Exact `1866cc21` VPN workflow was still running its initial OpenVPN unit steps at the last poll; its compile step is expected to fail until this workflow correction. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Apply bounded unlink retry to OpenVPN cleanup paths

- The VPN lease clear now uses `config_file_unlink_staged()` for the PPP/OpenVPN lease marker paths. Review of the OpenVPN-specific restart/stop path found the parallel `openvpn_server_lease_clear()` still performed one-shot raw unlink for the PID marker and lease snapshot; the script hook removals and stale client-export cleanup did too.
- Routed all five OpenVPN unlink operations (server/client hook scripts, PID marker, lease snapshot, and prior export config) through the shared bounded EINTR helper. The server lease PID-before-snapshot ordering and lease-lock scope are unchanged.
- Extended `check_vpn_server_lifecycle.py` to reject any raw `unlink(` in `vpn_openvpn.c`, require all five helper calls, and enforce the locked lease-marker order. The VPN workflow already compiles/runs the shared syscall-injected EINTR regression from the previous slice. Exact-head Actions pending; physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Make VPN lease marker cleanup EINTR-safe

- `clear_vpns_lease_file()` validated the persistent lease inventory, removed peer routes and held the shared lease lock, but then performed raw one-shot `unlink()` calls for the OpenVPN PID marker and lease snapshot. A transient `EINTR` aborted the clear/restart even though the files were safe to remove, leaving stale identity state.
- Switched both removals to the shared `config_file_unlink_staged()` bounded EINTR helper. The existing order is preserved: peer cleanup first, then OpenVPN PID marker, then lease inventory, all before releasing the lease lock; a non-retryable failure still aborts and preserves the errno.
- Extended the VPN source checker to require both helper calls and no raw unlink, and the VPN workflow now compiles/runs the shared unlink fault-injection regression under ASan/UBSan. Exact-head Actions pending. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Exact-head storage hotplug regression green

- Exact main `aea4eab544dc616e757e2491c9667d0a6265cab8`: USB storage hotplug stability #47680181590 PASS after the checker loaded both `storage_home_link_policy.h` and `tests/storage_home_link_policy.c`. This closes the consecutive checker-only failures on 98c/bb961; the production readlink guard and GNU89 policy regression passed the full workflow.
- Exact-head XY-C1 #47680181362 PASS as host-only; firmware Build, TRX verification and artifact upload were skipped, so this is not L3. AI handoff #47680181376, HTTPD #47680181371, NFQUEUE #47680181461, MiniUPnP select/UDP #47680181343/#47680181401 and 802.1x #47680181338 PASS. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Load home-link policy inputs in storage source checker

- Exact `bb9615ad` Storage hotplug run #47679894864 passed all preceding storage regressions and the media-link source contracts, then exposed a checker-only `NameError`: the newly added home-link policy assertions referenced `storage_home_link_policy` and `home_link_test` without loading those two files.
- Added explicit reads for `storage_home_link_policy.h` and `tests/storage_home_link_policy.c` alongside the other storage source inputs. No production code changed.
- Exact `bb9615ad` XY-C1 #47679894856 completed `success`, but all firmware Build/TRX/artifact steps were skipped (host-only); this is not L3. Exact `2cef8971` Process lifecycle #47679813731 PASS (141 steps). Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Normalize home-link readlink length contract

- Exact 98c188ed Storage run #47679591376 reached the final storage source checker; the production readlink bound, new symlink target policy and C policy regression were present, but the checker failed because it expected an uncast expression while the implementation correctly uses `(size_t)home_admin_link_length`.
- Normalized whitespace in the extracted function and updated the assertion to require the casted bound check. No production source behavior changed in this checker-only slice.
- Exact 98c Process inventory #47679591332 was cancelled by the follow-up commit before completion. Exact 2cef Storage #47679814123 and Process #47679813731 are queued/in progress; no exact-head conclusion yet. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Confine descriptor-relative staged unlink to leaf names

- Review of `config_file_unlink_staged_at(directory_fd, stage_name)` found that it accepted any non-empty string. `../name` or `subdir/name` could escape the intended leaf entry even though the parent directory descriptor was pinned.
- The helper now rejects names containing `/`, plus `.` and `..`, with `EINVAL` before issuing unlinkat. Its production caller passes a basename from `config_file_open_parent_dir()`, so the stricter contract preserves the current call path while hardening future callers.
- Added GNU89 regression coverage with parent and nested sentinel files; invalid names must not reach the unlinkat syscall hook and neither sentinel may be removed. Both storage workflow source-contract copies require the guard and test marker. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Preserve unrelated symlinks during storage home-link restoration

- Follow-up review found that the preceding lstat guard accepted every symlink at /home/admin, although only the managed /home/admin -> /home/root link may be replaced. A dangling or file-target symlink to an unrelated location could still be silently removed during USB eject cleanup.
- The production path now calls readlink without following the link and permits replacement only when the target bytes exactly equal /home/root, or when lstat confirms the path is absent. Unrelated symlinks and non-symlink nodes are preserved; readlink errors and oversized targets abort before unlink.
- Extended the GNU89 policy regression for the exact managed target, unrelated symlinks, EACCES/ENOENT/ENAMETOOLONG readlink failures, missing paths, regular/special entries and lstat failures. Updated the source checker and storage workflow to require lstat -> readlink -> exact target comparison -> policy gate -> EINTR-safe unlink -> symlink.
- Parent 53d3c0a71c350cfe4a173835160ce608ccb44de5; exact-head Storage sanitizer/source-contract and XY-C1 Build/TRX/artifact are pending. Physical router L4 remains NOT VERIFIED.

---

## 2026-12-06 — Finish process checker migration to EINTR-safe media rollback

- Exact 5f96aa8f Process lifecycle #47679131693 passed the updated first media-link contract block but then failed at a second legacy assertion in the same checker: it still required raw `unlinkat(link_directory_fd, link_name, 0)` in `create_mp_link_impl()`.
- Updated the duplicate media-create assertion to require both shared rollback helpers and forbid the raw unlink/unlinkat operations. This keeps the path and pinned-parent branches explicitly tested; the inventory first-error assertions remain.
- The exact e606 Storage run #47679220230 was still executing its independent regression sequence; the previous 5bce Storage run failed only at the now-updated `/home/admin` ordering assertion. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Update home-link checker for bounded unlink retry

- Exact 5bce3b74 Storage hotplug #47679004177 passed the media-link rollback contract and C storage graph, then failed later in `check_storage_safe_remove.py` because a second assertion still searched for raw `unlink("/home/admin")` to order the lstat gate.
- Changed the ordering assertion to locate `config_file_unlink_staged("/home/admin")` instead, and explicitly require the raw unlink to be absent. This retains the destructive-replacement safety ordering while matching production's bounded EINTR retry.
- Exact 5bce XY-C1 #47679004090 PASS (host-only/no firmware input change; Build and TRX steps skipped, so not L3). 5bce Storage failed only at this stale source-contract lookup; exact 5f96 Process run #47679131693 was still running after the checker implementation update. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Align process lifecycle source check with EINTR-safe media-link rollback

- Exact 5aef7082 Process workflow #47678807420 failed only in `check_process_lifecycle_integration.py`: the shared-library/RC integration check still demanded raw `unlink(link_path)` in `create_mp_link_impl()`, despite the production rollback moving to bounded EINTR-safe helpers.
- Updated the checker to require both pinned-parent `config_file_unlink_staged_at()` and fallback `config_file_unlink_staged()`, and reject the old raw unlink/unlinkat paths. The existing checks for incomplete inventory rejection and first-error preservation remain.
- Exact 5aef Storage #47678807270 also failed at its stale storage checker assertion; fixed separately in 5bce3b74. Exact 5bce Storage #47679004177 and XY-C1 #47679004090 were still in progress at this checkpoint. Physical router L4 NOT VERIFIED.

---

## 2026-12-06 — Update storage safety checker for EINTR-safe mount rollback

- Exact 8f2e66c8 storage-hotplug #47678548459 failed in `scripts/check_storage_safe_remove.py` after all prior C test steps and the storage caller graph succeeded. The final source assertion still required raw `unlink(link_path)`, while production now uses `config_file_unlink_staged_at(link_directory_fd, link_name)` and `config_file_unlink_staged(link_path)`.
- Updated the checker to require both helper-based rollback branches, reject raw path/descriptor unlinks and continue to require `first_error` propagation. This makes the checker enforce the new EINTR-safe semantics instead of reverting to the legacy implementation.
- Exact 5a `/home/admin` cleanup tests and new helper tests were queued/in progress; exact 5a Storage #47678807270, XY #47678807252 and NVRAM #47678807313 still pending at last poll. Parent f06 NFS/Storage/storage-enable/Samba/NVRAM all PASS; its XY build still pending TRX/artifact. Physical router L4 NOT VERIFIED.

---


 
## 2026-12-06 Continuation
- Main snapshot before this documentation commit: `07478b0a94acb35525f8318a3cfdabb1d6108acf`.
- Backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- DNS Forwarder / SmartDNS / Wing / FRP slices and the CI evidence are recorded in `SESSION_HANDOFF.md`.
- Adbyby source/test/checker identity migration present: yes.
- Current-main Actions: XY-C1 Firmware Validation: in_progress (#47727177599); Adbyby download and dnsmasq configuration stability regression: completed/failure (#47727177538); HTTPD Authentication and Security Regression: completed/success (#47727177588); Process inventory and lifecycle fail-closed regression: completed/failure (#47727177507); Process lifecycle inventory - 07478b0a94acb35525f8318a3cfdabb1d6108acf: completed/success (#47727177683); DNSMasq lifecycle stability regression: completed/success (#47727177547).
- FRP `73dd05a` Actions: FRP asynchronous startup lifecycle regression: completed/success (#47725875102); Process lifecycle inventory - 73dd05aa42be5cfed19d34f868133d5130c4c9eb: completed/success (#47725875087).

 
## 2026-12-06 Continuation
- Handoff refreshed against main `9808a8f696ca0a1533510f0681705cf50cea179d`; backup branch unchanged at `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Recorded DNS Forwarder, SmartDNS, Wing, FRP and Adbyby source/test/checker work plus exact-SHA Actions state in `SESSION_HANDOFF.md`.
- Adbyby identity patch present: source=true, test=true, checker=true, PID-race fixtures=3.
- Next implementation: remove ZeroTier's disabled BusyBox readlink dependency with stat device:inode identity and race regressions.
- No local build or hardware test result is claimed.


---

## 2026-12-07 — Align AliDDNS CA trust contract with readlink-free installer

- Base main/product-source SHA: `fd7766e941b4995d0880ea8f198aa7854cc8fa63`; resulting commit SHA: THIS COMMIT. Changed paths: `scripts/check_aliddns_api_transport.py`, `SESSION_HANDOFF.md`, `dev_log.md`.
- The CA installer on the base SHA already avoids the disabled BusyBox `readlink` applet: it resolves each staged hash link against staged non-symlink regular files using BusyBox-compatible `test -ef`. The shell regression verifies the published link resolves to the staged certificate and traps any readlink invocation.
- Exact-head AliDDNS run #47733021456 failed only in the final Python source contract because it still required the removed `copyscripts_ca_link_target=$(readlink ...)` expression. All prior shell syntax and runtime regression steps passed, including CA trust-store bootstrap, CA/default-seed status, and the readlink-call counter. Updated the checker to require regular-file candidate filtering, inode-equivalence validation, no installer readlink call, and the zero-call regression assertion.
- Local checkout/shell execution was unavailable and NOT RUN. The updated checker and documentation require exact-SHA Actions validation on the resulting commit; no firmware build or hardware result is inferred.
- At handoff: Process lifecycle regression #47733021380 was in progress on `fd7766e941b4995d0880ea8f198aa7854cc8fa63`; XY-C1 #47733021412 was building on the same SHA with TRX/artifact stages pending. HTTPD #47733021453, FRP #47733021468, Adbyby #47733021350 and Process inventory #47733021478 were completed/success on `fd7766e941b4995d0880ea8f198aa7854cc8fa63`.