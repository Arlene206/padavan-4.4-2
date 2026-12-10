## 2026-12-10 — Return meaningful GRO-cell receive status

- The MIPS XY-C1 build warned that `gro_cells_receive()` returns `int` but falls off the end. More importantly, its fallback discarded `netif_rx()`'s status and both packet-drop paths failed to return `NET_RX_DROP`, so callers inspecting the receive result could observe an indeterminate value.
- The helper now propagates `netif_rx()`, returns `NET_RX_DROP` after accounting/freeing a dropped packet, and returns `NET_RX_SUCCESS` after queueing and scheduling NAPI.
- Added a host regression that compiles the actual helper extracted from the header with GNU89, warnings-as-errors and ASan/UBSan, then exercises fallback-status propagation, interface-down drop, backlog drop, queue success, and RCU lock balance. The XY-C1 firmware workflow runs it and watches both changed paths.

---

## 2026-12-10 — Repair Samba null share-name patch context and regression fixture

- A second exact review of patch 508 found the first hunk had accidentally retained the old diagnostic as context as well as a deletion, and the generated checker over-escaped tabs and newlines. The patch would not have applied cleanly to the vendor files.
- Rebuilt the two 5-line hunks with the old `printf` present exactly once as a deletion. Simplified the checker to construct C source bytes with `chr(9)` and `chr(92)`, then apply both hunks to line-numbered fixtures. This prevents Python and JavaScript escaping layers from changing the source text.

---

## 2026-12-10 — Correct Samba null share-name patch escaping

- Review of patch 508 found the first generated diff contained a doubled backslash in C string newline escapes, so its context did not exactly match Samba 3.6.25 and the host checker fixture would not represent the source bytes. Corrected both hunks to preserve the single C \\n escape and rebuilt the Python fixture literals using explicit backslash character counts.
- Re-ran the patch application fixture after this correction; it must match both source branches and verify each replacement.

---

## 2026-12-10 — Avoid passing a NULL share pointer to Samba CLI printf

- The Samba 3.6.25 build emitted `-Wformat-overflow=` for both `smbcacls.c:1309` and `smbcquotas.c:703`. In each malformed-UNC branch, `strchr_m(server, '\\\\')` had returned NULL, but the error message still passed that pointer to `printf("%s", share)`. The C standard does not define `%s` handling for a null pointer.
- Patch 508 replaces both diagnostics with a fixed message identifying the missing share name. Error return/exit behavior is unchanged.
- Added a host checker that applies both hunks to line-numbered Samba 3.6.25 fixtures and verifies the null pointer is no longer formatted. The Samba stability workflow runs it for push and pull-request changes.

---

## 2026-12-10 — Compute Samba rename hash independently of local FSPs

- Review of Samba 3.6.25's `rename_share_filename()` showed that it assigns `se->name_hash = new_name_hash` to matching remote share entries unconditionally. Initializing the hash to zero would corrupt remote name hashes whenever the local smbd has no matching open FSP.
- Patch 507 computes the destination hash with `file_name_hash(conn, smb_fname_str_dbg(smb_fname_dst), ...)` before iterating local FSPs. This is the same hash path used by `fsp_set_smb_fname()`, so the correct destination hash is available even when the local loop is empty; hash allocation failure aborts propagation.
- The regression patch now includes the real declaration-to-loop trailing context, and the host checker verifies dry-run and actual application plus ordering before the remote share-mode propagation call.
---

## 2026-12-10 — Avoid stale BSS pointers after wpa_supplicant realloc

- The XY-C1 build log exposed `bss.c:686 -Wuse-after-free`: `wpa_bss_update()` called `os_realloc(bss, ...)` and then compared the old pointer against `last_scan_res[]`, `current_bss`, and the pending connect work context. The old pointer is invalidated by a successful realloc, so those comparisons are undefined behavior and can prevent reference repair when the allocation moves.
- Added `bss_realloc_policy.h` to snapshot the first scan-result slot and whether the current-BSS and pending-connect references match while the original pointer is still valid. After successful realloc, the code updates references using only the snapshot and the returned pointer; the old BSS pointer is not inspected again. The pending radio-work context is captured before realloc as well.
- Kept the existing allocation-failure behavior: when realloc returns NULL, the old object remains valid and its list link is restored.
- Added a GNU89 ASan/UBSan regression for first-match, current-BSS, pending-connect, absent-reference and null-array cases, plus a source-order checker. The WPA host workflow runs both checks; the XY-C1 firmware workflow now rebuilds on wpa_supplicant source changes.

---

## 2026-12-10 — Count the newline in LLTD debug output regression

- Executed the format fixture locally and corrected its expected `snprintf` length to include the terminating newline byte in the rendered output. The format-warning compile and output comparison both pass.

---

## 2026-12-10 — Correct LLTD time-format fixture newline escaping

- Tightened the new host checker fixture so its C program tests the actual newline escape emitted by the LLTD diagnostic instead of a literal backslash-plus-`n`. The asserted output length is consequently the exact rendered timestamp length.

---

## 2026-12-10 — Match LLTD timeval debug format to argument types

- The XY-C1 MIPS musl build reported two `-Wformat` diagnostics in `band_ChooseHelloTime()`: `%ld` was passed `time_t` and `suseconds_t` values both typedefed as `long long`. This is a variadic format/type mismatch in the LLTD trace path and has undefined behavior when tracing is enabled.
- Changed the diagnostic to `%lld.%06lld` and explicitly cast both fields to `long long`, so the call uses matching argument types whether a target defines timeval fields as `long` or `long long`.
- Added a host regression that checks the production call text and compiles/runs the same format pattern with `-Wformat=2 -Werror=format`. The LLTD lifecycle workflow runs this check; XY-C1 firmware validation now includes LLTD source changes in its path filters.

---

## 2026-12-10 — Replace fixed-width LDAP escape strncpy with memcpy

- The XY-C1 Samba compile log reported `source3/lib/ldap_escape.c:79` triggering `-Wstringop-truncation`: `strncpy(p, sub, 3)` copies the three-byte escape token without its terminator. That is intentional because the routine concatenates output bytes and writes one final NUL only after the loop, but GCC diagnoses this truncating `strncpy` idiom.
- Verified the Samba 3.6 branch source still has that exact line. Upstream Samba change `aff126166a1539504e0d471b890f28d21f649648` made the same replacement with `memcpy` for the same reason.
- Added patch 506 as a context-free one-line replacement, a GNU89/ASan/UBSan regression for concatenating all four three-byte LDAP filter escapes, and a host patch-application checker. The Samba host workflow runs both the behavior test and patch contract.

---

## 2026-12-10 — Preserve Samba patch-loop variables through GNU Make

- Reproduced a critical defect in the per-file patch loop: GNU Make expands single-character references such as `$patch_file` and `$found_patch` before the shell sees them. The actual recipe therefore tested and redirected to `atch_file`, and the non-empty-series check compared `ound_patch`. The patch stub was never invoked; the previous checker missed this because it ran the extracted command directly under `/bin/sh`.
- Escaped the loop references as `$$patch_file` and `$$found_patch`. Reworked the host regression to extract the real loop into a temporary Makefile and execute it through GNU Make. The test now covers successful patch invocation, a failing patch stub that must stop before configuration, and an empty patch series that must fail closed.
- The GNU Make fixture logic was validated locally. Exact-SHA host and XY-C1 validation are pending.

---

## 2026-12-10 — Preserve Samba patch-loop variables through GNU Make

- Reproduced a critical defect in the per-file patch loop: GNU Make expands single-character references such as `$patch_file` and `$found_patch` before the shell sees them. The actual recipe therefore tested and redirected to `atch_file`, and the non-empty-series check compared `ound_patch`. The patch stub was never invoked; the previous checker missed this because it ran the extracted command directly under `/bin/sh`.
- Escaped the loop references as `$$patch_file` and `$$found_patch`. Reworked the host regression to extract the real loop into a temporary Makefile and execute it through GNU Make. The test now covers successful patch invocation, a failing patch stub that must stop before configuration, and an empty patch series that must fail closed.
- Local GNU Make fixture simulation passes all three cases. Exact-SHA host and XY-C1 validation are pending.

---

## 2026-12-10 — Invalidate Samba source cache if the patch directory disappears

- Follow-up review found that deleting the final patch also removes the untracked `patches/` directory. A directory-mtime test then evaluates false for the missing path, and the `find patches ... | grep` pipeline can mask the missing-directory error. A cached source tree could therefore remain eligible for reuse.
- `config_test` now explicitly invalidates the configuration marker and extracted source when `patches/` is absent. The configure patch loop remains fail-closed if no patch files exist.
- Extended the regression to remove the remaining patch files and the entire directory while a valid cache exists; the recipe must invalidate and re-enter configure rather than reuse the old tree.

---

## 2026-12-10 — Verify the Samba patch stub is actually executed

- The first follow-up review caught an escaped-dollar mistake in the new host checker: its extracted Make recipe command still contained Make's doubled dollar, so the shell could fail during input redirection before invoking the fake `patch` binary and produce a false-positive test result.
- The checker now translates the Make escape using character codes and requires the stub to create a call marker before returning status 23. The regression can no longer pass unless it exercises the intended patch-command failure path.

---

## 2026-12-10 — Propagate individual Samba patch-file read failures

- Source review found a second fail-open case in `cat patches/*.patch | patch`: POSIX `/bin/sh` reports the last pipeline command's status. If `cat` fails to read one patch but `patch` successfully applies the remaining stream, the pipeline succeeds and the missing fix is silently omitted.
- Replaced the aggregate pipeline with a lexically ordered per-file patch loop. Each patch command is checked independently, and an empty patch series fails rather than proceeding with an unpatched vendor tree.
- Updated the host contract to execute the exact per-file command with a failing `patch` stub and assert that the old unchecked `cat | patch` pipeline is absent.

---

## 2026-12-10 — Invalidate Samba source cache when a patch is deleted

- Found a stale-cache gap in the timestamp-based patch check: modifying or adding a patch is detected by the per-file `find -newer` scan, but deleting or renaming a patch leaves no file to scan. The old extracted source can therefore retain code from a patch no longer present in the package series.
- The Samba `config_test` recipe now also compares the `patches/` directory timestamp with `config_done`, which changes on top-level patch additions, deletions and renames. Existing per-file checks continue to catch content modifications.
- Extended the host fixture to prove that a deleted patch invalidates the unpacked source even while a remaining patch is older than the configuration marker; unchanged caches and marker-removal rebuilds remain covered.

---

## 2026-12-10 — Rebuild Samba from source when patch inputs change

- The Samba package previously skipped extraction/patching whenever `samba-3.6.25` already existed. Removing `config_done` via clean/distclean re-ran configure but still reused the old unpacked source; adding or updating a patch could therefore leave the compiled tree stale.
- `config_test` now invalidates both the configuration marker and unpacked source when the marker is missing, the source directory is absent, or the package Makefile, source archive or any `.patch` input is newer than the marker. The configure path then extracts a clean vendor tree and applies the full patch series.
- Expanded the host test to run the actual extracted `config_test` shell recipe with a stub configure command, checking stale-patch invalidation, cache reuse when unchanged, and clean-triggered source refresh.

---

## 2026-12-10 — Use literal nonzero exits for Samba Makefile failure gates

- Replaced the shell-status escape with literal `exit 1` in the Samba package recipe. This avoids GNU Make interpreting an unescaped `$?` automatic variable and gives an unambiguous nonzero result for extraction, patch, configure and bin-directory failures.
- Updated the host regression to assert the literal fail-fast guards and verify the extracted patch pipeline stops on a simulated status-23 patch failure.

---

## 2026-12-10 — Preserve Make's shell-dollar escaping in Samba recipe

- Corrected the recipe to store doubled dollar signs for the shell's `$?` status expansion; GNU Make consumes one dollar before invoking the shell. The host contract now constructs that spelling from character codes and normalizes it before simulating the recipe, avoiding interpolation ambiguity.

---

## 2026-12-10 — Normalize Makefile dollars in the patch-failure test

- The fail-closed checker now expands Make's `$$` shell-variable escape before executing the extracted recipe fragment, so the simulated pipeline tests the same `exit $?` semantics that GNU Make passes to the shell.

---

## 2026-12-10 — Harden Samba patch-failure regression fixture

- Tightened the patch-failure regression so its fake `patch` executable is written with real line breaks and returns a deterministic nonzero status. This confirms the exact Makefile pipeline exits before the simulated follow-on configure command.

---

## 2026-12-10 — Stop Samba builds when source patches fail to apply

- The XY-C1 log for `704e156a5fa018b28458f7795db5dc23b3612bf2` showed patch 503 reporting `Hunk #1 FAILED at 381`, followed by compilation of the unchanged TSocket source and a repeat of the truncation warning. The package Makefile ignored the patch command's nonzero result and continued through configure/build, allowing a required source fix to be silently omitted.
- Updated the Samba package recipe to stop immediately on tar extraction or patch-application failure, and to propagate configure/bin-directory failures rather than masking them with subsequent commands.
- Added a host regression that checks the actual recipe guards and runs the extracted patch pipeline with a failing stub `patch` command, proving later configure work is not reached. The Samba push and pull-request path filters now both include all patch-application contract inputs. Host and exact XY-C1 verification are pending on this SHA.

---

## 2026-12-10 — Make the Samba TSocket port fix apply to the vendored source

- Exact XY-C1 build #48637652380 completed PASS, including TRX verification and artifact upload, but its build log exposed that patch 503's context-heavy hunk had failed at `lib/tsocket/tsocket_bsd.c:381`. The subsequent compiler warning still showed `sizeof(port_str) - 1`, proving the previous port fix was not present in the actual target build despite the host source-contract check passing.
- Reduced patch 503 to a context-free one-line replacement at the exact vulnerable `snprintf` line. Expanded `scripts/check_samba_tsocket_port.py` to validate the single-line unified-diff hunk and execute both `patch --dry-run` and a real application against a fixture with the exact source path and line.
- The prior `704e156` build therefore validates the other Samba changes, but not the TSocket port patch. Exact-SHA host and XY-C1 validation for this corrected patch are pending.

---

## 2026-12-10 — Preserve full Samba perf-counter system hostname

- Source review of Samba 3.6.25 `source3/registry/reg_perfcount.c` found that the performance-data header first allocated `temp` only for the four-character `PERF` signature, then reused that short allocation for `global_myname()` while passing `sizeof(temp)` (pointer size) as the destination byte limit. On the 32-bit MIPS target this limits the conversion buffer to four bytes, so the exported SystemName is truncated instead of preserving the router hostname.
- The earlier patch 502 only changed the `memset` operand to `sizeof(*temp)`; it did not fix the undersized `rpcstr_push` destination. Patch 505 now frees the signature buffer after the signature has been copied, allocates a correctly sized UCS-2 hostname with `rpcstr_push_talloc`, and computes the byte length using `sizeof(*temp)`.
- Added a unified-diff/source-contract checker to the Samba host workflow. The XY-C1 workflow already includes `trunk/user/samba36/**`, so the exact firmware build will compile patch 505. Host regression and XY-C1 validation are pending on the new source SHA.

---

## 2026-12-10 — Validate Samba HMAC-SHA256 patch hunk structure

- A local `patch --dry-run -p1` exposed an incorrect old-line count in the newly extended 504 patch's include-guard hunk. The patch was corrected to include all six original context lines.
- Extended the HMAC source-contract checker to parse every unified-diff hunk and verify declared old/new line counts, so malformed patch metadata fails in host CI before firmware packaging.
- Exact patch application, host checker and XY-C1 build validation are queued on this source SHA.

---

## 2026-12-10 — Complete Samba HMAC-SHA256 header contract

- Extended patch 504 beyond the digest-size correction to repair the same header's malformed include guard: the upstream header had `#ifndef _HMAC_SHA256_H` without a matching `#define _HMAC_SHA256_H`, so repeated direct inclusion could redeclare `struct HMACSHA256Context`.
- Kept the digest output declaration aligned with the implementation's 32-byte `SHA256_DIGEST_LENGTH`. Verified upstream `crypto.h` includes `sha256.h` before `hmacsha256.h`, matching the existing header's dependency on `SHA256_CTX`.
- Expanded `scripts/check_samba_hmacsha256_api.py` to require both the guard definition and the 32-byte digest declaration. Exact host and XY-C1 checks are pending on this source SHA.

---

## 2026-12-10 — Align Samba HMAC-SHA256 digest declaration with implementation

- The exact XY-C1 build log exposed a second Samba 3.6.25 API mismatch: `hmacsha256.h` declared the output as `uint8_t digest[20]`, while `hmacsha256.c` defines the output with `SHA256_DIGEST_LENGTH` (32). GCC emitted `-Warray-parameter`. Array parameters decay to pointers in C, so this is not claimed as an observed runtime overwrite; it is an incorrect public buffer-size contract that can mislead callers and warnings.
- Added patch 504 to declare `digest[SHA256_DIGEST_LENGTH]`, relying on the SHA-256 header already included immediately before `hmacsha256.h` by Samba's `crypto.h`. Added an exact patch-contract checker and wired it into the Samba host workflow. XY-C1 validation is triggered by the existing `trunk/user/samba36/**` production-source filter.
- Exact host checker and firmware build validation are pending on the new source SHA.
---
## 2026-12-10 — Fix Samba TSocket truncation of 5-digit numeric service ports

- The exact XY-C1 Build/TRX log for production source `e6abb277437cb0c93f72af40faac68654ab9e762` reported `-Wformat-truncation` in Samba 3.6.25 `lib/tsocket/tsocket_bsd.c`. The function accepts a `uint16_t`, stores into `char port_str[6]`, but passed `sizeof(port_str) - 1` (5) to `snprintf`; therefore ports 10000–65535 were truncated to four digits before numeric-service resolution (for example, 65535 became 6553).
- Added a Samba package patch to pass the full six-byte buffer size. Added a GNU89 host regression that formats and resolves boundary ports 0, 80, 9999, 10000, 49152 and 65535 via `getaddrinfo(AI_NUMERICSERV)`, plus a source-contract checker. The Samba host workflow runs both; XY-C1 path filters now include `trunk/user/samba36/**` so the exact firmware build also validates patch application and compilation.
- Exact Actions and firmware validation for the new commit are pending. This task does not change router service defaults or expose a new listening port.

---

## 2026-12-10 — Correct iNIC guest-recovery source contract after checked activation refactor

- Exact iNIC signal-lifecycle run #48632761130 on `299a4dc51600c071cc3313f70c50598b778490d0` compiled and passed the GNU89 iNIC signal, guest-schedule, detached-readiness, lifecycle-lock and unsupported-capability regressions. Its source-contract step failed because an old assertion still searched for `wireless_radio_status_success(status)` after `check_inic_mii_rebooted()` had moved to `control_guest_rt(1, 1)`.
- Corrected the checker to enforce the actual contract: guest recovery is gated by `guest_allowed`; the shared checked activation call must be followed by a negative-status guard, a deferral diagnostic and the existing fail-closed restart-status return. The existing assertion that the obsolete status-success helper is absent remains.
- No production code changed in this slice. Exact iNIC signal lifecycle run #48633255053 PASS (five GNU89 regression groups plus source contracts); the production WiFi source is firmware-validated at e6abb277437cb0c93f72af40faac68654ab9e762 as recorded in the source-build entry. Physical-router radio behavior/L4 remains unverified.

---

## 2026-12-10 — Restore MLME radio control after scheduled-off wireless restart

- Starting main before the radio fix: `39cbfd5859c4f6238b102efdd44522bb8fd27cee`.
- `39907bb2d0fdf8df8e20d1b27dff7d65758b1261`: fixed an MLME recovery gap after scheduled-off startup. The old selector required an UP VIF, but a normal radio-off restart had brought every VIF down while leaving registered interfaces available. The new radio-control selector prefers any UP VIF, falls back only to an existing registered VIF, and fails closed when no VIF exists. 5GHz MLME and non-iNIC 2.4GHz MLME use it; RT3352 MII iNIC remains UP-only. Added five GNU89 host regressions and exact source contracts.
- `f25d56bc5cc30fdad55d4e5f6e19c92302202d1c`: declaration-order follow-up keeps GNU89 context declarations before executable statements.
- Local regression compiled with `-std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined` and printed `WLAN interface lookup policy regression: PASS`.
- Exact-`39907` Wireless radio regression #48624510048 PASS. Exact-`f25d` Wireless radio #48625523000, AP/router #48625523527, USB #48625523084, HTTPD #48625523224, iNIC #48625523030, wireless marker #48625523043, watchdog #48625523060, process lifecycle #48625523032, process inventory/fail-closed #48625523247 and NVRAM audit #48625522972 all PASS.
- Exact-`f25d` XY-C1 run #48625522924 remained IN_PROGRESS at the latest poll, still executing `Build XY-C1`; TRX verification and artifact upload were pending. Do not claim L3.
- Main also advanced through independent guest LAN isolation source changes: `b5a46e455dcab32ef51f008b3d08f1aef67dc008` marks isolated guest bridge ingress and blocks routing it back onto the LAN bridge; `802a014c359909180fbd59d2b1313284da603c7b` restricts marked guest INPUT to necessary DHCP/DNS and IPv6 neighbor-discovery services before dropping other router-directed traffic.
- Exact-`802a` Wireless radio run #48626196592 initially failed step 6 only because the new Python source checker had an incorrectly escaped quote in an f-string. Checker-only correction `952b810d7dc198716ebd985ccdffaa73c46fd2f6` fixed that syntax; exact-`952b` Wireless radio run #48626349468 PASS. No production C failure was reported by the failed checker run.
- Exact-`802a` HTTPD #48626196849, process lifecycle #48626196621, WAN DHCP #48626196737, FULLCONENAT #48626196865, IPv6 service-type #48626196671, AP/router mode #48626196780, Firewall Startup #48626196640 and WAN route #48626196686 PASS. Process inventory #48626196637 and NVRAM #48626196658 were pending at last poll. XY-C1 #48626196566 remained in Build XY-C1 with TRX/artifact steps pending.
- Latest-main exact-`952b` HTTPD #48626349256 and process inventory/fail-closed #48626349201 were still IN_PROGRESS. The checker-only commit did not trigger a new XY-C1 build.
- Bounded APCLI/WDS startup cleanup review found no new reproducible defect. Physical-router L4 remains unverified. Next: poll the exact-SHA pending Actions above; continue only with an independently reproducible P1 defect.

---

## 2026-12-10 — Fail closed on unconfirmed authenticator stops during DBDC wireless restart

- Starting main `e9967ff04ed5343c7cf264df9f0dee725db76bde`; source commits `c53a6da83684a164457c52ed8dc91970f1d66a49` and `b0013cc31e22584e8a49c5613c32e6e03aad3699`.
- Fixed both `restart_wifi_wl()` / `restart_wifi_rt()` rollback directions. A nonzero authenticator stop result no longer restores a band whose authenticator is not confirmed STOPPED. If the peer stop fails, only the primary whose authenticator stop succeeded is restored; if the primary authenticator restart fails, the daemon is stopped again and the primary radio interfaces are stopped again. Daemon-stop and interface-cleanup errors are kept in the rollback status; APCLI-WAN reconciliation sees per-band outcomes.
- Added `wireless_restart_auth_restore_mask()`, GNU89/`-Wall -Wextra -Werror` tests, and static DBDC source contracts.
- Exact PASS on `c53a6da`: Wireless marker #48599259757, radio state #48599259911, AI handoff #48599259748, process matrix #48599259629, process inventory #48599259740, HTTPD #48599259755 and workflow-size #48599260178.
- Exact PASS on `b0013cc`: Wireless marker #48600018830, radio state #48600018977, AI handoff #48600018766, process inventory #48600018990, HTTPD #48600019395 and workflow-size #48600018735. Process matrix #48600018730 and XY-C1 #48600019288 were pending at last poll.
- No L3/TRX/artifact claim for `b0013cc`; prior `a025e2a` artifact applies only to its own SHA. Physical-router L4 remains unverified.
- Next bounded review: WDS/APCLI startup cleanup and per-interface DBDC restoration in `net_wifi.c`; only change reproducible failures.

---

## 2026-12-10 — Harden 802.1x receive validation and verify the XY-C1 TRX path

- Starting main: `18a363b5b92d76b065ab2220b034cac9887d2722`; handoff checkpoint before this documentation update: `a025e2a35b449b9a6f91c1afe009a3bd7dbe0203`.
- `5cfe7c365fde2ee889bc0baf5a3c74582f83dda4`: preflight EAP/EAPOL payload shape before station allocation. `0df1522610c6c1e162141c5ad08fb6a51d49f68e`: move preflight before existing-station lookup as well. `538984017a44053f07f70c90ec026627cd2d196d`: require the supplicant EAP-Response code and a complete Type byte. Exact EAPOL receive-hardening #48590882168 PASS; process lifecycle #48590881981 PASS.
- `a025e2a35b449b9a6f91c1afe009a3bd7dbe0203`: fix the XY-C1 TRX verification command to use `trunk/tools/mkimage/mkimage`. Exact XY-C1 run #48591459707 PASS including build, TRX verification and artifact upload. Artifact #16426854539, 12,994,067 bytes; L3 VERIFIED for this SHA, physical-router L4 NOT VERIFIED. Process inventory #48591459446, HTTPD #48591459118, AI handoff #48591459184 and workflow-size guard #48591459338 PASS.
- Bounded DHCP classless-route/partial-failure review found no additional reproducible defect: whole-list validation precedes mutation, classless option precedence is consistent, route operation errors remain retry-visible, and BusyBox handles renewal callback failure by retrying renewal/rebind. No speculative rollback change was made.
- Next bounded task: P1 wireless restart/reload rollback in `trunk/user/rc/src/net_wifi.c`; inspect DBDC recovery, WDS/APCLI restoration and paired 802.1X behavior before changing code.
 
---

## 2026-12-10 — Harden sestatus TTY handling and firmware CRC validation

- Parent main before source fixes: `02d9f1d093cba35da896477e95049edfb14d6a7f`. Main checkpoint at handoff: `0a7caf68bd563c2a4843f255b320b5d907bfda45`.
- `55d39d1c202b9d4295f983ce19b52afc9aa819db`: fixed `sestatus -v`'s NULL controlling-terminal dereference; missing/empty path now prints `(none)`. C test compile and exercise passed. First exact source checker #48584712955 failed only because the new checker referenced undefined `BUSYBOX`.
- `b22e4439fa8f23587b5731e910ab8f5e70a5be12`: corrected the checker to resolve source paths from repository root. Exact BusyBox procps run #48585107644 PASS; HTTPD #48585108536 PASS.
- `9a3a8d216228c6438b21c9d2040477485c6e80f0`: `mkimage -l` now exits failure on invalid header or payload CRC. Added generated-image regression and wired real XY-C1 TRX verification to `mkimage -l`. Exact firmware run #48586987191 passed the new checksum test (step 45); full build and output verification were still pending.
- The earlier XY-C1 build #48583339613 on `8e2ea476d313160e2df5990a39e61fb34f122d7b` completed successfully. Artifact `16423938282`: `TurBoTse-XY-C1-4.4-mipsel-linux-musl-20261210.trx`, 13,041,291 bytes, SHA256 `165ee527d25e4199221d90188b99864f27fcc62079bf3b38e25fcf1ad05cc061`. This artifact predates mkimage exit-status enforcement.
- Main then advanced with 802.1x commits `02d9f1d`, `e7cdcfb`, `0a7caf6`; exact 802.1x #48587213128 and #48588264617 PASS. Latest process inventory #48588264741 and HTTPD #48588264569 PASS. NVRAM #48588264481 and latest XY-C1 #48588264538 pending at checkpoint.
- The current BusyBox procps `find_pid_by_name()` / revalidation review found no reproducible additional defect; no source change made for that audit.
- Next: verify latest XY-C1 `mkimage -l` result and continue independent NVRAM/process lifecycle review.

---

## 2026-12-10 — Preserve BusyBox timeout countdown across caught signals

- Parent main: `0953b2dde7bbde5ef4c6c65757443b4b7c6384f3`. Production commit: `8e2ea476d313160e2df5990a39e61fb34f122d7b`.
- Fixed a real countdown drift: timeout monitor now repeats `sleep()` with the returned unslept remainder until one full second elapses, then decrements the configured timeout. Parent-generation revalidation and the final signal check remain unchanged.
- Exact BusyBox timeout workflow #48583339644 PASS (compile, exercise and production source contract); process inventory #48583339583 PASS; procps stat parser #48583339496 PASS; HTTPD #48583339623 PASS; NVRAM #48583339711 PASS; USB hotplug #48583339791 PASS.
- XY-C1 firmware #48583339613 was still executing `Build XY-C1` (step 49); TRX output verification and artifact upload pending. No firmware build or router-runtime result is claimed.
- Next: inspect the exact-head XY-C1 result and continue the bounded procps `find_pid_by_name()` snapshot/revalidation audit; only implement a reproducible defect.

---

## 2026-12-10 — Checkpoint PID1 delayed-KILL cancellation and continue to timeout timer audit

- Parent main: `9f77e8c24df74ec610d63c286dddac7660b8eabe` (`fix(ci): assert direct inittab reap queue drain`). The delayed-KILL cancellation source fix is production commit `7ed866c91cd8e4841ccbaf91db77bdf2f281f16f`; its exact GNU89/`-Werror`/ASan/UBSan injected-waitpid regression passed locally.
- Exact PID1 run #48581472574 failed only because the Python source checker still required the obsolete `flush_pending_reaped_children()` call inside reload. Checker follow-up `9f77e8c24df74ec610d63c286dddac7660b8eabe` corrected that assertion; exact PID1 #48581801064 PASS. Process inventory #48581472776: inventory: success; AI handoff #48581472690: validate-handoff-records: success; BusyBox tar #48581801335: host-regression: success.
- HTTPD #48581801191: HTTPD authentication and disclosure policy: success. XY-C1 firmware #48581472880: Cross-build XY-C1 firmware: in_progress.
- Next independent source slice: BusyBox `timeout.c` ignores the unslept remainder from `sleep(1)`, allowing caught signals to shorten the configured countdown. Fix via a remainder-aware helper, GNU89/`-Werror`/ASan/UBSan fake-sleep regression, source contract and path-filtered workflow coverage.
- Earlier XY-C1 firmware #48575874651 completed PASS (56 steps; build, TRX verification and artifact upload); artifact #16420157856 (12,993,853 bytes), L3 VERIFIED; physical-router L4 NOT VERIFIED.

---

## 2026-12-10 — Keep delayed timer cancellation responsive to urgent PID1 events

- Parent main: `0d9358aaf49f338098fe1fbf188664366bcbe67c`. A second SIGHUP can enter `reload_inittab()` while a forked delayed-KILL timer child exists. If the cancelled child is interrupted during `waitpid(pid, NULL, 0)`, retrying EINTR without dispatching urgent shutdown/restart events can starve PID 1. Separately, proceeding after a failed SIGTSTP mask operation could leave a handler-reaped timer PID queued and unsafe to signal after PID reuse.
- Fail closed when blocking/restoring SIGTSTP or draining its deferred-reap queue fails. Drain the queue under the outer block and call `mark_terminated()` for every queued PID before any cancellation kill; then cancel/reap the tracked timer child before parsing the next inittab.
- Factor an injectable exact-child reaper: every EINTR services shutdown/restart via `check_delayed_wait_signals()`, while HUP and Ctrl-Alt-Del remain queued until the mutable inittab traversal is safe. Accept ECHILD, reject unexpected positive PIDs, and preserve other wait errors.
- Add GNU89/`-Werror`/ASan/UBSan fake-waitpid coverage for repeated EINTR, ECHILD, unexpected PID, hard error and invalid input. Extend source assertions for queue-drain/cancel/parse ordering and fail-closed mask paths.
- Host regression: pending local compile after writing the exact fixture. Exact-SHA PID1 Actions pending after atomic commit. No firmware/router runtime result claimed for this source slice.

---

## 2026-12-10 — Preserve the complete init delayed-kill grace interval

- Parent main: `58318b84cdea14429145963b735623c459ebee35`. The timer child inherited PID 1's handled signal dispositions. A handled signal can interrupt `sleep(CONFIG_FEATURE_KILL_DELAY)`; ignoring its returned unslept remainder would allow the child to issue SIGKILL before the configured TERM grace period expired.
- Route the timer through `init_delayed_kill_wait()`, which repeats `sleep(remaining)` until zero. Extend the GNU89/`-Werror`/ASan/UBSan fixture with a fake sleep sequence (8 → 5 → 2 → 0) and a zero-delay case; extend the source contract to pin the wait loop before generation revalidation.
- Keep the limitation explicit: start-time revalidation and kill are separate syscalls; this Linux 4.4 tree has no pidfd interface to make the signal atomic with identity validation.
- Exact-SHA PID1 Actions are pending after atomic commit. No firmware build or physical-router test claimed.

---

## 2026-12-10 — Fence BusyBox init delayed SIGKILL against PID reuse

- Parent main: `a1c71053bdf2bab6a688c712a9cecb0c44af1608`. With `FEATURE_KILL_REMOVED` and nonzero `FEATURE_KILL_DELAY`, PID 1 forked a timer child that retained the stale inittab list. After the parent reaped a TERM-exited child, Linux could reuse that PID before the timer woke; the copied list then blindly delivered SIGKILL to the unrelated new process.
- Capture `/proc/PID/stat` start time for each positive stale action PID before sending SIGTERM. The delayed child now checks the same PID generation after sleeping and sends SIGKILL only when the start-time snapshot exists and `procps_pid_generation_is_current()` returns exactly 1. Missing, vanished, replaced and unreadable generations are skipped.
- Reset the snapshot when an action is reaped or reused. Add a GNU89/`-Werror`/ASan/UBSan policy regression, workflow path coverage, and a production source contract for snapshot-before-TERM and revalidate-before-KILL ordering.
- Exact-SHA PID1 Actions are pending after atomic commit. No firmware build or physical-router test claimed.

---

## 2026-12-10 — Normalize BusyBox init fork failures before storing action PIDs

- Parent main: `a1ab4b5c0b8aed66697cf50578c95c061b6b1761`. `run()` returned `-1` when fork/vfork failed. A RESPAWN/ASKFIRST caller wrote that negative value into `init_action.pid`, suppressing future respawns. If the action was later removed from inittab, the cleanup loop treated any nonzero PID as valid and could execute `kill(-1, SIGTERM)`, a broad signal target.
- Normalize every nonpositive parent-side fork result to PID 0, preserve positive child PIDs, and keep the child-side zero path unchanged. The error branch always restores the signal mask before returning, so future main-loop iterations may retry the service.
- Add a standalone policy helper, GNU89/`-Werror`/ASan/UBSan truth-table regression, workflow compile/run step and a production `run()` source contract.
- Exact-SHA PID1 reap queue run #48574115194 PASS, including the new GNU89/-Werror/ASan/UBSan spawn fixture and source contract; process lifecycle inventory #48574114845 PASS; AI handoff #48574115198 PASS. XY-C1 firmware run #48574114782 remained in Build XY-C1 at last poll. No firmware or physical-router result claimed.

---

## 2026-12-10 — Restart route reconciliation when DHCP-route acceptance changes

- Parent main: `117620ef975e3956d2bb0ac2ec6fdfe597aab94c`. The gateway/static-route page used `action_mode=Apply` whenever static routes were disabled, even if the DHCP dynamic-route setting `dr_enable_x` changed. That setting is checked only when `control_dhcp_routes()` adds a route; turning it off does not itself remove already-installed DHCP routes from the owner manifest. Without a WAN restart, those routes remained active contrary to the new setting.
- The page now captures the prior `RouterConfig/dr_enable_x` value and selects the existing `Restart` action if the current radio selection differs, in either direction. Existing static-route-enabled restart behavior is preserved. Extended `check_static_route_ui.py` to pin the NVRAM snapshot, change detection and restart decision; added a focused Actions workflow so the regression runs on every relevant change.
- Static pre-commit source assertions: PASS — the single `applyRule()` block reads current and original values, compares them, and combines that change flag with the existing static-route-enabled condition. The Python checker and exact-SHA Actions are pending after commit. No browser automation, firmware build or physical-router test is claimed.

---

## 2026-12-10 — Continue BusyBox process-lifecycle caller audit

- Reviewed the PID-generation signal paths in `init/halt.c`, `util-linux/mdev.c`, `init/bootchartd.c` and `networking/ifplugd.c`. These callers stage complete procfs inventories, propagate enumeration failures, verify PID start-time/command identity and fail closed before their signal pass; no reproducible defect was found in this bounded review.
- The remaining `ps`, `top` and `pstree` scan paths are read-only display consumers; do not make speculative behavior changes without a concrete user-visible requirement.
- Next independent check: complete exact-SHA XY-C1 firmware validation #48571282517 for source commit `a202b14f2840366d923a4e6e9563eee7688bd934`. It was still compiling at last poll.

---

## 2026-12-10 — Gate killall5 resume on a successful cohort stop

- Parent main: `ce848e55437a229112e9a79b7cf4c6b4c664bb92`. The killall5 error path could jump to `resume` when `kill(-1, SIGSTOP)` failed, then issue `kill(-1, SIGCONT)` unconditionally. Since the stop broadcast failed, this invocation had not established a stopped cohort; the extra SIGCONT could unexpectedly restart unrelated processes that were already stopped.
- Track whether a stop was requested and whether the broadcast actually succeeded. Resume the cohort only when both conditions are true; preserve the existing ESRCH handling and direct SIGSTOP/SIGCONT behavior.
- Add a GNU89 policy regression for success/failure/not-requested combinations and bind it to the production killall5 control flow with the BusyBox procps source checker.
- Initial exact-SHA BusyBox procps run #48571282603 failed at the final Python source checker with `SyntaxError` because the new checker comment used `//`; the GNU89/`-Werror`/ASan/UBSan killall5 policy compile and execution both passed before that step. Checker-only follow-up `3b45e82100a817b4382fe099bab80be6b53ee893` corrected the marker to `#`. Exact rerun #48571557314 PASS (45/45 steps), including the killall5 policy and production source integration contract; HTTPD #48571557461 PASS. Process lifecycle inventory #48571282498, AI handoff #48571282587, NVRAM #48571282668, USB hotplug #48571282524, 802.1x #48571282557 and associated MiniUPnP workflows PASS. XY-C1 firmware run #48571282517 remained in `Build XY-C1` at last poll; no firmware build or physical-router test is claimed.

---

## 2026-12-10 — Fix BusyBox fuser procfs network-table names

- Parent main: `340d43948dde49acd0a6acd139835a3e10d5307b`. `fuser_scan_network_protocol_name()` supplied uppercase `TCP`, `UDP`, `TCP6` and `UDP6` directly to the `/proc/net/%s` path builder. Linux procfs table names are lowercase, so valid port/protocol selectors failed the table availability check and fell through to file-target handling rather than finding socket-owning processes.
- Changed the internal enum-to-path mapping to `tcp`, `udp`, `tcp6` and `udp6`; accepted CLI protocol spellings remain unchanged. Added explicit assertions for all four path basenames and a source contract tying the mapper to the `access()` and `scan_proc_net_or_maps()` calls.
- The existing BusyBox procps workflow compiles and runs the fuser policy under GNU89, `-Werror`, ASan and UBSan, then invokes the expanded source checker. Static pre-commit checks: PASS — exact mapper block found once, all four lowercase targets asserted, and the integration contract binds path construction to table access/scanning. Exact-SHA BusyBox procps run #48568942686 PASS (GNU89/-Werror/ASan/UBSan fuser policy regression and production source contract); process lifecycle inventory #48568942456 PASS. No firmware build or physical-router test claimed.

---

## 2026-12-10 — Reject truncated argv[0] prefixes in BusyBox start-stop-daemon -x

- Parent main: `c7d79c1b596dc66279849e828aae3117efb688f0`. Production commit `609dace69505c19829329da8b2ed863c31039b5d` fixes a false-positive in `pid_is_exec()`: the bounded `/proc/PID/cmdline` read had appended a synthetic NUL at the expected executable length, allowing a longer argv[0] with the target as a prefix to pass `strcmp()`.
- Added `start_stop_daemon_exec_cmdline_snapshot_result()`: exact match requires a real NUL at precisely the expected argv[0] boundary; a full bounded prefix with no NUL is a nonmatch, and a short unterminated read is UNKNOWN/`EAGAIN`. The C policy fixture now covers exact, longer-prefix, shorter, empty, truncated and invalid cases; the source checker pins the production call and forbids the old synthetic-NUL/strcmp path.
- Initial exact source runs #48563971470 (start-stop-daemon) and #48563971451 (BusyBox procps) failed because four test fixtures contained escaped backslash-zero text rather than C NUL bytes. Corrected only those four literals in `f03e014356fb5c9ac0bce596e6a559defc5ca8ff`.
- Exact `f03e014` reruns: start-stop-daemon #48564103136 PASS; BusyBox procps #48564103022 PASS; process lifecycle inventory #48564103085 PASS; HTTPD #48564103203 PASS; NVRAM #48564103209 PASS; USB hotplug #48564103307 PASS.
- Concurrent checker-only WAN teardown commit `ad8f6839c3f403ebea21447f374cc896a398af3d` explicitly asserts both `zcip-viptv` and `zcip`; exact WAN teardown #48565233919 and AI handoff #48565233775 PASS. HTTPD #48565233800 remained IN_PROGRESS at last poll.
- XY-C1 firmware run #48563971694 completed PASS on production source SHA `609dace69505c19829329da8b2ed863c31039b5d`: 56 steps, zero failures; Build XY-C1, TRX verification and artifact upload all succeeded. Artifact #16414279354 (`XY-C1-firmware-609dace69505c19829329da8b2ed863c31039b5d`), 12,994,579 bytes, SHA-256 `c31a03c8672e2525f2f4e9601cb2517ddb184d846e6cefc71ce542e38d29e44d`. L3 VERIFIED; physical-router L4 NOT VERIFIED.
- AdGuardHome checker correction `845f4bca508b7b6d4791b69ad8395317d7c32a11` passed exact config security #48239307895; earlier #48238984700 was a stale source assertion after private PID snapshot staging. AI handoff run #48566157642 on `f13b553` failed only because the roadmap dashboard lacked the validator's required `AUDITING` token; corrected here, exact rerun pending.
- No code change was made to the open asynchronous zcip parent/child callback question; there is still no demonstrated synchronous contract requiring foreground mode or a fixed wait.

---

## 2026-12-10 — Pin both ZeroConf identities in full WAN teardown regression

- Main parent: `f03e014356fb5c9ac0bce596e6a559defc5ca8ff`. The WAN teardown source contract checked igmpproxy, xupnpd, udpxy and msd_lite, but did not pin the two distinct ZeroConf process identities even though `stop_wan_locked()` already includes both. Extended the assertion to require `zcip-viptv` and `zcip`, preventing a later omission or identity collapse from silently passing the full-WAN-stop regression.
- Changed `.github/workflows/wan-teardown-stability.yml` only for the executable regression contract. Production source is unchanged; this is a test-coverage hardening slice.
- Static pre-commit check: PASS — both process identities exist in the current `stop_wan_locked()` inventory and in the strengthened assertion. Exact-SHA WAN teardown Actions: THIS COMMIT (pending after push). No full firmware build or physical-router test is claimed.

---

## 2026-12-10 — Verify full WAN teardown firmware artifact and repair handoff headings

- Exact-SHA XY-C1 firmware run #48560316741 on production source commit `1c708d22388dfe7e44cdfe57f06b0e27152c0ac2` completed PASS: Build XY-C1, TRX output verification and artifact upload all succeeded (55/56 steps; the optional host-only report step was skipped). This validates the zcip-viptv identity, callback argv change, IPTV-specific stop target, and addition of both zcip process identities to full WAN teardown.
- Exact-main WAN route operation #48561065139 on `0a4856c9d179cdc83a1b1cc2bd94128a2701069e` PASS (71/71); HTTPD security #48561065346 PASS (59/59). Process inventory/lifecycle #48560463058 and WAN DHCP callback #48560463278 on `f38d2e8` both PASS. The WAN route failure #48560463015 on `f38d2e8` was a stale source-contract expectation for generic `zcip`; corrected in `9050dcb`, with later route run #48560819597 passing.
- The handoff checkpoint commit `f05a27619d35f4586b0fccebab49354d6f643314` triggered seven MiniUPnP/802.1x regressions, all PASS, but AI handoff docs #48561936396 failed because the validator requires exact headings `## Active task`, `## Verification boundary`, and `## Exact first action for the next GPT`; the prior handoff used semantically equivalent but nonmatching section names and lacked the mandatory checkpoint/cross-session phrases. This commit repairs the document contract; its exact-SHA docs rerun is pending.
- No new production source change in this documentation correction. No physical-router test is claimed.

---

## 2026-12-10 — Complete WAN/IPTV ZeroConf stop separation and close stale checker assumptions

- Main parent: `f38d2e89fcef8c5347327bd5912066f89c8cc272`; concurrent production commit `1c708d22388dfe7e44cdfe57f06b0e27152c0ac2` adds `zcip-viptv` to the full WAN stop inventory alongside the normal WAN `zcip`. This closes the orphaned IPTV-process path when full WAN teardown runs, complementing the earlier distinct argv0/comm identity and IPTV-specific dynamic rollback.
- `f38d2e8` corrected the IPTV NVRAM source-checker extraction boundaries. `9050dcb` then aligned the WAN VLAN/bridge integration assertion with the new IPTV stop identity; the failure on `f38d2e8` route run #48560463015 was checker-only at that stale expectation. `dcfc752` and `0a4856c` further tightened dynamic/full teardown source assertions.
- Exact-SHA process inventory/lifecycle #48560463058 on `f38d2e8` PASS; WAN DHCP callback #48560463278 PASS. Exact-main WAN route #48561065139 on `0a4856c` PASS (71/71); HTTPD security #48561065346 PASS (59/59). The WAN route pass supersedes the old-identity checker failure.
- XY-C1 firmware run #48560316741 for `1c708d2` remains IN_PROGRESS at `Build XY-C1`; 48 host/setup checks passed and TRX/artifact steps are pending. The previous successful XY-C1 run #48555222284 validates the SIT fix on `1e346e2`, and process regression #48558777876 validates the core IPTV process identity on `a5bddb7`; neither is a final artifact for the full-WAN-stop change.
- The async zcip behavior is documented for next review: `eval()` waits for the daemonizing zcip parent, not for the child's later `config` callback. It has not yet been proven to violate the intended IPTV startup contract, so no speculative timeout/foreground change was made.

---

## 2026-12-10 — SIT recovery checker is now part of exact-head CI

- Parent main: `1e346e230748894048fea6108ee0be0d888f7dc2`; commit: `b130e8f33dfb71f2d9f7b623c3853fbf193d1715`. The existing `scripts/check_wan6_sit_identity_rollback.py` had been strengthened with the callback forward-declaration ordering check but was not invoked by any workflow. Added it as a dedicated step in `wan6-native-route-rollback.yml`, added the script to both push/PR path filters, and added `wan_ipv4_endpoint_policy.h` as a dependency trigger.
- Exact-SHA WAN IPv6 native route rollback workflow #48556064044 PASS (8/8 steps; both GNU89 sanitizer policy fixtures and the new SIT integration checker passed).
- Exact-SHA AI handoff contract #48556064045 PASS (7/7); workflow-size guard #48556064128 PASS.
- XY-C1 compile recovery remains pending at this checkpoint: run #48555222284 targets source SHA `1e346e2`, where the missing `wan6_identity_set_value()` forward declaration was added. It had passed 48 setup/host checks and remained in `Build XY-C1`; predecessor #48553828104 failed at the target compile due to that declaration-order issue. Do not infer firmware/TRX success from the policy workflow PASS.
- No production source changed in this workflow-wiring commit. The callback, native-route, and SIT identity policy contracts are now exercised by the native-route regression workflow.

---

## 2026-12-10 — Fix SIT callback compile failure and wire its integration checker

- The cumulative XY-C1 build for `20bb2f2a8036a7c6506d189a7fe5b2ad33b409f2`, run #48553828104, failed during `Build XY-C1` with the target compiler diagnostic `net_wan6.c:1618:33: error: 'wan6_identity_set_value' undeclared`. The static callback was defined later in the translation unit and had no preceding declaration.
- Main commit `1e346e230748894048fea6108ee0be0d888f7dc2` (parent `2fafbf660e09124d1e9abeb116ab2c2dc95be08b`) added the matching forward declaration before `start_sit_tunnel()` and extended `check_wan6_sit_identity_rollback.py` to assert exactly one declaration precedes the caller and one definition follows it. The XY-C1 rerun #48555222284 is IN_PROGRESS at `Build XY-C1`; 48 preceding checks passed at checkpoint.
- Other exact-SHA `1e346e2` checks: WAN DHCP callback #48555222185 PASS; WAN route status #48555222173 PASS; WAN IPv6 native rollback #48555222254 PASS; DHCPv6 config durability #48555222262 PASS; DHCPv6 IA/delegated-prefix #48555222337 PASS; IPv6 service type #48555222283 PASS; 6rd #48555222591 PASS; static DNS #48555222629 PASS; AP/router checked consumer #48555222251 PASS; process lifecycle #48555222378 PASS; HTTPD #48555222321 PASS; NVRAM transaction boundary #48555222303 PASS.
- The prior zcip regression remains validated at current source line: exact-head WAN DHCP callback #48554172570 PASS on `95091bb`; AI handoff #48554172365, HTTPD #48554172406 and workflow-size guard #48554172460 also PASS.
- Found that `scripts/check_wan6_sit_identity_rollback.py` had been strengthened but was not invoked by any workflow. Wired it into `wan6-native-route-rollback.yml`, added its own path trigger and the additional `wan_ipv4_endpoint_policy.h` dependency to push/PR filters. Its source integration assertions supplement the existing GNU89/ASan/UBSan WAN6 identity policy fixture. The resulting workflow run will be checked on its exact commit.
- No successful XY-C1 build/TRX artifact or hardware test is claimed until the new exact-SHA build reaches final PASS.

---

## 2026-12-10 — Verify ZeroConf rollback fix and align the shared WAN6 checker contract

- Current main parent SHA: `20bb2f2a8036a7c6506d189a7fe5b2ad33b409f2`. The concurrent follow-up `95091bb4e449f759e87c0f97ae892005fdbde79b` updated the embedded WAN DHCP callback workflow assertion to expect `wan6_identity_retain_recovery_handle()`, matching the shared helper introduced by the SIT recovery-identity fix. No production code was changed in this follow-up.
- Exact-SHA validation for `95091bb`: WAN DHCP callback state stability #48554172570 PASS; AI handoff documentation contract #48554172365 PASS; HTTPD security #48554172406 PASS; workflow-size guard #48554172460 PASS. The callback workflow includes the newly strengthened zcip source contract and the native WAN6 embedded checker.
- The zcip production fix remains `ed86414d5cd29fc3c73aeada149b3189d1474492`: failed `config` callbacks no longer call generic `deconfig`, because WAN/IPTV preflight rejection can occur before any interface change and deconfig would erase the previously valid lease/routes/metadata. The monitor's ARP-conflict deconfig path remains intact and fail-closed.
- `20bb2f2a8036a7c6506d189a7fe5b2ad33b409f2` corrected the first new source-check failure (checker compaction removes spaces inside the C diagnostic string), explicitly asserting both WAN and IPTV preflight error paths return without interface mutation, and added the zcip source path to XY-C1 firmware validation.
- XY-C1 run #48553828104 targets the cumulative production source at `20bb2f2`. All 48 host-side checks passed; `Build XY-C1` is still IN_PROGRESS at checkpoint, with TRX verification and artifact upload pending. No build/TRX PASS or hardware validation is claimed. A separate older XY-C1 run #48553664081 for `1d96cc9` was also still compiling, but #48553828104 is the later cumulative build.
- The earlier callback failures were source-checker mismatches and have been fixed: #48553259033 at the compacted zcip diagnostic assertion; #48553827422 at the inline WAN6 recovery helper-name assertion. Latest exact-head callback #48554172570 passes. No production rollback was needed.

---

## 2026-12-10 — Fix ZeroConf regression assertion and require a target build for zcip

- Parent main SHA: `1d96cc963b20d1a1b451042b648233f66afcfecf`. Exact-SHA WAN DHCP callback run #48553259033 failed only at the new source assertion: the checker removes all whitespace, including inside C string literals, while the expected diagnostic text still contained spaces. The preceding 29 policy/source-contract steps passed. Corrected the compacted token and strengthened regression assertions to prove both WAN and IPTV prior-route preflight failures return before interface mutation.
- The preceding source commit also changed BusyBox `networking/zcip.c`, but the XY-C1 firmware workflow's path filter omitted that production file. No XY-C1 run was created for `ed86414d5cd29fc3c73aeada149b3189d1474492`. Added the exact zcip source path to the push filter. The workflow's existing self-trigger entry makes this path-filter update trigger the target firmware validation.
- Preserved two concurrent main commits while preparing this independent update: `986e36395c9b2dabc2cb0e9831c2facbde1be5b5` retained SIT recovery identity after tunnel cleanup failure, and `1d96cc963b20d1a1b451042b648233f66afcfecf` aligned both native/SIT recovery identity source checkers with the shared helper. This commit is based on their current tree, with no changes to those files.
- Exact-SHA callback rerun and XY-C1 build will be recorded after this commit completes. No firmware/TRX or hardware result is claimed.

---

## 2026-12-10 — Preserve the previous lease after a rejected ZeroConf config callback

- Parent main SHA: `7c42f589ee271f2f73512b3e0ed1ce2b86a6d01a`. BusyBox zcip previously called the generic `deconfig` callback whenever a `config` callback returned failure. This is destructive for the existing ZeroConf preflight guards: WAN/IPTV can reject takeover while previous DHCP route metadata remains, before touching the interface. The WAN deconfig path clears the address and runs MAN/WAN route teardown; the IPTV deconfig path clears its address, routes and (after successful cleanup) lease metadata. A blind compensation therefore defeated the preflight protection and could destroy a valid previous lease.
- `dhcp_wan_interface_apply()` already restores the old address when an interface ioctl fails, and the ZeroConf callbacks restore the old address when lease publication fails. Changed zcip to trust callback-local rollback, log the rejected candidate, and exit without invoking generic deconfig. Kept conflict-time deconfig and its fail-closed handling unchanged because that path tears down an address currently owned by the monitor.
- Extended `check_wan_dhcp_retry_intent.py` to require no deconfig in the config-failure branch while preserving the conflict cleanup contract.
- Source/checker changes were committed atomically. Exact-SHA WAN DHCP callback, WAN route and firmware Actions are pending at this checkpoint; results are recorded in the next handoff update. No full local firmware build or physical-router test is claimed.

---

## 2026-12-10 — Require a complete MAN gateway/address/netmask cleanup snapshot

- Parent main SHA: 61ecb1d59d6691c3095cf35de2e22f1e474f2f11. Commit 27b048e74717d1934ea313a72e332d4608771191 extends MAN teardown preflight: a usable unicast saved gateway is not enough to authorize legacy host-route/DNS-route cleanup; the same persisted address and netmask must also be valid. If that tuple is incomplete, cleanup records an error, avoids route deletes that need the missing fields, still attempts the known-gateway default route and independent DHCP owner/static routes, and preserves lease/route metadata for retry.
- Added dhcp_wan_route_transition_man_gateway_snapshot_status() policy and GNU89 regression for complete/incomplete tuples, invalid booleans and direct-default sentinel behavior. The WAN callback source checker uses whitespace-normalized matching for the multi-line call.
- Exact-SHA WAN DHCP callback #48549292012 PASS; WAN route operation #48549291819 PASS; HTTPD #48549291913 PASS; WAN interface teardown #48549291776 PASS; IPv6 service-type check #48549291854 PASS.
- XY-C1 build #48549291907 remained IN_PROGRESS at last inspection: all setup and pre-build checks passed, while Build XY-C1 was active and TRX/artifact steps had not started. NVRAM transaction boundary #48549291905 and process lifecycle #48549291974 were also IN_PROGRESS; no PASS is claimed.
- Separate WAN IPv6 teardown review found no concrete defect: the no-interface path keeps the SIT endpoint route record if its kernel delete fails, because route-record cleanup is transactional and runtime IPv6 metadata clearing does not erase the separate sit_route4 owner record.
- No local full firmware build or physical-router validation is claimed.

## 2026-12-10 — Fix LAN rollback checker extraction

- Exact-SHA WAN route operation run #48545119842: PASS for `cae648b6babd3656cd458b8bb1958be50c51f471`. Callback #48545669065: PASS after correcting its stale expectation; handoff/CI follow-up runs are recorded in the session handoff.
- Exact-SHA HTTPD run #48545917465, AI handoff validator #48545917455, and workflow-size guard #48545917457: PASS for `e42ccf683be6d156b58f75d81e810865c2c96f3f`.
- Parent main SHA: `b7c33b526b1a2df71cc7f0e602444df73250b3b1`. The route rollback source-contract commit's WAN DHCP callback workflow #48545669065 passed, including its GNU89 DHCP route-transition policy regression and the new host/default confirmed-delete checks.
- HTTPD security workflow #48545669156 re-ran the LAN contract but stopped at the newly inserted checker expression because that inline script does not define the generic `body()` helper. This was a checker implementation error, not a source/runtime failure.
- Replaced the helper call with explicit extraction bounded by the exact static function signature and closing brace. The HTTPD step's standalone DHCP lease policy compile/run had already passed; this commit re-runs its corrected source assertions.
- Exact-SHA HTTPD run #48545917465 PASS, including the corrected LAN DHCP gateway callback extraction; handoff validator #48545917455 PASS and workflow-size guard #48545917457 PASS. No target firmware or physical-router validation is implied.

## 2026-12-10 — Synchronize route rollback source contracts with confirmed-delete semantics

- Parent main SHA: `cae648b6babd3656cd458b8bb1958be50c51f471`. Exact-SHA WAN route operation run #48545119842 passed for `cae648b6babd3656cd458b8bb1958be50c51f471`; AI handoff validator #48545119918 passed. WAN DHCP callback #48545120353 failed only at a stale inline source assertion expecting `wan_dhcp_delete_old_host_route()` to directly return `route_del()`, while the accepted implementation captures the raw status and records a removal flag only on status 0. The C fixture step and all earlier callback steps passed.
- The d0e6915 LAN gateway rollback commit also exposed a stale HTTPD workflow assertion expecting `lan_dhcp_bound_delete_route()` to normalize `ESRCH` to 0. Its exact-SHA callback/route Actions and handoff validator passed; the HTTPD workflow #48544481629 failed at that obsolete assertion (line 175), not at a runtime or C test.
- Updated both workflow contracts to inspect the concrete callback bodies and require raw delete status/confirmed-removal flags plus their matching rollback guards. These are test-contract corrections; no production source changed in this commit.
- Exact-SHA WAN DHCP callback follow-up #48545669065 PASS. Its C policy/rollback regression and updated integration contract all completed successfully. The HTTPD follow-up #48545669156 failed at a test-only NameError caused by this workflow's lack of a generic `body()` helper; the fixed extraction was re-run and passed in #48545917465. No target firmware or physical-router validation is implied.

## 2026-12-10 — Do not resurrect absent WAN/IPTV legacy gateway routes

- Parent main SHA: `d0e6915b154047913ba7ba6d713170fddca319f8`. The DHCP route-transition policy accepts `ESRCH` for idempotent host/default-route cleanup, but `wan_dhcp_restore_old_routes()` unconditionally re-added both legacy route tuples whenever any later delete failed or lease publication rolled back. A route absent before the transition could therefore be recreated.
- WAN/IPTV route-transition context now tracks host/default route removal separately. Each raw delete callback sets its flag only when `route_del()` returns exactly 0; `ESRCH`/other statuses do not mark the route as removed. Rollback restores each legacy route only when its matching flag is set. Manifest restoration remains independent and restores only captured owner entries.
- Added GNU89 policy coverage for the confirmed-delete predicate and expanded the source checker to require raw status tracking and matching restore guards. The existing WAN DHCP callback workflow runs the route-transition fixture with sanitizers and checks production callback integration.
- Exact-SHA WAN DHCP callback Actions: PENDING at commit creation. No target firmware or physical-router validation is implied.

## 2026-12-10 — Preserve missing LAN DHCP gateway state across rollback

- Parent main SHA: `4935e862533634138a9fefa0e785bdcdc5f5f4bc`. The LAN gateway delete adapter wrapped `route_del()` in `route_status_idempotent_delete()`, converting `ESRCH` to success before `dhcp_lease_bound_apply()` could observe it. The transaction then marked the old route as deleted and, on a later failure, incorrectly re-added a route that had already been absent before BOUND/RENEW.
- The adapter now returns the raw route status. The existing policy still treats `ESRCH` as an acceptable idempotent deletion, but its `old_route_deleted = (status == 0)` ownership test correctly prevents rollback from restoring an absent route.
- Added a GNU89 fixture for `delete_old_status=ESRCH` followed by resolver-publication `ENOSPC`: the new gateway is deleted during rollback and the old gateway is not re-added (`dAPD`). The production source checker now requires the LAN adapter to call raw `route_del()` and forbids the ESRCH-normalizing wrapper.
- Exact-SHA WAN DHCP callback Actions: PENDING at commit creation. No target firmware or physical-router validation is implied.

## 2026-12-10 — Restore LAN DHCP routes from the ownership manifest

- Parent main SHA: `14fa2f180672202a84c44f5a380e874492f50d3a`. Continued the route-lifecycle review and found the same rollback-class defect on LAN: after a partial old-route cleanup, the BOUND/RENEW failure path replayed all saved NVRAM DHCP route strings. A stale option could therefore reinstall a route that was already absent before the transition.
- LAN BOUND now calls `del_dhcp_routes_by_prefix_snapshot()` to capture actual `lanv_` manifest entries under the shared ownership lock. Both cleanup-failure rollback and NVRAM-publication rollback restore only those exact captured entries via `dhcp_route_ownership_add_ex()`; the snapshot is released on every handled path. The add path still honors the existing `dr_enable_x` gate, and the old string-based helper is not used by LAN rollback.
- Added API declarations and updated the WAN DHCP callback workflow's embedded source contract to require manifest capture/restore and reject the old option-string replay. The exact owner fixture from the preceding commit covers stale-absent and failed-delete entries.
- Exact-SHA WAN DHCP callback workflow #48542574361: PASS. Exact-SHA WAN route operation workflow #48542574451: PASS, including the DHCP route ownership manifest regression, all subsequent WAN route policies and the final route source/ordering check. No target firmware or physical-router validation is implied.

## 2026-12-10 — Exclude already-absent DHCP routes from rollback snapshots

- Parent main SHA: `c0856e98c021f223137c44d65d6215074e6c09dd`. Review found a rollback mismatch in `dhcp_route_ownership_cleanup_snapshot_ex()`: the snapshot copied every manifest row before teardown, including an unshared route whose delete callback then returned `ESRCH`/`ENOENT`. If a later route deletion failed, WAN/IPTV rollback replayed that stale row and installed a route that was absent before the transition.
- The cleanup snapshot now removes only confirmed-absent, unshared entries from its rollback image. Shared entries remain captured without a kernel delete; successfully deleted and deletion-failed entries remain available for exact rollback. The manifest continues removing absent rows and preserving failed-delete rows.
- Added a GNU89 fixture with two ordered entries: the first returns `ENOENT`, the second returns `EIO`; replaying the resulting snapshot must leave only the second owner row. The existing WAN route-status workflow compiles and runs this fixture with sanitizers.
- Exact-SHA WAN route operation workflow #48541967257: PASS. Exact-SHA WAN DHCP callback workflow #48541966864: PASS. The owner GNU89/Werror/ASan/UBSan manifest regression passed in the route job. No target firmware or physical-router validation is implied.

## 2026-12-10 — Cover rollback snapshots with a shared DHCP route owner

- Parent main: `f6a0fdcfd4bffe55aa427fcc68c201622931ae4f`. The snapshot regression already covered empty and exclusively-owned entries. Extended the fixture to cover a route shared by WAN and IPTV owners: snapshot/cleanup must drop only the transitioning owner's manifest reference without deleting the kernel route, and rollback must reattach that exact owner entry while the other owner remains.
- The test then tears down the second owner first and asserts that only the final owner performs a kernel delete. This exercises the new snapshot API against the existing shared-reference behavior, not just a standalone route.
- The immediately preceding checker-alignment commit `f6a0fdc...` passed both exact-SHA workflows: WAN route operation #48540361969 and WAN DHCP callback #48540362160. This test extension has its own exact-SHA Actions pending inspection.

## 2026-12-10 — Align DHCP owner-manifest snapshot CI contracts

- Parent main: `366f93df270a473897e5afc03dc486b38a96f751`. Exact-child WAN route operation run #48539574163 failed in the Python checker because it still extracted cleanup logic from compatibility wrapper `dhcp_route_ownership_cleanup_ex()`; the implementation now lives in `dhcp_route_ownership_cleanup_snapshot_ex()`. The GNU89/Werror/ASan/UBSan owner regression compiled and ran before the checker failed.
- Exact-child WAN DHCP callback run #48539574054 failed in the final embedded source-contract block because it still tried to extract the removed `wan_dhcp_restore_dhcp_route_snapshot()` callback and expected raw option-string replay. The independent `check_wan_dhcp_retry_intent.py` source checker had passed.
- Updated both contracts to inspect the real snapshot cleanup implementation and WAN/IPTV manifest-entry restore path, including paired output validation and callback snapshot initialization/release. This is a checker-only follow-up; production source was unchanged.
- The corrected checks must be verified on this follow-up commit's exact SHA. No PASS is claimed before its Actions complete.

## 2026-12-10 — Restore WAN/IPTV routes from actual DHCP owner state

- Parent main: `a56e8f2d2d68e3e07f1896ae50bb25f39f0fd51d`. Previous rollback replayed saved DHCP route-option strings through the normal installer. A concurrent `dr_enable_x` change could suppress routes that had genuinely been installed and removed, while option strings alone cannot prove which routes were active.
- Added a lock-protected owner-manifest snapshot API that copies only this owner's exact route records before cleanup. WAN/IPTV rollback restores those entries with `dhcp_route_ownership_add_ex()`, preserving shared-owner accounting without NVRAM inference or a feature-toggle bypass.
- Added GNU89 regression coverage for empty owner state, direct/on-link default capture, delete/re-add/final cleanup and invalid output-pointer pairs. WAN callback triggers and the embedded workflow path check now include the owner header/fixture; source assertions cover snapshot initialization and every callback release path.
- Exact child-SHA WAN DHCP and route-owner Actions must be checked after the commit; no CI PASS is pre-claimed.

## 2026-12-10 — Restore mandatory handoff checkpoint contract

- Parent SHA: `0cfc4b1594b638dcd1aaf50033fa0c2499d00428`. The exact-head AI handoff documentation contract #48509103029 failed because the previous live handoff omitted the mandatory end-of-session accuracy checkpoint and did not use the validator's required section headings. Added the explicit mandatory checkpoint, cross-session execution mandate, and exact first-action section; refreshed the previously pending Actions state with observed outcomes.
- The seven sibling exact-head checks on `0cfc4b1` passed. The corrected handoff contract must be verified on this child commit's own exact `main` SHA; no PASS is claimed in advance.

## 2026-12-10 — Correct the IPTV direct-gateway retry contract

- Parent SHA: `0d9d70931ea03231e5de1bb1163a92ba332989c0`. This checker-only follow-up changes `scripts/check_wan_dhcp_retry_intent.py` to require `dhcp_wan_route_transition_old_gateway_is_valid_or_direct(old_gateway)` for the IPTV BOUND route operation, matching the production helper and the IPTV-only context flag.
- The preceding exact WAN DHCP run #48508250240 had passed the GNU89/ASan route-transition C binary but stopped at this stale string assertion. On this commit, exact WAN DHCP callback run #48508488370 passed all 33 steps; HTTPD security #48508488343 passed all 59 steps. Main: `168482c8d2d2cb48b990e4e0821887d81058850e`. No product C source changed in this checker repair.

## 2026-12-10 — Remove IPTV RFC3442 direct default routes on teardown and rollback

- Parent SHA: `2b21b1912383f37f6fc7ecce495cc3aa2e45970a`. RFC3442 classless default routes may use `0.0.0.0` as an on-link next hop. IPTV BOUND installed that default route, but the newly strict persisted-gateway validator rejected it during deconfig and failed-transition rollback, so a stale default route could survive a lease change.
- Added an exact-sentinel direct-aware validator, an explicit `allow_direct_gateway` bit in the route-transition context, and enabled the exception only in the IPTV callback. Normal WAN sets it to zero; IPTV sets it to one. The deconfig path uses the same scoped predicate. Added GNU89 cases for exact `0.0.0.0`, valid unicast and malformed/loopback/multicast/reserved/broadcast rejection, plus source-order contracts.
- The route-transition C fixture compiled and executed successfully with `-std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined`. WAN route #48508250280 and Firewall Startup #48508250252 passed on this SHA. WAN DHCP #48508250240 failed only at its stale IPTV source-check assertion; that was corrected in the child checker commit `168482c`. XY-C1 #48508250287 and NVRAM audit #48508249889 were pending at the last poll. Product SHA: `0d9d70931ea03231e5de1bb1163a92ba332989c0`.

## 2026-12-10 — Align static-route gateway regression contracts

- Parent SHA: `8a1ed24b52a72ee305f8436adf5ced091af8c7a6`. Updated `scripts/check_wan_firewall_status.py` and `firewall-startup-stability.yml` to expect strict usable-unicast validation for fallback and configured static-route next hops, rather than the old syntax-only IPv4 predicate.
- Exact WAN route #48507416588, Firewall Startup #48507416871, WAN DHCP #48507416513, HTTPD #48507416609, workflow-size #48507416680 and AI handoff #48507417796 passed. XY-C1 #48507416638 remained in progress at the last poll. No product source changed in this checker/contract follow-up.

## 2026-12-10 — Reject unusable static-route next hops

- Parent SHA: `16c9de608373164192b1b79b6fa221ade82c05d7`. Added `static_route_gateway_is_valid()`: exact `0.0.0.0` remains the explicit on-link sentinel; every other gateway must pass the canonical usable-unicast validator. Integrated it into `control_static_routes()` and firewall fallback route emission.
- GNU89 regression cases cover the direct sentinel, usable unicast/link-local, NULL/empty, zero-network aliases, loopback, multicast, class E, limited broadcast, malformed octets and abbreviated `127.1`. WAN route #48507024752 and Firewall Startup #48507024615 initially failed because their checker expectations still named the old predicate; the contracts were corrected in the subsequent `2b21b19` commit. Host C test execution was part of those runs; XY-C1 #48507024772 also failed before completing the build.

## 2026-12-10 — Validate saved MAN gateway before route cleanup

- Parent SHA: `071abab623eb38260ec791b7f9c033c8939523a5`. Changed `man_down_internal()` to reject malformed, loopback, multicast and reserved persisted MAN gateways before route deletion; added a source assertion to `check_wan_dhcp_retry_intent.py`.
- This closes the MAN teardown caller alongside the earlier BOUND/deconfig checks. Product commit: `16c9de608373164192b1b79b6fa221ade82c05d7`. Exact push checks had no recorded failure at the last poll; XY-C1 was still building.

## 2026-12-10 — Validate persisted IPTV DHCP gateways before cleanup

- Parent SHA: `6fac5c4073162b6d3e3f066c34171469b292dd93`. Extended strict saved-gateway validation to the IPTV BOUND old-default route and IPTV deconfig path; added source-contract assertions.
- This prevents corrupt persisted gateway text from reaching `route_del()`. A later regression found the exact on-link RFC3442 sentinel also needed a tightly scoped exception; that was addressed in `0d9d709`. Exact push checks had no recorded failure at the last poll.

## 2026-12-10 — Validate previous WAN DHCP gateway before route rollback

- Parent SHA: `c5c8a3cccf1db590d330e1a9a7d9d6c29b3da40a`. Added a route-transition policy helper for strict usable-unicast validation of the previous lease gateway and applied it to normal-WAN host/default route deletion and rollback restoration. The regression rejects NULL, empty, unspecified, loopback, multicast, class-E/reserved, limited broadcast and malformed octets while accepting usable unicast.
- Exact push-triggered checks for this commit completed successfully (26/26 workflows at the time of verification). Product SHA: `6fac5c4073162b6d3e3f066c34171469b292dd93`.

## 2026-12-10 — Supply both DBDC 802.11r profile values

- The MT7915 DBDC Ralink generator emitted `FtSupport=%d;%d` with only one variadic argument in both band branches. The second conversion read an unrelated value, so the generated 5 GHz/secondary profile could contain undefined configuration data.
- Emit the checked `ht_80211r` snapshot into both profile slots and remove the redundant band conditional. The wireless-radio workflow now inspects the production generator's DBDC preprocessor branch and rejects either the one-argument form or a reintroduced band-dependent split.
- Exact wireless-radio-state and XY-C1 firmware validation will be checked on this commit. No physical-router L4 test is claimed.

## 2026-12-10 — Exercise WAN DHCP route-transition rollback policy

- Added direct GNU89 tests for `dhcp_wan_route_transition_apply()` and snapshot-abort handling: complete delete inventory before rollback, attempt both address and route restoration after an error, treat already-absent routes as idempotent success, preserve the primary snapshot error, and reject invalid/no-op requests without network mutations.
- No production behavior change was made because the bounded caller review did not establish a separate source defect. The tests make rollback ordering/error precedence observable before further review of the initial BOUND/static-route caller.
- Exact WAN DHCP callback stability #48501365443, process inventory #48501365464, AP/router mode #48501365518, HTTPD #48501365340, XY-C1 cross-build #48501365523 and NVRAM audit #48501365379 all passed on `9e15855e2b6f2e2f4b05de5434edbc2f7f65fc1d`.

## 2026-12-10 — Preflight both FRP roles before lifecycle signalling

- `frp_signal_all()` previously completed and signalled the FRPC inventory before it even scanned FRPS. If FRPS procfs identity then became UNKNOWN, the stop operation failed closed against KILL escalation but had already partially stopped the paired service.
- Changed signalling to stage both complete role snapshots, revalidate every staged PID generation across both roles, and only then enter the immediate per-PID pre-signal identity check. The Linux 4.4 race window is still narrowed by the final check; no pidfd guarantee is claimed. Name-based signalling remains forbidden.
- Added a two-role regression with valid FRPC metadata and an extant FRPS process whose status file is unreadable. The entire batch now returns UNKNOWN with an empty signal log. The PID-reuse injection moved to the immediate pre-signal recheck, and the source checker enforces the cross-role preflight ordering.
- Exact FRP lifecycle #48501123861, process inventory #48501123718, HTTPD #48501123781 and AI handoff #48501123880 passed on commit `32185b3e518cc9fb1cea4d45948c03774cb87ab4`; XY-C1 #48501123843 remained in progress at the last poll. No physical-router L4 validation is claimed.

## 2026-12-10 — Verify NFS kernel-module unload postconditions without changing best-effort teardown

- `unload_nfsd()` previously discarded every `module_smart_unload()` result. The shared helper cannot distinguish an absent module from an unreadable `refcnt` file, and its positive result covers both an in-use module and a successful removal.
- Added an NFS-specific preflight/postflight: check `is_module_loaded_status()` before interpreting refcount, skip unload when the module is already absent, busy or uninspectable, request removal only at zero references, then verify sysfs presence/refcount afterwards. Logs now distinguish busy, unknown and failed removal. Dependency order and the `void` best-effort API are preserved; cleanup remains non-blocking for safe storage removal, and the caller's `errno` is restored.
- Added a GNU89 policy regression for absent/unknown/busy/attempt and removed/unknown/busy/failed postconditions. The NFS workflow compiles it with `-Wall -Wextra -Werror` plus ASan/UBSan and checks production integration.
- Exact-head NFS workflow #48500012762 passed on commit `5b22a56b99c0382659cd22de320eb4ea41c46c27`; XY-C1 #48500012670 remained in progress at the last poll. Hardware L4 remains NOT VERIFIED.

## 2026-12-10 — Enable BusyBox readlink -f and reconcile lifecycle contracts

- Packaged `aria.sh` uses `readlink -f`, but firmware BusyBox disabled both `CONFIG_READLINK` and `CONFIG_FEATURE_READLINK_FOLLOW`. `62be24d03d901c578ef2c8080fa9128ab81a8a35` enables both and adds a target-BusyBox/ash smoke check; the Aria2 checker asserts the dependency.
- Removed stale “readlink must be disabled” assumptions from dependent contracts/tests while preserving the requirement that unrelated identity probes (including ZeroTier, AdGuardHome and SmartDNS) do not invoke it. Storage's ash test uses test-only `storage_test_realpath()` rather than host `readlink -f`.
- Process-inventory checker fixes cover Transmission's optional-binary preflight and the ash-safe fixture resolver. On exact current SHA `5b22a56b99c0382659cd22de320eb4ea41c46c27`, NFS #48500012762 and AI handoff #48500012800 passed; process inventory #48500012663 remained active at last poll.
- USB hotplug/Optware #48498897188 passed on `b6ceffbb421bb6eb3f8cc9e4367fde43a7e581c8`; ZeroTier #48498784244, process inventory #48498784185, WAN route #48498784203 and XY-C1 #48498784271 passed on `b84b3e8014a429774ec7ba510abd8fa07d4e0fcf`.
- No physical-router validation; hardware L4 remains NOT VERIFIED.

## 2026-12-10 — Retry Optware host-link recovery after /opt is already detached

- opt-umount.sh previously returned success immediately when /opt was not mounted. If a prior teardown had unmounted /opt but failed while restoring /home/admin or /etc/localtime, the storage caller correctly refused detach once, but its retry skipped the outstanding host-link recovery and could detach the backing device with dangling links.
- Added a locked no-mount recovery path. It repairs /home/admin only when the symlink target is exactly /opt/home/admin, selects an unoccupied same-directory staging name before atomic rename, and retries the persistent localtime backup/absence marker. Unrelated host home links and pre-existing stage paths remain untouched; failed recovery continues to block storage detach.
- Extended the teardown regression for failed home-link rename followed by retry, failed localtime restore after successful unmount, and preservation of a custom home symlink. Enabled BusyBox readlink because the target-side recovery must compare the exact managed symlink target; the hotplug workflow now verifies the applet under the firmware BusyBox build and ash.
- Validation and exact-head Actions are recorded in the follow-up session handoff after this commit.

## 2026-12-10 — Reject corrupt NFS enable selectors and close the Aria2 checker loop

- `storage_nfs_enabled_status()` now preserves legacy missing/empty defaults and exact `"0"` / `"1"` values, but returns `EINVAL` for other present non-empty selectors without mutating the output. This prevents malformed NVRAM from being misread as an instruction to disable NFS and stopping the current daemon. GNU89 regression cases cover `"2"`, `"true"`, `" 1"` and `"01"`.
- `947fb98032f3a9dbd96c42ba8dbccbcdfefd7fad` introduced the policy/tests but encoded the empty C character literal with an extra backslash. Exact-head NFS run `#48487862764` failed at compile with `-Werror=multichar` / `-Werror=type-limits`; corrected by `6a10a35f5d094123ba56eeccf4a06998174c70c5` to `'\\0'`. Exact NFS run `#48487907207` then passed.
- Aria2 checker corrections culminated in main `ca2627ce6673e1a537488ac52a5590004d4cad02`: the exact-head HTTPD `#48486995163`, XY-C1 `#48486995212` and USB hotplug `#48486995413` all passed. The AI docs contract `#48486646544` passed on `40f2846009783eab56606ecaf5029d35267044f6` after roadmap compaction.
- On exact current source/test SHA `6a10a35f5d094123ba56eeccf4a06998174c70c5`, NFS `#48487907207`, AP/router mode `#48487907407`, HTTPD `#48487907269` and process inventory `#48487907365` passed. NVRAM audit `#48487907469`, XY-C1 `#48487907549` and USB hotplug `#48487907338` remained in progress/pending at the last poll.
- No physical router validation; L4 NOT VERIFIED.

## 2026-12-10 — Route Aria2 C lifecycle through the strict shell process identity

- `services_stor.c` previously used generic `storage_daemon_presence("aria2c")` and name-wide `kill_services()`, bypassing the stricter ownership gate in `aria.sh`. This could count or terminate an unrelated same-name process.
- Commit `8310f8d797b9e37bab647e35269fa6c033a1d34f` adds an `aria.sh status` tri-state adapter and routes C presence/stop operations through the shell's executable, PID-generation, launch-argument and pinned config-directory checks. It also permits a complete empty procfs scan to prove ABSENT before the config directory is published, while keeping live unprovable candidates UNKNOWN.
- The optional-binary support check now precedes the status command, avoiding attempts to execute a missing optional-package binary. Commit `16379181ef500f99a082c816cd0ede71bfdaa1be` also removes a duplicate `static int` declaration in the C integration.
- Shell lifecycle tests cover absent/running/foreign-config/UNKNOWN status, missing config, unreadable fd/cmdline, procfs failure, executable identity, PID reuse/revalidation and stop/reload. Aria lifecycle #48484157735 PASS on `387b561e418a77e1e076a5fd6e1a6729bce51742`; Aria MIPS/uClibc package build #48483369809 PASS on `8310f8d797b9e37bab647e35269fa6c033a1d34f`; storage stop errno #48483607961 PASS; broad process inventory #48484608241 PASS on `4bfa149fd79f24eb17b3412e74c92fb7c309fba1`.
- USB storage hotplug workflow #48483979734 exposed stale source checks that expected Aria's old name-wide stop. Updated both duplicated checker blocks and CI path in `b9f57bb6c597f03280ec571703bdea39f9b97c10`; exact rerun #48484964259 was IN_PROGRESS at the last poll. Workflow-size #48484964290, workflow syntax #48484964321, AI handoff #48484964430 and HTTPD #48484964301 passed on the same SHA.
- XY-C1 #48483979899 for production-source SHA `16379181...` was still at Build XY-C1; TRX/artifact pending. No L3 claim. Physical router L4 NOT VERIFIED.
- Reviewed wireless WL/RT restart and DBDC rollback, guest isolation restoration and APCLI-WAN reconciliation; found no additional confirmed defect and made no speculative source change. Next inspect the `rc.c` restart callers and error propagation.

## 2026-12-10 — Fail closed when the 802.1X main AP disappears during VIF discovery

- `start_8021x_wl()` and `start_8021x_rt()` now preserve the first checked main-AP readiness sample, re-probe the exact daemon-bound AP after the generic VIF scan, and abort with `ENETDOWN` if an initially-UP main AP drops while a guest/other VIF remains active. This prevents a stale main-AP sample from starting an authenticator against an unavailable interface.
- Added `wireless_radio_main_ap_recheck_status()` and GNU89 policy cases for stable-UP, UP→DOWN, initially-down and DOWN→UP. The source contract checks both bands and the fail-closed gate before daemon launch.
- Exact latest main `3a7a7a44f6b7d01a5d7f32964048f3a3c9142196`: Wireless radio state `#48481367282`, AI handoff `#48481367292`, HTTPD `#48481367300` and workflow size guard `#48481367373` PASS. Exact product-input XY-C1 `#48481104260` on `2d92f8614d6fd93bd3e6e440f8c693c664eeb2eb` remains IN_PROGRESS at the build stage; TRX/artifact are pending. Hardware L4 NOT VERIFIED.

## 2026-12-10 follow-up — Preserve active WISP semantics separately

A follow-up review caught an API-contract regression in the first radio-independent WISP identity change: `get_apcli_wisp_ifname_status()` is also used by manual reassociation and USB-modem selection, which need an ACTIVE APCLI and must continue to treat `radio_x=0` as inactive. The WAN restart/migration paths instead need CONFIGURED identity even after radio-off. The correction on current main `c0e3f5f622dfdd10068755de51f626f5867637b7` separates these contracts: `wireless_apcli_wisp_band_status()` plus `wireless_apcli_wisp_snapshot_status()` remain radio-independent for WAN teardown; new `wireless_apcli_wisp_active_band_status()` and `wireless_apcli_wisp_active_snapshot_status()` keep the old staged radio gate; public `get_apcli_wisp_ifname_status()` uses the active snapshot; `get_apcli_wan_snapshot_status()` continues to use configured identity. The pure-policy regression `test_apcli_wisp_active_resolve_preserves_radio_gate()` covers radio-off short-circuiting and staged read errors. Source guards were updated in the wireless identity, modem WAN and guest-LAN checkers.

Exact-head Actions for `c0e3f5f622dfdd10068755de51f626f5867637b7`: WAN route operation status regression #48478574224: completed/success; XY-C1 Firmware Validation #48478574146: in_progress; Process inventory and lifecycle fail-closed regression #48478574227: in_progress; HTTPD Authentication and Security Regression #48478574221: completed/success; Firewall Startup Stability Regression #48478574209: completed/success; WAN DHCP callback state stability regression #48478574213: completed/success; USB modem WDM/NDIS physical identity stability #48478574884: completed/success; Wireless radio state regression #48478574165: completed/success.

## 2026-12-10 — Preserve AP-client WISP identity and snapshot MAN/WISP state atomically

- Manual radio changes persist `wl_radio_x`/`rt_radio_x` before the restart callback. The former WISP identity helper incorrectly treated that target as a prerequisite for WISP identity. Turning off the currently selected WISP APCLI could therefore make reconciliation believe no WISP was selected and choose a full WAN restart instead of stopping WAN. Commit `44828d5a79f485a031d7a253e8a3b4a891e5bd6c` now resolves identity from STA mode, WISP selector and configured SSID independently of radio power.
- Commit `73c0da5ac4580cb67c2d0db2d31ae0aa4a567e27` adds the STOP-action regression for radio-off selected WISP, peer-band DBDC restart and APCLI startup failure. The focused marker workflow later passed on `de553a22b9a3748faf2fc7c418d913b0773b49b1` (#48477035596).
- A second consistency issue existed in WAN restart reconciliation: `wan0_ifname` and WISP identity were obtained through independent reads and could span different NVRAM generations. Commit `cd963fa6b981b933524fc37d8915b31fd9b0a4cd` introduced one checked transaction for that pair.
- Review found the analogous split read in `config_apcli_wisp()`. Commit `61bef523790847574258c69fb8cd3ee4cb58092d` promotes the helper to public `get_apcli_wan_snapshot_status()`, declares it in `rc.h`, and reuses it for migration. The optional MAN read preserves the no-WISP short-circuit; on a WISP migration the old MAN interface is captured in the same generation before cleanup/publication. Failed transaction close invalidates both outputs.
- Regression coverage/source contracts were updated in `scripts/check_wireless_wisp_identity.py`, `scripts/check_modem_wan_start_status.py`, `scripts/check_guest_lan_isolation_status.py` and `scripts/check_wan_dns_read_status.py`. Checker-only follow-ups: `ec28a6731dd7ed20b7267c8b9854351f4b660e60`, `77dbd05752d9afa27761caae0c176ba73b585f5a`, `2b40c6e6667c62ffeaf2e1acb9086f41510fb031`, `9c9647ff154e682eb7a2860684caa072cc117b15`, `de553a22b9a3748faf2fc7c418d913b0773b49b1`, `8d6fb009202f717cf817f57c3f89faa2fc0e23d8` and `1fe0c6bba4a1496758ba72e1a138920bb3d1972c`. The first failures on the source SHA were diagnosed as stale source-checker expectations/escaping; later exact-head checks passed.
- Exact-head PASS: WAN route #48477251412 and HTTPD security #48477251416 on `1fe0c6...`; Wireless marker #48477035596 on `de553a...`; Wireless radio #48476980560, USB modem #48476980169, USB storage #48476980192 and process inventory #48476980498 on `61bef...`.
- Pending at final poll: XY-C1 Firmware Validation #48476980228 and NVRAM transaction boundary audit #48476980501 on `61bef...`. No target image/TRX/artifact or physical-router verification is claimed until those exact workflows finish.

---

## 2026-12-10 — Return PHY register reads through the same switch ioctl path
- Exact Switch CLI run #48472766522 found a stale source-checker assertion still matching the earlier single-command guard after the code was expanded to include both read commands. The preceding rate-bound, unsupported-command and existing QDMA policy checks passed; this is a regression-checker defect, corrected in the follow-up commit.

- The adjacent `SW_IOCTL_GET_PHY_REG` getter exposed the same lost-output contract: `rtk_hal_get_phy_reg()` read into a local value and printed it, but did not fill `reg_val`; the RAETH dispatcher also did not copy its request struct back.
- Successful PHY register reads now publish `data->reg_val`, and the existing lock-safe userspace copyback handles both `SW_IOCTL_READ_REG` and `SW_IOCTL_GET_PHY_REG`. Failed SDK reads return before modifying the output field.
- Extended the focused source checker to verify both dispatcher-to-HAL paths and both success-only output assignments; added the HAL source to the workflow path filters. Exact f120 Switch CLI #48472766522 failed only at the stale checker assertion; the repaired checker passed on follow-up SHA `06fb2ea0bfdc85becb38c8e1384e92aac594badd` (#48472897321), and AI handoff #48472897332 passed. Exact production-source XY-C1 #48472766412 remained at Build XY-C1/in_progress at last poll; TRX/artifact pending.

---

## 2026-12-10 — Copy RTL8367C raw register reads back to userspace

- `rtk_hal_read_reg()` correctly populated `ra_switch_ioctl_data.reg_val` after a successful SMI read, but `ei_ioctl()` only copied the request from `ifr->ifr_data` and never copied the updated struct back. Thus `SW_IOCTL_READ_REG` completed successfully without returning the requested value to its caller.
- `RAETH_SW_IOCTL` now copies the updated request struct back only for a successful `SW_IOCTL_READ_REG`. It releases `page_lock` around `copy_to_user()` (which may sleep), reacquires the lock for the common epilogue, and reports `-EFAULT` on a failed userspace writeback. Failed SMI reads still return before publishing a value.
- Added `scripts/check_raeth_sw_ioctl_readback.py` and wired it into the switch ioctl regression workflow for both push and pull-request path filters. Exact Switch CLI #48472595963 passed on this SHA; production-source XY-C1 #48472595989 was still at Build XY-C1/in_progress at last poll (TRX/artifact pending). No L3 claim for this RAETH change until the combined later source SHA is built.

---

## 2026-12-10 — Gate 802.1X on the exact main AP VIF

- `find_wlan_if_up()` returns the first administratively-up VIF in priority order: main AP, guest AP, AP-client and WDS. The 802.1X launch path used that generic result as proof of readiness even though `rt2860apd` and `rtinicapd` are explicitly bound to `IFNAME_5G_MAIN` and `IFNAME_2G_MAIN`. A live guest/APCLI/WDS with the main AP down could therefore launch an authenticator against a down/nonexistent main interface.
- Both startup paths now probe the exact main AP flags and only read the auth selector / launch the daemon when that VIF is up. `ENODEV` means the optional main VIF is absent; other probe errors fail closed and remain visible. Generic first-up VIF selection remains for per-radio RSSI settings.
- Added GNU89 policy coverage for main-up, main-down, absent, permission-error, unknown-error and invalid-output cases.
- First exact-head run #48471092713 compiled and ran the policy tests, then its production-source checker failed because the expected regression marker omitted the `wireless_` prefix. Follow-up Wireless radio state #48471288649, AI handoff #48471288608 and workflow-size guard #48471288536 passed. Exact production-source XY-C1 #48471092612 passed Build, TRX verification and artifact upload for SHA `0b5e8b789c5d0d068e6341d4f5fd47ab2a6fe969`; this L3 claim applies only to the wireless change. No physical-router L4 claim.

---

## 2026-12-10 — Correct remaining normalized LED source-check tokens

- Exact WAN DHCP callback run #48467581467 passed the USB modem, WAN interface-name and compiled DHCP/LAN policy regressions, then failed at the source assertion for `goto failed;`. Since the checker strips all whitespace, the actual token is `gotofailed;`. The immediately following `return status;` assertion would have the same mismatch, so both tokens are normalized in this retry.
- HTTPD #48467581420 passed. XY-C1 #48467581393 was still performing host preflight; no firmware/TRX/artifact result claimed.
- Checker and handoff-only repair; exact-head WAN callback and AI documentation checks pending.

## 2026-12-10 — Restore mandatory Active task handoff section

- Exact AI handoff workflow #48467241171 rejected commit `6f25f9139f3b503080e784f56e3fa198b0547781` because the required literal `## Active task` heading was missing after the state section was rewritten. The section is now restored with a concrete next task.
- Concurrent follow-up `38971d685bc15b06df660a4ad1335e42f918582a` fixed the LAN LED checker formatting by removing all whitespace before token matching; its WAN DHCP callback, XY-C1 host preflight and HTTPD checks are pending as of this handoff edit.
- No production source changed in this documentation checkpoint. Firmware image and physical-device verification remain unclaimed.

## 2026-12-10 — Align WAN DHCP source contract with transactional Ethernet LED snapshot

- Exact parent #48466822884 passed its USB modem policy, interface-name bounds regression, DHCP lease policy, LAN DHCP callback policy and WAN NVRAM status policy under GNU89/Werror ASan/UBSan. It then failed the Python source contract because `check_lan_dhcp_deconfig.py` still required direct `lan_nvram_get_int_status()` calls in `update_ether_leds()`.
- The parent source now reads LED0/LED1/enable in one NVRAM transaction through `lan_ether_led_nvram_snapshot()`, then applies hardware LEDs only after snapshot success. Replaced obsolete direct-reader assertions with transaction ordering, checked field reads, transaction end and fail-before-hardware-mutation checks.
- Checker-only follow-up; exact-head WAN DHCP workflow pending. No production behavior changed in this slice.

## 2026-12-10 — Preserve RTL8367C register and rate ioctl failures

- `sw_ioctl()` previously discarded the return status for ingress/egress bandwidth changes and raw switch-register read/write. The raw SMI handlers were `void`, so failures only appeared in kernel logs while userspace observed success.
- The HAL now returns the exact SDK status, rejects null request data, and only publishes the read register value after a successful SMI read. The two rate handlers also fail closed on null input; all four ioctl dispatch cases propagate the return value.
- Extended the RTL8367C production-source checker to lock down handler, prototype and dispatcher status propagation. The existing focused workflow runs the checker with the GNU89/Werror ASan/UBSan policy regressions; exact-head Actions pending. No firmware/TRX or hardware validation claimed.

## 2026-12-09 — Re-quiesce WAN PHY after partial VLAN/restore failures

- Commit `57487c9e789a4d976882696c940dbb64336dd4ce` closes the failed-VLAN-apply gap in `full_restart_wan()`: `switch_config_vlan(0)` can fail during its first WAN PHY power-off, after some ports were already touched. The full restart now retries WAN power-off through `rc_bridge_vlan_topology_requiesce_wan()` before returning the original VLAN error. A failed retry is logged without masking the primary status.
- Commit `5179dbbc6e7b1f384353fc6e536df04670849150` closes the matching restore gap. The MTK ESW multi-port WAN PHY power-on loop continues across ports and returns the first error, so a reported restore failure may leave some PHYs enabled. `full_restart_wan()` now best-effort re-quiesces WAN after a failed restore and does not call `start_wan()`.
- The shared policy helper is tested in GNU89 by `test_runtime_vlan_failure_retries_wan_quiesce()`: successful topology is a no-op; failed apply triggers power-off; retry error is surfaced; null callback is rejected. WAN route and process-lifecycle source contracts check both failed-apply and partial-restore integration ordering. Exact 5179 WAN route #48456938417 PASS; process lifecycle #48456938420 PASS; AI handoff #48456938838 PASS; workflow-size #48456938945 PASS; NVRAM audit #48456938670 PASS; HTTPD #48456938598 PASS; firewall #48456938660 PASS; wireless #48456938658 PASS; WAN teardown #48456938685 PASS. XY-C1 #48456938668 remained in progress at the last poll.
- Current `main` then advanced to `00f9e7ec4663a9e369e2fc3b693905eb4e242f2f` with a separate BusyBox start-stop-daemon fix that sequences PID match evaluation before reading `errno`, avoiding dependence on unspecified C argument evaluation order. On exact 00f9: AI handoff #48457389256 PASS; process inventory #48457389262 PASS; NVRAM audit #48457389258 PASS; workflow-size #48457389390 PASS. XY-C1 #48457389260 was still building at the last poll; no TRX/artifact or L3 claim is made.
- Reviewed monitor recovery after `stop_wan()`: it pauses `detect_internet`; `start_wan()` resumes only after its preflight configuration/bridge/security gates pass. Failures in `full_restart_wan()` before `start_wan()` intentionally leave it paused. Unconditional resume would allow a monitor-triggered retry without reapplying failed VLAN/bridge topology or partial WAN NVRAM; preserve fail-closed state.
- Physical-router L4 remains NOT VERIFIED. No L3 result is claimed until an exact source-head XY-C1 build, TRX verification and artifact upload all pass.

---

## 2026-12-09 — Defer WAN PHY restore until PVID reconciliation

- Commit b6beac0c4ae929f5475abc3313b55fee4e6d0259 fixes a full-restart topology bug: switch_config_vlan(0) powers down the external WAN PHY before VLAN/bridge programming, but full_restart_wan() previously omitted the restore performed by restart_switch_config_vlan(). It now restores WAN forwarding after the entire switch and optional GMAC2 software-bridge setup succeeds, and aborts before start_wan() if the restore fails.
- Follow-up 6c31ba556aeceb6fb3a5cecb3366b5430958663b keeps the PHY quiesced through the post-VLAN WAN-PVID sample. If PVID changed or became unreadable, restart_switch_config_vlan() delegates recovery to full_restart_wan(), which owns the final PHY restore only after full WAN configuration succeeds. If PVID is unchanged, the local path restores after validation. This prevents enabling the external WAN port before confirming the forwarding/PVID state.
- The existing bridge_init_policy.c test test_runtime_vlan_restore_reenables_wan_only_after_success exercises the restore helper's success, upstream-error, invalid callback and callback-failure cases. Exact WAN route workflow checks full_restart_wan() restore ordering and restart_switch_config_vlan() PVID/restore ownership.
- Exact b6be Actions PASS: WAN route operation #48454421924, WAN interface teardown #48454422014, WAN IPv4 connectivity #48454421830, WAN gateway ARP probe #48454421782, wireless radio state #48454421868, AP/router #48454422067, HTTPD security #48454422106, firewall #48454422011, detect_internet/detect_link lifecycle #48454421792/#48454421848, process lifecycle inventory #48454421942/#48454422148. XY-C1 #48454421842 and NVRAM audit #48454421747 were still running at last b6be poll.
- Exact 6c31 Actions PASS: workflow-size guard #48454858362, wireless radio state #48454858325, firewall startup #48454858214. WAN route #48454858313, XY-C1 #48454858352 and NVRAM audit #48454858373 were in progress at last poll. Switch CLI PVID regression #48454858232 had passed its "Verify WAN PVID failures abort or reconcile WAN safely" step, but run-level completion was not yet confirmed.
- Both AI handoff runs #48454422700 (b6be) and #48454858273 (6c31) failed only because SESSION_HANDOFF used "## Completed active task..." rather than the validator's exact "## Active task" section. This checkpoint corrects that required heading; verify the doc workflow on this new SHA.
- DBDC APCLI-WISP startup-failure fixes remain complete: fb18531121ebc514e3f41a56e81078bbe334136d and d0216cd2af66f5f0e2da017613b7b8d2ba04a5d2, with source-checker follow-up 658be664500909e696107be705975870aa0ff6d8; exact Wireless radio state #48453730124 PASS.
- Next: determine the intended monitor-recovery behavior after full_restart_wan() has stopped WAN successfully but exits before start_wan(). The monitor is paused by stop_wan() and resumed by start_wan(); do not add a speculative resume against partial protocol state or incomplete switch topology.

---

## 2026-12-09 — Fix APCLI-WISP WAN state across DBDC startup rollbacks

- Source commit fb18531121ebc514e3f41a56e81078bbe334136d fixes the DBDC peer-band startup-failure path: both radios are rolled back/down, so APCLI WAN reconciliation must mark both primary and peer startup unavailable. The prior flags incorrectly allowed a primary-band APCLI-WISP WAN to reconnect after its interface had also been stopped. Added mirrored policy cases for 5GHz/2.4GHz primary orientation and WISP selection on either band.
- Source commit d0216cd2af66f5f0e2da017613b7b8d2ba04a5d2 fixes the DBDC primary-band startup-failure path after the peer was pre-stopped. The peer remains unavailable even though the local startup failure is primary-band; reconciliation now passes the captured peer radio target and need_reload_conf, with both startup flags false. Non-DBDC builds retain the no-peer path.
- Checker-only commit 658be664500909e696107be705975870aa0ff6d8 updates the wireless source-contract count from four to six textual APCLI reconciliation call sites per band function. The new compile-time #if/#else branches intentionally contain both alternatives. The exact d021 run #48453560871 failed at this stale Python count assertion only; preceding C policy/regression binaries all passed. Exact follow-up Wireless radio state #48453730124 PASS on 658be66.
- Exact 658be66 checks: Wireless radio state #48453730124 PASS; AI handoff documentation #48453730127 PASS; workflow-size guard #48453730035 PASS; HTTPD security #48453730089 PASS. The exact 658be66 XY-C1 run #48453730121 completed host validations but skipped Build/TRX/artifact because this follow-up changed only the checker workflow. Exact production-source XY-C1 run #48453560174 on d021 (which includes both source fixes) was still at Build XY-C1 in progress at the last poll; no firmware L3/artifact result is claimed. Earlier fb185 source build #48453462128 was also in progress.
- The DBDC startup-failure slice is complete at source and focused host CI level. Physical-router L4 is not verified.
- Next: continue the bounded review of full_restart_wan() failure handling in trunk/user/rc/src/net_wan.c, especially after stop_wan(): distinguish recoverable pre-reset failures from partial reset_wan_vars_status() NVRAM staging and later switch/VLAN failures. No new WAN source defect has been confirmed in this review yet; do not add speculative rollback.

---

## 2026-12-10 — Prevent stale deferred WAN reconnect after switching to AP mode

- Source commit `556c7d6a911cb9dfb02fe06d281ab4a98aad9dbd` fixes a stale queued `deferred_wan_connect` event: the event now re-reads the AP/router mode at consumption time, cancels its deadline in AP mode, preserves the deadline on mode-read failure, and starts WAN only in verified router mode.
- Added `wan_deferred_reconnect_mode_action()` and regression coverage for unreadable/malformed mode, AP cancellation, router allow and invalid arguments.
- Checker follow-ups: `de2dfb9b33adbcc2c9a95cd0b47643270429d405` aligns the compacted-source diagnostic assertion and teardown workflow's post-modem clear lookup; `e3e399a0b0d6be41dfc3e71015436d2eca3611c5` fixes the matching lookup in the WAN deferred reconnect checker.
- Exact PASS: WAN route operation status #48446305580 (`e3e399a`); WAN interface teardown #48446106857 (`de2dfb9`); AP/router checked consumers #48445587131; WAN DHCP callback #48445587013; wireless radio state #48445587052; HTTPD security #48446305734 (`e3e399a`); AI handoff #48446106866; workflow file-size guard #48446106867.
- The first exact-head route checks failed on checker assumptions, not the new C regression: #48445587208 searched a whitespace-containing phrase in compacted source; #48446106881 selected the AP-mode cancellation's earlier clear call. Both assumptions were corrected and the exact-head route run now passes.
- XY-C1 #48445587258 for the product source SHA `556c7d6` passed the host validation steps and was at `Build XY-C1` in progress at last inspection. Firmware build/TRX/artifact completion and physical-router L4 are not yet claimed.
- Next: inspect DBDC startup-failure rollback and APCLI-WISP WAN state in `net_wifi.c`; do not repeat the completed stop-failure rollback work.

---

## 2026-12-10 — Recover Wi-Fi guest isolation and AP-client WAN after stop-failure rollback

- `d1e670825ffa27c5404bd0a8517d3b5027804a04`: restored AP/WDS/AP-client interfaces now reapply guest-LAN isolation; failed verification triggers fail-closed guest rollback. First recovery error is retained.
- `4e1fe9ddf3f45baf4210b03ba2cd6164b3ebd636`: all Wi-Fi stop/802.1X-stop failure branches now reconcile AP-client WAN state after restoring VIFs. This covers a selected APCLI WISP that was shut down before the restart aborted, including DBDC peer-band state.
- `bec6d245374f2a2bcdcc40549d576f43dfb3b7fa` corrected a workflow checker that failed to locate the multiline helper signature; the original failure was test-harness lookup, not C compilation. `c1ddc1116c0a2b8a5dc8f1499d24f78791f91d39` expands first-error aggregation coverage; `1690d710e8e68c6bf15fc78a717b65d08adbdd33` adds mirrored 2.4GHz reconnect policy cases.
- Exact PASS: Wireless radio state #48440584388; corrected wireless restart marker #48441126819; process lifecycle inventory #48441126752; AP/router checked-consumer #48441126937; HTTPD security regression #48441126877. XY-C1 #48441283566 completed SUCCESS for `1690d710`, but firmware Build/TRX/artifact steps were SKIPPED (host-only validation; no L3 or physical-router L4 claim).
- Next: review `full_restart_wan()` failure handling after WAN stop and route-flush/MAC-table failures, distinguishing recoverable old-config failures from partial NVRAM staging.

## 2026-12-10 — Align wireless restart checker and restore roadmap size headroom

- `fa8527f92388b7836c3ec40e33a89a963e2bf663` aligned the wireless restart checker with stop-status assignments; its restart-marker Action passed. The radio-state checker still expected the old DBDC failure-log wording, and the AI handoff workflow found `REFACTOR_ROADMAP.md` 180 UTF-8 bytes over its 131,072-byte ceiling.
- This checkpoint updates the radio-state assertion to the actual checked error log and compresses the leading LPRng evidence block without removing its source SHA, Actions references, or artifact digest. Exact-head reruns are required; no PASS is claimed until they complete.

## 2026-12-10 — LPRng queue-owner generations: exact firmware validation complete

- Main product-source SHA `20926c9aafc79437132d727b2085e8251aee8f11` completes generation-aware LPRng ownership: job and destination scheduling use PID/start_time checks; queue restart preserves live/UNKNOWN workers; done-job retention shares the common probe; completion clears PID and generation together; malformed identity/legacy PID metadata fail closed; only ESRCH proves disappearance.
- The legacy `SERVER` parser is decimal-only with full-string and pid_t range checks and errno preservation. Leading-zero decimal values are accepted; hex/octal aliases, signs, whitespace and malformed fields are rejected.
- Exact Actions: LPRng lock/errno #48434791057 PASS; corrected SIGCHLD #48434967629 PASS (initial #48434791034 exposed only a checker TypeError after C tests passed; checker-only fix is `06becb8`); process inventory #48434791175 PASS; HTTPD #48434791099 and checker follow-up #48434967535 PASS; NVRAM #48434791025 PASS.
- Exact-source XY-C1 #48434791046 on product SHA `20926c9`: Build PASS, TRX verification PASS, artifact upload PASS. Artifact id `16350215915`, size 12,989,019 bytes, SHA-256 `6eb53a90cf630ade155b488bf616fa689e9d1b71ab20bddf3625ed57215e37a6`. L3 VERIFIED for this production-source SHA; physical-router/printer L4 NOT VERIFIED.
- Follow-on task moves to P1 network/wireless/router-state consistency at `trunk/user/rc/src/net_wifi.c`; inspect complete restart/reload status and rollback call paths before changing source. The DHCPv6 `net_wan6.c` path was reviewed and no new actionable defect was confirmed.
- Result: exact-source CI closure and handoff transition; no new production-source change in this entry.


---

## 2026-12-10 — Align RADIUS retry checker with identifier-prune timeout regression

- Base main SHA: `80bf5597645615ad44aa8a791c59656de262f9f5`. Exact 802.1x run #48427796982 executed all GNU89/Werror/ASan/UBSan compile and runtime steps successfully. The remaining source-checker failure was a stale test-name assertion: it expected `test_empty_queue_cancels_old_timeout()`, while the current policy fixture exposes `test_identifier_reuse_prune_cancels_old_timeout()`, covering the prune-to-empty cancellation path.
- Updated the marker to the actual test function; the semantic requirement is retained (the test removes the last pending request, cancels the old timer, and registers no replacement).
- AI handoff docs #48427796868 failed because the archive validator enumerates only pipe-delimited inventory rows; the new part-074 metadata prose was not enough. Added the exact index row for part-074 with 100 records, 92891 bytes and blob `c456016c3088cc457e2b49bfaf371116020d50b0`.
- No production C code or firmware input changed. Exact new-SHA 802.1x and AI docs workflows must pass before this slice is considered green; product-source XY-C1 #48425325567 for `b92a526...` already passed build/TRX/artifact upload. No physical L4 claim.
- Result: THIS COMMIT.

---

## 2026-12-10 — Correct RADIUS identifier-prune checker token and rotate the rolling log

- Base main SHA: `7506a094af812f44b3446bf3eecd9c562a68e4e9`. The focused 802.1x push run #48425770177 failed only in the final Python source contract: line 554 used uppercase `Radius_client_pending_count_after_remove(`, while production correctly calls lowercase `radius_client_pending_count_after_remove(`. All GNU89/`-Werror`/ASan/UBSan C fixture compile and runtime steps passed before that checker exception.
- Corrected the assertion's symbol spelling without weakening its ordering requirement: the identifier-prune path must decrement the pending queue count before rebuilding the retry timer. No production C code changed in this checker follow-up.
- Exact parent RADIUS source SHA `b92a526064cb8e8b5347087c9fa424004c3e8b75`: XY-C1 Firmware Validation #48425325567 completed PASS, including Build XY-C1, TRX output verification and artifact upload. NVRAM audit #48425325617 also PASS. On `7506a094af812f44b3446bf3eecd9c562a68e4e9`, AI handoff docs #48425770496 and HTTPD #48425770183 PASS; focused 802.1x #48425770177 failed at the checker assertion described above.
- Exact new-SHA 802.1x and AI handoff-docs push checks must be verified after this commit. This is checker/docs-only; it does not supersede the L3 result for the unchanged RADIUS product-source SHA. Physical-router L4 remains NOT VERIFIED.
- The 119-record root log reached its rotation boundary with this entry. Preserved the oldest 100 complete records in `docs/dev-log/2026/12/part-074.md` (`c456016c3088cc457e2b49bfaf371116020d50b0`, 92891 UTF-8 bytes), chronological oldest-to-newest; the newest 20 remain in `dev_log.md`.
- Result: THIS COMMIT.

---

## 2026-12-09 — Reconcile RADIUS retry queue, clocks and fail-closed source checks

- `Radius_client_get_id()` rebuilds/cancels the shared timer when identifier reuse prunes pending requests. `Radius_client_list_add()` re-arms the global timer after insertion into a nonempty queue and after capacity eviction, selecting the earliest `next_try`.
- Retry scheduler, timeout callback, new-request construction and server-switch reconciliation now detect POSIX `time()` failure (`(time_t)-1`) instead of computing deadlines from invalid/uninitialized values. Existing queued requests are flushed when their deadlines cannot be serviced; a new request is dropped before enqueue/send.
- Exact 802.1x #48425325766 on parent `b92a526064cb8e8b5347087c9fa424004c3e8b75`: every GNU89/`-Werror`/ASan/UBSan fixture compile/runtime step passed; source checker failed at its old list-add assertion because the newly added pre-enqueue clock-failure cleanup calls `Radius_client_msg_free(entry)` before timer registration. The checker must distinguish this new failure branch from later timer-registration cleanup and must inspect the actual timeout callback definition rather than its forward declaration.
- This checker-only correction asserts both cleanup branches independently and anchors the timeout callback to its full definition. Exact new-SHA 802.1x and XY-C1 results are required before the RADIUS clock-safety slice is fully validated.
- On parent `b92a526...`, AI handoff #48425325467 and HTTPD #48425325502 passed; XY-C1 #48425325567 and NVRAM #48425325617 were still running at last poll. Parent `aeb24276...` NVRAM #48424224374 passed; XY-C1 #48424224409 was still in progress at last poll.
- No physical-router L4 result is claimed.

---

## 2026-12-09 — Preserve the one-second retry grace after RADIUS failover

- Post-pass review found a pacing regression in the per-BSS queue reconciliation: the old server-switch code reset the affected request's `next_try` to `first_try + 1s` but then registered a fresh timer for one full second. With deadline-based rescheduling, an old `first_try` could make that deadline expired and trigger an immediate retransmission.
- Reset the affected BSS deadline from one captured switch-time snapshot (`now + RADIUS_CLIENT_FIRST_WAIT`). Other BSS deadlines remain untouched; the shared timer still selects the earliest deadline across all BSS queues.
- Added a GNU89/Werror/ASan/UBSan policy regression for switch-relative deadlines and source-checker assertions that reject the stale first-try calculation.
- Parent exact 802.1x workflow #48422810322 on `9534521cbc2a143446ac8c89099de373bb06d077` PASS (all C fixtures and source checker). Parent XY-C1 #48422810124 and NVRAM #48422810156 were IN_PROGRESS at last inspection; exact new-SHA workflows must be checked. No physical-router L4 validation is claimed.

---

## 2026-12-09 — Correct RADIUS server-switch test label and single-server init call

- Exact 802.1x run #48422551360 on `98f52bb7abdd229016873c6e6b8789bdc9315e53` passed every GNU89/`-Werror`/ASan/UBSan compile and runtime fixture, including the new per-BSS queue policy; final source checker failed only because one assertion still expected the previous test output string.
- The same diff review found the non-MULTIPLE_RADIUS `Radius_client_init_auth()` call had not been updated for the new `apidx` parameter. Added zero for this single-queue build and explicit source-checker assertions for both MULTIPLE_RADIUS and non-MULTIPLE_RADIUS init paths.
- No production behavior changed in the checker; the call-site correction is required for the non-MULTIPLE_RADIUS build. Exact-SHA Actions must verify both build configuration and source checker.

---

## 2026-12-09 — Scope RADIUS server failover queue changes per BSS

- Confirmed a MULTIPLE_RADIUS collateral-loss defect: `Radius_change_server()` globally flushed all pending requests when one BSS switched to a server with a different shared secret. When the secret stayed unchanged, it reset retry counters/deadlines for requests from every BSS.
- Added `radius_client_server_queue_action()` and C regression cases for KEEP on other BSSs, DROP on the target BSS after secret change, RESET on the target BSS when the secret is unchanged, and legacy whole-queue behavior without MULTIPLE_RADIUS.
- Added `Radius_client_reconcile_server_queue()`: it uses each request's existing `ApIdx`, updates only the matching BSS in MULTIPLE_RADIUS, maintains queue count and station identifiers on removal, preserves other BSS deadlines, and reschedules the single shared timer from the resulting queue. Timer rebuild failure retains the fail-safe global flush.
- Updated all server-change call sites to pass the relevant BSS index (or zero in the single-server build), and extended the source checker to verify BSS routing and config reload ordering. Both reload paths clear RADIUS queued pointers before freeing the old configuration.
- Existing server-switch workflow compiles/runs the expanded policy fixture with GNU89/Werror/ASan/UBSan; exact current-SHA Actions result is pending. No firmware or router validation is claimed for this source slice.

---

## 2026-12-09 — Fix firewall and RADIUS checker source-order assumptions

- On exact main SHA `689380fbe75be606a253976777cfc57689d74c9e`, Firewall Startup #48421371161 failed before C tests because the checker compared the token positions in reverse: in `if(include_mac_filter(...))`, the `if(` gate precedes the function name. Corrected the assertion to match source order.
- On the same SHA, 802.1x run #48421371156 compiled and ran every GNU89/Werror/ASan/UBSan regression successfully, then failed only in the source checker because the policy definition has `static inline int` and the function name on separate lines. Corrected the body locator to search for the function name.
- Neither failure indicates a production C regression; both workflows stopped in Python contract-check code. This commit changes only checkers and handoff logs; exact next-SHA workflows must be checked.
- XY-C1 run #48420610418 for the RADIUS source SHA `e75fb791842b6e62a1c0e69b2a23733f95f49de7` remained in progress at the last poll. The earlier production SHA `684a401e38a2a1f3dba912d438a6122c3bbfcc58` has L3 CI success.

---

## 2026-12-09 — Correct firewall MAC caller locator offset

- Exact Firewall Startup #48421043489 on `09794f159a3a4a701f6764d587834409af4aae41` reached the MAC-builder integration assertion and failed because `index("if(include_mac_filter(", mac_call)` searched after the function-name token, while the `if(` prefix occurs immediately before that token. The Python checker failed before compilation; no C regressions ran.
- Corrected the locator to find the `if(include_mac_filter(` prefix first, then locate the call name from that position. The source preflight confirms both IPv4 and IPv6 builders contain the expected MAC and URL schedule-abort paths, and IPv4 contains the separate Lightweight Filter path.
- This is still a checker-only repair. Exact Firewall Startup run after push must pass the checker and every later test step.

---

## 2026-12-09 — Update RADIUS retry test source-checker expectation

- Exact 802.1x workflow #48420610486 on source SHA `e75fb791842b6e62a1c0e69b2a23733f95f49de7` compiled and ran all GNU89/`-Werror`/ASan/UBSan tests successfully, including the expanded RADIUS retry timer tests. It failed only in the last Python source-checker step because the checker expected the old output label after the test had been renamed.
- Updated the checker to expect the actual new label. The timer source, policy and tests are unchanged by this correction; verify exact-SHA workflow after push.

---

## 2026-12-09 — Normalize firewall checker token after compacting whitespace

- Exact Firewall Startup #48419936463 on `f0aa82fef1e9d0028c9b2109490717cd1ba35e33` advanced past the first policy/test path assertion and failed at the MAC emitter source check: its whitespace compaction joins `goto failed` as `gotofailed`, but the assertion expected a space. No C compile/runtime test ran on that SHA.
- Updated the expected compact token; a preflight over the real `firewall_ex.c` verified all 55 intended URL/MAC/Lightweight Filter reader and caller markers exist, including the IPv4/IPv6 abort gates. This is checker-only; exact push workflow still required.
- XY-C1 Firmware Validation #48418371925 for source SHA `684a401e38a2a1f3dba912d438a6122c3bbfcc58` completed successfully: Build XY-C1, TRX output verification and artifact upload all PASS. This is L3 CI evidence, not physical router L4.

---

## 2026-12-09 — Keep one RADIUS retransmission timer across response callbacks

- Confirmed an event-loop timer ownership race: `Radius_client_receive()` removed a matching request from the retransmission list before calling the handler, but the already-registered global retry timeout stayed active. Callback-driven sends or a subsequent station request could then observe an empty queue and schedule a second timeout; after the queue refilled, two callbacks could service the same list.
- Added `radius_client_retry_timer_reschedule_with()` with injected cancel/register operations. `Radius_client_receive()` now replaces all old retry timeouts from the final queue after either an accepted response or a requeued unaccepted response. The helper computes the earliest remaining `next_try`, schedules no timeout for an empty queue, and flushes pending requests if a new timer cannot be registered.
- Extended the existing retry-policy C fixture with injected registry tests for collapsing old + callback-created timers to exactly one, clearing timers for an empty queue, preserving cancel/register failures, and rejecting invalid callback inputs. Extended `check_rtdot1x_eloop_safety.py` to assert the production binding and both response exit paths. Existing workflow compiles the test with GNU89/Werror/ASan/UBSan and runs the checker.
- This is a source change. Exact 802.1x Actions result must be confirmed for the new main SHA; no test or workflow PASS is claimed yet. No firmware/TRX or physical-router validation was performed.

---

## 2026-12-09 — Correct firewall schedule checker integration

- Exact Firewall Startup run #48419576487 on `0286b7be930a14adca31b513020545a56dac62b0` failed at its first Python assertion because the test looked for `firewall_schedule_is_active` in `firewall_nvram_match_policy.h` rather than `firewall_filter_policy.h`; all later compile/runtime steps were skipped. This was a checker-only failure, not a production C regression.
- Corrected the checker to read the actual schedule policy and test files, assert their validation/copy APIs are exercised, and simplify oversized MAC-schedule source guards. This follow-up does not change production C behavior; exact-SHA Firewall Startup must be rerun.
- Exact 0286 companion checks passed: AI handoff #48419576470, 802.1x #48419576579, MiniUPnP UDP #48419576542, NFQUEUE #48419576570, text-input #48419576528, SSDP header #48419576689, options parser #48419576419, select descriptor #48419576541 and HTTPD #48419576605.
- Production source SHA `684a401e38a2a1f3dba912d438a6122c3bbfcc58` host checks listed in handoff passed; XY-C1 #48418371925 remained at Build with TRX/artifact pending at the latest poll. No L3/L4 claim.

---

## 2026-12-09 — Verify scheduled firewall filter integration

- A focused caller/callee review of URL, MAC and Lightweight Filter schedules in `firewall_ex.c` found no confirmed production bypass: checked URL fields are copied before subsequent NVRAM reads; read failures abort both IPv4 and IPv6 rule publication; malformed/oversized schedules remain inactive rather than becoming unqualified all-time rules; MAC whitelist rows are counted before schedule evaluation, preserving the terminal DROP rule.
- Added semantic integration checks to `scripts/check_firewall_ip_nvram_status.py`. They guard formatter validation order, checked URL reads/copies, Lightweight Filter and indexed MAC pointer lifetimes, inactive-schedule behavior, whitelist terminal DROP, and caller abort ordering. The existing Firewall Startup Stability workflow includes this checker for push and pull_request; its exact-SHA result must be checked after this commit.
- Latest production source parent: `684a401e38a2a1f3dba912d438a6122c3bbfcc58`. Exact host regressions PASS: DHCPv6 IA #48418371782, WAN DHCP callback #48418371968, DHCPv6 config durability #48418371812, DHCPv6 Reply retry #48418371899, udhcpc event status #48418371786, USB hotplug #48418371878, NVRAM #48418371888, Process #48418371879 and HTTPD #48418371898. XY-C1 #48418371925 was still at Build XY-C1; no L3 claim.
- Documentation checkpoint `f70c114c936310b6a9160c205d3c06f608dd704b` exact checks: AI handoff #48418513677 and its seven MiniUPnP/802.1x companion checks PASS.
- No production source behavior changed in this review. No local full firmware build or physical-router L4 validation was performed.

---

## 2026-12-09 — Fail closed on incomplete enabled guest-AP schedules

- Source commit `430da1b07626e01b7e1e6d1d4377dbddfb34d8f3` adds `wireless_guest_schedule_config_status()` and calls it from the checked guest schedule resolver before reading the clock. With the guest flag enabled, missing/empty or malformed date, weekday time or weekend time now returns `EINVAL` instead of falling through to the legacy unrestricted result. The legacy helper remains unchanged and its permissive behavior is explicitly asserted by the new regression.
- `trunk/user/rc/src/tests/wireless_guest_schedule_policy.c` now covers complete valid schedules, each missing value, an empty weekday window, invalid day selectors, and out-of-range hour/minute values. The wireless and iNIC workflows compile and execute this test with GNU89, `-Wall -Wextra -Werror`, ASan and UBSan.
- Parent exact wireless run #48417676820 PASS. Follow-up comment-only commit `c127e8876c31014f0b5c803b0038f1b3834ca2db` avoids a stale source-checker function locator matching a comment; exact c127 wireless #48418031651 and iNIC #48418031587 PASS. On c127, AP/router #48418031720, Process inventory #48418031791 and HTTPD #48418031786 also PASS; NVRAM #48418031648 and XY-C1 #48418031619 were still running at checkpoint.
- The parent iNIC source-checker failure #48417676489 was caused by the comment/function-locator collision and is superseded by the exact c127 PASS. BusyBox telnetd's stale assertion was corrected in `642406278ec2822b1666e2b7213211088c27d3d6`; exact focused run #48417430512 PASS.
- No full local repository build, production firmware/TRX, or physical-router L4 validation is claimed.

---

## 2026-12-09 — Harden asynchronous signal snapshots and signal-mask failures

- **rp-l2tp** — `25d614b0b8dfa7369e9e58683a5699fc305830a4` fixes the `DoPipe()` read/clear race by blocking the corresponding signal across the snapshot, requeues/wakes on mask-restore failure, and rejects out-of-range signal indices. Exact focused run #48412595308 PASS.
- **BusyBox inetd** — `586099a39fbee26e3bfb8c42f45ffda57baadf39` adds checked managed-signal mask construction and restoration. Its first focused test exposed a missing `<string.h>`; `863c466dbf975de3e337d2c4a9a74d782f2c4a3d` adds it, and exact regression #48413406743 PASS.
- **PPPD** — `7832215036867a94e346f3ced702c2c10d4bd81e` checks all handled-signal mask construction/block/unblock operations and fails closed on syscall errors. `4c8fd5e5332977526ef3452496108cd80666ba3e` consumes and applies SIGUSR1 debug-toggle state while managed signals remain blocked. `6b295f1cff603a5b57d6dfdf2c5b3146a6b705e2` aligns the existing PID-file checker with the new signal path; an intermediate run failed because the checker referenced `re` without importing it. `9280cd09e4d0d2bcfc21fbe09c320700decf3367` removes that dependency. Exact PPPD regression #48414971778 PASS on the final checker/source SHA, including GNU89/Werror/ASan/UBSan policy tests and both production source checks.
- **UDPXY** — `67c5d9d83277ab41faf430a01388564605ef7872` adds checked `sigemptyset`/`sigaddset` construction and testable, failure-aware `sigprocmask` operations to both select and pselect server loops. Early errors now enter a cleanup path; the original signal mask is restored only when successfully captured. Exact workflow #48416084378 PASS, including all existing signal/fork/wait regressions plus the new signal-mask compile/run and source checker. Select descriptor regression #48416084340 PASS.
- On `67c5d9d83277ab41faf430a01388564605ef7872`, workflow-size guard #48416084410, handoff contract #48416084591, process lifecycle inventory #48416084477 and HTTPD #48416084469 PASS. NVRAM #48416084280 and XY-C1 firmware validation #48416085036 remained in progress at the last poll; retrieve their final exact-SHA outcomes before relying on them.
- Validation boundary: host-side GNU89/Werror/ASan/UBSan and source-integration tests only for these changes. No physical XY-C1 router or target firmware/TRX result is claimed.

---

## 2026-12-10 — Keep roadmap within the handoff workflow size limit

- AI handoff workflow #48407274084 found `REFACTOR_ROADMAP.md` at 131391 bytes, 319 above the 131072-byte limit. Consolidated duplicate runsvdir notes and compressed one historical PID 1 summary; detailed evidence remains in `dev_log.md`/Git history. The roadmap is 129185 UTF-8 bytes; recheck the handoff workflow on this docs commit.

---

## 2026-12-10 — Preserve runsvdir service-child exits during signal-script waits

- Parent main SHA: `d3ea089383bbce92257b09ac184072d6a2f19723`. Source review found that runsvdir temporarily changes SIGCHLD to SIG_DFL while running `-s SCRIPT`, then uses `wait()` for the script PID. Because `wait()` may return any exited child, an exited `runsv` service process could be reaped by this helper and silently discarded; its `sv[i].pid` remained nonzero, so `do_rescan()` would not restart that service.
- Commit `64f2cf5ad69d8f0950ac160cbf07381710d93156` adds a reaped-child callback to the wait policy and wires it to the live service table: matching PIDs are cleared and `need_rescan` is set before restoring the prior SIGCHLD disposition.
- Regression now injects another child PID before the signal-script PID and asserts the callback receives the PID and wait status. The checker verifies callback wiring and service-table reconciliation. Test-fixture correction `72e91ff27b6cc5b5f5f4a40e28021aa8eb1d59e2` fixed invalid-argument callback arguments and observer initialization; checker locator correction `93ce7701f46619888f9331c1859a5b804931f754` followed an exact-head checker-only failure (#48406503985).
- Commit `55410e690bf839c26e85738ef246621ec4ad7a62` also bounds consecutive wait EINTR retries to eight retries (nine attempts); regression exercises the limit and preserves errno=EINTR.
- Exact focused runsvdir CI #48406884304 PASS on the final source SHA: SIGCHLD policy compile/run, pending-signal policy compile/run and production checker all passed under GNU89, `-Wall -Wextra -Werror`, ASan and UBSan. Process lifecycle inventory #48406884279 and HTTPD #48406884413 also passed on this SHA. NVRAM #48406884330 and USB #48406884623 were pending at the checkpoint. No target firmware/TRX or physical L4 claim.
- This is a source/runtime fix, not only a docs/checker change.

---

## 2026-12-10 — Align process-inventory checker with bidirectional -x snapshots

- Parent main SHA: ef1f3f9055fe3e1caf584beb4cfcd528d57198a9. Process lifecycle run #48404398752 passed every compiled GNU89/Werror/ASan/UBSan host regression, including the new start-stop-daemon executable-path policy test, then failed only in scripts/check_busybox_pidlist_scan.py. The checker still required an old if (match) branch before the second /proc/PID/exe read and a return stable_match; the active matcher now intentionally takes two reads unconditionally and returns stable positive matches before the cmdline fallback.
- Updated the source contract to require first read < verification read < snapshot helper < positive return < cmdline fallback, forbid early match gating, and require the unstable-snapshot error path. Added the new nonmatching-to-requested-executable transition test token to the process-inventory contract.
- This is a test/checker repair; no production source change. Re-run the process lifecycle regression on the new main SHA. The original #48404398752 is accurately a checker failure after all host C tests passed, not a production regression.

---

## 2026-12-10 — Remove the preserved backslash before GitHub SHA expression

- Parent SHA: 44b5077d8e582c7040e1ffb6d8311fab26a1e0a9. Follow-up review of the committed YAML found that using String.raw preserved the escaping backslash, so the first workflow correction still emitted a literal backslash before ${{ github.sha }}. The exact-head run is pending/failed at the guard and has not compiled the C regression.
- Replaced the malformed literal directly with the native GitHub Actions expression. This is the first workflow file revision expected to populate SOURCE_SHA with the checked-out commit SHA; compile remains one line.
- Validate by inspecting the next exact-head run environment: SOURCE_SHA must equal the full 40-character commit SHA, with no leading characters. Then require regression compile, execution and Python source checker.

---

## 2026-12-10 — Repair exact-SHA guard in new start-stop-daemon -x workflow

- Parent SHA: 5ba487ba23891aaac008693bee838cc0cc57b9ad. The first exact-head run (#48404398753) stopped at the checked-out revision guard, before compiling or executing the new C regression. Logs show the workflow environment contained a literal leading backslash in SOURCE_SHA because the committed YAML had "\\${{ github.sha }}" rather than the GitHub expression. The assertion correctly rejected it.
- Rewrote the workflow expression as the native ${{ github.sha }} syntax and collapsed the compiler invocation to one shell line to avoid another escaping ambiguity. No production source or regression policy changed.
- Exact-head rerun after this workflow-only commit must pass the guard, compile/run the GNU89/Werror/ASan/UBSan policy binary, and run the production source checker. The prior run is a workflow-configuration failure, not a C test result.

---

## 2026-12-10 — Close the start-stop-daemon -x nonmatch-to-match execve window

- Parent SHA: a55a0aba95baa8c42faa3e94c44455e0d65d19d1. Source review found pid_is_exec() only re-read /proc/PID/exe when its first symlink target already matched --exec. A process could execve() from another image into the requested executable between the first read and cmdline fallback; because execve preserves PID start_time, this transition could be missed and a duplicate daemon launched.
- The active pid_is_exec() now takes two executable-link samples before classifying either a match or a stable nonmatch. Changed snapshots return UNKNOWN/EAGAIN, stable positive matches return 1, and only stable nonmatches continue to the existing cmdline fallback. ENOENT/ESRCH behavior remains consistent with the former positive-match path.
- Added a nonmatching-to-requested-path execve transition case to the GNU89/ASan/UBSan policy test, a dedicated production source checker, and a push/PR regression workflow. The same helper test retains stable positive, stable negative, changed-positive and invalid-argument cases.
- Exact-host and exact-head Actions for this source SHA are pending. Target BusyBox/MIPS and physical-router L4 are not verified.

---


---

## 2026-12-10 — Preserve MAN RFC3442 direct-default route acceptance

- Source review traced classless DHCP route publication through `dhcp_lease_gateway_option_select()`, `man_up_internal_with_route_status()` and `add_man_gateway_routes()`. For a valid RFC3442 default entry `0.0.0.0/0 0.0.0.0`, the classless route parser accepted the direct next hop and the `wanx_` ownership manifest installed/tracked it, but the subsequent separate MAN gateway helper rejected `0.0.0.0` as non-unicast. That returned `EINVAL` through `dhcp_route_status`, so repeated BOUND/renew callbacks could keep failing despite the directly connected default route being present.
- Commit `64838d143f361fc8c39194da3ece41131677dcab` adds `wan_ipv4_gateway_route_required_status()`: empty and exact `0.0.0.0` snapshots require no separate unicast MAN gateway/host/DNS route; malformed and non-unicast non-empty snapshots still fail closed. The RFC3442 route remains owned by the normal DHCP route manifest and is removed by its existing scoped cleanup path. This does not enable legacy normal-WAN direct-default rollback.
- Added GNU89 regression coverage for empty/direct/unicast/invalid gateway decisions, and extended the WAN route workflow with ASan/UBSan compilation and an integration source contract proving the classless manifest-add path precedes the separate gateway decision.
- Local focused fixture: `cc -std=gnu89 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer` compile and ASan/UBSan execution PASS.
- Exact new-SHA Actions at checkpoint: WAN IPv4 connectivity #48527659276 IN_PROGRESS; WAN route operation status #48527659437 QUEUED; WAN DHCP callback #48527659383 IN_PROGRESS; XY-C1 Firmware Validation #48527659172 QUEUED; workflow-size guard #48527659192 PASS; AP/router mode #48527659233 PASS; WAN 6rd #48527659270 PASS. These are not yet final results for the source commit. Previous product baseline `0d9d70931ea03231e5de1bb1163a92ba332989c0` XY-C1 #48508250287 has since completed PASS; that does not validate the new source SHA.
- No full local firmware build, target firmware/TRX result for this new SHA, or physical-router L4 test is claimed.

---

## 2026-12-10 — Make DHCP route rollback restore the exact owned route inventory

- Follow-up work after the MAN RFC3442 direct-default fix exposed a second lifecycle defect: WAN/IPTV and LAN BOUND rollback could delete the previous lease's owned classless routes, then skip route replay or reread partially restored NVRAM if a setter/transaction-close rollback failed. WAN/IPTV now replay the immutable route strings captured before interface changes using the existing `control_dhcp_routes()` validator and owner manifest; LAN uses the matching `add_dhcp_routes_from_snapshot()` wrapper. Route restoration is attempted even when the NVRAM rollback itself reports failure, and the original publication error remains primary.
- `393b724bfc0f65c3fbf6637b9efdf08f0a27efcb` fixes a related IPTV-only duplication during rollback: a direct RFC3442 `0.0.0.0/0` is restored by the `manv_` owner manifest, so the separate legacy gateway restore must not also add a metric-10 default. The new policy predicate selects non-empty RFC3442 before option 249, parses the captured classless default, and suppresses the legacy add only when that exact direct default is already manifest-owned. Tests cover RFC and option-249 direct defaults, precedence, invalid/empty lists and non-direct gateways.
- Supporting atomic commits: `d7b24bac9353c4cb091b14eec0b41e3c09440167` corrected shell line continuations in the WAN route test; `7685e420f3df58805a35a6b2700940bea4efb8ff` and `8af2ae053bbb130a548058651f083dba91487271` aligned the MAN/route rollback checkers with the source contract; `79677b62d731601f40472c2f9a756e511a3ddebf` added immutable WAN/IPTV route snapshot restoration; `2aaa55a627be0641bb190a1a6303018ecd4b3965` applied the same failure-safe snapshot replay to LAN.
- Exact-source Actions on `393b724bfc0f65c3fbf6637b9efdf08f0a27efcb`: WAN DHCP callback state stability #48531203780 PASS, including the GNU89 DHCP route-transition policy regression and both integration checkers; WAN route operation status #48531203962 PASS; WAN IPv4 connectivity #48531204086 PASS; AI handoff contract #48531203923 PASS; workflow file-size guard #48531204014 PASS; NVRAM transaction boundary audit #48531203925 PASS. XY-C1 Firmware Validation #48531203809 was still IN_PROGRESS at the checkpoint (source and pre-build checks passed; the firmware build/TRX steps had not completed).
- No local full firmware build or physical-router validation is claimed. The unrelated concurrent main commit `2c0e034569d230f70b66681f330edd3d182bcced` was preserved unchanged.


---

## 2026-12-10 — Preserve DHCP feature-toggle semantics and repair firmware CI cache setup

- The parallel commit `b4543e49148ee4090267151dc885ec4d51fc6e0c` added shared ownership handling for overlapping DHCP classless routes. Its exact-SHA WAN DHCP callback, WAN route operation, and WAN IPv4 regressions passed. XY-C1 did not reach compilation: `ccache-action` failed while installing ccache because apt could not locate the package.
- I temporarily split `control_dhcp_routes()` to add a force-replay mode that bypassed the live `dr_enable_x` setting during rollback. Review found this is not safe: when dynamic DHCP routes were disabled before a lease callback, route strings could remain in NVRAM while the owner manifest contained no installed route. Replaying those strings unconditionally would install routes that the feature had deliberately kept disabled. The entire speculative split and its dependent checkers/workflow assertions were reverted atomically in `816e0e46d231be42c65367a18b942e93a39fa959`, restoring the exact eight affected files from the `b4543e4` tree while retaining the shared-owner source fix. Do not reintroduce a bypass without snapshotting actual pre-transition ownership, not merely NVRAM text.
- The new `313a5a3c1c260081aedba5889b8c62852d3195fa` workflow-only commit sets `update-package-index: true` for `hendrikmuhs/ccache-action`. This directly addresses the exact b454 failure (`E: Unable to locate package ccache` with package-index refresh disabled); the normal dependency-install step already refreshes apt later, but the cache action runs first.
- On revert/source SHA `816e0e46d231be42c65367a18b942e93a39fa959`: WAN DHCP callback #48533799745 PASS; WAN route operation #48533800362 PASS; WAN IPv4 #48533799566 PASS; workflow-size guard #48533799630 PASS; AI handoff contract #48533799757 PASS. XY-C1 #48533799790 was still in progress at the ccache setup step and uses the old workflow configuration.
- On current main SHA `313a5a3c1c260081aedba5889b8c62852d3195fa`: workflow-size guard #48534096091 PASS; AI handoff contract #48534096515 PASS; HTTPD authentication/security regression #48534096177 PASS; XY-C1 #48534096144 IN_PROGRESS at ccache setup after the package-index fix. No firmware build/TRX result is claimed until this run completes.
- Exact b454 Actions also passed WAN DHCP callback #48532501699, WAN route operation #48532502246, WAN IPv4 #48532501541, file-size #48532501625 and AI handoff #48532501564. XY-C1 #48532501668 failed before any build step because ccache installation could not find the package; it was an environment setup failure, not a source compile error.
- No local full firmware build or physical-router validation is claimed. Hardware L4 remains NOT VERIFIED.


## 2026-12-10 — Separate direct classless defaults from unicast gateway routes

- Main source commit `f94f2d9b8280156df26ce98ca8e9178ece0d9ded` corrected a route-identity mistake: a unicast /0 in the DHCP classless route manifest is installed at metric 0, while the normal WAN/MAN/IPTV gateway helper can install a distinct unicast default at metric 1/2/10. Matching next-hop text does not make those kernel routes identical. Only the exact direct `0.0.0.0/0 via 0.0.0.0` suppresses the separate legacy gateway route. The direct-only helper now covers WAN/IPTV transition rollback and IPTV deconfig; C regression cases distinguish direct and unicast defaults.
- Exact-SHA WAN route-operation #48534679682, WAN interface-teardown #48534680292, WAN IPv4 connectivity #48534679878 and workflow-size #48534680042 passed on the source SHA. The WAN DHCP callback initially exposed a bad Python checker newline boundary; `0be2a2b5f781159d5c6470084056df2ce654778a` corrected it, after which the checker exposed one old assertion that still expected unconditional IPTV default deletion.
- `877adb1b08c60159737b2fb8352609092c09d8d2` updated that assertion to require the direct-only guard. Exact-SHA WAN DHCP callback #48535172177 then passed, including the C policy binary and source-level contract. HTTPD authentication/security #48535172493 also passed.
- XY-C1 run #48534935581 on `0be2a2b5f781159d5c6470084056df2ce654778a` passed ccache setup, dependency installation and host-only checks, then remained in `Build XY-C1` at last inspection. No final build/TRX or physical hardware result is claimed.
- The force-replay bypass of `dr_enable_x` remains reverted; current DHCP route rollback continues to use the ordinary checked install path. Next action: inspect the exact XY-C1 build/TRX outcome and only reopen route teardown review with new evidence.


## 2026-12-10 — Protect LAN shared direct classless defaults during deconfig

- Found a second shared-owner bypass in `lan_down_auto()`: after `del_dhcp_routes_by_prefix("lanv_", ...)` performed manifest cleanup, deconfig unconditionally issued a legacy `route_del()` for `snapshot.lease_gateway`. For the exact classless direct default `0.0.0.0`, this could remove a route intentionally left installed for another DHCP owner.
- Added `lan_dhcp_deconfig_legacy_gateway_delete_required()` and gated only that second raw deletion. The caller still uses the legacy `is_valid_ipv4()` result for upgrade compatibility; valid unicast gateways continue through the legacy cleanup path. The helper suppresses only the canonical direct sentinel and null/empty/invalid values.
- Added `test_deconfig_legacy_gateway_cleanup_skips_manifest_direct_default()` to the LAN DHCP callback policy binary and extended `check_lan_dhcp_deconfig.py` to pin the source integration.
- Commit `422a360f23afd079f8fdb1dcb7366cbcefc0f679` is one atomic four-file main update. Exact-SHA WAN DHCP callback #48536941654 passed the C policy regression and source checker. At checkpoint, 19 of 20 push workflows were complete and successful; only exact-head XY-C1 run #48536941596 remained in progress at `Build XY-C1`.
- Source-equivalent XY-C1 run #48534935581 later passed both `Build XY-C1` and `Verify TRX output`; this is recorded separately from the pending exact-422a firmware run. No physical hardware validation is claimed.

