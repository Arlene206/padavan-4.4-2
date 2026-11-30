## 2026-11-30 — Restore required AI handoff section heading

- The PAX-span source commit d3c0ba7 was correct, but its documentation-contract run #46530587427 rejected SESSION_HANDOFF.md because the active heading read “Active source work” instead of the required “Active task”.
- Restored the canonical required heading, documented the exact failed SHA/run, and kept the current Storage/XY-C1 pending state explicit. No firmware source changed in this follow-up.

---

## 2026-11-30 — Bound BusyBox PAX record spans before advancing parser cursor

- process_pax_hdr() previously did p += len and sz -= len before validating an untrusted PAX record length. The later wrap check rejected oversized records, but the pointer had already been advanced outside the allocated header buffer, which is undefined C pointer arithmetic.
- Added a bounded-span policy checked before cursor movement, GNU89 boundary cases, and an archive-level fixture with a 4 GiB declared PAX record followed by a normal member. The storage hotplug workflow already compiles and runs the shared TAR-policy tests and host BusyBox archive fixtures.

---

## 2026-11-30 — Add missing XY-C1 trigger for BusyBox libarchive tar sources

- The TAR-size fix commit aa70d3224e35435e3f272a904c38e6fe9ba03036 triggered storage/host CI but no XY-C1 workflow: the workflow path allowlist named several BusyBox sources but omitted archival/libarchive production files. A successful host check is not firmware L3.
- Added get_header_tar.c and tar_size_policy.h to the XY-C1 push path filter and regression assertions that both files are firmware inputs. Updating the XY-C1 workflow itself also forces this follow-up commit through the full Build/TRX/artifact path.

---

## 2026-11-30 — Reject malformed negative BusyBox tar member sizes

- Bound the raw octal/base-256 TAR size against OFF_T_MAX before converting to signed off_t. This closes a parser-to-copy-helper mismatch: a wrapped negative length is otherwise treated as an absolute length by the copy path and can cause malformed archive members to be written.
- Added GNU89/ASan/UBSan boundary tests and an end-to-end host BusyBox extraction test for negative octal and base-256 sizes. The existing storage-hotplug workflow builds the production BusyBox tree and executes both regressions; exact-head CI is pending.

---

## 2026-11-30 — Prevent BusyBox tar --overwrite symlink and hardlink truncation

- `tar --overwrite` sets `ARCHIVE_O_TRUNC`, which previously bypassed old-leaf unlinking and opened archive members with `O_TRUNC`. A symlink member followed by a same-name regular member could write through the symlink; an existing hardlink could truncate its shared inode. Treat `ARCHIVE_O_TRUNC` as an unlink-old policy and keep `O_EXCL` for creation. `unlink()` acts on the directory entry itself and a racing replacement is rejected by exclusive create.
- Added regressions proving a symlink's target contents and a hardlink's shared inode survive overwrite cleanup. Exact HTTPD security `#46527247259`, BusyBox/storage hotplug `#46527247227` (includes compilation of `archival/libarchive/data_extract_all.o` and ash lifecycle regressions), Process `#46527247240`, NVRAM `#46527247281`, and AI handoff `#46527247125` all PASS on `070e6a8fe9bf35e5e4c7f60474a7fea368311c3c`. Full XY-C1 Build/TRX/artifact PASS remains verified on parent production SHA `4529f804a9b66a2617013c563cafe4c482a11dd2`, not on current main.

---

## 2026-11-30 — Bound HTTPD legacy NVRAM profile length before signed conversion

- Legacy `HDR1` upload headers carry an unsigned 32-bit profile length, but HTTPD stores the decoded value in signed `long`. On 32-bit router builds, values above `LONG_MAX` could become negative and corrupt upload-length handling. Added a shared length decoder that rejects unrepresentable `HDR1` lengths while retaining `HDR2`'s intentional low-24-bit encoding.
- Added a simulated 32-bit-boundary regression covering `LONG_MAX`, `0x80000000`, HDR2 masking, invalid format flags and output preservation. Exact HTTPD #46525448176 and AI handoff #46525448215 PASS on `4529f804a9b66a2617013c563cafe4c482a11dd2`; exact-SHA XY-C1 #46525449024 was still building.

---

## 2026-11-30 — Decode HTTPD firmware headers without aligned struct access

- The multipart receive buffer is offset from the allocation base and is not guaranteed to meet `image_header_t` alignment. Casting it to a structure and reading the 32-bit magic/size fields can trigger undefined unaligned accesses or a MIPS alignment exception. Replaced those reads with explicit big-endian byte decoding and checked payload-size addition against `LONG_MAX`.
- Added a dedicated parser header and a regression that forces a misaligned buffer, checking successful parse, product mismatch, truncated header and invalid magic. HTTPD #46524630680 and AI handoff #46524630873 PASS on checker-fix SHA `ea7d38e3758f2837493c8f7050aa97c6d8481f36`; exact-SHA XY-C1 was not complete in this slice.

---

## 2026-11-30 — Retry interrupted COMGT serial writes

- `writecom()` sent each modem byte with one raw `write()` call and treated `EINTR` as a fatal communication error. A signal arriving before byte transfer could abort an otherwise healthy modem script. Added an EINTR-only retry helper while preserving the existing success return convention and propagating real I/O failures.
- Added regression cases for a synthetic one-time EINTR followed by success, real pipe byte delivery (`0x80`), preserved `EPIPE`, zero-byte `EIO` and invalid arguments. The isolated GNU89/Werror/ASan/UBSan smoke test passed; exact COMGT #46525067135, Process inventory #46525067261 and NVRAM boundary #46525067124 PASS on `8eb11cabb2ce04bd1955350886da144a5fa5e9f6`. XY-C1 #46525066928 remained at Build XY-C1 when last polled.

---

## 2026-11-30 — Require MiniUPnP firmware-stop gate in process lifecycle contract

- `flash_firmware()` already stopped MiniUPnPd explicitly, preserved the first failure and aborted before storage persistence/MTD because MiniUPnPd is not part of `stop_services(0)`. The existing source contract did not protect that important call site.
- Added source-order checks for `stop_upnp()`, first-errno capture, `stop_services(0)` and the combined abort gate before later stop/persistence/flash operations. Exact process-lifecycle run #46522609305 was pending at last poll.

---

## 2026-11-30 — Reject non-canonical USB storage device aliases

- Tightened `storage_hotplug_device_name_is_valid()` to reject leading-zero aliases for SCSI partition numbers and MMC disk/partition numbers. This closes ambiguous path/lock/swap identities such as `sda01`, `mmcblk01` and `mmcblk0p01`.
- Added regression cases. On parent production SHA `721ce2f`, USB storage #46522107790, NVRAM #46522107892 and Process inventory #46522107826 PASS; XY-C1 #46522108108 was still building.

---

## 2026-11-30 — Reject undefined hardware NAT selector values

- WAN UI exposes only `hw_nat_mode=0,1,2`, but the transactional NVRAM snapshot accepted any signed integer. An out-of-range nonzero value could incorrectly enable HW NAT with undefined mode semantics.
- The snapshot now rejects values outside 0..2 before publishing its settings structure. GNU89/ASan/UBSan regression cases cover negative, unknown and extreme values and assert that prior settings remain unchanged on error.
- WAN route #46521884834 and Process inventory #46521884781 PASS; NVRAM #46521884595 was cancelled; XY-C1 #46521884630 was building. NVRAM #46522107892 later PASS on descendant `721ce2f`.

---

## 2026-11-30 — Validate USB SCSI/MMC identity before hotplug side effects

- `mdev_sd_main()` and `mdev_mmc_main()` now reject non-canonical block-device names before creating a lock path or attempting swapoff. The parser accepts whole disks and positive partition indices, rejects traversal/malformed suffixes, and excludes MMC boot/RPMB/GP nodes.
- Added host regression cases and source-order assertions; updated storage and XY-C1 path filters. Exact USB storage, NVRAM, Process inventory and fail-closed Process workflows on `32f0b11` passed.

---

## 2026-11-30 — Revalidate VSFTPD upload descriptor against authorized path

- After opening an upload target, VSFTPD checks regular-file type, single-link count and the no-follow directory entry; the opened descriptor's device/inode must still match the authorized leaf. Newly hard-linked files and renamed/replaced leaves are rejected.
- Added hard-link and pathname-replacement regression cases. A first workflow attempt exposed an older static-contract expectation; the follow-up retained direct regular-file/link-count checks and exact VSFTPD run #46519049451 PASS.

---

## 2026-11-30 — Verify XY-C1 production artifact for complete source SHA

- Exact XY-C1 workflow #46519772726 PASS on production SHA `32f0b11fdc43aa793e8c071d134741e44d8d701f`: Build XY-C1, TRX verification and artifact upload all completed successfully.
- Artifact #15426622396: 12,876,809 bytes, SHA-256 `6aaa77308d59ee8ec786ef072707d41d2e62f6af711c9faa8e6ce593e04a126b`. Subsequent HW NAT and canonical storage-name production commits require later exact-SHA XY-C1 validation; the earlier L3 claim does not extend to them.

---

## 2026-11-30 — Correct RC integer source-contract helper name

- Exact NVRAM workflow #46518194482: the new checked-integer C regression passed under ASan/UBSan; all previous NVRAM transaction, lock, compaction, rehash and snapshot tests also passed. The only failure was a Python source-contract typo that expected `rc_nvram_legacy_publish_and_unset()` instead of the actual existing helper `nvram_legacy_publish_and_unset()`.
- Corrected the two contract assertions to match the real helper. No production code changed in this follow-up; the exact workflow rerun is pending.

---

## 2026-11-30 — Reject out-of-range RC NVRAM integer conversions

- `rc.c` used `atoi()` on persistent `mr_ttl_fix` and `front_leds` values before legacy NVRAM migration. ISO C leaves `atoi()` behavior undefined when the decimal result is outside `int`; malformed flash state could invoke undefined conversion while startup decides which keys to publish and delete. Two LED command arguments used the same unchecked conversion.
- Added `rc_atoi_checked()`, based on `strtol()`, preserving decimal-prefix/no-digit behavior while rejecting LONG or int-range overflow. Legacy migration validates before publishing replacements or unsetting the original keys; on overflow, startup returns the conversion error and retains the source key. LED CLI commands also return the checked error instead of passing an undefined integer to control functions.
- Added GNU89/Werror/ASan/UBSan regression for valid prefixes, whitespace/sign, no-digit behavior, INT_MIN/INT_MAX, both out-of-range directions, output preservation and invalid arguments. A Python source contract confirms all four `atoi()` call sites are removed and validation precedes NVRAM deletion. Exact NVRAM Actions are pending for this source SHA.

---

## 2026-11-30 — Detect overflow in COMGT val()/atol() conversion

- COMGT's `val($s)` and `atol($s)` expression functions called C `atol()` on script-provided strings. On 32-bit router targets, a modem response or script value outside signed-long range invokes undefined behavior in the C library conversion; the result is then assigned to an unsigned-long expression value.
- Replaced the conversion with a small `strtol()` policy that preserves the legacy decimal-prefix behavior (leading whitespace/sign, ignored trailing characters, and zero when no digits are present) while detecting `ERANGE` before unsigned conversion. Valid negative values retain the prior unsigned conversion; out-of-range values fail the script explicitly.
- Added GNU89/Werror/ASan/UBSan tests for legacy prefix semantics, LONG_MIN/LONG_MAX, both overflow directions, output preservation, and invalid arguments. Exact COMGT and XY-C1 Actions are pending.

---

## 2026-11-30 — Align COMGT source contract with combined monotonic timer declarations

- Exact-head COMGT workflow #46515637064 executed all baud, duration, ASan/UBSan and legacy GET/string/serial/WAITFOR regressions successfully, then the final Python source contract failed because it required `unsigned long duration;` as a standalone declaration. The monotonic-clock slice legitimately declares `unsigned long duration, htime_value;` in `doscript()`; runtime behavior and tests were not the failure.
- Updated the checker to accept either the standalone declaration or the combined declaration while still requiring `long microseconds`, checked delay conversions, and the rest of the sleep/flash contract. Exact rerun pending. The same SHA's AI handoff, MiniUPnP, 802.1x and process-inventory checks passed; XY-C1 is still independently building.

---

## 2026-11-30 — Use CLOCK_MONOTONIC for COMGT elapsed-time deadlines

- `htime()` previously subtracted wall-clock `gettimeofday()` samples from a startup `time(0)` anchor. NTP synchronization or an administrator changing the clock could move waits and modem GET timeouts forward or backward even though elapsed time had not changed.
- Rebased `htime()` and the `hset` command onto `CLOCK_MONOTONIC`. The policy helper preserves the hundredths-of-a-second API and unsigned wrap semantics; a failed transient clock read returns the last valid sample rather than jumping to zero. Startup now fails cleanly if the monotonic clock cannot be initialized.
- Added GNU89/Werror/ASan/UBSan tests for anchor/reset semantics, centisecond progress, and malformed timespecs. Exact COMGT and XY-C1 checks for the monotonic slice are pending.

---

## 2026-11-30 — Wire LPRng device lock-policy tests into exact-head CI

- `lpd_lock_policy.h` and `lpd_lock_policy.c` already covered `LockDevice()` fallback errno, bounded eight-EINTR retries for flock/lockf/fcntl, non-EINTR propagation, missing-errno normalization, and real `flock(LOCK_UN)` release. The existing LPRng workflows did not compile or execute this test file, leaving those regressions outside exact-SHA CI.
- Added `scripts/check_lprng_lock_policy.py` to pin all three `Do_lock()` backend wrappers, all three `Do_unlock()` release operations, `LockDevice()` fallback-errno propagation, the retry cap and all unit-test cases. Added a dedicated GNU89/Werror/ASan/UBSan workflow with a hard runtime timeout.
- No production C code changed in this CI-coverage slice. Exact-head source-contract, compile and runtime Actions are pending.

---

## 2026-11-30 — Make COMGT wait/get deadlines safe across unsigned clock wrap

- COMGT stores elapsed time in unsigned-long hundredths of seconds. On 32-bit MIPS the counter wraps after about 497 days; direct absolute `now >= deadline` / `now < deadline` tests then expire or extend waits incorrectly when a deadline crosses the wrap.
- Added `comgt_time_before()`, using forward modular distance with a half-range guard. The duration parser limits relative deadlines to `INT_MAX` centiseconds, below half the unsigned-long range on supported 32-bit targets, so the comparison remains unambiguous. Converted WAITQUIET, WAITFOR and GET loops; ambiguous half-range distances fail closed.
- Added tests for normal deadlines, equality, past deadlines, wrap-crossing cases and ambiguous half-range values. The integrated GNU89/Werror/ASan/UBSan test is wired into the existing COMGT workflow. Base COMGT #46513577410 and AI handoff #46513577645 PASS on `2b9107f`; XY-C1 #46513577516 on that docs/checker descendant skipped Build/TRX/artifact. Exact Actions for this source slice are pending.

---

## 2026-11-30 — Prevent symlink redirection on LPRng Checkwrite-created files

- `Checkwrite()` opened `O_CREAT` targets without `O_NOFOLLOW`. Its privileged spool lock/hold-file call sites could follow a substituted final-component symlink and redirect writes to an unintended target.
- Added a narrow policy: add `O_NOFOLLOW` only when the effective final `open()` flags include `O_CREAT` (whether requested by `create` or supplied through `rw`). Existing non-creating printer/device/log opens retain legacy symlink behavior.
- Added regression coverage: `O_CREAT` through an existing symlink fails with `ELOOP`; a non-creating symlink open remains allowed; the referenced file contents remain unchanged. Exact LPRng workflow #46512830763 PASS on source SHA `b50d3d5b91ff6d0b47540f9bc09db5d552f4b548` (source contract, GNU89 ASan/UBSan compile and runtime regression all SUCCESS). XY-C1 #46512830752 was still IN_PROGRESS on that SHA at last poll; L3 is not claimed.

---

## 2026-11-30 — Validate COMGT duration values before conversion and delay arithmetic

- `getdvalue()` previously parsed with `sscanf("%f")` into an uninitialized local and never checked conversion success or trailing input. Negative, NaN/Inf and out-of-range values could then reach an undefined float-to-unsigned conversion; `senddelay` and `flash` also multiplied unchecked centiseconds by 10,000 in signed `long`.
- Added a complete-token `strtod` policy rejecting malformed, negative, NaN/Inf and out-of-range durations, while retaining the historical small rounding epsilon and decimal/exponent syntax. Values are bounded to `INT_MAX` centiseconds for legacy integer consumers. `senddelay` and `flash` now use a checked centiseconds-to-microseconds conversion bounded by `LONG_MAX`; `sleep` uses the wide parsed value and only multiplies the short-delay branch.
- Added GNU89/Werror/UBSan tests for normal decimals, exponent notation, epsilon behavior, malformed/trailing/negative/non-finite/overflow inputs, output preservation, and microsecond conversion bounds. Local GNU89/UBSan regression PASS; local ASan is blocked by inherited jemalloc preload/shadow-memory reservation. Exact COMGT #46513130016 ran both new ASan/UBSan tests successfully, then the existing source-contract checker failed because one old marker still expected the previous getdvalue comment. AI handoff #46513129802 failed only because REFACTOR_ROADMAP.md exceeded its 131,072-byte limit (131,625 bytes). The checker anchor and roadmap queue are corrected in this follow-up; exact reruns pending.

---

## 2026-11-30 — Reject COMGT baud-rate integer overflow before formatting

- `doset()` accumulated the decimal baud-rate prefix with signed `int` arithmetic and then formatted it into the fixed 11-byte global `cspeed` buffer. A long script-provided rate could overflow the signed accumulator; the resulting negative boundary value can require more bytes than that destination and corrupt adjacent global state.
- Added a bounded decimal-prefix parser capped at the highest supported rate (4,000,000), with checked multiply/add, explicit `ERANGE` failure and a suffix offset for the existing parity/data/stop-bit parser. The legacy no-prefix `B0` spelling remains accepted. `cspeed` formatting now uses the existing capacity-aware string helper.
- Added GNU89/Werror boundary regression for supported limits, preserved suffix offsets, long decimal overflow, unchanged output parameters on failure and invalid arguments. Local GNU89/UBSan compile and run PASS; ASan could not initialize in this container because its inherited jemalloc preload prevents shadow-memory reservation. The first exact COMGT workflow #46511882159 ran both the new ASan/UBSan baud test and all existing regression/source checks successfully, then failed because the checker found the new header path missing from one workflow trigger. The push/PR path filters were corrected; exact COMGT #46512227068 and AI docs #46512226917 PASS on descendant `bfa3485`. That workflow-only descendant's XY-C1 #46512227040 correctly skipped Build/TRX/artifact; production-source XY-C1 #46511882170 remains IN_PROGRESS at Build, with TRX/artifact pending.

---

## 2026-11-30 — Confirm Adbyby with shared procfs tri-state when pidof misses it

- Defect: `smartdns_named_process_state()` treated BusyBox `pidof` status 1 with empty output as confirmed ABSENT, despite the shared lifecycle contract documenting that this status can also mean an incomplete procfs scan. `Change_adbyby()` could therefore skip the required DNS-owner transition while an Adbyby process was live but omitted by `pidof`.
- Route the name-only Adbyby probe through shared `pl_process_state`. Extend the process-lifecycle regression with a synthetic live Adbyby entry omitted by `pidof` (must still perform the ownership transition) and a malformed/incomplete procfs entry (must return UNKNOWN and leave NVRAM untouched).
- First exact run #46508228449 exposed that delegating valid `pidof` output unconditionally weakened the helper's prior delimiter contract: tabs were accepted by the generic shared parser. Keep the original strict canonical-space PID validation for status 0; invoke the shared procfs scanner only for the ambiguous status 1 case. The exact rerun is pending.
- The first follow-up on `56dd9082b6f99f640b04796d84cb720f41b7675d` exposed a syntax error: the restored one-line PID-delimiter `case` was missing its closing `esac`. Close the case explicitly and add a checker assertion that guards the nesting. Exact process/firmware rerun pending.
- Exact DNSMasq run #46508914472 on `b229f64f929570af092ddb317af339f3fbcdc556` found the second parser defect at line 26: the per-PID validation `case` inside the `for` loop also lacked its closing `esac`. The outer case closure had allowed parsing to advance far enough to expose this next omission. This commit closes the loop case and adds a checker assertion. Exact process/firmware reruns pending.
- Exact DNSMasq run #46509315253 on `aa3b13363e1568d80d53f62a1c9cab274e69e78e` passed shell syntax but failed the new source checker because its expected `esac` indentation did not match the nested loop. Replace the brittle full-line string with separate structural checks for the PID case marker and the correctly indented closure. Exact process/firmware reruns pending.
- Process inventory/lifecycle #46509647242 and DNSMasq lifecycle #46509646986 PASS on checker/docs descendant `cb0fd2f1fea9b9608cfd784441767263838ffde0`; AI docs #46511014335 PASS on `95c4ff4e2294c6c52e93dcc96c25fdb1b416f291`. XY-C1 #46509315446 completed Build, TRX verification and artifact upload successfully on production source `aa3b13363e1568d80d53f62a1c9cab274e69e78e`; artifact `15421639088` (12,876,727 bytes). L3 is verified on that exact production SHA only; physical-router L4 remains NOT VERIFIED.
- Handoff/roadmap record commit `95c4ff4e2294c6c52e93dcc96c25fdb1b416f291` passed exact AI handoff contract #46511014335; the handoff/log refresh below keeps the production L3 state explicitly pending.
- The first exact AI handoff run #46508228293 exposed a missing required `## Active task` heading in the new checkpoint; this schema issue is corrected in this commit and its exact rerun is pending.

---

## 2026-11-30 — Verify same-process SysV semaphore reinitialization

- The existing public-API regression proved that a forked child attaching to a parent-held SysV binary semaphore does not release the parent's lock. Added a same-process repeated `bin_sem_init()` call immediately after `bin_sem_wait()`, asserting `GETVAL` remains zero before and after reinitialization.
- This exercises the EEXIST attach path without using the private `semid_bs` global and preserves the child-process attach test. Exact GNU89/Werror ASan/UBSan workflow result pending; no L2 closure until that exact run passes.

---

## 2026-12-01 — Preserve COMGT format-string whitespace in source contracts

- Exact COMGT run #46505352279 on `41bb8afec119c4be85e781dc8e3b1d4c64f8843d` passed the shell/C regressions, including the bounded GET, string, serial I/O, WAITFOR, token, command/path, COM-device and long-diagnostic tests. The checker then falsely rejected `printwhere()`: its whitespace compaction also removed the significant space inside the C format string `"@%04d "`.
- The same whole-function compaction would also corrupt the space-bearing diagnostic labels in `dodump()` and `serror()`. Keep whitespace-insensitive matching for non-literal call structure, but verify those format-bearing calls against the original function text.
- No production source changed. Exact-head COMGT source-contract rerun is pending. XY-C1 Build, TRX verification and artifact upload completed successfully on production-input SHA `f59ed04bff8a1653d3a6cb9ddeb70ff779c9dd06` (run #46503842297; artifact 15418413774). Physical hardware L4 is not verified.

---

## 2026-11-30 — Repair COMGT source-checker quoting

- Exact COMGT run #46504707520 on `9bf6f72fc30697a8f78316b4e70f0a8a9dce2917` passed all shell/C regressions, including bounded modem GET, string composition, serial I/O, WAITFOR, token parsing, command/output and path bounds, script-COM handling, and long diagnostic truncation. The checker then stopped at a Python `SyntaxError` in `scripts/check_comgt_get_buffer.py:275` caused by over-escaped quotes in an expected C source fragment.
- Replaced the malformed double-quoted expected fragment with a single-quoted Python literal so the checker can parse and execute. Re-run exact-SHA COMGT Actions; no PASS claim until source contracts pass.

---

## 2026-11-30 — Fix COMGT diagnostic truncation test capacity

- COMGT run #46503115977 exposed a test-only underflow: `test_long_diagnostic_text_is_bounded` used an 8-byte canary buffer with a 5-byte prefix, then reserved three bytes for ellipsis despite only two bytes being available.
- Added a dedicated 11-byte guarded diagnostic buffer and an explicit `available > 3` precondition before subtracting the ellipsis width. Production `printwhere()` already handles the insufficient-space case; its bounded append implementation is unchanged.
- Exact-head COMGT Actions pending; verify the regression and source contract before claiming PASS.

---

## 2026-11-30 — Fix FRP PID collision fixture and restore full development log

- Exact FRP lifecycle #46503842353 on `f59ed04bff8a1653d3a6cb9ddeb70ff779c9dd06` exercised the new PID-scoped staging allocator but failed because the config regression expected a literal-dollar path instead of the process ID. Correct the assertion to `${$}`.
- Exact AI documentation check #46503842127 detected that the preceding update had truncated the append-only development log to one entry. Restore the complete historical `dev_log.md` from parent `57c9bc9216270df853d70b65a127ba77709ddef5` and prepend this correction record.
- XY-C1 #46503842297 passed production-input detection and was building XY-C1 on the same SHA; TRX/artifact remained pending. No FRP PASS or L3/L4 claim yet.

---

## 2026-11-30 — Bound script-provided COM device paths

- A source scan found one remaining unchecked copy in comgt `doopen()`: script-controlled `string` was copied into fixed `device` storage with `strcpy(device,string)`. The interpreter string buffer and COM path buffer have separate capacities.
- Replaced the assignment with `comgt_string_copy(device,sizeof(device),string)` and fail closed before device open if it does not fit. Added source-contract checks requiring the bounded call and rejecting the old copy.
- Existing C path capacity/canary tests cover the shared bounded-copy policy. Exact-head host/AI and same-SHA XY-C1 checks pending.

---

## 2026-11-30 — Replace FRP runtime mktemp calls unavailable in target BusyBox

- XY-C1 BusyBox configuration has `# CONFIG_MKTEMP is not set`, yet FRP runtime watchdog crontab, client/server config and paired-backup staging depended on `mktemp`. Host regression coverage did not catch the missing target applet.
- Replace runtime staging with bounded exclusive `mkdir` allocations (PID plus 16 collision attempts, `umask 077`). Keep config files mode 0600 in mode-0700 directories and keep staging on the same filesystem so existing atomic rename and rollback semantics remain intact. Cleanup removes only known files and empty private directories.
- Add collision, unsafe-prefix, allocation-failure, last-good preservation, backup-failure and cleanup regressions; source contract asserts `CONFIG_MKTEMP` remains disabled and runtime files do not invoke it. Host-only packaging helpers are unchanged.
- Commit and exact-head FRP lifecycle/AI docs/XY-C1 Build-TRX-artifact verification remain pending. No target-runtime or L3/L4 claim.

---

## 2026-11-30 — Bound comgt source, variable and error diagnostics

- `printwhere()` copied the source line containing the current parser position into the 1024-byte global message buffer with unchecked indexed writes. Long or generated script lines could overflow the buffer during error reporting.
- `dodump()` interpolated string variables (up to 1023 bytes) with a prefix and quotes into a 1024-byte local buffer using unbounded `sprintf`.
- `serror()` wrote tab alignment at `lmsg[a+8]` and placed a caret based on the source column without clamping either index. A long input line could corrupt the stack while reporting an unrelated script error. Its dynamic error text was also interpolated into the fixed buffer without a bound.
- Reworked source context, string-variable dump and error text composition using bounded string helpers; long diagnostic values are visibly shortened and the caret column is clamped. Added a canary-backed long-diagnostic truncation regression and source contracts for all three paths. Exact-head Actions pending.

---

## 2026-11-30 — Harden comgt device-open and verbose diagnostics

- Device-open failure formatting interpolated the user-controlled COMGTDEVICE/-d path into msg and then passed msg itself to printf as the format string. This allowed percent sequences in a device path to be interpreted as format directives; long paths could also overflow msg first.
- Replaced the failure output with fprintf using a constant format, bounded the success message, changed verbose argv output to checked append, and converted remaining printf(msg) calls to printf("%s", msg).
- Added a test proving percent conversion sequences such as %n and %s remain literal data, plus source contracts for fixed-format output and bounded argv/device diagnostics. Exact-head Actions pending.

---

## 2026-11-30 — Bound COM speed token copy and correct stale checker marker

- Further source review found COM speed parsing copied the global string buffer (up to 1023 characters) into token[MAXTOKEN] (20 bytes) with unchecked strcpy. A script-controlled long COM specification could overwrite adjacent parser state.
- Replaced the copy with comgt_string_copy and fail closed when the specification exceeds token capacity. Added a canary-protected 19-byte exact-fit / 20-byte overflow regression.
- Host run #46500513279 on e26318ee766a921835fbe405664ada5a3f3a8c2b passed all seven C regression suites but failed the Python source contract because it still expected the obsolete /etc/abc path fixture; the actual corrected fixture is /etc/ab. Updated the contract to the new exact-fit fixture and added a production source assertion for COM token bounds.
- AI docs #46500513566 PASS; XY-C1 #46500513443 and NVRAM #46500513425 were still pending at last poll.

---

## 2026-11-30 — Correct comgt path regression fixture boundary

- Exact host run #46500144586 failed at test_path_buffer_composition_boundaries before the source contract. The test used an 8-byte char array and expected the 8-byte payload "/etc/abc" to fit; it did not leave room for the required NUL terminator.
- Corrected the fixture to test the exact-fit 7-byte payload "/etc/ab", then reject the next byte without modifying the destination. Production code was not changed.
- AI documentation contract #46500144519 PASS. XY-C1 #46500144603 on production source SHA df4cd7707c1a7e3828d9acb67d5e65401212475d was still building at last poll; TRX/artifact pending.

---

## 2026-11-30 — Bound comgt command-line and environment paths

- Fixed-buffer device and script paths accepted external COMGTDEVICE, -d and positional argv values with unchecked strcpy. The fallback loader also concatenated /etc/comgt/ plus the filename without checking combined capacity.
- A 1023-byte script filename fits scriptfile but cannot fit beside the fallback prefix; unchecked concatenation could overflow scriptfilepath. The old sprintf("Script file: %s", scriptfile) could overflow msg even when the filename itself fit.
- Switched these copies/joins to bounded string policy calls. Overlong device/script paths now produce a clear error and return before being used; status logging is bounded with a safe fallback.
- Added GNU89/Werror/ASan/UBSan exact-fit/overflow/canary path composition tests and source contracts. Exact-head Actions pending.

---

## 2026-11-30 — Bound comgt PRINT and EXEC output composition

- `doprint()` appended arbitrary repeated script string expansions to global `msg[1024]` via unchecked `strcat`; enough fragments could overwrite adjacent globals. Numeric output used `sprintf(string,...)` then the same unsafe append.
- `doscript()` prepended `"exec "` to a full 1023-byte script command with unchecked `strcpy` + `strcat`, allowing a deterministic five-byte overflow before passing the buffer to `/bin/sh -c`.
- Switched PRINT string fragments to bounded append and numeric fragments to bounded formatted append. EXEC now uses bounded copy and append, rejecting an overlong combined command before calling the shell.
- Fixed empty LOG handling: the old `msg[strlen(msg)-1]` accessed before the array when there were no output fragments. It now strips a trailing newline only when the buffer is non-empty.
- Added GNU89/Werror/ASan/UBSan exact-fit/overflow/canary command composition tests and source contracts. Exact-head Actions pending.

---

## 2026-11-30 — Bound comgt operator and ordinary token parsing

- `gettoken()` already bounded ordinary identifiers, but its special operator path appended arbitrarily long runs of `=`, `<`, `>` and `!` directly into fixed `token[MAXTOKEN]`, then wrote a terminator at the unbounded index. A crafted script operator sequence could overflow the parser token buffer.
- Added a shared token append helper that checks room for both the byte and terminating NUL before writing; both operator and ordinary token branches now use it. Ordinary parsing stops at script NUL rather than reading beyond the logical input.
- Added GNU89/Werror/ASan/UBSan capacity/canary/invalid-input tests and exact source/workflow contracts. Exact-head Actions pending.

---

## 2026-11-30 — Bound comgt WAITFOR patterns and rolling matcher

- `dowaitfor()` copied script-provided match strings (up to the global 1023-byte limit) into 80-byte rows with unchecked `strcpy`, and incremented an index into a fixed 20-row array without a count guard. Excess patterns/lengths could overwrite the stack.
- The 127-byte rolling window initialized only its final NUL. It compared patterns immediately, before enough serial bytes had arrived, so early comparisons read uninitialized stack bytes and could spuriously match.
- Added a bounded matcher state with an explicit pattern count/length, 20-pattern and 79-byte limits, initialized sliding window, and explicit prefix-length checks. ASCII case-insensitive behavior is preserved; empty patterns now fail explicitly instead of silently truncating the pattern list.
- Added GNU89/Werror/ASan/UBSan tests for pattern/count boundaries, overflow, canaries, empty patterns, incremental and case-insensitive matching, and rolling-window behavior, plus source/workflow contracts. Exact-head Actions pending.

---

## 2026-11-30 — Correct comgt unsigned-byte source assertion

- Exact C regression on `3725e377` compiled and passed all three suites under GNU89/Werror/ASan/UBSan, including pipe-backed timeout/NUL/high-bit/EOF/descriptor tests.
- The Python source checker failed on a test-only mismatch: it searched raw C source for the compacted spelling `unsignedchar ch;`; the actual declaration correctly contains the space `unsigned char ch;`. Corrected the raw-source assertion without changing production code.
- Exact-host rerun pending. AI docs #46497359664 PASS; XY-C1 #46497359787 was still at Build with TRX/artifact pending on production SHA `3725e377`.

---

## 2026-11-30 — Harden comgt nonblocking serial select/read handling

- `getonebyte()` treated every nonzero `select()` result as readiness. A negative result such as EINTR therefore fell through to `read()`; with the modem fd opened O_NONBLOCK, transient read errors could be converted to byte 0, which GET/WAIT callers treated as real modem data. Fatal select/read errors were also collapsed to 0.
- The local `char ch` return could sign-extend byte 0xff to -1, colliding with the existing no-data sentinel and silently dropping a valid serial byte.
- Added a shared select/read helper that checks `0 <= fd < FD_SETSIZE` before FD_SET, distinguishes readiness/timeout/transient EINTR or EAGAIN from fatal errors, detects EOF, and copies the timeout to avoid select() modifying caller state. Production returns serial data as an unsigned octet.
- Added pipe-backed GNU89/Werror/ASan/UBSan regressions for no-data timeout, NUL/0x7f/0x80/0xff bytes, EOF, invalid descriptors and EBADF, plus exact source/workflow contracts. Exact-head Actions pending.

---

## 2026-11-30 — Repair comgt string-parser source contract

- Exact host run #46495464881 compiled and passed the expanded GNU89/Werror/ASan/UBSan C regression, then failed in the Python source contract. The checker removed all whitespace from `getstring()` before searching for the literal `"String too long"`, so the checker itself removed the space inside that C string and created a false failure.
- The assertion now checks the `if(truncated)` control flow on the compact source and the error literal in the original function. Added an explicit push/PR path assertion for the new bounded string policy header.
- Exact-head host rerun pending. AI docs #46495464718 PASS; XY-C1 #46495465007 was still at Build XY-C1 with TRX/artifact pending on product-source SHA `8014a47fd4859241d10d883c2d278d9dc7bfcf25`.

---

## 2026-11-30 — Bound comgt string-literal and expansion composition

- Found additional memory-corruption paths in `comgt-0.32:getstring()`: quoted/unquoted script characters, string variables, device/script/baud/time expansions, formatting functions and recursive transformations used unchecked append/copy/format operations against the fixed 1024-byte `string` and 1024-byte temporary `toto`. The previous GET/hard-string guards did not cover this general parser.
- Added a reusable bounded string policy for exact-byte, C-string, character, copy and formatted append operations. Every parser branch now checks capacity before publishing new data; overflowing composed strings fail closed instead of overwriting adjacent state. Overlapping `sprintf` source/destination operations were removed.
- `$rpipe()` now preserves its legacy first-line result, drains all later child output to prevent full-pipe deadlock, checks read and `pclose()` errors, and fails closed if the first line exceeds 1023 bytes. It removes only an actual newline, preserving a final non-newline byte.
- Extended GNU89/Werror/ASan/UBSan boundary, canary, overlap, copy and formatted-output regressions; added source contracts and a dedicated workflow path for the new policy header. An isolated policy prototype had already passed locally; exact-head combined host regression, AI docs and XY-C1 Build/TRX/artifact are pending on this commit.

---

## 2026-11-30 — Reject parent traversal in privileged config-file path walks

- `config_file_open_parent_dir()` rejected a final `..` but opened intermediate `..` with `openat()`. This allowed relative privileged target paths to climb out of the caller's starting directory, weakening the directory-pinning boundary.
- Added an explicit `EINVAL` rejection before opening every intermediate parent component. Safe `.` normalization and `O_NOFOLLOW` symlink protection remain unchanged.
- Added GNU89/Werror/ASan/UBSan regression coverage for safe dot normalization, absolute and relative traversal attempts, and symlink parents. The test fails against the pre-fix helper and passes with the guard.
- Wired the source/test into both storage workflow path filters, added its sanitizer step, and extended the storage source checker. Exact-head Storage and XY-C1 Actions pending.

---

## 2026-11-30 — Bound comgt hard-string token parsing

- A second fixed-buffer write was present in gethardstring(): it copied an arbitrary non-whitespace script token into the same 1024-byte global string using string[a++] with no capacity check. An oversized COMGT script token (notably OPEN com's unquoted device argument) could overwrite adjacent state.
- The parser now uses the bounded append policy already introduced for modem GET responses and fails closed with a script error before exceeding the buffer. The shared C regression covers the 1023-byte payload ceiling and safe terminator; the source contract now verifies the parser uses that helper.
- The exact-parent comgt host regression #46492564368 and AI handoff contract #46492566236 PASS on ae087f1...; XY-C1 #46492564905 detected production input changes and was still building at last poll. New exact-head comgt/XY validation is pending.

---

## 2026-11-30 — Bound comgt modem GET response accumulation

- doget() read serial-modem bytes into the fixed 1024-byte global string with string[b++] = c and no bound check. An unterminated or oversized modem response could write beyond the buffer and corrupt adjacent process state.
- Added a bounded append policy that always preserves a NUL terminator, stops storing bytes at the maximum payload, drains remaining input until the configured terminator/timeout, and sets resultcode=-1 when the response is truncated or times out.
- Added a GNU89/Werror regression for exact-capacity writes, repeated overflow, one-byte buffers, invalid state, and adjacent canaries; the same test is configured for ASan/UBSan in CI. Added source/workflow contracts and an XY-C1 production path trigger.
- Local helper compile/run with GNU89, -Wall -Wextra -Werror: PASS. ASan/UBSan could not initialize in this container (shadow memory allocation failed); GitHub sanitizer result pending. Target firmware and modem hardware behavior remain unverified.

---

## 2026-11-30 — Repair PoPToP checker comment anchor

- Exact PoPToP runs #46490261872 (7e19b9f...) and #46490961449 (f0ea904...) both compiled and ran the C signal-pipe/select regression successfully, then failed in the Python checker at its main-function boundary.
- Source has a three-line comment containing the stable phrase "Local functions only below"; the checker repair mistakenly encoded literal backslash-n sequences. Replaced the fragile full-comment literal with the stable phrase token.
- Production source is unchanged. Exact-head PoPToP rerun pending. XY-C1 #46489969545 for production source SHA 419ae068... was still building at last poll; Build/TRX/artifact not yet claimed.

---

## 2026-11-30 — Repair PoPToP source-contract boundary marker

- The exact-head host run compiled and passed the C pipe-readiness regression, then the Python checker failed before assertions because it expected a one-line comment. The actual `pptpctrl.c` boundary is a three-line block comment; the checker now matches that real source delimiter.
- Exact-head AI handoff contract #46490261819 passed. XY-C1 #46490261799 ran the workflow but skipped Build/TRX/artifact because only a host test and documentation changed; this is not a product-code validation.
- New exact-head PoPToP host re-run pending. The firmware Build/TRX/artifact must run on a production-input SHA before L3 can be claimed.

---

## 2026-11-30 — Correct PoPToP regression include and handoff contract heading

- Exact-head PoPToP workflow #46489969674 exposed that its test source lives under `tests/` while the policy header is one directory above; the compiler include path did not reach the header. The regression now includes it relative to its source directory.
- AI handoff contract #46489969721 exposed the current checkpoint heading had drifted from the required `## Active task` label, and the handoff omitted the explicit mandatory-checkpoint/materiality sentence. Restored both exact contract strings without changing the historical ledger.
- The first commit's other exact-head checks: MiniUPnP UDP #46489969627, select #46489969483 and 802.1x #46489969458 PASS. PoPToP host regression and XY-C1 Build/TRX/artifact require rerun on this correction SHA.

---

## 2026-11-30 — Monitor PoPToP control-child signal pipe in select()

- `pptpd` passes each accepted TCP control socket to `pptpctrl` as fd 0. After exec, `pptpctrl` creates its own close-on-exec signal pipe (normally fd 3/4), but the event loop initialized `maxfd` only from fd 0 while setting the signal-pipe bit. If SIGTERM arrives while a nonblocking packet read is being handled as retryable EINTR, the handler queues a signal byte but the next `select(maxfd + 1)` still does not watch that pipe, so the shutdown event can be stranded.
- `pptpctrl` now fails closed if signal-pipe creation fails and accounts for signal, PTY and GRE descriptors before select. A shared policy rejects descriptors outside `[0, FD_SETSIZE)` before they reach `FD_SET`.
- Added a GNU89/Werror/ASan/UBSan pipe-readiness regression that reproduces the old `nfds=1` blind spot, plus source-order/workflow contracts and an XY-C1 firmware path trigger.
- Local policy regression passed. Exact-head PoPToP Actions and XY-C1 Build/TRX/artifact are pending on the commit containing this entry; target MIPS runtime and hardware L4 remain unverified.

---

## 2026-11-30 — Trigger BusyBox regression for logical-ring compatibility refinement

- The logical-ring compatibility follow-up changed the policy helper/test, but the dedicated BusyBox workflow path filters initially watched only the earlier shmat header/test. Added the new layout header and regression C file to both push and pull_request path lists so future edits cannot bypass host validation.
- Current 4db348e... local GNU89/Werror/ASan/UBSan test is PASS; exact-head CI will be triggered by this workflow-only commit. XY-C1 #46489344270 on the preceding source SHA remained in progress at last poll.

---

## 2026-11-30 — Preserve larger stale SysV segments in logread layout validation

- Compatibility review found a pre-existing shared-memory segment can be larger than the current syslogd logical ring after a configuration change or unclean restart. shmget(KEY_ID, 0, 0) returns the existing segment; syslogd writes its configured ring size into the header while the kernel segment may remain larger.
- Relaxed the metadata helper from exact size equality to 0 < logical_size <= actual_segment_capacity, while preserving tail bounds and safe indexing of the reserved NUL byte. Added a regression for a larger segment with a smaller valid logical ring.
- Revised GNU89/Werror/ASan/UBSan policy test passes locally. Exact-head Actions pending for this follow-up.

---

## 2026-11-30 — Validate BusyBox logread shared-memory ring metadata

- Follow-up review found `logread` trusted the mapped segment's in-band `size` and `tail`. `shmget(KEY_ID, 0, 0)` does not enforce the expected capacity; stale or malformed SysV IPC state could advertise offsets outside the mapped segment before string/copy operations.
- Added a kernel-reported `shmctl(IPC_STAT)` size check before mapping, then validate the exact syslogd ring-size ABI, tail bounds, reserved final NUL and saved cursor while the reader semaphore is held. Malformed state releases the semaphore and exits with `EINVAL`.
- Added GNU89/Werror/ASan/UBSan tests for undersized/oversized segments, negative/mismatched size, invalid tail/cursor and missing sentinel. Extended source-order checker, dedicated BusyBox workflow and XY-C1 trigger paths.
- The preceding logread sentinel change has exact XY-C1 #46487062139 PASS on `c24a1e925e83e12ec25e7cc5ca64266ae5867683` (Build, TRX and artifact all PASS); the new metadata slice requires its own exact-head validations.

---

## 2026-11-30 — Add BusyBox logread to XY-C1 firmware path filter

- BusyBox logread shmat-sentinel host workflow #46486409242 passed on `3372f798ba74309d47ab3889ba3a5958e565b148`, including GNU89/Werror/ASan/UBSan and source-order validation.
- The XY-C1 workflow's existing push path filter omitted production `sysklogd/logread.c` and its policy header; no firmware validation was triggered by the BusyBox fix. Added production source, helper header and host regression paths.
- Same-source firmware run is triggered by this CI-only commit; require Build, TRX and artifact upload before target verification is claimed.

---

## 2026-11-30 — Make UDPXY packet registry growth allocation-safe

- `dpkt.c:register_packet()` doubled a signed 32-bit capacity with `<<= 1` and assigned `realloc()` directly to its only live pointer. On allocation failure, the old registry allocation was leaked and `spc->pkt` became NULL while its capacity had already changed; allocation-size multiplication was also unchecked.
- Added capacity arithmetic bounded by the actual `int32_t max_pkt` field and `SIZE_MAX / sizeof(iovec)`. Reallocation now uses a temporary pointer and publishes pointer/capacity only after success. Initialization validates positive, representable message counts and the initial allocation product.
- Added GNU89/Werror/ASan/UBSan tests for normal growth, limit saturation, invalid states, signed-capacity exhaustion and allocation multiplication overflow. Extended the existing UDPXY workflow and production-source checker. Exact-head Actions are pending; no firmware or IPTV runtime claim.

---

## 2026-11-30 — Correct BusyBox logread shared-memory attach failure check

- BusyBox `logread_main()` treated `shmat()` failure as `NULL`. System V `shmat()` reports failure as `(void *)-1`; the code could therefore continue with the invalid pointer and dereference it at `shbuf->tail`, crashing the log reader instead of reporting the attach error.
- Added a tiny shared result policy and changed logread to reject exactly the `(void *)-1` sentinel before semaphore lookup or shared-buffer access. NULL remains classified as a possible successful mapping, matching the API contract.
- Added GNU89/Werror/ASan/UBSan tests for the failure sentinel, NULL and ordinary mapping values, plus a source-order checker and a dedicated path-filtered workflow.
- The prior LPD printer-lock and transactional reservation suite passed exact-head LPRng #46485620902 on `a50f30540f5efd9d7910661776b83fc1ef92bc83`; XY-C1 #46485620695 was building on that predecessor at last poll. New BusyBox and firmware validation are pending on this commit.

---

## 2026-11-30 — Require successful LPD busy-state publication before worker fork

- After acquiring the printer lock, LPD previously ignored both `nvram_set_int_temp("MFP_busy", 1)` and `nvram_set_temp("u2ec_busyip", ...)` results, then unlocked and forked anyway. A backend failure could let another printer service observe an idle device and start a competing job.
- Added an injectable reservation transaction: publish busy first, then owner metadata; if either write fails, compensate under the still-held printer lock, do not fork, close the accepted client, and preserve the original error. A failed busy-marker rollback is reported and leaves the possibly-published marker intact (fail closed).
- Added GNU89/Werror/ASan/UBSan failure-injection coverage and production source-order assertions. The exact LPRng SIGCHLD workflow #46485003710 also confirms the prior printer-lock fix and corrected source checker PASS before this slice.
- Current reservation source SHA requires exact-head LPRng and XY-C1 verification.

---

## 2026-11-30 — Fix LPD lock-order checker to inspect the successful reservation path

- Exact LPRng workflow #46483712507 on `df6515d38fbf0e0ea0ccf9704d6485ce59f4eb93` compiled and passed all host policy binaries, including the new fail-closed printer-lock test. Its source checker then failed because the reservation slice contains an intentional early `file_unlock(lock)` in the already-busy rejection branch before the successful `MFP_busy=1` update.
- Corrected the source contract to locate the successful busy-state publication first, then assert the corresponding busy-IP write and subsequent unlock. Production C source and policy tests are unchanged; exact LPRng rerun pending.

---

## 2026-11-30 — Validate remote U2EC PipeHandle indices before descriptor access

- The 32-bit and 64-bit U2EC URB dispatchers decoded peer-supplied PipeHandle nibbles for `ABORT_PIPE` and `RESET_PIPE`, subtracted encoding biases without checking sentinel values, then indexed configuration/interface/alternate/endpoint arrays. This bypassed existing bounds checks in other URB paths; malformed TCP requests could underflow indices or read beyond device-owned descriptor arrays.
- Added a checked PipeHandle decoder and a validated endpoint-address resolver. Both URB widths now use the resolver before `usb_clear_halt()` and `usb_resetep()`; invalid indices fail closed before opening or touching the USB device.
- Added GNU89 host regressions for valid encoded handles, invalid sentinel/underflow cases and null outputs, plus source checks for all four abort/reset handlers. Exact U2EC Actions for this commit are pending; no physical USB-device runtime claim.

---

## 2026-11-30 — Correct LPD printer-lock source checker ordering

- Exact LPRng run #46483436981 on `cafdd069beb45ba81982e0a629b1e5136327a905` compiled and passed the new GNU89/Werror/ASan/UBSan printer-lock policy test and every preceding host regression. The Python integration checker then stopped before evaluating the new call-site assertions because `main_body` and the prior rollback slice were initialized later in the checker.
- The checker now extracts the LPD main body and brace-balanced rollback function locally before using either. Production source and C test behavior are unchanged.
- Exact-head LPRng rerun pending; XY-C1 #46483436485 on the production source SHA was still in progress at last poll.

---

## 2026-11-30 — Fail closed when LPD printer-state lock acquisition fails

- Four LPD state paths previously ignored a failed `file_lock("printer")`: periodic busy-state reconciliation, raw-socket admission, accepted-worker reservation and failed-fork rollback. They could read or mutate shared busy/NVRAM state without owning its cross-process lock.
- All four now require a nonnegative lock descriptor before the protected operation. Descriptor zero remains valid. Failed raw admission is deferred; failed accepted-client reservation closes the socket; failed-fork rollback preserves the busy reservation rather than racing another owner, while still releasing the client descriptor.
- Added a GNU89/Werror/ASan/UBSan policy regression for negative descriptors and descriptor zero, plus production source-order assertions for every protected call site. Exact-head LPRng and XY-C1 validation pending.

---

## 2026-11-30 — Normalize WSD Content-Type field handling

- The WSD HTTP parser recognized only the exact case-sensitive prefix `Content-Type: `. HTTP field names are case-insensitive, so lowercase/uppercase or tab-separated valid headers were ignored; an unsupported media type in a differently-cased header could therefore bypass the parser's media-type check. Multiple Content-Type fields were not rejected.
- Added case-insensitive field extraction with optional SP/HTAB after the colon, validates the SOAP 1.2 media type case-insensitively (with trailing optional whitespace), rejects malformed lookalikes, unsupported types and duplicates. Existing behavior that does not require Content-Type to be present is retained.
- Added GNU99/Werror/ASan/UBSan regression cases for casing, whitespace, mismatched media types, malformed field names and duplicates at the parser source-contract level. Exact bounded HTTP framing Actions pending.

---

## 2026-11-30 — Correct WSD horizontal-tab test literals

- Post-commit source review caught that the new C helper and regression fixture encoded a backslash-plus-`t` sequence rather than the intended horizontal-tab character. Corrected both character constants and the fixture string before accepting the WSD HTTP framing CI result.
- No behavior is claimed verified from the initial parser commit; the current exact-head WSD framing workflow is the required compile, sanitizer and source-contract check.

---

## 2026-11-30 — Parse WSD Content-Length field syntax consistently

- The WSD HTTP parser only recognized the exact spelling `Content-Length: ` (one literal space after the colon). Valid HTTP field values using no optional whitespace or horizontal tab were ignored; in a request containing both a recognized Content-Length and an alternate valid duplicate, that duplicate escaped the parser's duplicate-field rejection.
- Added a case-insensitive field recognizer that accepts the HTTP optional whitespace after the colon, distinguishes unrelated fields, and rejects malformed Content-Length lookalikes. The parser now tracks field presence separately from its numeric value and rejects every duplicate before reading the body.
- Added host regression coverage for standard, lowercase, uppercase, no-space, tab/space, unrelated and malformed field variants, plus source-contract assertions for duplicate rejection. Exact WSD HTTP framing Actions pending; this parser test does not claim target-firmware or router runtime validation.

---

## 2026-11-30 — Pace empty nonblocking reads in p910nd bidirectional mode

- In bidirectional mode, `printerToNetworkBuffer` is initialized with `detectEof=0`, and `readBuffer()` maps `EAGAIN/EWOULDBLOCK` and zero-byte reads to result zero. The printer descriptor can remain readable on zero/EOF; the old pacing timer was entered only for `result > 0`, allowing a persistent zero-result descriptor to cause a tight select/read loop.
- Added `p910nd_printer_read_needs_pacing()` and now apply the existing 100 ms monotonic delay to every nonnegative printer-read result. Positive-byte logging remains positive-only; hard read errors preserve existing error/stop-polling behavior.
- Added GNU89/Werror/ASan/UBSan policy coverage for positive, zero and negative read results and an integration source contract requiring the pacing predicate in the actual printer-read branch. Exact p910nd Actions pending.

---

## 2026-11-30 — Align MTD checker with renamed workflow step

- Exact MTD run #46479547391 on `db204d5d3b59bc236ea2fc08ccba37d2112022b8` passed all three host/policy regression steps and the whitespace-insensitive mapped-verifier source assertion. It then failed because the checker still expected the old workflow label `Compile and run shared MTD read result regression`, while the actual workflow was renamed to `Compile and run shared MTD read and NAND bad-block mapping regressions`.
- Updated the exact step-name contract. This follow-up changes only the integration checker and handoff/log metadata; production source and test behavior are unchanged. Exact rerun pending.

---

## 2026-11-30 — Correct over-escaped MTD whitespace normalization

- Follow-up checker SHA `cf0cbcc9369e99d48ad667351070956bcc7f9664` used the raw regex `r"\\s+"`, which matches a literal backslash sequence rather than arbitrary C whitespace. Replaced it with `"".join(write_body.split())` so the full mapped-verifier call is checked independent of formatting.
- Exact MTD workflow #46479345445 for the previous SHA was IN_PROGRESS at last poll. Checker correction and exact rerun pending; no production code changes.

---

## 2026-11-30 — Make NAND mapped-readback source contract formatting independent

- Exact MTD workflow #46479008063 on `74731a8df40efd75a043ef8f230bcb28a084f9c2` passed the GNU89/Werror/ASan/UBSan bad-block mapping regression, EEPROM factory/read policy and atomic config-file publication tests. Its Python production integration checker failed only because it expected the mapped-verifier call on one line; the valid C invocation spans two lines.
- Normalize whitespace in the extracted `flash_mtd_write()` body before matching the full argument sequence. No production source or test behavior changed. Exact MTD rerun pending.
- Same-SHA AI handoff #46479007841 PASS; XY-C1 #46479007973 remains in progress with Build/TRX/artifact not yet confirmed.

---

## 2026-11-30 — Verify NAND MTD writes through the bad-block relocation map

- `flash_mtd_write()` already relocated logical erase blocks around NAND bad blocks by accumulating `bad_shift`, but its non-UBI verification called `flash_mtd_read()` over the original offset/count. When an erase block was skipped, valid relocated output was read from the wrong raw offsets and reported as a verification failure after the write had completed.
- Added one bounds-checked erase-block resolver shared by the write path and readback. Verification now advances through logical chunks while reading each from the same mapped physical block used during the write; bad-block probe errors and exhausted partition space remain fail-closed.
- Extended the GNU89/Werror/ASan/UBSan MTD policy regression for clean mappings, consecutive bad blocks, propagated shifts, partition exhaustion, probe errors and invalid boundaries. The host policy test passed locally; exact MTD Actions and XY-C1 validation for this commit are pending.

---

## 2026-11-30 — Align Infosvr source checker with send-bounds test output

- After the file-scope test placement was corrected in `65bf4a700251a7ec1c7921c2da449a0511b803ed`, exact Infosvr run #46477576334 compiled and passed all GNU89/Werror/ASan/UBSan packet, dispatch, PID-file, signal, interface, select-FD, daemon-failure and lifecycle-lock tests.
- The Python integration checker then failed solely because it still required the previous output text `infosvr packet initialization, length and UDP truncation policy: PASS`; the C regression now prints `infosvr packet initialization, receive and send bounds policy: PASS`. Updated the exact message matcher without relaxing behavior assertions. Exact rerun pending.

---

## 2026-11-30 — Move Infosvr send-bound assertions into the test entry point

- Exact Infosvr run #46477370721 on `90c515943df91b7acea6e444354be63c5b04f7bd` failed at the first GNU89 compile because the new send-argument assertions were placed at file scope. No runtime tests or source contracts ran in that attempt.
- Moved the assertions into `main()` after the local declarations. Production `send_packet()` guard is unchanged; exact rerun pending.

---

## 2026-11-30 — Bound Infosvr sendto buffer and length arguments

- `send_packet()` accepted an unvalidated signed `int size` and passed `(size_t)size` to `sendto()`. Negative values can become huge unsigned lengths, and a NULL buffer was left to the syscall to diagnose.
- Added a shared policy gate requiring a non-NULL packet and a frame length from 1 through the existing 512-byte discovery buffer before any address setup or `sendto()`. The only current production caller sends the existing 512-byte response, so valid behavior is unchanged.
- Extended the GNU89/Werror/ASan/UBSan packet policy tests and the integration checker to cover NULL, zero, negative, over-limit and valid full-frame sizes. Exact Infosvr, AI handoff and XY-C1 verification pending.

---

## 2026-11-30 — Reject invalid LPRng Checkwrite pointers before use

- `Checkwrite()` assumed both caller pointers were valid and used `file` in a debug `%s`, then dereferenced `statb` with `memset()`, before any guard. A NULL path or status pointer could crash the printing daemon.
- Added `lprng_checkwrite_validate_args()` and call it at function entry, before logging, memory access or open. Invalid pointers return `-1/EINVAL`; successful validation leaves incoming errno untouched.
- Extended the existing GNU89/Werror/ASan/UBSan regression and Python source contract for NULL path/stat cases and required validation ordering. Exact LPRng, AI handoff and XY-C1 verification pending.

---

## 2026-11-30 — Report recursive shared file-lock refusal as EDEADLK

- `file_lock()` intentionally rejects same-process reentry before opening the lock path, preventing a second descriptor from bypassing process-associated POSIX record-lock semantics and avoiding fd leakage. The rejection previously returned `-1` without setting `errno`; callers that preserve and log the error could surface an unrelated stale errno.
- Set `errno = EDEADLK` on the reentry path. The GNU89/ASan/UBSan regression now seeds `EACCES` before every one of 128 rejected reentries and requires `EDEADLK`, while retaining the open-fd count invariant.
- Exact combined shared/POSIX/SysV workflow #46474889827 passed on predecessor `ab25db0524ef1cd1c5a503b67f367c5ce1445efd`. Exact-head shared, AI handoff and XY-C1 Build/TRX/artifact for this production change are pending.

---

## 2026-11-30 — Isolate the SysV semaphore host regression key

- The first shared workflow #46474518129 exposed a compile-only test bug (private `semid_bs` access), corrected in #46474889827; the corrected GNU89/Werror/ASan/UBSan file-lock + semaphore regression and AI handoff #46474889907 now PASS on `ab25db0524ef1cd1c5a503b67f367c5ce1445efd`.
- The test previously removed the fixed firmware `KEY_ID` semaphore before exercising the initializer. Added a compile-time-required `BIN_SEM_TEST_KEY` and configured the workflow with a dedicated host-only key, so running the regression cannot interfere with a live firmware semaphore.
- Production still defaults to `KEY_ID`; exact shared and XY-C1 reruns pending on this commit.

---

## 2026-11-30 — Keep SysV semaphore regression within the public API

- Exact shared regression #46474518129 compiled the production and test translation units until the test's private-state assertion failed: `semid_bs` is intentionally file-local to `bin_sem_asus.c`. The semaphore lifecycle test already verifies teardown by checking that `semget(KEY_ID, 1, 0)` returns `ENOENT` after `IPC_RMID`; removed the unnecessary private-global assertion.
- No production code or exclusion assertion changed. The forked child still attaches while the parent owns the semaphore and the test verifies its value remains zero. Exact rerun pending.

---

## 2026-11-30 — Preserve an existing SysV binary semaphore lock

- `bin_sem_init()` previously ran `semctl(SETALL, 1)` after both successful creation and the `EEXIST` attach path. A second process initializing an existing semaphore while another process held it at zero could reset it to one and allow concurrent entry into the protected section.
- Initialization now sets the initial value only for the process that actually created the semaphore set. Attaching to an existing set leaves its live value untouched. A forked regression holds the semaphore in the parent while a child calls `bin_sem_init()`, then asserts the value is still zero before release.
- `bin_sem_dealloc()` now passes a defined `semun` argument, uses semaphore index zero, and clears `semid_bs` after successful removal. Exact GNU89/Werror/ASan/UBSan regression, AI docs, and XY-C1 Build/TRX/artifact are pending.

---

## 2026-12-01 — Correct LPRng Checkwrite source-contract function boundary

- The Checkwrite errno change was committed at `f16f87f673ba8249e3c5f61381778c4cd89fa50d`. Review immediately found its Python checker searched for the two-character sequence `\\n` rather than a newline at the function boundary. The production helper and C regression are unchanged by this follow-up.
- Replaced the escaped matcher with `chr(10)` boundaries and renamed the workflow step to reflect both Checkread and Checkwrite contracts. Run #46473671355 on the preceding SHA had not yet reached the source-check step when observed; its exact outcome should be recorded after completion. Exact checker rerun pending.
- XY-C1 #46473671169 on production SHA `f16f87f673ba8249e3c5f61381778c4cd89fa50d` was still in progress before Build at last poll. This is a checker-only follow-up.

---

## 2026-12-01 — Preserve LPRng Checkwrite F_GETFL errno

- `Checkwrite()` saved `errno` after `open()`, but a later `fcntl(F_GETFL)` failure only set the failure status. Its final cleanup restored the stale open-time errno, hiding the descriptor-flag error.
- Added `lprng_checkwrite_get_flags()` to capture the F_GETFL failure errno before logging/cleanup. Production Checkwrite uses it; GNU89 regression covers a valid descriptor, invalid-descriptor `EBADF`, and invalid arguments. Existing Checkread FIFO/symlink behavior is retained.
- Checkread FIFO regression #46450143082 PASS on checker-correction SHA `431ab00e`. BusyBox IPv6-only and dual-stack fixtures PASS on `5f29275f`; XY-C1 Build/TRX/artifact were pending at last poll. New exact LPRng and XY-C1 checks pending on this commit.

---

## 2026-12-01 — Restore roadmap UTF-8 byte-limit compliance

- AI handoff #46472408429 on `5f29275f63e1d20136e48df6069e600b2979cf1f` failed only because `REFACTOR_ROADMAP.md` was 131229 UTF-8 bytes, 157 above the 131072-byte hard limit.
- Compressed the LAN DHCP status row while preserving the active transport fix, regression coverage and honest L3/L4 boundary. The roadmap is now 130247 UTF-8 bytes (limit 131072).
- On that same source SHA, dual-stack and IPv6-only production-source packet-info fixtures, ancillary-bounds, MiniUPnP, 802.1x and Process inventory checks passed. XY-C1 #46472408495 was building; TRX/artifact pending. Exact AI docs rerun is required.

---

## 2026-12-01 — Regress the dual-stack mixed-family UDP source-selection contract

- The dual-stack compatibility follow-up restored the prior condition that allows an IPv4 source address to accompany an IPv6 destination while carrying IPv4 `IP_PKTINFO`. The existing IPv6-only fixture cannot exercise this mixed-family branch because it deliberately removes the IPv4 macro.
- Added a second fixture that includes the production `libbb/udp_io.c` translation unit with both packet-info families enabled and checks the exact ancillary level/type/source address for IPv4-source→IPv6-destination, plus the IPv6-source→IPv6-destination path. It is wired into the XY-C1 push trigger and GNU89/Werror/ASan/UBSan job.
- On the preceding production SHA `efdcfed9e56f33628462789f7a34cf38645e45d0`, the IPv6-only source regression passed; XY-C1 was still building at `Build XY-C1` and TRX/artifact were pending. The dual-stack fixture's exact-head run remains pending.

---

## 2026-12-01 — Preserve existing dual-stack IPv4-source send semantics

- Review of the IPv6-only packet-info fix found that its new IPv4 send branch had become narrower than the original dual-stack condition: an IPv4 source paired with an IPv6 destination had previously received the IPv4 `IP_PKTINFO` ancillary record. Restored the original family-selection condition when `IP_PKTINFO` is defined, and kept the IPv6 branch as an `else if` in dual-stack builds; when the IPv4 macro is absent, the IPv6-only branch remains a standalone `if`.
- This follow-up preserves the prior mixed-family behavior while retaining the repaired IPv6-only `recvmsg`/ancillary and `sendmsg` paths. The new actual-source IPv6-only fixture already passed on ancestor `b437017001df6e032c5acfd8c1110d85e6df5724`; this compatibility-only follow-up needs exact-head Actions and Build/TRX/artifact verification.
- U2EC #46471115998 and AI handoff #46471115827 passed on `cde7ac488a7fcb414ae708ddd1832954b01e22a5`.

---

## 2026-12-01 — Make U2EC descriptor assertions independently auditable

- The U2EC host regression on ancestor `4240a11e6d698dbdd809ac95abfc27c65d5f3a2b` compiled under GNU89/Werror/ASan/UBSan and all runtime assertions passed. Its exact workflow #46470102786 then failed only in the Python source checker because the fixture combined `status.st_nlink == 2` with the preceding `stat()` assertion and combined `FD_CLOEXEC` with the `fcntl()` success check.
- Split those two checks into sequential assertions. This preserves the same runtime conditions, makes the security invariants individually visible to the existing checker, and avoids weakening the contract.
- Exact U2EC and AI handoff reruns are pending on this commit. XY-C1 #46470636536 on preceding transport source SHA `b437017001df6e032c5acfd8c1110d85e6df5724` has passed the existing UDP packet-info regression and the new actual-source IPv6-only fixture; Build XY-C1 was still running, with TRX/artifact pending.

---

## 2026-12-01 — Preserve IPv6 packet-info without IPv4 IP_PKTINFO

- Closed the prior FRP slice: exact FRP workflow #46467615360 on `509c99cfc94f97388ad8b325c3652f74de16e37c` passed all 22 steps. XY-C1 #46466701169 on production source `efd37cde924b523317c09f55387f9e5599875d81` passed Build, TRX verification and artifact upload; artifact SHA-256 `004d9e6c6e7417f04dcc3562d62f3e47744905ed08207b30b50ed9a8ac84b553`.
- Found a BusyBox transport feature-guard mismatch: `send_to_from()` and `recv_from_to()` selected IPv4-only `sendto()/recvfrom()` whenever `IP_PKTINFO` was absent, even where IPv6 `IPV6_PKTINFO` existed. This discarded IPv6 ancillary interface/scope metadata and source-address selection.
- Updated both helpers to retain message-control I/O whenever either family is supported, and conditionally allocate/parse only family-specific control records.
- Added a GNU89/Werror/ASan/UBSan fixture that includes production `udp_io.c` using a test `libbb.h` that hides `IP_PKTINFO` but retains IPv6 packet info. It checks receive scope/address, send source-address control data and IPv6 socket-option setup. The fixture is wired into XY-C1's push path filters and validation job. Exact-SHA Actions and Build/TRX/artifact results are pending.

---

## 2026-11-30 — Harden the U2EC hotplug log append path

- On little-endian firmware, `hotplug_print()` writes to the predictable `/tmp/hotplug_usb` path through `fopen(path, "a")`. This follows a pre-planted symlink and can block the service on a FIFO before any file-type check; rotation does not protect the subsequent append.
- Added a descriptor-bound append helper using `O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC`, then `fstat()` checks for a regular file owned by the daemon with a single link before applying mode 0644 and converting the checked descriptor to a stream. The literal `fputs()` message path remains unchanged.
- Added GNU89 regression coverage for creation/append, close-on-exec, permission normalization, symlink referent preservation, hard-link rejection, FIFO/directory rejection and invalid paths. Exact U2EC, AI handoff and XY-C1 Build/TRX/artifact Actions pending.

---

## 2026-11-30 — Match FRP extraction contract to the validated role loop

- Exact FRP run #46467063669 on descendant `afd347656f829cf234a895151cd38801836e4378` passed archive download/cache, extraction helper/test syntax, atomic extraction fault-injection and all FRP lifecycle shell regressions. The final checker then rejected a hard-coded `frpc` path assertion even though production validates both roles inside `for frp_binary in frpc frps` using the dynamic `$frp_binary` path.
- The preceding checker-only correction also established the actual symlink-refusal syntax. This update checks the role loop and its regular/non-symlink/nonempty postconditions directly; no production behavior or regression expectation is weakened.
- Exact FRP source-contract rerun pending. XY-C1 exact source run #46466701169 on `in_progress`.

---

## 2026-11-30 — Correct FRP atomic-extraction source contract

- Exact FRP run #46466701241 on source SHA `efd37cde924b523317c09f55387f9e5599875d81` passed the download/cache regression, extraction helper/test syntax, atomic extraction regression and all FRP lifecycle shell regressions. The final Python source checker alone failed because it expected the symlink guard as `[ ! -L "$frp_target" ]`; the correct production implementation rejects the link with `if [ -L "$frp_target" ]; then`.
- Corrected the static contract to match that actual fail-closed branch. No product source or test behavior changed. Exact FRP checker rerun pending; same-source XY-C1 #46466701169 remained in progress at Build setup when last checked.

---

## 2026-11-30 — Publish FRP archive extraction atomically

- The package Makefile extracted the checksum-verified archive directly into the source tree. If `tar` failed after creating the package directory, the next build saw that directory and skipped extraction, leaving a partial package to fail later during ROMFS installation.
- Replaced direct `tar xf` with a dedicated helper that validates the archive member root and path components, extracts into a private same-filesystem staging directory, requires nonempty regular `frpc` and `frps` binaries, and atomically renames the complete package into place. Existing incomplete or symlinked package paths fail closed; failure cleanup removes partial staging state.
- Added regression coverage for successful/idempotent extraction, injected partial failure and retry, traversal rejection before extraction, incomplete-directory preservation and symlink rejection. Local shell syntax and extraction regression PASS. Exact FRP and XY-C1 Build/TRX/artifact Actions pending on THIS COMMIT.

---

## 2026-11-30 — Exercise FRP downgrade and path guards with a valid checksum

- Exact FRP run #46463005184 passed all new checksum/cache cases, then exposed a stale fixture counter: the added cases perform three more successful Wget invocations, so the HTTP/path rejection checks must expect eight rather than five.
- Those two negative-test invocations also omitted `FRP_SHA256`; the helper therefore rejected the missing required pin before reaching the HTTP-scheme or archive-name validation branches. They now pass the valid fixture pin and assert the unchanged count of eight.
- No production behavior changed. Exact-head FRP rerun and XY-C1 Build/TRX/artifact remain pending.

---

## 2026-11-30 — Pin FRP v0.60.0 MIPSLE archive to its SHA-256

- The FRP package previously accepted any nonempty tar-valid cache or HTTPS download. TLS authenticated the connection but did not pin the requested release bytes, allowing a substituted valid archive to be reused or published.
- Added a version-specific SHA-256 pin for `frp_0.60.0_linux_mipsle.tar.gz`. The helper now fails closed for missing/malformed pins or missing `sha256sum`, verifies cache bytes before reuse, and verifies the private staged download before tar validation and atomic publication.
- Expanded the fake-Wget regression for valid-but-mismatched cache replacement, malformed pin rejection without cache/network access, mismatched download rejection, retry success and verified-cache reuse. Exact FRP and XY-C1 Actions pending.

---

## 2026-11-30 — Reap workers that fail UDPXY client registration

- After a successful `fork()`, `udp_relay()` returned an `add_client()` error without terminating the newly created child. If source metadata lookup or client registration failed, the relay remained alive but was absent from the parent client table, so restart/shutdown could not target it through `terminate_all_clients()`.
- Added a checked cleanup policy that sends SIGTERM only when registration failed and the child PID is positive. The parent logs unexpected cleanup errors (but treats ESRCH as already-exited) and restores the original registration errno.
- Extended the GNU89/Werror ASan/UBSan fork-policy test and source integration checker. Exact-head UDPXY and XY-C1 verification pending.

---

## 2026-11-30 — Check the shared UDPXY EINTR limit in its owning policy header

- Exact request-parser workflow #46460734716 ran all parser, RTP, HTTP-send and receive EINTR regression binaries successfully, then its Python checker failed because it searched for `UDPXY_IO_EINTR_RETRY_LIMIT` inside `udpxy_recv_retry_policy.h`. That wrapper deliberately delegates the retry budget to `udpxy_io_retry_policy.h`.
- Updated the source checker to require the include edge and assert the retry-limit constant in the shared policy header. This is a checker-only correction; production UDPXY behavior is unchanged. Exact-head rerun pending.

---

## 2026-11-30 — Fail closed when UDPXY cannot fork a relay worker

- `udp_relay()` tested only whether `fork()` returned nonzero. The error result `-1` therefore entered the parent path and was registered through `add_client()` as if it were a worker PID. This could consume a client slot permanently, report a phantom client and leave the accepted socket without a relay process.
- Added explicit fork-result classification. Fork failure now logs the saved errno, returns HTTP 503 and `ERR_INTERNAL` without registering a client; child and positive-parent results remain distinct, and the original fork errno is restored after response handling.
- Added a GNU89/Werror ASan/UBSan regression for failed/child/parent classification and a source-order checker; the focused UDPXY workflow now runs both. Exact-head CI and XY-C1 verification pending.

---

## 2026-11-30 — Correct LPRng bounded PID-reader source assertion

- Exact LPRng workflow #46459615020 on `282165921bc126e7a1f128d6b123092e3d8110ff` compiled and ran the GNU89/ASan/UBSan regression binaries, then failed in the integration checker because it searched for the single-line literal `process_io_system_read, NULL`; the actual call wraps the arguments across lines.
- Relaxed the source assertion to check the callback and NULL argument separately. This is a checker-only correction; no production source behavior changed. Exact-head rerun pending.

---

## 2026-11-30 — Keep LPRng legacy PID-file reads within the EINTR budget

- `read_lpd_pidfile_legacy()` wrapped the shared `process_io_read()` helper in its own EINTR retry loops. The shared helper already retries eight interruptions before returning EINTR; the outer loop reset that budget indefinitely under a continuous signal stream.
- Added `lpd_pidfile_read_legacy_bounded()` to read the bounded PID record and one-byte overflow probe through `process_io_read_with_retry()`. Retry exhaustion now propagates to the caller, which closes the descriptor and returns the error without restarting the budget.
- Extended the GNU89 regression for successful retry, bounded exhaustion, non-EINTR error propagation and oversized records. The SIGCHLD source checker now rejects a second outer retry loop. Exact host and XY-C1 verification pending.

---

## 2026-11-30 — Fix HTTPD syscmd PATH environment lifetime

- `sys_script()` passed a stack-local `char path_env[64]` to `putenv()`. POSIX `putenv` retains the caller's pointer, so the process environment could keep a PATH pointer into expired stack storage and later calls could overwrite it.
- Replaced the borrowed buffer with `setenv("PATH", SYS_EXEC_PATH_OPT, 1)`, which copies the value into environment-owned storage. If the environment update fails, the pending command is cleared, a warning is logged, and no command is executed.
- Added an exact-source contract to the HTTPD host workflow. Exact-head HTTPD and XY-C1 Build/TRX/artifact checks pending.

---

## 2026-11-30 — Index the preserved LPRng development-log batch

- Exact AI handoff run #46456926709 on `ada72019` passed the root log-window check, then found one archive inventory gap: `docs/dev-log/2026/11/part-046.md` existed and was described in the index narrative but lacked its machine-readable table row.
- Added the missing row with the verified 105-record count, chronological range, UTF-8 byte size and Git blob SHA. Archived content is unchanged; exact AI rerun pending.

---

## 2026-11-30 — Restore networkmap's default executable build target

- XY-C1 firmware run #46453678866 on source baseline `e08b22f5` passed all pre-build checks but failed during ROMFS assembly: `networkmap/src/Makefile` declared `networkmap.o: networkmap_lease_file_policy.h` before `all: $(EXEC)`. GNU make therefore selected the dependency-only rule as its implicit default goal, compiled only `networkmap.o`, never linked `networkmap`, and later failed to install the missing executable. This is a package Makefile defect, not a compiler failure.
- Moved the `networkmap.o` dependency rule below `all: $(EXEC)`, restoring the package's intended default link target. Extended the existing networkmap source-contract checker to pin target ordering; the dedicated networkmap regression and exact XY-C1 Build/TRX/artifact run are pending on this commit.
- Shared POSIX file-lock regression #46455572347 PASS on parent `22039e5a`. AI handoff check #46455572572 failed because the root development log reached 120 records; this commit rotates the oldest 100 records verbatim, retains the newest 20, and adds this 21st current record.

---

## 2026-11-30 — Fix shared-file-lock regression header

- Exact shared POSIX file-lock run #46455235400 on `0e7ef8ba` failed before executing the regression because the newly added assertions referenced `errno` and `EINVAL` without including `<errno.h>`.
- Added the missing standard header to the test translation unit. Production code is unchanged; exact-host rerun pending.

---

## 2026-11-30 — Harden shared POSIX file-lock paths

- `file_lock()` opened privileged `/var/lock/<tag>.lock` paths without no-follow or inode validation, then wrote PID metadata through the opened file. A planted symlink could redirect that write; hard links and special files were not rejected, and slash-containing tags could escape the intended lock directory.
- Lock acquisition now opens with `O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK` and mode 0600, then requires an effective-UID-owned single-link regular file without group/world write permission. Empty, dot, dot-dot and slash-containing tags fail closed.
- GNU89/Werror ASan/UBSan regression extended for symlink target preservation, FIFO/directory/hard-link rejection, tag validation, inode ownership/mode/link count and FD_CLOEXEC. Exact-head workflow and XY-C1 Build/TRX/artifact are pending.

---

## 2026-11-30 — Harden the web_ex VPN lease JSON reader

- A source-wide HTTPD scan found `ej_get_vpns_client()` in `web_ex.c` still used plain `fopen("/tmp/vpns.leases")`. The earlier ralink.c lease fix did not cover this separate JSON status callback; a planted symlink could be followed and a FIFO could block the privileged HTTPD worker.
- Moved the descriptor-to-`FILE *` adapter into the common HTTPD lease policy header and routed the web_ex callback through it. The same helper is used by both DNSMasq readers and the ralink VPN table. Extended the GNU89/Werror/ASan/UBSan regression to test regular-file reads and reject symlink/FIFO/directory/missing/invalid paths through the stream API.
- Exact-head HTTPD source contract, host regression and XY-C1 Build/TRX/artifact pending.

---

## 2026-11-30 — Use the HTTPD syslog identifier in NAT capture error reporting

- Parent main SHA: `9bdf93d7b28b268abe6005bf7beed1ef2614b596`.
- Exact XY-C1 run #46450673115 on production source `33ddb0a1a464ff13135e172a89ce53ab1d88ec72` failed during the firmware compile at `httpd/src/ralink.c:474`: `LOGNAME` was undeclared. This is a compile-time defect in the new NAT pipe error path, not an infrastructure failure.
- Use the existing `SYSLOG_ID_HTTPD` identifier from `httpd.h`; pin the logger identifier in the NAT source checker and explicitly include `ralink.c` in the XY-C1 HTTPD source-trigger regression.
- HTTPD run #46450672921 compiled and executed the lease-file and command-output GNU89/ASan/UBSan regressions successfully, then failed in the source checker because the pull_request path list omitted the new NAT policy/test/checker. The matching path entries were added to both push and pull_request in main commit `9bdf93d7`; exact source-triggered rerun is pending.
- Firmware Build/TRX/artifact are not verified; the previous target build stopped at the HTTPD compiler error before TRX verification.

---

## 2026-11-30 — Wire NAT command-pipe regression into pull-request triggers

- Exact HTTPD run #46450672921 on `33ddb0a1`: DNSMasq lease contract and both GNU89/Werror/ASan/UBSan binaries passed; NAT source checker failed because new policy/test/checker paths were added to push but omitted from pull_request.
- Added the same trigger paths to pull_request. Production source and test behavior are unchanged; exact rerun pending.

---

## 2026-11-30 — Remove privileged HTTPD NAT output redirection through shared /tmp

- `ej_nat_table()` redirected privileged `iptables` output to predictable `/tmp/nat.log`. A local user able to plant that path could make a root HTTPD request truncate an arbitrary file through a symlink; a FIFO could block the request during shell redirection.
- Replaced the file round-trip with a fixed-command `popen()` pipe and `pclose()` wait-status handling. Added GNU89/Werror ASan/UBSan coverage for captured output, nonzero child status and invalid inputs; the focused HTTPD workflow now checks the source and test.
- Exact-head HTTPD and XY-C1 Build/TRX/artifact validation pending.

---

## 2026-11-30 — Repair LPRng Checkread checker false positive

- Dedicated Checkread workflow #46449783930 on `0158d57458f9a953043a20370e3095b78c363f20` stopped at source-check step 3; compilation and FIFO runtime were skipped. The failing assertion `"stat(" not in policy` also matched the substring inside `fstat()` in a descriptive comment, so it did not actually distinguish pathname stat from descriptor fstat.
- Narrowed the assertion to reject `stat(path` and `lstat(` rather than rejecting the legitimate `fstat()` substring. Production source, policy implementation and test fixture are unchanged; exact-head workflow rerun pending.
- On `0158d574`, LPRng SIGCHLD #46449783940, AI docs #46449783985, Process inventory #46449784014, MiniUPnP select #46449784082/UDP #46449784117/NFQUEUE #46449784302 and 802.1x #46449784012 passed. XY-C1 #46449784056 and NVRAM #46449784016 were still in progress.

## 2026-11-30 — Prevent LPRng Checkread from blocking on FIFO paths

- `Checkread()` used a blocking `open(O_RDONLY|O_NOCTTY)` and ran its regular-file `fstat()` guard afterward. A FIFO substituted at a file path LPD attempts to read could therefore park a privileged process in `open()` before the guard was reached.
- The read-open helper now uses `O_NONBLOCK`; `Checkread()` fstats the opened descriptor, keeps its regular-file-only check, then clears `O_NONBLOCK` for regular files so normal reads retain their prior semantics. Existing symlink-following behavior is deliberately preserved. NULL path/stat arguments are rejected safely.
- Added a GNU89/Werror/ASan/UBSan regression for regular-file contents and restored flags, symlink compatibility, FIFO/directory rejection, missing/empty/NULL paths, 64 repeated FIFO attempts with stable FD count, and a 10-second hard timeout. Local test PASS; exact-head Actions pending. XY-C1 path filters already include all `trunk/user/LPRng/**` production sources.

## 2026-11-30 — Extend safe lease-file opens to VPN leases

- The HTTPD DNSMasq lease reader was already protected, but ej_vpns_leases() still used fopen("/tmp/vpns.leases") on another file in shared /tmp. A substituted symlink could redirect the reader and a FIFO could stall a web request.
- Generalized the descriptor-to-FILE wrapper to accept a path and routed both DNSMasq and VPN lease displays through the same O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC + fstat/S_ISREG + clear-nonblocking + fdopen policy. Existing generic fixture already exercises regular, symlink, FIFO, directory, missing and invalid paths with FD_CLOEXEC/blocking checks.
- Source contract now pins both DNSMasq IPv4/IPv6 reads and the VPN lease reader to the checked wrapper. The dedicated HTTPD lease workflow is triggered by ralink.c; exact-head rerun pending.

---

## 2026-11-30 — Harden Networkmap dnsmasq lease-file lookup

- Follow-up to the HTTPD reader fix: networkmap's independent lookup_dhcp_list() still opened the same shared /tmp/dnsmasq.leases path with plain fopen(), so a substituted symlink could be followed and an attacker-created FIFO could stall the scanner.
- Added a descriptor-based stream opener that uses O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC, fstats the opened inode, accepts only regular files, clears O_NONBLOCK after validation and then fdopens it. The original missing-file behavior remains a quiet return.
- Added GNU89/Werror/ASan/UBSan coverage for readable regular files, symlinks, FIFOs, directories, missing/empty/null paths, normal blocking flags and FD_CLOEXEC. The existing Networkmap workflow now compiles/runs it and pins both new paths in push/PR triggers.
- HTTPD dnsmasq lease safety SHA 6b9fd1ec: dedicated workflow #46446891281, AI docs #46446891102, Process inventory #46446890979, MiniUPnP NFQUEUE #46446890922/select #46446891103/UDP #46446891390 and 802.1x #46446890994 PASS. NVRAM #46446891028 PASS; XY-C1 #46446891030 was still building. Local MIPS/runtime L4 not claimed.

---

## 2026-11-30 — Harden HTTPD dnsmasq lease-file opening

- The LAN lease display in `trunk/user/httpd/src/ralink.c:ej_lan_leases()` opened `/tmp/dnsmasq.leases` twice with plain `fopen()`. Because the path is in shared `/tmp`, a substituted symlink could be followed and an attacker-created FIFO could block the HTTPD request thread indefinitely.
- Added a descriptor-based opener using `O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC`, then `fstat()` and require `S_ISREG` before returning. It clears nonblocking mode only after verifying a regular file. The HTTPD wrapper then uses `fdopen()` and closes on failure while preserving the original errno. Both IPv4 and IPv6 lease scans use this wrapper.
- Added host regression for a readable regular file, symlink rejection, nonblocking FIFO rejection, directory rejection, missing/empty/null paths, and FD_CLOEXEC/normal read flags. Local GNU89/Werror/ASan/UBSan run PASS. Dedicated exact-head Actions and XY-C1 target Build/TRX/artifact are pending.
- Networkmap exact host/source workflow #46446335329 PASS on parent `f42ca417`; AI docs #46446335391 failed only because prior handoff omitted `## Active task`, which this checkpoint restores. No hardware L4 claim.

## 2026-11-30 — Finish Networkmap IBOX/NBNS source matcher migration

- The follow-up source checker run on `2eeb7deb` failed at the obsolete ARP cast; correction `305ec7a7` updated that token to `packet_buffer.data`.
- Reviewed all remaining packet-buffer references and found four more stale IBOX/NBNS expectations still referring to the previous `buffer` / `recvbuf` arrays. Updated recvfrom destinations and datagram capacity expectations to match the production union-backed byte members.
- No production code or test semantics changed. Exact-head Networkmap rerun on the resulting SHA is pending. The production-source XY-C1 gate remains associated with `73707513`; no same-SHA Build/TRX/artifact pass is claimed.

## 2026-11-30 — Correct networkmap alignment source matcher

- Exact networkmap run #46444921197 for `16f5e7b371703f67bd9f6b3f02d78be2b89e07b5` compiled and ran all host C regressions successfully, including the zero-initialized ARP/IBOX/NBNS alignment test. Its Python source contract failed at the ARP truncation assertion: it still expected the previous `sizeof(buffer)` spelling, while the aligned production code correctly uses `sizeof(packet_buffer.data)`.
- Updated the checker to match the union-backed buffer and explicitly require the production packet-buffer declaration/data member. No production source or test logic changed in this follow-up.
- Process inventory #46444921299 and AI docs #46444923923 PASS; MiniUPnP UDP #46444921209, select #46444921151, NFQUEUE #46444921138 and 802.1x #46444921120 PASS. Correction-only XY-C1 #46444921177 skipped Build/TRX/artifact. NVRAM #46444921067 was still in progress.
- Exact-head networkmap rerun pending; XY-C1 production-source validation remains tied to #46444454946 on SHA `73707513`.

---

## 2026-11-30 — Initialize networkmap alignment-test fixtures under Werror

- Exact networkmap Actions #46444454911 for source SHA `73707513a48dca1857f833c783208bc1033db75d` passed the signal, daemon identity, lifecycle lock, ARP, fixed-width packet strings, snapshot output, PID file and peer/NBNS tests. The new aligned-wire-buffer fixture failed to compile because GCC's `-Werror=maybe-uninitialized` flagged each uninitialized union local when its `.data` member was passed to the alignment helper.
- Zero-initialize all three test-only union objects and make the source checker require those initializers. Production receive-buffer alignment code is unchanged.
- On parent SHA, Process inventory #46444454947, AI handoff #46444454870, MiniUPnP UDP #46444455097, select #46444455012, NFQUEUE #46444454805 and 802.1x #46444454933 passed. XY-C1 #46444454946 was still installing dependencies before Build/TRX/artifact; NVRAM #46444455336 was still running.
- Corrected host regression and exact-head checks are pending; no new build or target pass is claimed.

---

## 2026-11-30 — Align networkmap wire-packet receive storage

- Defect: networkmap received ARP, ASUS IBOX discovery and NBNS datagrams into plain character arrays, then parsed those bytes through structs containing 16-bit or 32-bit fields. C only guarantees byte alignment for those arrays; strict-alignment MIPS targets can fault on typed accesses even when the datagram length is valid.
- Added union-backed byte buffers aligned by ARP_HEADER, IBOX_COMM_PKT_RES_EX and NBNS_RESPONSE, retaining the existing 64-byte ARP and 512-byte discovery capacities. All three recvfrom/parser paths now use the aligned byte member.
- Added a GNU89/Werror ASan/UBSan regression checking the actual union data-member addresses against each parser type's __alignof__ and verifying unchanged capacities. The networkmap source checker and push/PR workflow pin the three production buffers and execute the new regression; XY-C1 already watches trunk/user/networkmap/**.
- Exact-head networkmap, Process/AI and XY-C1 Build/TRX/artifact Actions are pending at commit creation. No local MIPS toolchain, firmware execution or physical-router L4 is claimed.

---

## 2026-11-30 — Restore roadmap size margin after shared lock slice

- Exact SHA `fc8ec40c4bf600b122ad40a61798d12ee2f7e9ec` passed the dedicated shared POSIX file-lock GNU89/Werror/ASan/UBSan regression (#46443620309), Process inventory (#46443620379), MiniUPnP UDP/select/NFQUEUE (#46443620246, #46443620134, #46443620399) and 802.1x (#46443620376).
- AI handoff check #46443620270 failed because the roadmap reached 131,326 bytes, exceeding its 131,072-byte hard limit. This docs-only follow-up compresses the just-added shared-lock row/priority entry to restore margin and records the exact validation boundary. No production source is changed.
- XY-C1 #46443620321 was still before the detector/build steps; NVRAM #46443620364 and Process lifecycle umbrella #46443620237 were still running. Target Build/TRX/artifact is not yet claimed.

## 2026-11-30 — Shared POSIX file-lock reentrancy and stale PID metadata

- Confirmed a process-wide descriptor leak in `trunk/user/shared/src/bin_sem_asus.c:file_lock()`: each same-process reentry opened the lock inode, detected its PID marker, and returned `-1` without closing the descriptor. Closing that second descriptor would release all POSIX record locks held by the process for the inode, so the old code intentionally retained it; repeated reentry could exhaust the daemon's descriptor table. The PID marker could also falsely reject a free lock after an interrupted process exit and PID reuse.
- Added a process-local active-path registry checked before `open()`, preserving the existing `-1` nested-call contract without another descriptor. The PID marker remains diagnostic only; `F_SETLKW` is the cross-process lock authority. After `fork()`, the child closes inherited registry descriptors because POSIX record locks are not inherited. Path truncation now fails with `ENAMETOOLONG`.
- Added a GNU89/Werror/ASan/UBSan regression for 128 nested attempts with stable FD count, stale same-PID metadata, and parent/child record-lock exclusion. The XY-C1 detector test and push path filter now classify the production shared object as a firmware input. Isolated host execution passed before commit; exact-head shared regression and XY-C1 Build/TRX/artifact Actions are pending. MIPS/uClibc and physical-router L4 are not claimed.

## 2026-11-30 — Correct handoff heading rejected by exact-SHA documentation contract

- The Ralink IAPP signal-safety source commit `53d9a36f551073c7a8d6bb9b216284c430b4ccac` passed its dedicated GNU89/Werror ASan/UBSan regression (#46442304858), Process inventory (#46442304802), Ralink lifecycle host job (#46442304951), 802.1x signal/FD_SET (#46442305105), MiniUPnP UDP (#46442305071) and MiniUPnP select (#46442304818).
- Exact AI handoff workflow #46442304876 failed because the new checkpoint labelled the active section `## Active source fix` rather than the contract's exact `## Active task`. This follow-up restores the required heading and records exact-SHA statuses; no production-source code was changed.
- At correction time XY-C1 #46442304960 was in ccache setup before Build/TRX/artifact; optional IAPP event-log MIPS compile under #46442304951 and NVRAM #46442304910 and NFQUEUE #46442304853 were still running. Target L3 is not claimed until the same source SHA has Build, TRX and artifact all PASS.

---

## 2026-11-30 — Defer Ralink IAPP termination cleanup out of signal context

- Found a signal-safety defect in `trunk/user/ralinkiappd/src/rtmpiapp.c`: SIGINT/SIGTERM invoked `IAPP_SocketClose()` from the handler. That routine walks global descriptor state, closes multiple sockets/pipes and can call `DBGPRINT`/syslog; it also updates ordinary struct state. This can interrupt the event loop during socket processing or re-enter logging.
- The `FlgIsTerminated` field was a plain `BOOLEAN`. It is now represented by `iapp_signal_flag_t` (`volatile sig_atomic_t`); the handler only sets this flag. `IAPP_SocketClose()` now runs after `IAPP_Start()` exits in ordinary task context.
- Moved flag initialization to the beginning of `IAPP_Task()`, before installing SIGINT/SIGTERM handlers. The old initialization at `IAPP_Start()` entry could erase a shutdown request delivered during setup.
- Added GNU89/Werror ASan/UBSan signal-delivery coverage and a static contract enforcing the minimal handler, early initialization and deferred cleanup. Existing XY-C1 path filtering includes `trunk/user/ralinkiappd/src/**`.
- Parent SHA `05818813abab1246f2f3c5c876f8feda9c05448d`: corrected WSDD2 wakeup #46437431373, Process #46437431507, NVRAM #46437431554, AI docs #46437431622 and other host checks passed; production-source XY-C1 Build/TRX/artifact had passed on WSDD2 parent #46436662119. New Ralink regression and same-SHA XY-C1 target validation are pending.

---

## 2026-11-30 — Fix WSDD2 signal-wakeup test fixture include

- Exact run #46436662408 for `b94f924a584ce81f217b5680d8ce9c03e9073ba6` failed before running the policy or source contract: the GNU89 test fixture passed `NULL` but omitted `<stddef.h>`. The production finite-select change was not implicated.
- Added the standard header and strengthened `check_wsdd2_signal_wait.py` to require it, preventing recurrence. Exact-head rerun is pending; no test pass is claimed yet.
- On parent SHA, Process inventory #46436662410, WSDD2 netlink #46436662310, fd_set #46436662158, AI docs #46436662140, hostname #46436662100, async handler #46436662088, MiniUPnP NFQUEUE/select/UDP and 802.1x passed. XY-C1 #46436662119 remained at Build; NVRAM #46436662178 remained in progress.

---

