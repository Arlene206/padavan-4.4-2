## 2026-12-05 UTC — Clear descriptor outputs on failed interface lookup

- `get_ifname_descriptor()` left caller-provided `ifindex` and optional `wan_no` untouched when the interface name was NULL or unknown. A failed lookup could therefore leak metadata from a previous successful lookup into later routing decisions.
- Added a small checked preparation policy that clears every non-NULL output before validating the required name/index arguments; the production adapter now invokes it before scanning the descriptor table. Existing matched-interface values and dynamic index lookup behavior are unchanged.
- Added GNU89/Werror ASan/UBSan coverage for NULL name, missing required output, optional WAN output, and an unmatched-name query. Extended the netutils source contract and both XY-C1 shared-header path filters for the production policy.

## 2026-12-05 UTC — Clear stale MTU output before validating interface names

- `get_interface_mtu_status()` returned EINVAL for a NULL or empty interface before clearing a valid `mtu` output pointer. Callers could therefore observe a stale MTU after a failed checked read, contrary to the status API's zero-on-error convention.
- Added a small injectable preparation policy that clears the output before validating the interface name, and made the production adapter call it before opening the socket. The public declaration now documents the output contract.
- Added NULL, empty, valid-interface and NULL-output regression cases under GNU89/Werror/ASan/UBSan; the focused host test passed. Added a source contract and both XY-C1 firmware path-filter entries for the new production header.

## 2026-12-05 UTC — Reject embedded NUL in sysfs counter streams

- The bounded WAN sysfs counter reader used `fgets()` and then parsed a C string. A record such as the bytes `123\\0garbage\\n` is read in full, but string parsing stops at the embedded NUL; the subsequent EOF check then sees no unread bytes and incorrectly accepts the prefix as counter 123.
- Replaced the line read with a bounded raw-byte read, explicit embedded-NUL rejection, and a framing check that permits at most one final newline. The output remains zero on every failure; overlong records fail with `EOVERFLOW`.
- Added binary fixtures for NUL before trailing data and NUL after the newline, plus trailing-record and capacity regressions. The GNU89/Werror ASan/UBSan host probe for the revised reader passed before commit; the WAN counter workflow source contract now requires the raw-byte and binary regression checks.
- XY-C1 already tracks both `net_ifstats_policy.h` and its test, so the production integration build will retrigger for this change.

## 2026-12-05 UTC — Clear stale hardware-address results on query failure

- `get_interface_hwaddr_status()` validated the interface name before clearing a valid output buffer. A NULL or empty interface therefore returned EINVAL while leaving stale MAC bytes visible. The legacy `get_interface_hwaddr()` duplicated the ioctl path and likewise left its output untouched on socket, name-copy or ioctl failures.
- Centralized output initialization: a valid six-byte destination is zeroed before interface-name validation. The legacy API now delegates to the checked status API and restores its `-1`/`errno` convention, keeping both entry points consistent.
- Added GNU89/Werror ASan/UBSan policy coverage for NULL, empty and valid interface arguments plus a source contract for both adapters. Added the production policy header to both XY-C1 path filters; exact firmware build/TRX/artifact remains required.
## 2026-12-05 UTC — Reject extra bytes and embedded NUL in WAN counter streams

- The production sysfs reader originally used `fgets()`, which could accept only the first line and hide a second record. A follow-up found that C-string parsing could also stop at an embedded NUL and accept a valid numeric prefix while ignoring the remaining bytes.
- Replaced the stream adapter with bounded raw-byte framing: reject embedded NUL, extra records/bytes after a final newline, and input that fills the bounded buffer. Keep the output value zero on failure.
- Added binary stream fixtures for NUL before trailing bytes and NUL after newline, as well as multi-line, over-capacity, empty and valid counter records. The first complete-stream implementation passed exact host regression #47568170562; the embedded-NUL follow-up exact run #47568786494 was still pending at the latest checkpoint.


## 2026-12-05 UTC — Guard public network utility NULL inputs

- Review of exported string utilities found missing pointer checks before `strcmp()`, `strncmp()` and `strlen()`. Added fail-closed guards to interface descriptor lookup, USB-network classification, hostname validation and WISP interface classification; descriptor lookup also rejects a missing required `ifindex` output.
- Added a source-contract step that verifies each guard appears before the first string dereference. Exact WAN sysfs/utility Actions #47568538765 on commit `9304d46f2ead4476963016ab099e06d67fd81fef` passed.


## 2026-12-05 UTC — Check sysinfo() before reading swap totals

- `get_swap_size()` ignored the return value of `sysinfo(&info)` and immediately read `info.totalswap`. Linux leaves the output structure undefined when the call fails, so the legacy wrapper could return an uninitialized value rather than its existing zero-on-error fallback.
- Route the call through a small injectable policy that returns zero on a missing/failing getter and reads `totalswap` only after success. Added GNU89/Werror ASan/UBSan tests for failed sysinfo, positive swap, zero swap, and a null getter, plus a source contract for the production adapter.
- Added the policy header to XY-C1 path filters so header-only source changes trigger firmware validation. The new host workflow checks exact failure behavior; XY-C1 Build/TRX/artifact remains required for integration.
## 2026-12-05 UTC — Include new Ethernet parser policy in firmware CI inputs

- The strict MAC parser production wrapper includes `ether_addr_parse_policy.h`. The XY-C1 workflow's path filter already watched `shutils.c` but did not list this newly introduced header, so the later header-only ASan fix did not automatically start a fresh firmware build.
- Added the policy header to XY-C1 production inputs. This workflow-file change itself also triggers an exact-head build, covering the final parser implementation and preventing future header-only changes from bypassing firmware integration validation.
## 2026-12-05 UTC — Short-circuit malformed MAC octet reads

- Exact Ethernet parser run #47567104276 on `1512f9e9372ef89ec83c9413963dbff50a257bc6` caught a real out-of-bounds read under ASan: the parser evaluated the low nibble at `text[1]` even when the high-nibble read had already identified an empty/one-byte input as invalid.
- Changed the parser to reject an invalid high nibble before reading the next byte, then validate the low nibble separately. Added a one-byte input regression alongside the empty-string case. Production output remains transactional; malformed strings still leave the destination unchanged.
- Exact Ethernet parser Action and XY-C1 firmware Build/TRX/artifact checks must pass on the resulting source SHA.
## 2026-12-05 UTC — Reject malformed Ethernet address text

- `ether_atoe()` used `strtoul()` without checking that each octet consumed hexadecimal digits or that separators were colons. It advanced one byte after every parse regardless of the character, so inputs such as malformed hex pairs or arbitrary separators could still be reported as six-byte MAC addresses and passed to `SIOCSIFHWADDR`.
- Replaced it with a strict, transactional parser for exactly six two-digit hexadecimal octets separated by five colons. It accepts upper/lowercase hex, rejects short/long/whitespace/junk/non-hex inputs, and leaves the caller's output unchanged on failure. Added GNU89/Werror ASan/UBSan unit coverage plus a source contract proving `set_interface_hwaddr()` checks parse failure before issuing the ioctl.
- The new focused parser workflow validates the host-side policy; XY-C1 firmware build is also required for the shared-library integration. No hardware MAC change is claimed.
## 2026-12-05 UTC — Reject invalid Ralink radio mode selectors

- Checked reads and AP-client startup/reconnect/WISP resolvers now reject `wl_mode_x`/`rt_mode_x` outside the documented 0–4 selector range. The follow-up resolver clears caller output on read or domain errors rather than leaking the invalid integer to callers.
- Added boundary regressions for negative, out-of-range and integer-extreme values, plus source-contract assertions for production checked-read consumers. Wireless radio state regression #47568538769 on descendant `9304d46f2ead4476963016ab099e06d67fd81fef` passed.


## 2026-12-05 UTC — Fix Python regex escaping in Redsocks contract

- The second exact Redsocks run on `e1fbe39688dfb1913bd73a0c08a2cc531a0088e9` still failed only in the static checker. The multiline-local assertion had been emitted with doubled backslashes inside a Python raw regex, so it searched for literal `\s`/`\b` text rather than whitespace/word boundaries. The shell syntax and full regression (including deleted executable behavior) passed again.
- Corrected the regex to use normal single regex escapes. No production/test behavior changed; exact Redsocks Actions rerun required.
## 2026-12-05 UTC — Correct Redsocks local-variable contract matcher

- Exact Redsocks run #47566122609 on `164f636c87214d1d5651c7a26a177f042b62efb1`: shell syntax and the complete lifecycle regression PASSED, including the new exact `(deleted)` executable-path stop case. The source-contract checker alone failed because its function-body extractor includes a leading blank line, while the new local-variable assertion inspected `splitlines()[0]`.
- Replace the brittle first-line check with a multiline declaration regex requiring `final_exe` in a shell `local` declaration. No production or test behavior changes; exact source-contract workflow rerun required.
## 2026-12-05 UTC — Preserve Redsocks identity after binary unlink

- Redsocks compared `/proc/PID/exe` only with `readlink -f BINARY_PATH`. During atomic package replacement, an old daemon can continue executing the configured image after its pathname is unlinked; Linux exposes the procfs executable path with the exact ` (deleted)` suffix. The old check returned UNKNOWN and blocked safe stop/replacement even though the path still identified the configured image.
- Accept only the exact canonical path plus kernel suffix, continue requiring both executable reads and all three PID-generation reads to match, and keep the final readlink in function-local scope. Added a file-backed regression proving the deleted-image daemon receives only identity-bound TERM and reaches ABSENT; foreign executable still fails closed.
- Exact Redsocks lifecycle Action and XY-C1 build required; no hardware result claimed.
## 2026-12-05 UTC — Preserve procfs stat errors during cmdline disappearance checks

- The initial cmdline read, the intermediate argv verification read and the final argv recheck all use a stat fallback when cmdline returns ENOENT/ESRCH. The inline logic mapped only confirmed stat disappearance to ABSENT, but discarded any other fallback stat error (for example EACCES) and surfaced the original cmdline ENOENT. That violated the process identity API's precise-error contract.
- Centralized this fallback: only confirmed ENOENT/ESRCH from stat maps to ABSENT; other stat failures remain UNKNOWN with their own errno; a still-present process keeps the cmdline error. Added fault injection for all three cmdline-read stages and EACCES fallback reads, including snapshot cleanup checks.
- Exact process-lifecycle Actions and XY-C1 build required.

## 2026-12-05 UTC — Correct Redsocks execve fixture newline escaping

- Exact Redsocks lifecycle run #47564366798 on 4489617a51575c12a9ebd3e5a8f3d76db9bdfb6f passed shell syntax and the existing procfs/PID-reuse/foreign-executable cases, then failed because the new readlink counter fixture used double-escaped printf newlines. Its counter file contained literal backslash-n bytes, so the assertion reported that the final executable lookup had not run.
- Corrected both counter initializers, the counter write and mocked readlink outputs to use a single printf newline escape. Production Redsocks source is unchanged; exact lifecycle rerun required.

## 2026-12-05 UTC — Release retained argv snapshot on final-stat failures

- Reviewing the new final cmdline recheck found that retaining the original argv snapshot through the final stat step also requires releasing it on every final-stat failure/absent return. Added cleanup for path construction, stat read/parse errors, and zombie/dead-state returns.
- Added fault injection for an EACCES on the second stat read and asserted all three allocations (scan context, argv0 and cmdline snapshot) are released. This is a memory-safety follow-up to the argv race fix; exact process-lifecycle regression rerun required.

## 2026-12-05 UTC — Recheck process argv after final procfs stat

- Process-inventory review found a remaining execve window: the scanner read cmdline twice, then checked start_time/comm once more. A process execing a different script under the same interpreter after the second cmdline read but before that final stat check kept the same start_time and comm, so the stale argv could still be accepted.
- Added a final cmdline comparison after the final stat verification, retaining the first cmdline snapshot until all checks complete. This preserves PID-reuse and disappeared-process handling while rejecting the same-interpreter execve race at the previously unobserved point.
- Added injected regression that changes argv on the third cmdline read while keeping PID, comm and start_time stable. Process-lifecycle regression and XY-C1 firmware build required; no router hardware test is claimed.

## 2026-12-05 UTC — Revalidate Redsocks executable identity across execve

- Redsocks already checked PID start_time before and after reading `/proc/PID/exe`, but start_time is unchanged by execve. A same-comm process could replace its executable between the first executable lookup and the final start-time read, then be published as the configured daemon and receive a later TERM/KILL signal.
- Added a final executable-path read after the second stat-generation read and require it to equal the initially verified target. A third stat-generation read brackets that final link observation, preventing a same-binary PID reuse from inheriting an earlier identity.
- Added a file-backed readlink fixture that holds PID/start_time constant while changing the executable path on the second `/proc/PID/exe` lookup. The stop regression must fail closed and send no signal. Exact Redsocks lifecycle Actions required.

## 2026-12-05 UTC — Align 802.1X signal helper checker with wrapped C declaration

- Exact 802.1X run #47564002255 on ff65e8457d6dcca93e04e34cba1f22bbd0c6bdf8 passed GNU89/Werror ASan/UBSan compilation and the deferred-signal runtime regression, then the static checker failed to find the helper because the C declaration intentionally puts `static int` and the function name on separate lines.
- Relaxed only the checker marker to anchor on the function name while retaining the body assertions for every checked registration and the fail-closed call site. Production behavior is unchanged; exact rerun required.

## 2026-12-05 UTC — Fail 802.1X startup when signal registration fails

- Review found all four production calls to `eloop_register_signal()` ignored its integer result. The API explicitly fails on invalid registrations, allocation failure, or `sigaction()` failure; the authenticator could nevertheless publish startup readiness and run without one or more termination/reload handlers.
- Added a single checked registration helper for SIGINT, SIGTERM, SIGUSR1 and SIGHUP. Any failure now aborts child initialization through the existing cleanup/startup-pipe error path before driver registration or readiness publication.
- Extended the production source contract to require all four checked results and the fail-closed call site. Existing GNU89/Werror ASan/UBSan event-loop runtime test covers invalid/catchability errors; exact 802.1x workflow and XY-C1 validation are required.

## 2026-12-05 UTC — Cover SCUT watchdog legacy clock fallback failure path

- The corrected SCUT watchdog regression on exact SHA 79bb0df5232c73c63ace2d3bf6cb9d8d75e20623 passed shell syntax, lifecycle/restart failure tests, status-hook publication and fail-closed source contract.
- Added coverage for the third production restart-wrapper call site: the pre-2019 clock/NTP fallback path. When the clock is below 06:00 and year is before 2019, a failed `restart nolog` must return its exact status 76 and release the watchdog PID ownership. This complements existing modern forced re-auth and normal network-failure tests.
- Test-only follow-up; exact-head SCUT Actions rerun required.

## 2026-12-05 UTC — Fix newline encoding in SCUT auth-marker fixture

- Exact SCUT run #47563632252 on 68bd6a2eac1d95874b2a6719be72eade18bb192e still failed at the forced re-auth scenario: the prior fix wrote the two-character literal `1\\n` because the test fixture printf format was over-escaped. The production marker validator correctly rejected its three-byte file (expected `1\\n` plus newline to be two bytes).
- Correct the fixture to write one digit followed by a real newline, then set mode 600. No production change. Exact SCUT workflow rerun required.

## 2026-12-05 UTC — Restore trusted auth marker in forced re-auth regression

- Exact SCUT watchdog run #47563481231 on 3fd4d0225941d704d9e2ec5cc097e88391d7257a passed shell syntax, then the new forced re-auth failure case returned 0 instead of 76. The previous authentication-marker negative test intentionally left the shared fixture at mode 666; `reset_watchcat_case()` resets config/logs but does not restore marker metadata, so the forced `auth("flag")` branch was not entered.
- Recreate the marker with content `1` and mode 600 immediately before the forced re-auth scenario. No production change; rerun exact SCUT watchdog workflow.

## 2026-12-05 UTC — Pin all three SCUT restart wrapper call sites

- The exact-head SCUT watchdog Actions exposed a static source-contract spelling issue: the first contract asserted a literal backslash-n instead of an actual line ending. Replace it with a direct count of all three restart-wrapper invocations and reject any remaining direct client restart.
- No production/test behavior changed; exact workflow rerun is required.

## 2026-12-05 UTC — Propagate SCUT watchdog authentication restart failures

- The SCUT watchdog's `auth()` path invoked the lifecycle-aware `scutclient.sh restart` command but discarded its exit status in both the normal connectivity-failure path and the pre-06:00 forced re-auth path, then called `go_exit` and returned success. This hid failed recovery from cron/callers.
- Added one checked restart wrapper that preserves the exact nonzero client status through the watchdog's existing error logger and PID-file cleanup. Added regressions for both restart call sites and pinned them in the workflow's source contract.
- Production shell change plus regression; exact-head SCUT watchdog Actions and firmware integration checks required. No router hardware result is claimed.

## 2026-12-05 UTC — Revalidate Dropbear executable identity across execve

- Dropbear already bracketed executable metadata with PID start-time reads, but starttime is unchanged by execve. A process could replace its executable after the initial inode/path check and before identity publication while retaining the same PID generation.
- Added a second `stat -L` of `/proc/PID/exe` after the first generation recheck, require the inode to match the initial observation, and revalidate the exact canonical ` (deleted)` path when the inode is not the installed binary. A final stat-generation read brackets the second executable observation to reject same-binary PID reuse at the end of validation.
- Added a fixture that preserves PID/starttime while switching the reported deleted-executable path between first and final observations. The inventory must become ABSENT and stop must send no signal. Exact Dropbear lifecycle Actions are required.

## 2026-12-05 UTC — Isolate AdGuardHome PID-reuse and execve fixture assertions

- On exact SHA ea822b0f36add928a606ef8f37ec5732ee0067f1, run #47562857994 passed shell syntax and the new executable-path recheck, but the final fixture check failed because a concurrent test-only commit restores PID-reuse start_time 91 after the execve case; the intended execve fixture is 92 only during that case.
- Assert 92 immediately after the execve injection, then assert 91 after the explicit restoration at the end. Keep both race scenarios isolated; production source is unchanged. Exact rerun required.

## 2026-12-05 UTC — Restore AdGuardHome PID-reuse fixture after execve regression

- The exact AdGuardHome test run passed the new execve/path-switch regression, then failed its existing final assertion because the independent execve case left the synthetic start_time at 92 while the legacy PID-reuse case asserts the injected value 91.
- Restore the original PID-reuse marker after the new case so the regressions remain isolated. Production source is unchanged; rerun the exact AdGuardHome workflow.

## 2026-12-05 UTC — Reset Aria2 executable-race fixtures before legacy stop tests

- The exact Aria2 workflow passed all three new regressions (deleted configured executable, unrelated deleted path rejection, and execve inode-switch rejection), then failed the pre-existing graceful-stop case because the synthetic executable mode remained set to the race fixture for subsequent tests.
- Reset the executable inode/path modes to the normal live fixture immediately after the execve regression so later legacy lifecycle cases remain isolated. Production code is unchanged; exact Aria2 rerun required.

## 2026-12-05 UTC — Recheck AdGuardHome executable path after argv validation

- AdGuardHome already rejects unrelated executable paths and recognizes the exact configured path with procfs ` (deleted)`, but its identity check sampled `/proc/PID/exe` only before reading argv. Since execve() preserves PID start_time, a process could replace its executable between that first link read and the final start_time read while the verifier published a mixed snapshot.
- Added a final `readlink /proc/PID/exe` after complete argv validation and require it to equal the initially accepted exact path/deleted-path value before rechecking start_time.
- Added a file-backed readlink fixture that reports the configured executable on its first lookup and a different image only on the final lookup while keeping start_time stable. The regression requires status 1 and two link observations. Exact AdGuardHome process-identity Actions are required.

## 2026-12-05 UTC — Export Aria2 executable paths to the process-identity fixtures

- The first exact Aria2 lifecycle run reached the new atomic-replacement case and correctly classified its PID as absent; investigation found the synthetic `readlink` subprocess did not inherit the shell-only `TEST_BIN` and `TEST_SPOOF_BIN` fixture variables, so it returned an empty path rather than the intended exact deleted path.
- Exported both fixture paths so the process-level `readlink` wrapper can return the canonical configured target or an unrelated target deterministically. Production code and its source contract are unchanged. Exact rerun required.

## 2026-12-05 UTC — Harden Aria2 identity across atomic binary replacement and execve

- Aria2 previously required the running process executable inode to equal the currently installed `/usr/bin/aria2c` inode. After an atomic package/firmware replacement, an old daemon can continue running from the unlinked prior inode; the old logic classified it as ABSENT, allowing a duplicate daemon start and preventing a safe targeted stop.
- Added exact canonical-path deleted-image handling: the old inode is accepted only when `readlink /proc/PID/exe` is exactly the resolved configured Aria2 path plus ` (deleted)`. Other deleted executables remain a mismatch.
- Closed an execve race: process start time is unchanged by execve, so after the second start-time read the verifier now re-reads the executable inode and requires it to equal the initial observation. Both initial and final observations re-apply the exact deleted-path rule.
- Added regressions proving the exact deleted executable prevents duplicate start and allows exact-PID TERM, unrelated deleted paths are never signaled, and an executable switch between stat observations is not signaled. The Aria2 process-identity workflow is the exact-head validator; physical-router runtime remains unverified.

## 2026-12-05 UTC — Reject unrelated deleted executable paths in AliyunDrive inventory

- Added the negative half of the deleted-inode regression: a same-UID process whose executable resolves to an unrelated path ending in ` (deleted)` must be classified ABSENT and never signaled. The existing positive regression still proves that only the exact configured canonical path is recognized and safely stopped after binary replacement.
- The exact AliyunDrive lifecycle workflow on `d8a8fd6d51548c3c5ee7c3ef02983d63639ceb56` passed both deleted-executable positive paths, the execve/PID-reuse and owner/PID-reuse regressions, MIPSel CLI compatibility, lock provisioning, and RC integration. This follow-up strengthens negative-path coverage only.

## 2026-12-05 UTC — Apply deleted-inode identity to the pidof reconciliation pass

- The first exact-head lifecycle run for the deleted-executable fallback passed the pidof-negative procfs enumeration and targeted-stop regression but failed the pidof-visible path. The direct pidof preflight used the shared helper, while the later post-scan reconciliation loop still retained its old unconditional live-inode equality check.
- Replaced that remaining equality gate with the same canonical-path-plus-` (deleted)` helper; the already-added final inode-stability and deleted-path checks still run before publication. Extended the checker to pin this additional helper call.
- Exact run `#47561136812` for parent `704278f7e31fa397f014f07e0caaf4fcd1846892` failed only at the new pidof-visible deleted-executable regression after shell syntax, QEMU CLI and the procfs/stop regression passed. The corrected source needs fresh lifecycle, process-inventory and XY-C1 Actions.

## 2026-12-05 UTC — Align AliyunDrive deleted-executable source contract

- The deleted-executable identity change replaced exact-inode-only assertions in procfs and pidof paths with a shared helper, but the static checker still asserted the removed direct comparisons. Updated it to require the helper at the initial and final procfs observations and during pidof validation, and to pin canonical path resolution in the successful-pidof path.
- Checker-only follow-up; production and shell regression behavior are unchanged. Exact-head AliyunDrive lifecycle, Process inventory and XY-C1 checks remain required for source commit 704278f7e31fa397f014f07e0caaf4fcd1846892.

## 2026-12-05 UTC — Preserve AliyunDrive process identity after atomic executable replacement

- Dropbear's exact-path ` (deleted)` fallback exposed a corresponding gap in AliyunDrive: both procfs enumeration and pidof-visible validation required the live device/inode of `/usr/bin/aliyundrive-webdav`. After an atomic firmware/package replacement, a still-running daemon keeps its old unlinked inode; if its comm is renamed, procfs reconciliation skipped it as ABSENT, while pidof-visible cases became UNKNOWN, preventing reliable stop and allowing a duplicate start through the false-negative path.
- Added one shared identity helper: accept the current configured inode, or only when that differs, accept the exact canonical configured executable path followed by procfs's ` (deleted)` suffix. A different deleted path is a positive mismatch; unreadable link metadata for an extant PID remains UNKNOWN. Both first and final executable observations in the procfs fallback and successful-pidof final validation use the same rule, while inode stability across observations is still mandatory.
- Added regressions for pidof-negative enumeration + exact-PID stop and pidof-positive reconciliation after atomic replacement; existing execve inode-change regressions still ensure a process switching to another image during validation returns UNKNOWN. Exact-head AliyunDrive lifecycle, Process inventory and XY-C1 Build/TRX/artifact must be checked separately; physical-router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Revalidate executable identity across PID metadata reads

- Review of the owner-bracketed process inventory found a separate execve race: a process can keep the same PID and starttime while replacing its executable image. Both the procfs fallback and successful-pidof final pass previously read executable identity only once inside their generation checks, so a daemon that execed another image during a scan could still be published as the configured daemon.
- Added a second executable-inode observation after the starttime/UID checks in both inventory paths; a changed or malformed executable now makes the snapshot UNKNOWN before it can be used for duplicate-start decisions or signaling.
- Added file-backed synthetic stat modes that switch PID 12345 from the target inode to an impostor inode on the final observation in both the pidof-negative procfs scan and successful-pidof final validation. Static source checks pin the second executable check before publication. Exact-head lifecycle, process inventory and XY-C1 Build/TRX/artifact are required.

## 2026-12-05 UTC — Recheck PID ownership after pidof inventory generation validation

- The AliyunDrive procfs fallback brackets PID-generation validation with owner reads, but review found the same PID-reuse boundary remained in the successful pidof reconciliation pass: it checked owner UID before executable identity and a second starttime read, then published the snapshot without a final UID read.
- Added a final numeric owner check after the second stable-starttime read for every pidof-visible PID. A PID recycled by a different UID during that validation now makes the complete inventory UNKNOWN rather than eligible for signaling or duplicate-start suppression.
- Added a synthetic procfs regression with a persistent counter across command substitutions: the first four owner reads report the expected UID and the final post-generation read reports a foreign UID. The lifecycle checker pins the final UID check after the starttime comparison. Exact-head AliyunDrive lifecycle, process inventory and XY-C1 Build/TRX/artifact remain required.

## 2026-12-05 UTC — Make AliyunDrive UID-race fixture survive command substitution

- Exact AliyunDrive lifecycle #47559493139 on `aa7ab8188bf18fd260a922b265e6b6082a1b77aa` passed launcher syntax and bundled MIPSel QEMU compatibility, then the new owner-change regression was accepted unexpectedly. The production recheck is present; the test stub incremented a shell variable inside `$(stat ...)`, which runs in a subshell, so its counter reset on every UID lookup and both reads returned the initial owner.
- Replaced that counter with a dedicated file under the test temp directory. The mocked `stat` records each lookup through `command cat` + file update, so the second process-owner read deterministically returns the foreign UID and the test verifies exactly two reads. Tightened the source-contract checker accordingly.
- Exact AliyunDrive lifecycle and XY-C1 Build/TRX/artifact must rerun on the corrected SHA. No physical router validation is claimed.

## 2026-12-05 UTC — Revalidate procfs owner across PID-generation reads

- Review of the comm-independent AliyunDrive fallback found a narrow PID-reuse race: it read `/proc/PID` ownership, then read starttime and executable identity twice, but did not re-read the directory UID. If a PID were recycled by a different UID between the first owner read and starttime, a same-inode executable owned by the new UID could enter the signal inventory.
- The scanner now checks owner UID again after the second starttime read and requires it to match the initial UID. A vanished PID remains a normal procfs race; malformed, unreadable or changed ownership returns UNKNOWN. Added synthetic procfs coverage for expected UID on the first read and foreign UID on the second.
- Exact AliyunDrive lifecycle, Process inventory and XY-C1 firmware checks are pending for this follow-up. Router L4 remains unverified.

## 2026-12-05 UTC — Document full-name mdev regex contract at PID 1 publisher

- The multi-digit PID 1 mdev rules were covered by the GNU89/ASan/UBSan regex regression and the init-mdev-security Actions run passed on bf569776. The follow-up XY-C1 workflow was triggered by workflow-only/test commits but its Build/TRX/artifact steps were skipped; therefore that result is not L3 firmware evidence.
- Added a call-site comment at the generated mdev.conf publisher documenting BusyBox's complete-name POSIX-ERE matching and the need for variable-length kernel indexes/partition suffixes. This keeps the reason for the [0-9]+ policy next to its firmware use and triggers an exact-head XY-C1 firmware build as well as the PID 1 host regression.
- Require Build XY-C1, TRX verification and artifact upload all PASS on this resulting SHA. Hardware USB enumeration remains unverified.

## 2026-12-05 UTC — Add stage diagnostics to ZeroTier lock regression

- The ZeroTier lifecycle suite still fails in the cross-process lock section after all process identity, bounded stop/start, readiness, route and orbit rollback checks, but its compound subshell collapsed every assertion into one generic error.
- Added progress markers for private inode creation, owner/mode/link-count validation, unsafe mode/hardlink/symlink rejection, occupied FD 9, unavailable flock, zero-deadline contention, concurrent callers and action-status release. This commit changes test diagnostics only; the production lock functions are unchanged.
- Use the first missing/last printed marker in the exact-head rerun to isolate the lock regression before changing production behavior.

## 2026-12-05 UTC — Correct AliyunDrive procfs foreign-UID source contract

- Exact lifecycle run `#47558629740` on `2a1a088feb8ff8d876feed5ba41de4d5dc814ee2` passed shell syntax and the runtime lock/readiness/process tests, then the static source checker failed because it required a foreign-UID process encountered during the full `/proc` enumeration to abort the scan.
- That contract was too strict: procfs fallback enumerates every system process, so a well-formed process owned by another UID must be skipped (`continue`), not make the daemon inventory UNKNOWN. Unreadable or malformed owner data still fails closed. A PID specifically returned by `pidof` remains strictly bound to the current UID and returns UNKNOWN on mismatch; the test suite covers that path with foreign/inaccessible/malformed UID modes.
- Updated only the checker expectation to match the safe production behavior. Rerun the exact AliyunDrive lifecycle and XY-C1 validations on this source SHA.

## 2026-12-05 UTC — Remove synthetic AliyunDrive PID before asserting ABSENT

- Exact lifecycle run #47558230326 on `bff6e1fa69dadabfe64a4fe8ec0591d0de62f35d` passed shell syntax, QEMU MIPSel daemon CLI compatibility and private lock provisioning, then failed at the confirmed-ABSENT status case. The previous RUNNING case deliberately left synthetic PID 12345 present with the matching executable inode; the production procfs inventory correctly found it even though the mocked `pidof` switched to ABSENT.
- The ABSENT fixture now removes `$TEST_PROC_ROOT/12345` before calling `status_ald`. The unrelated second fixture PID remains a different executable and therefore must be ignored. Added a static contract requiring this synthetic PID cleanup to precede the ABSENT assertion.
- Exact AliyunDrive lifecycle, Process inventory and XY-C1 firmware checks must rerun on this corrected SHA; no L3/L4 claim is made.

## 2026-12-05 UTC — Keep AliyunDrive status regression on synthetic procfs

- Exact lifecycle run #47557991072 on `e4ea069b61be43750d0731fde8c75b66d736ea7d` passed launcher syntax, QEMU daemon CLI compatibility and the private-lock regression, then the status test failed because its final RUNNING/ABSENT/UNKNOWN section reset `ALD_PROC_ROOT` to the host runner's real `/proc`. The test's fixed PID 12345 and generation-counting `cat` mock are only present in its synthetic proc tree.
- Switched that status fixture back to the existing synthetic proc root, leaving the earlier real-`/proc` fallback smoke coverage intact. Added a checker assertion that the firmware rollback status fixture uses the synthetic root before its RUNNING assertion.
- The exact AliyunDrive lifecycle and XY-C1 workflows must rerun on the new SHA; no L3 or router L4 claim is made.

## 2026-12-05 UTC — Correct AliyunDrive renamed-comm regression fixture

- Exact AliyunDrive lifecycle run #47557685708 on `5795b291989fc2ee313dcc8aa063e6456b05a84d` passed shell syntax, QEMU MIPSel capability detection and credential-environment compatibility, then failed before exercising lifecycle assertions: the per-PID executable-identity mock retained one extra `esac`.
- Removed the unmatched terminator. The same-binary renamed-comm fixture remains: PID 23456 uses a valid executable identity mode and a `renamed-worker` comm; the wrong-inode case remains separately covered. Re-run the lifecycle workflow and XY-C1 build on the corrected source SHA.

## 2026-12-05 UTC — Re-run PID 1 mdev suite on fixed firmware dependency trigger

- The exact-head mdev run on `06d9420652c7cbe5063189ff50392dd0a6896047` passed its new multi-digit device regex sanitizer test, then stopped at the XY-C1 dependency trigger contract because the newly included `init_mdev_device_regex_policy.h` was absent from the firmware workflow paths.
- Commit `50a61b60...` added that header to the XY-C1 push filter. The mdev security workflow was updated to run its mdev config publication regression with both ASan and UBSan failure checks, which also re-triggers the complete PID 1 mdev suite on the fixed trigger graph.
- Recheck the exact-head mdev contract and XY-C1 Build/TRX/artifact. No hardware USB validation is claimed.

## 2026-12-05 UTC — Trigger XY-C1 for PID 1 mdev regex dependency

- The first exact-head PID 1 mdev security run on `06d9420652c7cbe5063189ff50392dd0a6896047` passed the new POSIX-ERE GNU89/ASan/UBSan regression but failed the boot-source contract: `scripts/check_dev_init_boot.py` found that XY-C1 push paths did not include the newly added direct `init.c` dependency `init_mdev_device_regex_policy.h`.
- Added that production header to the XY-C1 firmware-validation push path filter. The checker verifies all direct `init.c` headers; this was the only missing entry. The XY-C1 workflow itself has only a push path filter, so no pull-request block exists there.
- Exact-head PID 1 mdev security and XY-C1 Build/TRX/artifact must pass on this follow-up SHA before the regex fix is considered CI-verified.

## 2026-12-05 UTC — Identify AliyunDrive processes independently of mutable comm names

- The procfs fallback filtered candidate processes by the first 15 bytes of `/proc/PID/stat` comm before checking executable identity. A daemon whose comm was rewritten (for example via `PR_SET_NAME`) could therefore be invisible to both `pidof` and the fallback, causing a false ABSENT result and allowing duplicate launch or a false successful stop.
- The inventory now checks the owner UID first, then compares the executable device/inode and brackets that observation with stable starttime reads; it does not treat the mutable comm field as an identity boundary. Foreign-UID processes remain excluded; unreadable or malformed same-UID identity remains UNKNOWN.
- Added lifecycle regression coverage for a second same-binary instance with a renamed comm, preserved foreign-executable filtering, and updated the static source contract. Exact-head AliyunDrive lifecycle and XY-C1 firmware validation are pending; L3/L4 are not claimed.

## 2026-12-05 UTC — Match multi-digit kernel device names in PID 1 mdev rules

- `init_mdev()` emitted POSIX-ERE patterns such as `sd[a-z][0-9]`, `mmcblk[0-9]p[0-9]`, `ttyUSB[0-9]` and `sg[0-9]`. BusyBox 1.24.2 `mdev` uses full-string regex matching, so these rules did not match valid multi-digit node names such as `sda10`, `mmcblk0p10`, `ttyUSB10` or `sg10`; the applet and storage name policy already support these names, but the hotplug handler was never dispatched.
- Centralized the rules as POSIX extended-regex constants and changed numeric suffixes to `[0-9]+` and SCSI disk letters to `[a-z]+`. Added a GNU89/ASan/UBSan regex regression that mirrors mdev's whole-name match semantics and covers multi-digit disk indexes, partitions, serial/WDM, SCSI, network, printer and video device names. Added the constants/test to the PID 1 init-mdev source contract and both workflow path filters.
- Exact `init-mdev-security` and storage/USB hotplug workflows must pass on the resulting source SHA. Hardware USB device enumeration remains unverified.

## 2026-12-05 UTC — Include factory-reset CLI regression in pull-request filters

- The factory-reset policy/test were added to `push.paths`, but the workflow's second occurrence was not extended because the first-occurrence string replacement updated only the push block.
- Added both paths to `pull_request.paths` as well. The exact Storage Hotplug workflow must validate this trigger contract before the factory-reset source fix is considered complete.

## 2026-12-05 UTC — Reject operands before RC factory reset

- The `reset_to_defaults` dispatcher unconditionally called `erase_nvram()` and restarted PID 1 without inspecting `argc`; an invocation with stray operands could still trigger a full factory reset.
- Added a no-operand argument policy and return `EINVAL` before NVRAM erase on any argument-count mismatch. Added GNU89/ASan/UBSan cases plus a source-order contract and push/PR path filters.
- The bulk eject pull-request filter follow-up is in `7f203ae5...`; exact Storage Hotplug rerun on this new combined source SHA must validate both CLI guards.

## 2026-12-05 UTC — Add bulk eject regression to pull-request path filters

- The first exact-head Storage Hotplug run #47555734649 reached the bulk-eject GNU89/ASan/UBSan test and the `ejmmc`/`ejall` source contracts successfully, then failed the final path-trigger contract: the two new helper/test files were added to `push.paths` but not `pull_request.paths`.
- Added both bulk-eject paths to the pull-request filter. No production code changed; the exact-head Storage Hotplug workflow must rerun and pass its source-contract step.

## 2026-12-05 UTC — Reject operands for bulk MMC/all-storage eject applets

- The `ejmmc` and `ejall` RC applets have no documented operands, but their dispatcher branches ignored `argc` and unconditionally entered whole-MMC or all-storage removal. A malformed invocation such as `ejall unexpected` could still unmount/eject every storage device.
- Added a shared no-operand argument policy and validate before either destructive call. Kept the zero-option behavior unchanged; GNU89/ASan/UBSan cases cover the accepted no-argument form and reject missing/extra argc values. Storage Hotplug source contract checks both validation-before-side-effect paths.
- Exact Storage Hotplug, Process inventory and XY-C1 Actions are required for this production SHA. Physical-router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Reject extra operands before ATA disk eject

- The `ejata` RC applet accepts an optional single device name, but previously used `(argc > 1) ? argv[1] : NULL` without bounding `argc`. Calls with three or more argv entries silently ignored the extra operands and continued into `safe_remove_stor_device()`, so a malformed command line could still unmount/eject a disk.
- Added a small GNU89-compatible argument policy accepting only argc 1 (default ATA target) or argc 2 (one optional device). Invalid arity returns EINVAL before the storage removal function is invoked; the legacy no-argument/default-device path and valid one-device path are unchanged.
- Added a GNU89 + ASan/UBSan regression and Storage Hotplug source contract verifying validation precedes the eject side effect, with push/PR path filters. Exact-head Storage Hotplug Actions remain required.

## 2026-12-05 UTC — Synchronize IPTV lifecycle checker with validated WAN snapshot

- The exact-head Process inventory / fail-closed run #47554211270 on `7aa69ed4f74af5c1301c10a4a677519ae8ddc860` failed at source-contract step 122. Its checker still required the old local declaration `int port = 0, port_status, port_enabled;`, while production `start_udpxy_locked()` had added `interface_status` for the WAN interface snapshot.
- Replaced the stale assertion with checks for the IFNAMSIZ snapshot buffer, the shared `wan_ifname_copy()` call and error return, ordering after the disabled-port no-op but before process inventory, and reuse of the validated name for MSD Lite config and UDPXY `-m`. The new assertions match current source and preserve coverage of the startup fail-closed contract. No production source changed.
- Parent commits `42ffdb36...` and `b6b6ecd8...` added NFS mount access-mode validation and reset the output on invalid input; their Actions must be tracked separately against each exact source SHA.

## 2026-12-05 UTC — Fail closed on malformed NFS mount access flags

- `write_nfsd_exports()` classified every mount option not beginning with the two bytes `ro` as read-write. A malformed/unknown leading option such as `rwx` or `rwfoo` could therefore be published with write access instead of aborting the generated export transaction.
- Added an exact leading `ro`/`rw` token parser, rejecting unknown prefixes and empty comma fields. The NFS writer now aborts staged export publication for an invalid `/media` storage mount mode, preserving the previous exports file. Added GNU89 ASan/UBSan policy cases and a source integration contract. A host test also pinned the output-reset contract for a NULL option string.
- Exact storage hotplug/NFS, NVRAM and XY-C1 checks are required for this source SHA. Physical-router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Make LED CLI operand errors fail visibly

- leds_front and leds_ether previously printed usage when called without a value but left the global dispatch result at its initialized zero; extra operands were silently ignored while the first value was applied.
- Added a shared exact-argument policy requiring precisely one non-NULL operand. Missing or extra values now return EINVAL, preserving the existing checked integer parser and LED operation result for valid calls.
- Added GNU89 + ASan/UBSan argument-boundary regression and a Wireless Radio State source contract for both branches. Exact-head Actions are required; actual front-panel LED hardware is not claimed tested.

## 2026-12-05 UTC — Validate IPTV proxy interface before IGMPproxy restart

- `start_igmpproxy_with_settings_locked()` checked only for a nonempty pointer before passing the interface into the IPTV transition. Its config token filter rejected whitespace and comments but did not enforce the shared kernel-sized interface-name grammar, and the same input also flowed to UDPXY and optional XUPnPD startup. The transition could therefore stop existing daemons and publish configuration for an invalid interface token.
- Snapshot through `wan_ifname_copy()` at the start of the locked transition; fail before VLAN inspection, stop/start operations or config publication, then reuse the validated IFNAMSIZ buffer for IGMPproxy config and child proxy launchers. The existing interface policy regression covers malformed/empty/overlong names; the UDPXY lifecycle checker now asserts the shared snapshot precedes all transition effects and all consumers use it.
- Exact Process lifecycle, WAN DHCP/interface-name and XY-C1 Actions are required on this source SHA. Physical-router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Validate WAN interface identity before UDPXY/MSD Lite startup

- `start_udpxy_locked()` passed its caller-supplied `wan_ifname` directly to UDPXY's `-m` argument and the MSD Lite configuration publisher. Unlike other WAN consumers in this file and DHCPv6 startup, this path did not apply the shared kernel-sized interface token validation, so empty, overlong or malformed names could reach daemon/configuration work and fail only downstream.
- Reuse `wan_ifname_copy()` after the configured port's disabled gate, preserving legacy disabled no-op behavior. Reject invalid interface names before process inventory/config publication, then pass only the validated 16-byte copy to UDPXY and MSD Lite. The regression source contract pins this ordering and both consumers; the existing GNU89/ASan/UBSan interface-name policy regression covers accepted VLAN/PPPoE/USB names, invalid tokens and the IFNAMSIZ boundary.
- Exact Process lifecycle, WAN interface-name and XY-C1 Actions must be checked on this commit SHA. Physical-router L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Reject malformed supplied EEPROM MAC CLI arguments

- Reviewed all four RC EEPROM-MAC applets (`radio2_eeprom_mac`, `radio5_eeprom_mac`, `lan_eeprom_mac`, `wan_eeprom_mac`). Their old `argc > 1 && strlen(argv[1]) == 17` test sent any missing, malformed-length, or extra-argument invocation to the "show current MAC" branch and returned that read result, so an invalid supplied write request could report success without attempting the requested write.
- Added a shared GNU89-compatible CLI policy: no operand means READ; exactly one operand must be a six-octet colon-separated hexadecimal address before WRITE; malformed characters/separators/lengths, extra arguments, and invalid argc return EINVAL. All four applets now return the validation error instead of falling through to a successful read.
- Added ASan/UBSan boundary tests and an inline source contract that checks all four command branches route validation errors separately from read/write actions. Exact-head Wireless Radio State Actions are required; no EEPROM hardware write is claimed.

## 2026-12-05 UTC — Reset MTK ESW runtime gate during platform teardown

- Traced the platform removal path: `raether_remove()` closes and unregisters the primary netdev, then calls `esw_ioctl_uninit()`. A successfully opened interface has already set static `g_switch_inited=1` in `esw_ioctl_init_post()`, but uninit previously cleared only the bridge-member initialization flag and the status callback. The module's static state survives a platform-device unbind/rebind, so `change_bridge_mode()` could still pass its `g_switch_inited` gate during the next uninitialized interval and issue MDIO/VLAN writes before the next interface open completed switch initialization.
- Uninit now clears `g_switch_inited` and `g_switch_allow_irq` while holding the same `esw_access_mutex` used by switch ioctls, before unregistering the character device. This serializes the lifecycle gate reset with in-flight MTK ESW ioctl handling and restores the pre-init guard for subsequent calls.
- Extended the exact Switch CLI source contract to require both reset flags under the mutex, before `unregister_chrdev()`, and to retain the `change_bridge_mode()` initialization guard. Exact-head Switch CLI Actions are required; no physical hardware test is claimed.

## 2026-12-05 UTC — Repair ZeroTier source-checker lexical escape handling

- The ZeroTier lifecycle checker's C-style function-body scanner compared one input character against a two-backslash string, and compared a newline against the literal two-character sequence `\\n`. Thus escaped quotes could prematurely end string state and `//` comments did not terminate on newline; a brace inside either could truncate the extracted function and make the source contract incomplete.
- Corrected both character comparisons and added an inline scanner regression fixture containing an escaped quote, a closing brace inside a string, a closing brace inside a line comment, and a real return statement after the comment. The fixture requires the complete function body to be extracted. A separate local run of the corrected parser against that fixture passed; exact ZeroTier lifecycle Actions on the new SHA are required.
- Checker-only change; ZeroTier production shell/C sources are unchanged.

## 2026-12-05 UTC — Validate UDPXY numeric launch options before invoking daemon

- Traced `start_udpxy_locked()` into `trunk/user/udpxy/src/udpxy.c`: the `-c` option uses `atoi()` and accepts only 1..5000; `-M` casts `atoi()` to `u_short` before accepting only zero or 30..64000 seconds. RC previously checked only that both NVRAM strings fit in 16-byte buffers, then passed them unchanged. Malformed strings were silently prefix-parsed/treated as zero, out-of-range values failed only after launch, and overflowing decimal text could invoke signed-`atoi` undefined behavior or wrap through the 16-bit multicast-refresh cast.
- Added strict bounded decimal policy: empty client count uses udpxy's actual default 3; empty refresh uses its default 0; client count is constrained to 1..5000; refresh must be zero or 30..64000. RC canonicalizes both values before building the argv, so udpxy's existing parser sees only safe in-range decimal strings.
- Added GNU89 + ASan + UBSan boundary tests for empty defaults, minimum/maximum, malformed/negative/prefix values, integer overflow and the 65536-to-u_short wrap case; added source-order assertions and push/PR workflow path coverage.
- Local host test: `UDPXY launcher option validation regression: PASS`. Exact-head Process Lifecycle Actions remain required for CI validation.

## 2026-12-05 UTC — Make SW-LRO ioctl checker ordering assertion self-contained

- Exact Switch CLI run #47550773162 on `78b0ae16bc96a26fa179ca4ad62bb287db4abdf4` failed with `NameError: name 'validate_fail' is not defined`. The previous repair moved `lan_handler` extraction above its first use but left the assertion dependent on `validate_fail` and `bounded_copy`, which are assigned later in a separate source-check sequence.
- Replaced that fragile cross-section dependency with local extraction of the RAETH_SET_LAN_IP case and its validation, failure, SW-LRO setter and publication positions in the same block. The contract still requires validation → failure gate → SW-LRO update → setter failure gate → stored-address publication.
- Checker-only correction; no production source changed. Re-run Switch CLI on the new exact head. The exact XY-C1 result for the corrected production/header source SHA `00786d9f263a128320267fd743093d39e1b3f446` must be checked independently; no L3 claim until Build, TRX verification and artifact upload all pass on one SHA.

## 2026-12-05 UTC — Initialize RAETH ioctl source context before SW-LRO assertion

- Exact Switch CLI push run #47550589405 on `00786d9f263a128320267fd743093d39e1b3f446` passed the private-ioctl, MDIO-status and LAN-IPv4 GNU89/ASan/UBSan regressions, then failed with `NameError: name 'lan_handler' is not defined`. The source contract used the extracted `ei_ioctl()` body in the SW-LRO publication-order check before initializing that local; its initialization was located later in the same block.
- Moved the existing `lan_handler` extraction before its first use and removed the later duplicate. All ordering/authorization assertions remain intact; no production source changed.
- Exact-head Switch CLI rerun is required. XY-C1 firmware validation #47550589324 and NVRAM audit #47550589356 are separately running on the parent source SHA; L3 is not yet verified and hardware L4 remains NOT VERIFIED.

## 2026-12-05 UTC — Fix SW-LRO header prototype mismatch found by XY-C1 compile

- Exact XY-C1 build #47550014449 for source `ec61e6e5e9fc2a2b62d1efa4bcb10e7533dd870e` failed at kernel compilation: `raether.c` defined `int fe_set_sw_lro_my_ip(char *)`, while `raether.h:411` still declared `void`. Earlier host tests and source checks did not catch the conflicting declaration.
- Updated the public prototype to `int`, and extended the Switch CLI source contract plus push path filter to require declaration/definition agreement. Re-run firmware Build/TRX/artifact on the corrected exact production SHA; no L3 claim until all three pass.

## 2026-12-05 UTC — Correct SW-LRO status-return source assertions

- The follow-up Switch CLI run on `da807f076e30537ebfb9783e2cd4386f465b6003` reached all three parser host tests successfully, then failed in the newly added SW-LRO source contract. Two assertions still described the earlier void helper (direct `if (str_to_ip(...) != 0)` and bare `return;`) rather than the status-returning `err = str_to_ip(...)` / `return err;` implementation.
- Updated those source assertions to match the intended status-return structure and preserve the check that parsing finishes before LRO state mutation. No production code changed in this checker-only repair.

## 2026-12-05 UTC — Synchronize SW-LRO source checker with status-returning setter

- The exact-head Switch CLI run #47550014555 for source commit `ec61e6e5e9fc2a2b62d1efa4bcb10e7533dd870e` failed in the Python source contract before later checks: it still looked up `void fe_set_sw_lro_my_ip()` after production code had intentionally changed the return type to `int`. The RAETH IPv4 unit tests passed in that run; this is a stale checker signature, not a compiler or runtime failure.
- Updated the source checker to inspect the new `int` signature. No production source was changed in this checker-only repair. The new exact-head run must pass before the contract is considered repaired.

## 2026-12-05 UTC — Propagate invalid SW-LRO LAN identity instead of opening the interface

- A follow-up found the same fail-closed gap in software LRO: the setter rejected malformed addresses but returned void, so `ei_open()` continued opening the interface with stale LRO state. The LAN-IP ioctl also previously published the new string before calling the setter.
- The setter now returns the parse status. `ei_open()` routes failures through its existing `fail_open` teardown; the ioctl applies the validated temporary string first and publishes it only after the SW-LRO update succeeds. This preserves the previous configured value on a setter failure.
- Switch CLI source contracts now pin both error-propagation paths and the rollback ordering. Exact-head validation is pending.

## 2026-12-05 UTC — Reject invalid boot LAN identity before HW-LRO ring setup

- Follow-up review found that the guarded HW-LRO address setter returned early on malformed LAN IP, but auto-learn startup still continued to configure and enable LRO rings. That left an incomplete destination-address configuration while reporting initialization success.
- Added a preflight in `fe_hw_lro_init()` for auto-learn mode before relinquish polling, secondary ring allocation or RX register publication. Force-port mode is exempt because it uses fixed addresses rather than `lan_ip4_addr`. The setter's local output is initialized defensively.
- Extended the Switch CLI source contract to require the validation/rejection ordering ahead of wait, allocation and register publication. Exact-head Switch CLI and XY-C1 checks remain pending for this follow-up commit.

## 2026-12-05 UTC — Fix RAETH IPv4 parser stack overwrite and fail closed on malformed LAN identity

- `ra_mac.c::str_to_ip()` passed pointers to individual bytes of a four-byte array as `unsigned long *` outputs to `kstrtoul()`. Each conversion wrote a machine word through a one-byte destination, corrupting adjacent stack memory. The final octet also used base autodetection, while malformed input could leave SW/HW LRO setters consuming an uninitialized address.
- Added one bounded dotted-quad parser shared by ioctl, procfs and `str_to_ip()`. It validates exactly four decimal octets (0–255), at most 15 bytes, and only writes the output after the entire address succeeds. Both LRO setters now return before touching software state or hardware registers on parse failure.
- Added GNU89/ASan/UBSan regression cases for normal/zero/maximum addresses, malformed/range/hex/missing/extra/overlong octets, unchanged output on failure, invalid procfs values and ioctl rejection. Switch CLI source contracts verify parser use and failure-before-LRO-mutation; Switch and XY-C1 path filters include the changed production parser.
- Parent main: `ecfc35c317246e558ecf3dc5d2784e0c212c074a`. Exact-head Switch CLI and XY-C1 Actions are required; no PASS or firmware L3 is claimed until their results are checked.

## 2026-12-05 UTC — Match PHY ownership source assertion to pointer-member syntax

- Exact-head Switch CLI #47548856500 passed the compiled policy regressions and the earlier RAETH ioctl checks, then failed the workflow's source assertion because it searched for `.mii_info.phy_id` while both production handlers correctly use pointer-member syntax `->mii_info.phy_id`. The expected assignment was present; the checker needle was wrong.
- Updated the assertion to anchor on the member name independent of the pointer operator while preserving assignment-before-`dev_put()` ordering. Rerun the Switch CLI job on this exact SHA.

## 2026-12-05 UTC — Fix GMAC PHY-ID procfs parsing and device-reference leaks

- Both `change_phyid()` and `change_gmac2_phyid()` passed NULL as the `kstrtol()` result pointer. A valid numeric procfs write can therefore NULL-dereference; the string-form `sscanf("%4s %1d")` path accepted a missing second field (only checking `EOF`), could publish an uninitialized PHY ID, and truncated multi-digit IDs.
- Added a length-bounded parser for bare decimal IDs or the legacy `eth2 <id>` / `eth3 <id>` form, strict five-bit range 0..31, and LF/CRLF line endings. Both writers now reject empty/oversized/malformed values before lookup or mutation.
- Balanced both successful `dev_get_by_name()` lookups with `dev_put()`; each prior procfs write leaked a net-device reference. Added GNU89/ASan/UBSan regression coverage and wired the source/helper/test into Switch push/PR checks and XY-C1 production-input filters.

## 2026-12-05 UTC — Correct the schedule-policy contract and test headers

- Corrected the workflow source checker to compare all statement offsets in the same un-compacted source buffer; the normalized string remains used only for the multiline argument-shape assertion.
- Made the host test's `NULL` dependency explicit with `<stddef.h>` and removed duplicate malformed-input checks so each invalid fixture represents a distinct parser case.

## 2026-12-05 UTC — Fix RAETH schedule procfs NULL-result crash and stack overwrite

- `schedule_write()` copied arbitrary procfs `count` bytes into `char buf[2]`, so writes longer than two bytes overflowed the stack. It then called `kstrtol(buf, 10, NULL)`: Linux 4.4's `kstrtol` returns a status and writes the parsed value through its required result pointer; on valid numeric input it dereferences that NULL pointer. Invalid input was also published as the return code rather than a schedule value.
- Replaced the unsafe conversion with a bounded parser accepting only `0` (tasklet) or `1` (workqueue), with optional LF or CRLF. The writer bounds the copy to three bytes, validates before changing `init_schedule`, and propagates copy/parse errors.
- Added GNU89/ASan/UBSan tests for valid modes, LF/CRLF, NULL/empty inputs, embedded NUL, signs, whitespace, extra bytes and invalid modes; wired both push/PR Switch tests and the policy header into XY-C1 production-input triggers.

## 2026-12-05 UTC — Remove redundant mismatched-length LAN IP fixture call

- The dedicated 18-byte `proc_over_capacity` fixture already exercises the destination-capacity rejection. Removed a redundant second assertion that paired that length with the shorter normal fixture; the helper rejected it before reading, but the dedicated fixture keeps the test contract straightforward and avoids relying on early-return ordering for fixture memory safety.

## 2026-12-05 UTC — Tighten LAN IP input byte checks and test fixture bounds

- Follow-up review caught two issues in the new host regression itself before claiming validation: its NUL-position assertion checked the destination's last byte rather than the string terminator, and one oversize-length case described more bytes than its fixture contained. Corrected both and added a real over-capacity fixture.
- The shared copy helper now also rejects tabs, spaces and all ASCII control/DEL bytes in the retained address, in addition to embedded NUL/CR/LF. This keeps the procfs input an unambiguous single line before it reaches LRO address setters.
- Exact-head Switch CLI and XY-C1 validations must run on the resulting commit; no PASS is inferred from the predecessor.

## 2026-12-05 UTC — Bound the RAETH procfs LAN IP writer

- The `/proc/raeth/set_lan_ip` writer copied user-controlled `count` bytes into a 16-byte stack array, allowed `count == 16`, and then passed that unterminated buffer to `strncpy` and `%s` logging. A full-width write could read beyond the stack input; shorter writes could also leave stale suffix bytes in the published address.
- Added a shared bounded input-copy policy: accept a 15-byte address with optional LF/CRLF, reject empty/overlong input and embedded NUL/newline framing, and publish a NUL-terminated value only after validation. The proc writer now bounds the user copy and propagates policy errors before logging or LRO updates.
- Extended the GNU89/ASan/UBSan policy test with maximum-length LF/CRLF, unterminated-length, embedded NUL/newline, empty and overlong cases. The Switch CLI inline source contract now verifies copy/validation/publication ordering and rejects the old `strncpy(..., count)` path. Exact-head Switch CLI and XY-C1 validation pending.

## 2026-12-05 UTC — Refresh handoff after Dropbear and RAETH diagnostic hardening

- Main is `16fc666290ad2f673c9a3d2579b37bf680e48f30`. The handoff now records the OpenVPN peer-identity, Dropbear replaced-executable identity and RAETH RX descriptor-base fixes, exact-head host Actions, and the still-pending XY-C1/NVRAM runs. The frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Updated the Dropbear roadmap row from regression-pending to L2 HOST/ACTIONS VERIFIED based on exact lifecycle #47546430667 plus process inventory/umbrella #47546430677/#47546430744. XY-C1 remains pending; no firmware L3 or hardware L4 claim is made.
- RAETH RX NULL-base source contract and policy checks passed on current main `16fc666290ad2f673c9a3d2579b37bf680e48f30` in Switch CLI #47546850576. Exact XY-C1 #47546791017 and NVRAM #47546791111 had not completed at handoff.

## 2026-12-05 UTC — Make the RX diagnostic source check branch-bounded

- Tightened the new RAETH NULL-ring regression's source extraction to split directly at the RX/TX switch, avoiding an over-escaped newline delimiter that would have included the TX branch in the inspected text. The test now explicitly scopes the `!rxring` requirement and descriptor-read ordering to the RX branch itself.
- Revalidate on the new exact source SHA; no PASS is inferred from the previous broad-scope assertion.

## 2026-12-05 UTC — Guard the RX diagnostic against an uninitialized ring base

- RAETH `get_ring_usage(mode=2)` validated descriptor count and CALC/DRX indices before reading DDONE, but unlike the TX diagnostic branch it did not validate the descriptor base pointer itself. If the RX base register is zero or the ring is not initialized while the count remains nonzero, reading `rxring[rx_drx_idx]` can dereference address zero from the diagnostic proc path.
- Added an explicit `!rxring` guard before all RX descriptor access and a source-contract regression in `check_raeth_compile_integrity.py` that requires the guard to precede the DDONE read. This complements the existing RX index/empty/full/wrap policy tests. Exact-head Switch CLI, process inventory and XY-C1 firmware validation pending.

## 2026-12-05 UTC — Preserve the deleted-inode fallback after PID-generation revalidation

- Exact Dropbear run #47546281375 for `fb833dc3f0e8cd0e1a50483f087774eb18b255ad` passed shell syntax and the existing process/PID-reuse cases, then failed the new deleted-executable regression. The fallback's path match succeeded, but a stale unconditional device/inode comparison after the second `/proc/PID/stat` read rejected the same process again.
- Removed that redundant final inode comparison: identity is now accepted only after either the live inode matched, or the fallback matched the exact configured executable path with ` (deleted)`, and the process start time remained unchanged across metadata reads. Also restore the original non-executable Git modes (`100644`) for both shell source and test files; the firmware Makefile installs the daemon script as a binary independently of its repository mode.
- Re-run the Dropbear lifecycle workflow on this correction SHA; no PASS is inferred from the preceding failed attempt.

## 2026-12-05 UTC — Keep replaced Dropbear daemon generations identifiable

- Dropbear process discovery matched only the live `stat` device/inode of `/usr/sbin/dropbear`. During a package/firmware replacement while a daemon still holds the old, now-unlinked executable inode, procfs continues to expose the process as `/usr/bin/dropbearmulti (deleted)`; the inode mismatch was classified as ABSENT, allowing startup to overlook the old listener and direct stop to miss it.
- Process matching now preserves the exact canonical configured executable path and accepts the procfs ` (deleted)` suffix only when the process link names that same path. The existing PID/comm/start-time bracketing remains in force; unreadable executable-link metadata stays UNKNOWN, and unrelated deleted paths remain ABSENT.
- Added shell regressions for replacement-generation discovery and targeted stop, plus rejection of a same-comm process whose deleted executable path differs. Dropbear CI pending on this exact source SHA.

## 2026-12-05 UTC — Validate TX ring indices before proc descriptor reads

- `get_ring_usage(mode=1)` trusted the TX_CTX/TX_DTX register values and indexed `txring[tx_ctx_idx]` in the equal-index path without checking the ring pointer, descriptor count, or either hardware index. Invalid/stale register values could make this proc diagnostic read outside the allocated descriptor ring.
- Added `raeth_tx_ring_usage()` with count/index/output validation and explicit empty/full handling; the proc path checks the pointer and indices before reading DDONE. Regression cases cover a 100-entry non-power-of-two ring, wrapped and linear indices, equal-index empty/full, zero count, out-of-range indices, and a null output. Added push/PR path filters, sanitizer-backed GNU89 test step, and source-contract assertions.
- Commit: `9eba3bb4ce3a6c717b0fa77e8edce90190ed8b64`. Exact-head Switch CLI #47545840912 PASS, including RAETH TX/RX ring, LRO and IRQ policy tests; workflow-size #47545840941 PASS; AI handoff contract #47545840889 PASS. XY-C1 #47545840948 and NVRAM audit #47545840851 remain PENDING at handoff.

## 2026-12-05 UTC — Consolidate RAETH IRQ, statistics and diagnostic hardening

- Since `e43777b195884e220adbd899286e80d0683475d2`, added the IRQ errno/deferred-probe and RSS irq3 request fixes (`75ba7ff`, `3edfd7e`, `2a51422`, `7622c82`, `ad8a32c`); checked WAN MIB snapshots and 64-bit good-frame totals (`220dba5`, `19563fc`); and fixed software-LRO zero-flush and RX ring empty/full accounting (`bd7c147`, `c5a9531`, `f94eade`).
- The c5 Switch CLI run initially failed only because the new static checker searched the entire RX/TX function and matched a legitimate TX assignment. The checker was scoped to the RX branch in f94; exact-head Switch CLI #47545325196 subsequently passed.
- On 9eba, Switch CLI #47545840912 passed all included host policy tests and source contracts. Current XY-C1 and NVRAM results remain pending; do not infer hardware validation from host tests.

## 2026-12-05 UTC — Clarify optional-interface disconnect assertion

- Cleaned the OpenVPN callback-policy regression to assert the expected truth value directly instead of relying on a double-negation comparison. Behavior is unchanged; this test-source commit also triggers the VPN stability workflow so the latest whitespace-insensitive checker can run against the production/test slice.
- Exact-head VPN Actions pending.

## 2026-12-05 UTC — Normalize OpenVPN callback identity contract formatting

- The checker-only follow-up #47545402519 on `824c61652838dddabf38bc43df0b1c14465680bb` passed the new OpenVPN lease GNU89/ASan/UBSan regression but exposed a second formatting-sensitive source assertion: callback arguments are wrapped across lines in the C implementation. The first lease-writer call assertion had already been made whitespace-insensitive.
- The connect/disconnect contract now compacts whitespace before comparing the full argument tuple and still checks validation occurs before peer logging. Exact-head VPN Actions must be rerun again.

## 2026-12-05 UTC — Match OpenVPN source contract to multiline identity validator call

- Exact-head VPN server lifecycle run #47545210796 on `7e229ffd3ea5ee4eaf74ac359af38def7dc009eb` passed all GNU89/ASan/UBSan policy tests, including the new OpenVPN peer-identity regression, then failed only in the Python source checker: its assertion expected the validator arguments on one line while production intentionally wraps them across lines.
- The checker now compacts whitespace before matching the complete validator call, retaining the same argument-order contract without depending on C formatting. Re-run the exact-head VPN workflow before claiming the checker fix is complete.

## 2026-12-05 UTC — Reject malformed OpenVPN peer identities before lease publication

- OpenVPN's shared lease writer previously rejected CR/LF but accepted tabs and other control bytes, plus leading/trailing spaces in certificate Common Names. Its scanf-based reader also collapsed leading whitespace. The resulting row could not be parsed consistently by the PPP lease cleanup path, leaving stop-time firewall/route cleanup blocked by a malformed shared inventory.
- Added a bounded 63-byte peer-name validator matching PPP's printable, no-edge-space grammar; strict token checks for interface/address fields; and a parser that preserves the identity bytes rather than normalizing whitespace. OpenVPN connect/disconnect callbacks now reject malformed identity tuples before logging or invoking user hooks.
- Added GNU89/ASan/UBSan regressions for maximum-length names, edge spaces, tabs/control bytes, malformed row parsing, failed-copy non-publication, and optional device identity on disconnect. Wired the test into both push and pull-request VPN workflow filters and its job; exact-head Actions pending.

## 2026-12-05 UTC — Clear both VLAN snapshot words after partial MDIO reads

- `mtk_esw_vlan_entry_snapshot()` passed VAWD output pointers directly to the injected MDIO reader. If a reader wrote a partial value and then returned an error, the VAWD1 error path exposed that partial word; the VAWD2 error path cleared VAWD1 but left partial VAWD2 visible. The tuple contract is all-or-nothing even though callers also receive a failure status.
- Both VAWD read-error branches now clear both output words and retain `entry_valid=0`. The fake reader can deliberately write `0xa5a5a5a5` before failing; regressions cover all four command/read failure positions and assert both outputs remain zero. Positive status normalization gets the same partial-write case.
- Added a Switch CLI inline source contract requiring both output resets in both read-error branches. Exact-head Switch CLI/firmware Actions pending.

## 2026-12-05 UTC — Update the inline Switch CI contract for external PHY identity status

- Switch run #47541270255 on source SHA `8ba6cc4a860cc12a5571016148449b52f825ddc0` passed the C policy host compile/run steps, then failed in the workflow's inline source contract because it still required `return -EIO;` directly from both detector wrappers. The new wrappers intentionally return the shared helper's propagated status or a 0/1 match.
- Updated the inline workflow to verify GE-specific helper invocation, both PHY address selectors, ID constants, zero/nonzero status propagation, and absence of the inverted read test. Actions on the workflow correction commit pending.

## 2026-12-05 UTC — Bind external PHY identity checker to the actual test fixture

- Review after commit `8ba6cc4a860cc12a5571016148449b52f825ddc0` found that the new checker attempted to extract an intermediate `ra_switch_detect_phy_id()` helper that was not kept in production, and looked for the added identity tests in the unrelated `mii_mgr_indirect_policy.c` variable.
- Remove the stale helper extraction and bind the three identity test contracts to `tests/ra_switch_mdio_policy.c`. Structural validation now checks both production detector bodies and the shared policy directly; Actions on the corrected checker commit remain pending.

## 2026-12-05 UTC — Correct external Marvell/VTSS PHY identity detection

- `ra_switch_mdio_read()` returns zero on success and `-EIO` on failure, but `is_marvell_gigaphy()` / `is_vtss_gigaphy()` used `if (!read()) return -EIO`, inverting the result: healthy reads aborted detection while I/O failures could fall through as a non-match.
- Both detectors also ignored their `ge` argument and selected the PHY address from the GE1 AN flag alone, so GE2 could be inspected at GE1's address when both external PHY links negotiated.
- Added a shared status-returning identity policy: GE1/GE2 maps to the corresponding DT-validated PHY address, both Clause-22 ID words are checked before publishing a match, and transport failures propagate. Added GNU89 host regressions for GE address selection, exact two-word matches, non-match, first/second read failures, positive-status normalization and invalid callbacks/GE. Added source contracts for the four existing GE1/GE2 call sites. Exact-head Switch CLI/firmware Actions pending.

## 2026-12-05 UTC — Match PHY resolver source-checker signatures to multiline C definitions

- Exact-head Switch CLI #47540719056 reached the new RAETH PHY resolver contract after preceding C host regressions passed, then failed with `ValueError: substring not found`: `raeth_of_phy_address_read()` and `raeth_resolve_phy_address()` declare `static int` on a separate line from the function name, while the checker searched same-line signatures.
- Update both function-body extraction signatures to match the actual formatting. Structural validation verified the resolver's fail-closed flow, four AN call sites and probe abort ordering; Actions still required.

## 2026-12-05 UTC — Synchronize RAETH compile-integrity signature after parser error propagation

- Switch CLI exact-head #47540497309 (def54) and #47540581288 (e544) failed at `check_raeth_compile_integrity.py`, which still hard-coded `raeth_arch_setting: void`. The production parser intentionally changed to `int` so DT PHY address failures can abort platform probe; no weakening of runtime validation is warranted.
- Update the explicit signature allowlist to `int`, and move the MMD-address explanatory comment back directly above its helper after inserting the DT resolver. Re-run exact-head Switch CLI; previous failing commits remain in history.

## 2026-12-05 UTC — Keep the RAETH architecture parser's success return inside its function

- Immediate review of commit `def54c1219002a044f299c8d4621d3e9a7037320` found the new `return 0;` was inserted after the old `raeth_arch_setting()` closing brace. This was a source-construction error, not a CI-reported diagnosis; fix the brace boundary before relying on its exact-head checks.
- Move the success return before the parser's closing brace. The previous exact-head runs were still pending when the correction was made; check both the original tip and corrected tip separately. The frozen backup remains untouched.

## 2026-12-05 UTC — Reject missing or invalid Device Tree PHY addresses before MDIO setup

- Four external-PHY auto-negotiation branches in `raeth_arch_setting()` ignored the return value from `of_property_read_u32()`, then copied an uninitialized local into the global PHY address. A missing property could select arbitrary MDIO PHY state.
- Added a reusable callback-driven resolver which propagates the original DT read errno, enforces the five-bit Clause-22 address range 0–31 and leaves output untouched on failure. All four GMAC1/GMAC2 SGMII/RGMII AN branches use the checked resolver; architecture parsing now returns status and the platform probe aborts before descriptor setup/device registration when required DT is invalid.
- Added GNU89 host-test coverage for PHY address 0/31, missing-property ENOENT, EIO, invalid 32/UINT_MAX, null arguments and output-preservation. Static source contracts bind all four production paths and probe error propagation. Exact-head Switch CLI and XY-C1 validation pending.

## 2026-12-05 UTC — Rotate the development log and harden the MDIO source guard

- Exact-head Switch CLI workflow #47539630586 for source SHA `1feb32ea54871f221a81df0fa7469db8b21d3983` passed, including the GNU89/ASan/UBSan MDIO timeout-policy test and the indirect-MDIO source contract. The 1feb AI handoff workflow #47539630603 failed only because `dev_log.md` reached its 120-record rotation threshold; the oldest 100 complete records are now preserved verbatim, chronological oldest-first, in `docs/dev-log/2026/12/part-059.md`, and the root retains its newest 20 plus this checkpoint.
- Replaced the over-escaped regex in `check_mii_mgr_indirect_locking.py` with direct forbidden-token checks for both signed bit-31 forms. The existing 19-use count also binds all MII busy-mask sites to `MDIO_BUSY_BIT`.
- Exact SHA 1feb XY-C1 #47539630542 and NVRAM audit #47539630584 were still IN_PROGRESS at the last poll. XY-C1 Build/TRX/artifact must all pass on the exact production SHA before L3 is claimed.

## 2026-12-05 UTC — Use an unsigned 32-bit MDIO command-busy mask

- The RAETH MII manager repeated `1 << 31` / `0x1 << 31` as the active-command and autoneg-polling bit mask. These are signed-int shifts whose conversion to a signed 32-bit value is implementation-defined; the hardware fields are explicitly 32-bit.
- Centralized all 19 call sites on `MDIO_BUSY_BIT (1U << 31)` in the timeout policy header. Added a GNU89 ASan/UBSan assertion for the exact high-bit value and strengthened the existing MII source checker to enforce unsigned-mask use.
- The Switch CLI workflow already watches `mii_mgr.c`, the timeout policy header/test and the checker. Exact-head result pending; no hardware behavior is claimed.

## 2026-12-05 UTC — Make Samba transaction metadata errors deterministic

- The shared Samba transaction lock and both V1/V2 journal readers combined `fstat()` syscall failure with invalid file-type/owner/mode checks, then selected `errno` after the compound condition. Successful POSIX calls do not clear errno, so a caller's stale EINTR/EACCES could leak as the reported metadata error.
- Split each branch: failed `fstat` preserves its syscall errno (or EIO if absent); successfully inspected but invalid metadata now sets EINVAL deterministically. Added FIFO lock-path and directory-valued journal-state regressions that seed EINTR first and assert EINVAL from both journal readers.
- Added the regression names to `check_samba_transaction_durability.py`; Samba stability workflow must validate exact head. No Samba files are published if lock/journal metadata validation fails.

## 2026-12-05 UTC — Guard WAN IPv6 6rd recovery against concurrent DHCP writers

- `wan6_publish_6rd_snapshot()` previously released the original transaction and then restored all previous values unconditionally under a new lock. A newer DHCP event could publish a valid 6rd tuple between those transactions, only to have the delayed failure recovery overwrite it.
- The production fix captures the complete post-compensation tuple while the first transaction lock is still held. Recovery acquires a fresh transaction and calls `dhcp_lease_nvram_restore_if_current()`; only an unchanged complete tuple is eligible for restoration. Read failure or a newer tuple prevents writes.
- Added a 6rd workflow source contract for the production compare-and-restore call and in-lock snapshot ordering, bound to the existing `test_dhcp_lease_nvram_restore_if_current_protects_newer_writer` regression. WAN DHCP callback run #47538309132 passed on exact source SHA `7e3622170bd93a7b102d8c7b8f2b8b0921abe8ec`.
- Exact 7e362 6rd run #47538309034 passed both C policy compile/run steps and SIT rollback integration, then failed only because the new checker used a nonmatching comment delimiter while extracting the helper. This commit corrects that checker boundary. Exact-head 6rd rerun required; no router L4 claim.

## 2026-12-05 UTC — Align storage safe-remove checker with bounded hotplug retry

- On exact source/test SHA `07309af3fadf4666126ca8936200dedbad810485`, the new `Compile and run storage hotplug notification failure regression` passed under GNU89 + ASan/UBSan, and the whole storage caller-graph / operation-lock step passed.
- The storage workflow then failed only in the later `scripts/check_storage_safe_remove.py` contract: it still required `notify_rc_status(event_name)`, `errno = saved_errno` and the final queue error to appear inside the outer `queue_storage_hotplug_notification()` body. Those operations now correctly live in the two callbacks; the wrapper delegates to the tested one-retry policy and logs retry acceptance or persistent failure.
- Updated the checker to verify both callback implementations, their errno reset, the tested bounded retry policy, and persistent-error logging/return. No production or test behavior changed; exact-head storage rerun required.
- Firmware XY-C1 #47537890542 on the same `07309af3fadf4666126ca8936200dedbad810485` is IN_PROGRESS: Build XY-C1 running; TRX verification and artifact upload pending. NVRAM audit #47537890499 is also IN_PROGRESS. Process inventory #47537890536, workflow-size #47537890544, HTTPD #47537890447, MiniUPnP NFQUEUE/UDP/select #47537890473/#47537890477/#47537890625, AP/router #47537890457, AI handoff #47537890461 and 802.1x #47537890500 PASS on this exact SHA.

## 2026-12-05 UTC — Retry transient storage hotplug notification failures

- Confirmed a recovery gap: generated `/etc/mdev.conf` invokes `mdev_sd`/`mdev_mmc` as BusyBox mdev command handlers, but BusyBox's `system(command)` path does not propagate a configured helper's nonzero exit status. Therefore returning failure from the storage helper does not make mdev retry a lost PID 1 notification.
- Storage hotplug performed only one `notify_rc_status()` attempt even though RC exposes `rc_notify_schedule_deferred_hotplug_retry()` for short-lived event handlers. A transient queue failure could leave a successfully mounted disk unannounced, or a removed disk's mounts/swap unprocessed.
- Added one bounded retry through the existing RC helper for both plug and unplug notifications. PID 1 callers retain alarm-backed retry semantics; short-lived mdev handlers get one additional queue attempt. Persistent failure still returns nonzero and logs both attempts.
- Extended the gnu89 ASan/UBSan policy test with callback-count, event-preservation, retry-success, retry-failure and invalid-input cases; added a CI source contract proving the production wrapper uses both tested callbacks. Exact-head storage Actions required.
- Parent main: `ca3e98c29ce3e502894f428567414fc7366aa6f7`; no filesystem mount/eject semantics changed.

## 2026-12-05 UTC — Validate the lock-scoped ZeroTier restart from storage checks

- USB storage hotplug run #47535597685 on `ec96288b1f03b37470b48d986419c348eb06081c` failed only in `scripts/check_storage_safe_remove.py`: its C source contract still expected `restart_zerotier()` to call `stop_zerotier()` and `start_zerotier()` separately. The C wrapper correctly delegates to `/usr/bin/zerotier.sh restart` so the complete selector/stop/optional-start operation remains under one flock.
- Updated the storage checker to require the wrapper delegation, checked enable selector before stop, preservation of stop status, disabled-mode no-start gate, a single start after successful stop, FD-9 flock acquisition/release, and the existing selector/stop/start failure regression fixture. No production source changed.
- PID 1 notification checker now passes on exact SHA `82cb1e6f7d0c1d24aad7a6a7457a725edeed4617` (#47536820074). Process lifecycle #47536397337 and process inventory #47536397281 pass on `8118933795e185017cc58a12a822aac401709715`; NVRAM audit #47536397300 also passes on that SHA. XY-C1 #47536397383 remains in progress on 8118933: detector PASS, Build running, TRX verification and artifact upload pending.

## 2026-12-05 UTC — Add the existing ZeroTier restart delegation to PID 1 checker

- PID 1 notification run #47536583071 on `5b5cac1c132b7f30ab84446dc5d21d3ed0630f78` passed the SSH dual-backend checks and SSH-specific restart wrapper, then failed on the next generic restart-dispatch assertion.
- The restart list also includes ZeroTier, whose public `restart_zerotier()` intentionally delegates to the lock-owning shell command `eval("/usr/bin/zerotier.sh","restart")`, rather than calling `start_zerotier()`. The static checker lacked this existing special case and incorrectly fell through to the one-call restart rule.
- Added an explicit ZeroTier restart assertion for the shell transaction and forbade the old `return start_zerotier()` fallback. Removed the unreachable SSH branch from this list; the full SSH dual-backend restart contract is checked separately.
- Process inventory/lifecycle on `8118933795e185017cc58a12a822aac401709715` passed; XY-C1 #47536397383 was still in progress. PID 1 workflow reruns on this checker-only commit.

## 2026-12-05 UTC — Special-case SSH dual-backend restart in PID 1 static contract

- Exact PID 1 notification workflow #47536171871 on `f4b78d58f446cb2a1b7f6f5827bf67d5e051db4b` passed the new SSH dual-backend assertions, then failed in the generic restart-dispatch loop's assertion that every restart body must contain `return start_<name>();`.
- The SSH restart implementation intentionally differs: `restart_sshd_unlocked()` gates stop on tri-state inventory, verifies previous daemon absence, launches the NVRAM-selected backend via `start_sshd_with_mode(sshd_mode)`, reconciles the firewall, and returns the selected start status. The detailed SSH-specific checker already covers this behavior; the generic one-backend assertion was inappropriate.
- Added an SSH-specific loop branch requiring dual-backend stop/start gating, firewall refresh and status propagation while retaining the generic assertion for all other services.
- Process inventory/lifecycle and XY-C1 Actions on `8118933795e185017cc58a12a822aac401709715` were still running at last poll; this checker-only commit triggers a new PID 1 workflow run.

## 2026-12-05 UTC — Reject torn procfs cmdline snapshots across exec

- `proc_read_identity()` previously read stat → cmdline → stat. This brackets a PID generation but does not detect `execve()` of a different script under the same interpreter: PID, starttime and comm can remain unchanged while argv0/argv1 changes. The scanner could then accept a cmdline snapshot from a process image that no longer owns the PID.
- Preserve the exact initial cmdline bytes, re-read `/proc/PID/cmdline`, and require identical length and byte content before the final stat identity check. Changed arguments return UNKNOWN/EAGAIN. If the second cmdline read reports disappearance, a stat recheck distinguishes a gone PID from unreadable metadata.
- Added an injected regression that changes argv on the second cmdline read while keeping stat comm/starttime stable. It asserts UNKNOWN/EAGAIN and an empty partial snapshot. Updated fault-injection allocation count because the scanner now retains an exact temporary cmdline copy until verification.
- Parent PID 1 notification queue #47536171871 was IN_PROGRESS after the dual-backend checker update. Exact Process/Inventory and XY-C1 checks for this source change are pending; older L3 remains tied only to SHA `230139b058d09540c98972d4210937a5dbe08c44`.

## 2026-12-05 UTC — Align PID 1 SSH source contract with Dropbear/OpenSSH dual inventory

- Exact PID 1 notification workflow #47535597690 on `ec96288b1f03b37470b48d986419c348eb06081c` failed in its inline source checker after the dedicated SSH rollback workflow #47535597438 passed. The first stale assertion expected `process_inventory_scan()` directly inside `sshd_process_presence()`; the implementation now separates per-name scans, both-backend aggregation, and the public tri-state accessor.
- Further stale assertions expected the deleted binary-presence selector, single-backend start postcondition, and unlocked stop/restart bodies under the public wrapper names. Updated the PID 1 checker to verify: both process names are scanned and merged fail-closed; NVRAM mode maps to Dropbear/OpenSSH; idempotence requires selected RUNNING plus alternate ABSENT; mode switching stops both before relaunch; readiness confirms selected RUNNING and alternate ABSENT; stop targets both names; public start/stop/restart hold the lifecycle lock while unlocked implementations preserve internal serialization.
- The checker also verifies both exact launcher forms, timeout rollback, restart absence gating, firewall refresh and policy regression dispatch. Production SSH source and policy tests are unchanged.
- Parent `234de363943378934fcf8ecdf5c6b64c198c1503` Process umbrella #47535895339 was IN_PROGRESS; its sibling MiniUPnP, 802.1x and AI runs passed. XY-C1 on source SHA ec962 remained IN_PROGRESS at last poll and is not inherited by this checker-only change.

## 2026-12-05 UTC — Synchronize SSH firewall checker with dual-backend lifecycle

- Exact SSH startup/firewall workflow #47535597438 on `ec96288b1f03b37470b48d986419c348eb06081c` passed its policy build/run, cross-process lifecycle-lock regression and detached-start rollback/source contract.
- The broad Process lifecycle umbrella #47535597469 on that same SHA failed only in the later `scripts/check_sshd_firewall_status.py` source contract: lines 136 onward still required the removed single-backend `sshd_start_allowed(state)`/single-process readiness path and lines 194–218 still referenced deleted `sshd_process_name_for_binaries()` helpers. Earlier umbrella checks, including scanner/identity, process inventory, service all-target preflight and detached-daemon policy regressions, all passed.
- Updated that independent firewall/source checker to assert selector-to-backend mapping, both-backend tri-state aggregation, alternate-daemon absence before accepting startup, and stop targeting for both names. Product code and policy tests are unchanged in this checker-only follow-up.
- WAN route status #47535597612 and AI handoff #47535597392 passed on exact SHA ec962. XY-C1 #47535597584 on ec962 was still building; TRX verification and artifact upload pending.

## 2026-12-05 UTC — Keep SSH backend inventory aligned with the selected daemon

- Confirmed a concrete dual-backend bug in `trunk/user/rc/src/services.c`: process selection preferred `dropbear` whenever `/usr/bin/dropbearmulti` existed, even when `sshd_enable=2` selected OpenSSH. The Dropbear package installs its binary unconditionally; the OpenSSH package independently installs `/usr/sbin/sshd` when enabled, so both can be present. In that configuration, SSH readiness/stop/restart could inspect the wrong daemon and report absence while the other listener remained active.
- RC process inventory now checks both `dropbear` and `sshd`, merges them fail-closed (UNKNOWN from either remains UNKNOWN), and stop targets both known backends. Startup is idempotent only when the configured backend alone is RUNNING; a stale alternate backend is stopped and verified absent before launching the selected backend, and readiness requires the selected one RUNNING with the alternate ABSENT.
- Added GNU89 policy regressions for both-mode selection, dual-backend state aggregation, and wrong-backend idempotence; updated the source contract. Exact SSHD Actions are required on this commit. This is an RC daemon-selection fix, not a change to either SSH package's daemon implementation.
- Parent main: `fd80e75ed5eb6179faaa21d0e99865b3caa2cdc0`; frozen backup remains untouched.

## 2026-12-05 UTC — Correct newline matching in ZeroTier shell-function extractor

- The first shell-aware extractor in `111ebf457a89b7f5eb68eb25627822d660ae7c00` used an over-escaped Python string and searched for literal backslash-n tokens instead of line breaks. That would still report shell functions unterminated.
- Replaced the escaped patterns with `chr(10)` boundaries so function extraction uses actual newline followed by a standalone `}` and newline. The C function parser remains unchanged.
- This is a checker-only correction; production lock and restart code plus the shell regression are unchanged. Run the ZeroTier lifecycle checker again on this exact SHA.

## 2026-12-05 UTC — Make ZeroTier static checker extract shell functions safely

- Exact ZeroTier run #47534340600 on `a73b459e11a972364f68f5a099983b87fb4285de` passed shell syntax, the full lifecycle/orbit tests, flock inode/FD/concurrency regression and restart preflight/order tests.
- The static checker then failed while extracting `zerotier_lifecycle_lock_prepare()`. Its generic parser understands C strings/comments but not shell's nested double quotes inside command substitutions (for example `"$(stat ... "$zt_lock_dir")"`), so the function body was incorrectly reported as unterminated.
- Added a dedicated line-delimited shell-function extractor for the lock, dispatcher, restart and read-enable functions. It uses the actual standalone `}` line boundary and leaves the stricter C parser in place for C sources. Production ZeroTier source/test logic is unchanged.
- Exact ZeroTier and WAN source-contract reruns are required for this checker-only correction; Process source repair `230139b` has its own queued exact-SHA regression.

## 2026-12-05 UTC — Prevent stale argv0 from matching the next procfs PID

- `procps_scan()` reuses its `procps_status_t` for each numeric /proc entry. The old implementation released `sp->argv0` only after stat parsing, inside the cmdline-read branch. If PID N had a valid argv0 and PID N+1 failed stat/path parsing before that branch, the returned record contained PID N+1 with PID N's argv0.
- `find_pid_by_name()` has a basename(argv0) fallback, so this stale field could falsely append an unrelated PID to a name match and expose it to kill/pidof callers.
- Added `pids_scan_reset_argv()` to free the prior string and clear argv length immediately after validating the next numeric PID entry, before path construction or stat reads can break. Removed the later duplicate free.
- Added a C89 + ASan/UBSan helper regression for release/length reset and idempotency, plus a workflow source-order assertion that reset precedes all per-PID early exits. Exact Process and XY-C1 validation is pending on the new SHA.

## 2026-12-05 UTC — Update ZeroTier static check for deliberate FD 9 closure

- Exact ZeroTier lifecycle #47534185537 on `f5ea6919933fbf00ced8765fb9414e346a0f0b91` passed shell syntax, all bounded lifecycle tests, the unsafe-lock validation/concurrency group and checked-enable restart status/order regression.
- The subsequent source checker failed because `scripts/check_zerotier_lifecycle.py` still searched for the pre-lock launch text `$PROG $args $config_path >/dev/null 2>&1 &`. Production now correctly uses `$PROG $args $config_path 9>&- >/dev/null 2>&1 &` so the daemon cannot inherit FD 9 and hold the lifecycle lock.
- Updated only the static checker to recognize the descriptor-closed launch command. Production and test files are unchanged. Exact ZeroTier + WAN checker rerun is required on this commit.

## 2026-12-05 UTC — Correct failed-enable restart trace expectations

- On exact SHA `2b818325535583475364115153abb82b94d8fab2`, ZeroTier lifecycle #47534046534 passed shell syntax and the new stable-inode/concurrency regression, then failed the restart regression.
- Root cause was a test expectation, not production code: the mocked `nvram get_checked zerotier_enable` appends `read` to the trace before returning an injected failure or invalid value. The test correctly expects no stop/start side effects but incorrectly expected an empty trace.
- Updated the two assertions to require the trace to equal exactly `read`, proving the selector read occurred and neither stop nor start ran. Production ZeroTier and RC source are unchanged; rerun the full lifecycle suite on the new SHA.

## 2026-12-05 UTC — Use real sleep in ZeroTier lock contention regression

- ZeroTier lifecycle run #47533843476 on `8732911a45ef59c12b83c45dcb6fed09e4667ec7` passed both shell syntax checks, then failed in the new lock serialization test. Earlier ZeroTier lifecycle/orbit cases in that same script had passed; source-contract and WAN-status steps were skipped after test failure.
- Diagnosed the host fixture interaction: the existing test harness overrides `sleep()` to append to a log and return immediately. The new lock contention helper correctly retries while the first caller holds FD 9, but its retry loop was intercepted by that no-delay stub and expired before the first 250ms critical section ended.
- Updated only the new lock-test subshell to use real `/bin/sleep`, leaving the old deterministic sleep logger intact for prior tests. Added a diagnostic print of the observed critical-section sequence on ordering failure. Production ZeroTier source is unchanged; exact-head rerun is required.

## 2026-12-05 UTC — Serialize ZeroTier start, stop and restart transactions

- A concrete concurrency gap remained in ZeroTier's multi-step lifecycle: public start/stop shells could interleave while changing identity/configuration, firewall checkpoints and owned static-route manifests. RC restart launched stop and start as separate commands, leaving an interleaving window.
- Added a stable mode-0600 lock inode under sticky /tmp, exclusive creation with umask 077, owner/mode/link-count/type checks and bounded BusyBox flock descriptor locking. Missing flock or unsafe inode state fails closed. The daemon closes FD 9 so it cannot retain the launcher lock after startup.
- Added one restart operation that reads zerotier_enable with nvram get_checked before stopping, rejects invalid state, preserves a healthy daemon on read failure, and performs stop plus optional start under one lock. RC restart dispatches this single command.
- Added host regressions for symlink/hard-link/permissive inode rejection, descriptor reservation, missing-flock fail-closed behavior, bounded contention, concurrent callers, action status and lock release, plus restart state/order/error propagation. The source checker asserts BusyBox applet availability, all dispatcher paths, child FD closure and RC's single-command restart. Workflow filters now include BusyBox config/source and explicit shell syntax checks.
- Parent Process lifecycle #47532929728, Process inventory #47532929819 and AI handoff #47532929739 passed on 38d780f. Later process comm-boundary commits ddde6d6 and 79b82db were still awaiting exact-head Process/XY validation at last poll. New ZeroTier exact-head CI and XY-C1 Build/TRX/artifact remain to be checked; no L3 or L4 claim is made.

## 2026-12-05 UTC — Synchronize process comm-boundary static checker

- Exact Process run #47533296509 on `e13e59e4e002cecdbfa73b30972dd74a9cd95d42` compiled and executed the process inventory C sanitizer regression, then failed in the following Python source checker, which still asserted the obsolete `comm_length > sizeof(comm)-1` condition and removed test name.
- Parent `ddde6d62811042453f5ff4b925e8445fb89a6156` already implements the conservative full-width comm gate and dispatches matching/mismatching long-script argv1 tests, plus exact-15 ambiguous comm rejection and argv0-confirmed match.
- Updated the static checker to require the >= 15-byte potentially truncated condition, argv1 fallback, comm-only fail-closed gate and all four regression names. Only workflow contract and handoff/devlog changed in this commit.
- Parent XY-C1 #47533392231 and other Actions were queued/in progress at last poll. The new commit must be validated on its exact SHA, including Process and XY-C1.

