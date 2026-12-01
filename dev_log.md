## 2026-12-01 — Repair mandatory handoff checkpoint and USB modem section

- AI handoff documentation run #46712787787 on SHA `81d2a71822f38ea1d0539ad72460258e78576c10` failed because the preceding handoff edit had removed the required `## Mandatory handoff checkpoint` section and its exact contract sentence. Restored the section with the mandatory end-of-session accuracy rule and exact-SHA/CI/verification requirements.
- Also repaired a truncated USB modem physical-identity subsection left by an earlier handoff replacement; restored its L3 evidence and the ENOENT-only fallback/UNKNOWN semantics from the recorded test results.
- Parent 81d Process inventory/lifecycle #46712787705 and MiniUPnP UDP #46712787732, select #46712787749 and NFQUEUE #46712787699 PASS. AP production-source XY-C1 #46711849261 on `a04f747aa7e3fa5e0afc26a5eb4f78631e0a1af2` remained IN_PROGRESS at Build XY-C1; TRX/artifact are not claimed yet. Exact AI rerun pending.

---

## 2026-12-01 — Align AP lifecycle checker with atomic refresh

- Exact Process umbrella run #46711849145 on AP source SHA `a04f747aa7e3fa5e0afc26a5eb4f78631e0a1af2` failed in `scripts/check_process_lifecycle_integration.py` line 3050 because the static contract still required hard-link `ln` publication, while the corrected publisher intentionally uses same-filesystem atomic `mv -f`. The AP host test in the same run passed, including repeated existing-target refresh and injected move failure with last-good preservation.
- Updated the static contract to require both duplicated publishers to use atomic move, reject symlink/non-regular destinations before publication, and cover refreshed content, injected failure and the renamed regression success message. No production source changed in this follow-up.
- On the a04 source commit Process inventory #46711848854 passed; XY-C1 #46711849261 was still building when recorded. Follow-up exact-head Process/XY-C1 status pending.

---

## 2026-12-01 — Fix AP relay daemon refresh of existing config

- The embedded `sh_apauto` loop republishes `/tmp/ap2g5g` every 15 seconds, but `ap_publish_tmp_config()` previously refused every existing destination. Therefore, after initial safe publication, the daemon's first refresh failed and terminated the reconnect monitor; re-running setup could also fail when its sample already existed.
- Both publisher copies now stage mode-0600 content in a private same-filesystem directory and atomically move it over an existing regular non-symlink destination. Symlinks, directories and special files remain rejected; injected move failure keeps the previous profile intact.
- Expanded `trunk/user/scripts/tests/ap_script_lock_cleanup.sh` to cover successful repeat refresh, a failed move with last-good preservation and stage cleanup, while retaining prior symlink/directory rejection. Process lifecycle path filters already include the source and test. Exact-head Process/XY-C1 results pending.

---

## 2026-12-01 — Correct anti-AD caller regression sentinel newline

- Exact Adbyby run #46708470541 on test SHA `012fa8b94e2b3683835228aa15314ae8d54013ab` passed shell syntax and all earlier Adbyby regressions, then failed at the new symlink-target content assertion. The fixture format string contained two backslashes before `n`, so `printf` wrote literal backslash-n characters instead of a line terminator; this was a test-fixture false failure, not evidence that production cleanup followed the symlink.
- Replaced the doubled escape with the normal single `\\n` printf newline. No production source changed. Exact corrected-head Adbyby/Process/AI Actions are pending.

---

## 2026-12-01 — Cover Adbyby caller abort on anti-AD cleanup failure

- `anti_ad()` may fail when the persistent conf-dir include cannot be unlinked. The `add_dns()` caller must not continue publishing unrelated DNSMasq fragments while a symlink or unexpected directory remains at that include path.
- Extended `trunk/user/adbyby/tests/dnsmasq_output_publication.sh` to execute the actual caller with injected optional anti-AD failure and both leftover types. The regression requires `add_dns()` to fail before touching the top-level DNSMasq config or publishing escaped, blacklist, Douyin or WAN fragments; it also checks symlink-target preservation and that unexpected directories remain untouched.
- Test-only SHA `ed6ca09462d8876f4e44c5510086acf5eb35ad1c` separately covers rollback after removal of an existing Douyin fragment and preserves an originally absent fragment. On production SHA `31c2119a6cdcd7a3c16cc1e6f17f20f3b11877f2`, Adbyby #46706984692, DNSMasq #46706984649, HTTPD #46706984498, Process inventory #46706984688, USB storage #46706984618 and Process umbrella #46706984470 PASS; XY-C1 #46706984560 remained IN_PROGRESS. The Adbyby #46708177439 and Process inventory #46708177385 runs on ed6 were also IN_PROGRESS. Exact-head results for this caller-regression follow-up are pending. Hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Match PPPD quoted option boundaries and preserve key=value rejection

- Code review of PPPD 2.4.7 `getword()` found the serialized-text scanner was still too shell-like: it opened quote delimiters in the middle of unquoted words and concatenated characters after a closing quote. PPPD treats embedded quotes literally, but a matching quote at the start of a word ends that word immediately; therefore `"ipparam"attacker` is parsed as first word `ipparam` followed by a second word. The former scanner missed that protected first token.
- Updated `ppp_option_text_reject_ipparam()` to only open quotes at token start, break at the matching quote, and parse any adjacent suffix as a new token. Added regression for the adjacent-suffix bypass, and compatibility fixtures for embedded quotes and serializer-escaped single quotes.
- Exact run on `41adb360561eaa6d8f3f2a8a2636850a02b32267` failed in PPP value regressions because the rewrite had omitted the legacy `ipparam=attacker` delimiter. Restored `=` as an unquoted token boundary in `6652aac33d0a48981c09771b34a3e8a59de5a7cc`. Exact 6652 WAN #46704265224, VPN #46704265127, HTTPD #46704265119 and Process inventory #46704265091 PASS; Process umbrella #46704265452, NVRAM #46704265102 and XY-C1 #46704265107 were pending at checkpoint. Firmware Build/TRX/artifact and hardware L4 are not yet verified.

---

## 2026-12-01 — Validate PPP reserved options after final serialization

- Rechecked the full writer path: \`ppp_options_write_text()\` calls \`ppp_option_text_escape()\`, and \`ppp_option_escape_internal()\` doubles user backslashes and escapes single quotes before the text reaches pppd. Thus raw inputs such as \`\\151pparam\` are literal data after serialization, not active octal escapes; the previous pre-serialization guard caused false-positive rejection. The pppd token parser must inspect the serialized bytes.
- \`ppp_option_text_escape()\` now serializes first and then applies the PPPD 2.4.7 \`getword()\`-compatible protected-key check to the exact emitted text. Direct/double-quoted/concatenated \`ipparam\` options remain rejected. GNU89 regressions expect literal octal, hexadecimal and NUL-looking backslash sequences to survive with doubled slashes in output.
- WAN route #46701227508 and VPN server #46701227298 passed on test-corrected SHA \`2170de5a38593a170ca074f4e98a75e0efc563bb\`. Exact reruns on this follow-up are pending. This entry supersedes the earlier raw-escape bypass interpretation.

---

## 2026-12-01 — Decode PPPD option escapes before blocking RC-owned ipparam

- PPPD 2.4.7 \`getword()\` decodes octal (\`\\ddd\`) and hexadecimal (\`\\xhh\`) escapes in option names after removing quotes. The RC custom PPP option preflight only copied the next byte after backslash; this allowed a user option such as \`\\151pparam attacker\` (or \`\\x69pparam attacker\`) to be interpreted by pppd as the reserved \`ipparam\` option after passing validation.
- The parser now mirrors PPPD 2.4.7 escape decoding for C escapes, octal/hex values and backslash-newline continuation while comparing the option token. Added regression cases for both encoded forms and mixed literal/encoded tokens. Existing WAN route and VPN server workflows compile this test with sanitizers.
- Exact WAN-route, VPN-server, AI, Process and XY-C1 Actions on the resulting source SHA are pending; no L3 claim yet.

---

## 2026-12-01 — Align HTTPD modem staging checker with shared metadata reader

- USB modem WDM/NDIS workflow #46697595606 passed on source SHA `66acf84a3035812be001469ae00a4689887365f5`, including GNU89/ASan/UBSan tests and the updated USB identity source contract. WAN DHCP callback #46697595475, Process inventory #46697595159 and AI handoff #46697595217 also passed on that exact SHA.
- HTTPD security run #46697595183 failed at step 22 after its independent inline checker still required `fopen(node_fname, "r")` in `usb_modem.c`. The same step's C metadata regression and source contract had already passed. This is a stale checker expectation from the now-removed stdio bypass, not a product-source test failure.
- Updated the HTTPD checker to require the common hardened `modem_node_file_read_identity_ex()` API and explicitly prohibit the old stdio reader; it also checks the unknown-key regression. Exact-head rerun pending. Process umbrella #46697595296 and NVRAM #46697595208 were still running, and XY-C1 #46697595444 was in progress at last poll.

---

## 2026-12-01 — Route USB modem identity discovery through the hardened metadata reader

- `find_modem_node_by_usb_identity()` had a second `fopen()/fgets()` parser despite `modem_node_file_read_identity_ex()` already providing descriptor-relative `openat(O_NOFOLLOW|O_NONBLOCK)`, directory/file identity checks, a 127-byte cap, strict schema validation and bounded EINTR retries. This duplicate path could follow a link, block on a FIFO, or consume unbounded metadata; it also swallowed corrupt-record errors and allowed the preferred-to-fallback scan to continue.
- WDM/TTY discovery now reuses the bounded reader, skips only confirmed `ENOENT`, returns UNKNOWN (`-2`) for unsafe or malformed files, and keeps manual-index scanning pinned. Huawei NCM rejects an unknown WDM identity. A GNU89 regression now asserts unknown metadata keys fail and clear all outputs; the existing fixture continues to cover symlink/hard-link/FIFO/mode/owner and EINTR handling.
- Exact USB modem/Process/NVRAM Actions and production-source XY-C1 Build/TRX/artifact are pending on this commit. No local checkout or physical router validation is available.

---

## 2026-12-01 — Bound DHCPv6 callback generation-file EINTR retries; verify Networkmap L3

- Found unbounded `read()` and `write()` EINTR retry loops in `dhcp6c_callback_session_lock()` and `dhcp6c_callback_session_write()`. Persistent signal interruption could indefinitely delay a WAN DHCPv6 callback while the generation-state lock was held.
- `d17f699bb181febcd3f0642915e1a7e5eadcebdd` added injectable operations and an eight-consecutive-EINTR policy with exhaustion and partial-progress reset fixtures. Its exact DHCPv6 Actions run #46692491706 FAILED: outer session loops retried the helper's exhausted EINTR and reset the bounded helper on the next call. Corrected in `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`: exhausted read interruption now follows locked cleanup, and exhausted write interruption returns directly; the helper is the sole EINTR retry layer.
- Exact DHCPv6 IA regression #46692706361 PASS on SHA `47ddd727504b8cf1a425ada7e8b9ef01f4131aaa`, including GNU89/-Werror/ASan/UBSan callback regression and source checker. Process inventory #46692706100 PASS. WAN DHCP callback stability #46692706090 and NVRAM #46692706448 are IN_PROGRESS; XY-C1 #46692706261 is IN_PROGRESS, so DHCPv6 L3 is pending.
- Networkmap lease-line fix `3039157fa8972b480400eddc46863f357b5f9501` is L3 VERIFIED: Networkmap host/source #46690143777 and NVRAM #46690143794 PASS; XY-C1 #46690143852 passed Build, TRX verification and artifact upload on that exact production SHA. Artifact size 12,890,790 bytes. ttyd L3 remains verified; physical-router L4 remains unverified.

---

## 2026-12-01 — Reject truncated Networkmap DHCP lease records; close ttyd L3 verification

- Found a bounded-input defect in `networkmap.c:lookup_dhcp_list()`: `fgets(buff, 256)` fragments an overlong physical dnsmasq lease row, but the parser treated each fragment as a complete record. `sscanf` width limits could independently truncate a field and accept its prefix.
- Commit `3039157fa8972b480400eddc46863f357b5f9501` adds an eight-interruption-bounded complete-line reader. Overlong records are drained to newline and skipped; the following record stays aligned. A final unterminated row is accepted only when it fits. Parsed lease fields that fill their scan width are rejected. The GNU89/ASan/UBSan regression covers overlong-row draining, following-row preservation, unterminated EOF, invalid arguments, and the existing symlink/FIFO/regular-file checks.
- Exact Networkmap workflow #46690143777 PASS and NVRAM transaction audit #46690143794 PASS on this SHA. Exact XY-C1 #46690143852 is IN_PROGRESS at Build XY-C1; TRX/artifact remain pending. Networkmap L3 is not yet claimed.
- Also closed the prior ttyd slice: Process lifecycle umbrella #46688427649 PASS on descendant fixture SHA `d8f9c95e78c9e0ef712fc7489c354864a79423e9`; production-source XY-C1 #46686358116 PASS on exact source `7638c3e328c91c106e0aeb945b69a3c7f3b36910`, including Build, TRX verification and artifact upload (12,890,676 bytes). ttyd L3 VERIFIED; physical-router L4 remains NOT VERIFIED.

---

## 2026-12-01 — Correct ttyd one-shot sleep counter formatting

- The first one-shot fixture rerun (#46687591971) reached the ttyd test but failed at the KILL escalation assertion. Its logs showed the counter file contained a literal backslash-n sequence (for example `0\\n`), because the generated `printf` format had been over-escaped. The mock's numeric comparison therefore rejected the counter before it could reach the intended one-shot branch.
- Corrected both counter writes to use the shell format `printf '%s\n'` with exactly one backslash. The sleep mock now has a numeric counter and can fail only the first readiness wait while allowing TERM/KILL observation waits to proceed.
- No production source changed; ttyd rollback remains `7638c3e328c91c106e0aeb945b69a3c7f3b36910`. Exact Process rerun pending.

---

## 2026-12-01 — Make ttyd rollback timeout regression deterministic

- Exact Process lifecycle run #46686357568 on production source SHA `7638c3e328c91c106e0aeb945b69a3c7f3b36910` failed only in the new ttyd regression: the mock made every `sleep` fail, so the cleanup helper exited UNKNOWN before reaching its bounded KILL stage. The source rollback itself and the independent inventory check were not implicated.
- Updated the test fixture to inject only the first readiness-sleep failure and then allow subsequent stop-wait sleeps to run. This distinguishes a readiness interruption from cleanup timeout, lets a stubborn child exercise TERM and KILL, and verifies that the original readiness status is preserved when cleanup times out.
- Production rollback remains `7638c3e328c91c106e0aeb945b69a3c7f3b36910`; this is a test-only follow-up. Exact Process lifecycle rerun pending. Original exact-source XY-C1 run #46686358116 was still building at last poll.

---

## 2026-12-01 — Roll back ttyd when detached startup never becomes ready

- Found a lifecycle leak in `trunk/user/ttyd/ttyd.sh`: after `start-stop-daemon -S -b` succeeded, a failed `pl_wait_started` returned an error immediately without stopping a child that could already exist or appear late. This left a failed startup partially active and made a retry hit the duplicate-process guard.
- The failure path now calls the existing tri-state `pl_stop_named ttyd 3 2` helper. It only signals a confirmed RUNNING process, requires a fresh confirmed ABSENT postcondition, and reports incomplete cleanup separately while preserving the original readiness status.
- The existing process-lifecycle regression now covers a live child plus interrupted readiness (successful rollback), and a stubborn child whose TERM/KILL cleanup fails (primary status preserved, incomplete rollback logged). Existing no-child, UNKNOWN, NVRAM and restart cases remain. The process-lifecycle workflow already executes this harness, and XY-C1 path filters already include `ttyd.sh`; exact Actions pending.
- Parent main `061e65e3895e3510c0832a4858b928bbec00f262`: storage checker #46685028018 PASS, AI docs #46685028159 PASS; MiniUPnP select/UDP/NFQUEUE and 802.1x checks #46685028061/#46685028175/#46685028214/#46685028075 PASS. XY-C1 #46685028095 was running but skipped Build/TRX/artifact because the parent change was checker/docs-only. MTD source `e91678b` and UDPXY source `cd228372` separately have exact Build/TRX/artifact PASS.

---

## 2026-12-01 — Fix storage checker syntax and close MTD restore validation

- Storage run #46683242822 on checker/docs SHA `b1976ad86535be605ad7c44df06be72d36ce324e` failed at the final Python checker before evaluating contracts: the newly added shell-fixture assertion had unescaped nested double quotes and caused a Python `SyntaxError` at line 1398. Corrected the matcher to use a single-quoted Python literal; this is test-harness-only.
- The HTTPD archive safety contract update passed: HTTPD security #46684572654 completed SUCCESS on exact workflow/docs SHA `c8fa4f14a09e0cc39d773b715df6cb519a9c41b3`, including the new private-stage, 8 MiB expansion bound, size-gate, bounded extraction and pre-service-stop ordering assertions.
- MTD production SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` passed storage host + firmware BusyBox restore tests (run #46682276258 step 23), AI #46682276139, Process #46682276143 and XY-C1 #46682276231 Build/TRX/artifact. MTD source L3 VERIFIED. UDPXY production SHA `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c` passed XY-C1 #46680927680 Build/TRX/artifact; together with checker/docs #46681521777 and AI #46681522746, UDPXY L3 VERIFIED.
- Exact-head storage regression is retriggered by this checker correction; its outcome is pending. No production source is changed in this test-harness correction.

---

## 2026-12-01 — Refresh HTTPD BusyBox MTD restore security contract

- MTD restore production source SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` passed the host and firmware BusyBox restore transaction regression (including the <64 KiB compressed archive expanding to 9 MiB and injected `bzcat` failure) at step 23 of storage run #46682276258. Process #46682276143 and AI handoff #46682276139 also passed.
- Storage run #46682276258 then failed only because `scripts/check_storage_safe_remove.py` still expected the removed direct `tar xjf "$rtbz"` path; that matcher was corrected in `b1976ad86535be605ad7c44df06be72d36ce324e`. HTTPD security #46682276023 separately failed in the BusyBox archive safety contract for the same obsolete extraction command at Python line 880. The underlying BusyBox symlink-parent safety assertions ran before that point and passed.
- Updated `.github/workflows/httpd-security.yml` to validate the bounded path: private decompression stage, 8 MiB POSIX file-size limit, expanded-size check, bounded `tar xf`, and ordering before service stop, plus cleanup and startup-script symlink guards. Exact-head storage/HTTPD reruns pending. XY-C1 #46683243194 on b197 was still running at last poll.

---

## 2026-12-01 — Bind the MTD restore checker to bounded decompression

- Exact source SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` passed the host and firmware BusyBox restore transaction regressions, including the <64 KiB compressed fixture expanding to 9 MiB and injected `bzcat` failure (storage workflow step 23). Process inventory #46682276143 and AI handoff #46682276139 also passed.
- Storage-hotplug #46682276258 failed only in its final Python source contract: `scripts/check_storage_safe_remove.py` still required the removed direct `tar xjf "$rtbz"` path. Updated the checker to require the private expanded archive, 8 MiB POSIX file-size limit around both decompression and extraction, explicit decompressed-size validation, and guard ordering before `func_stop_apps()`; it also pins the bomb/failure/cleanup fixture.
- Exact-head storage-hotplug rerun is pending. XY-C1 #46682276231 for production SHA `e91678b7c2a2b768f93dc40b552d8ead21268fd4` was still building at last poll. HTTPD security run #46682276023 on the same SHA separately failed in its auth/route-access source checker and must be diagnosed independently.

---

## 2026-12-01 — Bound MTD restore BZ2 expansion before extraction

- `func_restore()` validated the uploaded compressed archive against flash-partition size, then called `tar xjf` into RAM-backed `/tmp` with no bound on decompressed bytes. A sub-64 KiB BZ2 upload could therefore force multi-megabyte expansion before the service-stop/rollback gate.
- Added exclusive private mode-0600 same-directory decompressed-archive staging, POSIX `RLIMIT_FSIZE` at 16,384 512-byte blocks (8 MiB), an explicit output-size check, and the same per-file limit during tar extraction. Error paths remove the staged tar and extraction scratch while preserving the uploaded archive and live storage tree.
- Extended `mtd_storage_restore_transaction.sh` with a <64 KiB archive expanding to 9 MiB plus an injected bzcat failure; assertions require no rstats stop, no live-tree change and no stage leak. Storage workflow now runs the test with host tools and the firmware BusyBox ash/tar/bzcat. Exact-head Actions pending.
- Parent main `d5e68248fe86a10ed192be307fad3e54bf80b004` has UDPXY host/source contract #46681521777 and AI docs #46681522746 PASS; production-source XY-C1 #46680927680 on `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c` was IN_PROGRESS at last check. RStats L3 confirmed by #46677863274; MTK L3 by #46676527195.

---

## 2026-12-01 — Correct UDPXY request-buffer source-contract expectations

- Exact UDPXY run #46680927963 on production commit `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c` passed the parser bounds test, the new received-buffer ASan/UBSan regression, RTP, HTTP-send, bounded-recv and packet-registry tests. The final Python source contract failed before reaching the new assertions because an older assertion still required `sizeof(httpbuf)` as the recv length; the production code correctly changed it to `sizeof(httpbuf)-1U`.
- Updated the stale expectation to the bounded receive size and corrected the Python literal to match the C source's single backslash NUL terminator. This is a checker-only follow-up; the production fix remains at `cd228372b84c18b3ac50a2e3f5bdff9a67b1f32c`. Exact-head rerun pending.
- RStats ifindex-epoch/rollover fix is now L3 VERIFIED: exact source SHA `1f7512222029765fbf8d8453d65c484d38230249` passed RStats #46677862628, AI #46677862796, Process #46677863263, inventory #46677863556 and XY-C1 #46677863274 including Build/TRX/artifact. MTK selectors also remain L3 VERIFIED on `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec`.

---

## 2026-12-01 — Terminate received UDPXY HTTP request buffers safely

- Found that `read_command()` passed the raw `recv()` buffer to a `%s` trace. When a client filled all 2048 bytes, no NUL was guaranteed and the trace could read beyond the stack buffer even though the request parser itself was length-delimited.
- Reserve one byte beyond the 2048-byte payload, cap the receive length at 2048, and explicitly terminate the received span before any string logging or parsing. A shared checked helper rejects negative/out-of-capacity lengths without mutating the buffer; GNU89/Werror/ASan/UBSan cases cover empty, full-capacity, negative and invalid arguments.
- Parent main `1f7512222029765fbf8d8453d65c484d38230249`: RStats host/source regression #46677862628, AI docs #46677862796, Process #46677863263 and inventory #46677863556 PASS; XY-C1 #46677863274 was still building after input detection PASS. MTK ESW strict selector source SHA `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec` subsequently passed XY-C1 #46676527195 including Build, TRX and artifact upload. UDPXY exact-head checks are triggered by this new main commit; hardware L4 remains unverified.

---

## 2026-12-01 — Prevent RStats spikes when an interface is recreated

- Found that `iterate_netdev()` handled an ifindex change by zeroing the previous counters, then computed the recreated interface's entire byte total as traffic for the last sampling interval. The resulting one-sample spike was also added to WAN history. The existing 32-bit wrap path undercounted by one byte because it omitted the rollover byte.
- Added a reset-aware counter-delta helper: on ifindex change it yields zero for the current interval while updating the new baseline, and the caller skips WAN history accumulation for that interval. Corrected 32-bit rollover arithmetic and added GNU89 boundary tests for normal delta, baseline reset, ordinary counter decrease and wrap. RStats workflow source contracts now pin the guard/order.
- Parent main `55af6af7805a0876ebb3a19f56cdbcb70d21e9ec` has MTK ESW selector L2 verified: Switch CLI #46676526436 and AI docs #46676526301 PASS; XY-C1 #46676527195 was still IN_PROGRESS; NVRAM audit #46676526292 was also in progress but is a separate workflow. The RStats exact-head Actions are pending after this commit.

---

## 2026-12-01 — Reject non-boolean MTK ESW PHY power ioctl selectors

- Confirmed a UAPI validation bypass: `esw_port_phy_power()` normalized `power_on` and `is_force` with `!!` before the strict helper, while `change_ports_power()` and `change_wan_lan_ports_power()` accepted arbitrary nonzero selector values. This could silently treat 2/UINT_MAX as enabled and invalid `is_wan` as WAN; an empty port-mask path could also hide an invalid power selector.
- Added a shared exact-0/1 predicate and enforced it at the PHY entry point and both UAPI dispatchers before port-mask selection or MDIO. Added GNU89 regression coverage for 0, 1, 2 and UINT_MAX plus workflow source contracts. Exact-head Switch CLI, Process, AI docs and XY-C1 results remain pending until Actions for this commit complete.
- Closed OpenVPN certificate signing atomic publication: OpenVPN #46674904228 and AI docs #46674904873 PASS on exact test/docs SHA `b51a3fab35c599b998186037ac40f245be9622c0`; XY-C1 #46673329297 on production source SHA `0c2b951b6caeaf9dec7d5a4672ea2584c3a6b2c3` passed input detection, Build XY-C1, TRX and artifact upload. Test-only descendants do not alter firmware inputs. OpenVPN L3 verified; hardware L4 unverified.

---

## 2026-12-01 — Scope the OpenVPN certificate-stage test assertion to the staged certificate

- On test-only correction fabdbf81befedd0f3d890212786940f5202c25b5, exact OpenVPN workflow #46674364289 passed shell syntax and the static mktemp check, then failed with exit 67. The fake OpenSSL harness enforced a 0700 parent directory for every generated output; normal key generation writes ca.key directly in the current directory, so the test tried to stat a path that did not exist yet. This was a harness assertion bug, not a production failure.
- Restricted the mode-0700 assertion to the generated certificate.pem inside the private signer staging directory. The actual product staging mode contract remains enforced, while key/CSR/DH creation continues using its existing independent permissions assertions.
- AI handoff docs #46674364251 PASS on fabdbf81befedd0f3d890212786940f5202c25b5. Exact-head OpenVPN validation is pending for this correction. XY-C1 #46673329297 on production source 0c2b951b6caeaf9dec7d5a4672ea2584c3a6b2c3 remained at Build IN_PROGRESS after input detection PASS; TRX and artifact steps pending.

---

## 2026-12-01 — Remove a comment false positive from the OpenVPN mktemp dependency check

- OpenVPN signer transaction source/test baseline is 0c2b951b6caeaf9dec7d5a4672ea2584c3a6b2c3. Exact-head OpenVPN certificate permissions #46673329225 passed bash -n then failed the regression's static scan because it matched the full-line explanatory comment at openvpn-cert.sh:553, not a runnable mktemp command. The product source uses exclusive mkdir staging and has no mktemp dependency.
- Updated the regression scan to ignore full-line shell comments before searching executable source; the existing runtime mock still records and rejects any actual invocation. No production source changed in this test-harness correction.
- On the parent SHA, VPN server lifecycle #46673329561, Process inventory #46673329598 and AI handoff docs #46673329674 PASS. XY-C1 #46673329297 passed production-input detection and had Build IN_PROGRESS with TRX/artifact pending; exact follow-up CI on this correction is required. VSFTPD L3 is separately confirmed by XY-C1 #46668809228 on exact production-input SHA 151d05b953e3a12a8906ee1f20412d3654ac4662 (Build/TRX/artifact PASS); hardware L4 remains unverified.

---

## 2026-12-01 — Publish OpenVPN signed certificates transactionally

- `sign_cert()` previously directed OpenSSL at the live certificate path and deleted that path after signer failure; partial or empty output could destroy a last-good server/client certificate. It now signs into a private exclusive-`mkdir` stage beside the destination, verifies the X.509 output, applies the existing mode (0600 for new certificates), revalidates destination identity, and atomically renames the completed certificate into place. Failed signing, validation, permission changes or concurrent destination replacement leave the prior certificate untouched and retain the CSR for retry.
- Extended `scripts/tests/openvpn_cert_key_permissions.sh` with partial/empty/malformed signer output, staging chmod failure, concurrent replacement, stage cleanup, existing-mode preservation, new-file mode and no-direct-write regressions. Source and test changes are in this atomic main commit; exact OpenVPN certificate workflow, AI handoff and XY-C1 results are pending for the resulting SHA. VSFTPD Storage #46669740290 PASS on parent `85a4ceffc249842dad31063f14680d1463284547`; XY-C1 #46668809228 on `151d05b953e3a12a8906ee1f20412d3654ac4662` remained IN_PROGRESS, so no VSFTPD L3 claim.

---

## 2026-12-01 — Repair the remaining VSFTPD storage-workflow caller contract

- The production final-ABSENT FTP firewall/UPnP gate remains at `a5787fce12ba5dc052558534e78c2f3128d6ab19`. Dedicated VSFTPD #46666874767 and Process inventory #46666875180 PASS. Checker descendant #151d has Firewall, USB modem, WAN route and Process workflows PASS; XY-C1 #46668809228 was still building.
- Storage hotplug #46668808274 on #151d reached only a stale inline assertion requiring `is_run_before = is_ftp_run()` and `control_ftp_fw(is_run_before)`, both intentionally removed by the source fix. The workflow-only contract now checks lock → locked stop → final-ABSENT gate → no-argument refresh helper → Samba stop, and checks the no-argument helper in restart.
- AI docs #46669296462 PASS on parent documentation SHA 49d. This commit records the Storage mismatch and rerun boundary. No VSFTPD firmware L3 or hardware L4 claim yet.

---

## 2026-12-01 — Refresh VSFTPD governance state and restore roadmap size headroom

- Parent main `151d05b953e3a12a8906ee1f20412d3654ac4662` already contains the checker updates for the new no-argument `control_ftp_fw(void)` and final-ABSENT gate. Its Firewall #46668808516, USB modem #46668808126 and WAN route #46668808087 workflows PASS; XY-C1 #46668809228, Storage #46668808274 and Process #46668808132 were running when this entry was prepared.
- VSFTPD source SHA `a5787fce12ba5dc052558534e78c2f3128d6ab19` has dedicated VSFTPD #46666874767 and Process inventory #46666875180 PASS. Firmware L3 still awaits exact production-input XY-C1 Build/TRX/artifact evidence.
- AI docs #46666874385 identified the previous roadmap at 131149 UTF-8 bytes, exceeding the 131072-byte hard limit. This update condenses several historical ledger rows, records current run states and leaves explicit size headroom. Hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Publish Adbyby custom policy files as a recoverable five-file transaction

- add_rules() previously wrote five live files through direct grep pipelines. Each redirection truncated its target before the full source was read, and an early grep/read error could be masked by a later successful pipeline stage, leaving a mixed or partial firewall/DNS/adblock policy.
- Added adbyby_prepare_custom_config_files() and adbyby_recover_custom_config_transaction(). All five storage inputs are individually checked and filtered in a private 0700 sibling stage; grep status 1 is accepted only as no-match, hard errors abort. Existing outputs are snapshotted, symlink/hard-link paths rejected, and a mode-0600 journal lets the EXIT/signal path restore the previous generation after partial rename or interruption. Startup/update callers now stop before daemon launch on failure.
- Added a five-file regression for valid publication, comment-only input, partial stdout followed by status-2 failures in both grep stages, third-file publish failure with complete rollback, and interrupted journal recovery. The Adbyby suite including the new test passed.
- Production source commit: ed0983168de876a81abdd7c22bcb389bdae10b01; runtime recovery's unset-variable guard is in 8c65317a506593fa5eb5f585bd73833fc6faa032; comment-aware checker follow-up is eb0c12090bf2c7833172587046ba4edcfe6d184b. Adbyby #46662803435 PASS on eb0c...; Process inventory #46662476646, Process umbrella #46662477039, HTTPD #46662476614 and DNSMasq #46662476526 PASS on 8c653.... XY-C1 #46662476520 on the exact production source SHA 8c65317a506593fa5eb5f585bd73833fc6faa032 later completed SUCCESS: firmware input detection, Build XY-C1, TRX verification and artifact upload all PASS (job #142695466302). Adbyby L3 verified; hardware L4 NOT VERIFIED.

## 2026-12-01 — Propagate Adbyby user-rule filter failures without replacing last-good data

- The remote user-rule code previously connected comment filtering, format filtering and sorting in one pipeline. A grep/read failure after partial stdout could be hidden by successful downstream sort, allowing an incomplete list to replace last-good user.txt.
- Split each remote transformation into private-stage files and check every command independently; errors fall back to the last usable user-rule generation without invalidating compiled cache. Local base-rule filtering now distinguishes grep status 1 (no matches) from hard errors, which abort the transaction.
- Fault injection writes partial output then returns status 2 from both remote grep stages, sort and local base-rule grep; the regression asserts published user.txt and compiled cache are unchanged. Source SHA 338e2a844c555da2bbe6279a95e98c5e68f06f9b; checker/test follow-up a23f38abe3ff30d42dbf0ea4afdcd33e2a0fc63f; exact Adbyby workflow #46659401860 PASS on a23f....

## 2026-12-01 — Correct Shadowsocks staging source and exact-SHA verification record

- The private-stage implementation's production source commit is d205e1e9381f49f48056e59099bf2fb605fbe126 (parent 8101decd80c836987012a7bbeeff0f6467224593). The earlier ce735fdf20550c96f083147bf9d6e98407807aaf is a checker-only follow-up, not the production source SHA.
- Exact production-SHA Actions: Shadowsocks #46647533204, Process inventory #46647533104, AI handoff #46647533113 and XY-C1 #46647532866 PASS. XY-C1 completed Build, TRX verification and artifact upload #15490046524. DNSMasq directory checker #46647533120 initially failed only on its obsolete mktemp expectation; checker-only ce735... passed exact DNSMasq run #46648072599. Hardware L4 NOT VERIFIED.

## 2026-12-01 — Replace Shadowsocks staging calls on BusyBox targets

- The board BusyBox config disables CONFIG_MKTEMP, but six production staging calls remained in DNSMasq exact-directive cleanup, DNS profile publication/rollback, Adblock config/rules publication and remote-list download. Those features could not allocate staging files on the target image.
- Added shared private sibling-stage helpers to dnsmasq_config_lifecycle.sh: PID via shell-builtin read from /proc/self/stat, temporary umask 077, exclusive mkdir, at most 32 candidates, and a return path in caller state. Cleanup removes only explicitly named children and uses rmdir; no recursive deletion.
- Migrated DNSMasq rewrite/publish/rollback and Adblock config/rules/download staging to private 0700 sibling directories. Final rename remains same-filesystem atomic; failed DNSMasq restart restores the previous config; invalid Adblock input preserves last-good output.
- Extended DNSMasq and Adblock regressions to stub runtime mktemp, test collisions/mode/umask/exhaustion, DNSMasq publication/rollback/invalid config and Adblock stage cleanup. Updated source contracts to enforce CONFIG_MKTEMP disabled and no runtime applet calls.
- Parent main SHA: 8101decd80c836987012a7bbeeff0f6467224593. Resulting atomic source commit SHA: ce735fdf20550c96f083147bf9d6e98407807aaf. Exact-SHA Shadowsocks/Process/AI checks pending on the new atomic commit. Hardware L4 NOT VERIFIED.


- Corrected exact-SHA verification: production source d205e1e9381f49f48056e59099bf2fb605fbe126 passed Shadowsocks #46647533204, Process #46647533104, AI #46647533113 and XY-C1 #46647532866 (Build/TRX/artifact #15490046524). ce735fdf20550c96f083147bf9d6e98407807aaf is only the DNSMasq checker follow-up and passed #46648072599. Backup branch remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
---

## 2026-12-01 — Exercise Dropbear owner gate through both key callers

- Review of the first ownership regression found it directly called func_key_owner_check() and used grep to confirm call sites. It did not prove either caller enforces owner validation before parsing or chmod at runtime.
- Added a parser-attempt log to the test dropbearkey mock. The regression invokes func_validate_key() and func_ensure_key() for a current-UID fixture, verifies parsing and mode-0600 restriction, then simulates a foreign owner and proves both callers fail without parser calls or changing the 0644 mode.
- Existing hard-link, stat-failure and malformed-metadata checks remain. Production logic is unchanged; this test-only follow-up is parented on 7d12019225f8176de0c6d430b7cd2a14aaa82a2b.
- Exact Process/AI checks pending for the follow-up SHA. XY-C1 #46644851905 is independently running against the unchanged Dropbear production source SHA. Hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Enforce Dropbear host-key file owner before key mutation

- Cross-stack review found `func_ensure_key()` checked hard-link count but chmodded an existing key before validation; neither it nor `func_validate_key()` checked file ownership. A foreign owner can rewrite a mode-0600 key and control the bytes root Dropbear later loads.
- Add one shared fail-closed `stat -c '%u:%h'` check against `id -u`, and invoke it at the start of both validation and ensure paths, before chmod or key parsing. Reject foreign owners, symlinks/non-regular paths, malformed metadata, stat errors and link counts other than one.
- Extend Dropbear daemon lifecycle regression for current UID, foreign UID without chmod side effects, hard links, stat failure and malformed metadata. Exact Process/AI/XY-C1 Actions pending; hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Rotate NTP fallback after failed one-shot synchronization

- `refresh_ntp()` previously advanced `ntpc_server_idx` only when `ntpd -qt` returned zero. If the preferred NTP source was unreachable or rejected synchronization, every retry selected the same failed server; the configured secondary source was never tried.
- Add a bounded two-server selector policy and advance it after every completed one-shot `eval()`, including failures. NVRAM snapshot/config errors and failure to stop the previous `ntpd` still return before selection/launch and do not rotate. Invalid selector state is logged and reset to the first configured server.
- Add GNU89 policy regressions for 0→1 and 1→0 rotation plus invalid index/null output, and a source contract that forbids success-only rotation. Parent main `305625df614cf3b94333aa11cf1384b0bdd1e4a7`; exact watchdog workflow pending. ZeroTier L3 is independently verified on `f735d04783351549ee734c9769c54d28c643cc8c` with Build XY-C1, TRX output and artifact upload all PASS. Hardware L4 remains NOT VERIFIED.

---


## 2026-12-01 — Validate ownership and integrity of existing OpenSSH configuration files

- `func_config_path_check()` rejected symlinks and non-regular paths, but accepted an existing regular `sshd_config` without checking owner, write permissions or hard-link count. SSH configuration controls root authentication and forwarding policy; a foreign-owned mode-0644 file remains writable by its owner and can be changed even though the containing storage directory is root-owned.
- For existing configuration files, require owner to match validated `id -u`, reject group/other write bits, and require a single hard link. Read `%u:%a:%h` in one stat and fail closed on malformed metadata or stat/UID errors. Preserve a missing-file path so `func_create_config()` can stage and atomically publish the default configuration.
- Extend direct OpenSSH tests for current-owner 0644 success, foreign owner, group/other writable mode, hard-link count, stat failure, malformed mode and missing config. Exact Process/AI/XY-C1 Actions pending; hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Correct the OpenSSH mocked key-stat newline

- Review of the new host-key owner fixture caught an over-escaped `printf` format: the mock emitted the literal characters `\n` after the link count, so the owner/link parser would reject even a valid key fixture.
- Use the normal single-escape newline so the mocked `stat -c '%u:%h'` output is one well-formed `UID:linkcount` record. No production source behavior changed.
- Exact Process/AI/XY-C1 Actions for the key-owner change are pending; rerun the corrected regression on the successor SHA. Hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Require OpenSSH private host-key files to match the effective service UID

- After hardening the host-key directory, review of `func_validate_host_key()` found it checked symlinks, file type, non-empty contents, hard-link count, mode 0600 and key parseability, but never checked file owner. An unprivileged owner can still rewrite their own mode-0600 file; root sshd could load a key whose bytes remain replaceable by that owner.
- Read owner and link count together with `stat -c '%u:%h'`, compare the owner to the validated `id -u`, and fail closed on stat errors or malformed metadata before chmod/key parsing. Production service UID is root; host-driven fixtures use their actual runner UID.
- Extend the OpenSSH lifecycle regression with current-owner success/mode restriction, foreign-owner rejection without changing permissions, and stat-failure coverage. Exact Process/AI/XY-C1 Actions pending; hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Keep OpenSSH malformed-stat tests on the current UID

- The first dynamic-owner test correction still reset the fixture to UID 0 before the malformed-stat case and fresh-directory test. On non-root runners this could mask invalid-mode parsing with an owner mismatch and make the final create/recheck fail.
- Restore the actual `id -u` before the malformed-stat case and emit that same UID with the intentionally invalid octal mode `888`. This independently exercises malformed mode rejection and allows the later fresh-create check to pass on host runners.
- No production source change. Exact Actions on the preceding OpenSSH UID fix pending; rerun after this test correction. Hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Match OpenSSH storage ownership to the effective service UID in host tests

- Exact Process run #46641387578 on `1483ff0999a83376999463e9e5b30e5045a9b4e1` passed every preceding regression but failed `check_optional_app_start_status.py` at the successful generated-key startup fixture. The new check required literal UID 0, while that host-only fixture runs the script as the non-root Actions runner and creates its temporary storage directory under that UID.
- Compare directory owner to `id -u` instead: the production OpenSSH service still runs as root on the router, while isolated host fixtures remain valid for their actual effective UID. Preserve fail-closed id/stat parsing and the no-group/other-write rule. Make the direct host test select the current UID and a guaranteed different foreign UID.
- The umbrella failure was only the UID assumption in the new source; all preceding Process steps (including bridge, boot, procfs, policy and unrelated service regressions) passed. Exact rerun pending; XY-C1 result on parent SHA is separate.

---

## 2026-12-01 — Require trusted ownership and write permissions for OpenSSH host-key storage

- `func_storage_dir_check()` rejected symlinks and non-directories but accepted an existing directory regardless of owner or mode. A pre-existing user-owned or group/other-writable storage directory could let an unprivileged principal replace the private host keys that root sshd later loads.
- Require existing host-key storage to be UID 0 owned and reject group/other write bits; stat failures and malformed owner/mode metadata fail closed. Freshly created storage remains mode 0755 and is checked again after creation.
- Extend the existing OpenSSH process-lifecycle test with owner/mode, stat-failure, malformed-metadata, symlink-victim and non-directory cases. Exact Process/AI/XY-C1 Actions pending; hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Remove ZeroTier dependence on disabled BusyBox CONFIG_MKTEMP

- The tracked XY-C1 BusyBox configuration `trunk/configs/boards/busybox.config` explicitly sets `# CONFIG_MKTEMP is not set`, while `zerotier.sh` used the applet in identity, planet decode/import, firewall checkpoint, static-route state and Moon create/remove paths. Those production paths fail on the router even though host regressions passed.
- Replace all nine production calls with a bounded 32-candidate exclusive-`mkdir` allocator. It reads the current shell PID with builtin `read` from `/proc/self/stat`, creates mode-0700 same-filesystem staging directories under `umask 077`, restores the caller mask and returns paths in caller state. Single-file checkpoints unlink only their known staged file and `rmdir`; existing multi-file transaction rollback directories retain their recovery behavior.
- Extend the ZeroTier lifecycle suite to stub the optional applet unavailable and test symlink-collision skip, mode 0700, umask restoration and bounded exhaustion; update the Python source contract to forbid production references. Parent main `f0599682f5299f5dbdc4518baca6d27cd432f478`; exact ZeroTier/Process/AI Actions pending. Parent `a29df84164f664eafca0f0a445c82a67e81a443f` SoftEther runtime staging #46640271333, Process #46640271472, AI #46640271612 and unrelated MiniUPnP/802.1x checks PASS. No exact-SHA XY-C1 result; L3/L4 NOT VERIFIED.

---


## 2026-12-01 — Run SoftEther link tests only after creating the private runtime directory

- Exact SoftEther run #46640018926 on `05fb7526e503360116a3f17315b3a5405dff6047` failed before exercising the link helper: the newly inserted link tests ran immediately after the negative regular-file runtime-path fixture, while `vpn_exec_dir` still referred to that regular file. Creating `$vpn_exec_dir/vpnclient` therefore failed with `Directory nonexistent`.
- Move the link regression after the fixture has created `$TMP/runtime-config` and after the test command wrappers are installed. No production source change; exact rerun pending.
- Process inventory #46640018899 was still in progress at the time of inspection. AI handoff #46640018954 and MiniUPnP/802.1x checks on the failing SHA passed; no XY-C1/L3 result is inferred.

---

## 2026-12-01 — Replace SoftEther runtime executable links atomically

- `func_install_exec_link()` removed an existing runtime executable/link before calling `ln -s`. If symlink creation failed, the working executable path was left missing.
- Build the replacement link under a bounded sibling name inside the already-private runtime directory, then use same-directory `mv` to replace the target atomically. Reject targets outside that directory and non-file objects; failed link creation or publication leaves the existing target untouched and removes the temporary link where possible.
- Add collision, existing-file/symlink, injected `ln`/`mv` failure and cleanup regressions. Local POSIX-shell harness PASS. SoftEther dual-direction config staging passed exact run #46639468819 on `d9939034d775f178f708254afb7779b6a90fb9f9`, with Process #46639468810 and AI #46639468787 also PASS. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Repair SoftEther runtime-staging test tail after dual-path extension

- The first dual-direction extension malformed the runtime stage-mode assertion while composing the regression file; the exact SoftEther job had not completed when this was caught. Replace that damaged tail with a bounded `awk` mode assertion and keep the symlink victim check before the existing lifecycle checks.
- No production behavior changed in this test-only correction. Exact SoftEther Actions on the corrected test SHA pending; hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Preserve last-good SoftEther runtime config during startup staging

- Follow-up review of the save-side fix found the mirror-image startup path still unlinked the runtime destination before copying from persistent storage. A failed/partial `cp` could destroy the last-good runtime config. The existing partial-copy stub also wrote to the source argument instead of the `cp -f` destination.
- Stage startup copies in a bounded private directory under `vpn_exec_dir`, chmod the staged file to 0600, then publish with same-filesystem `mv`. Failures preserve the previous runtime file; the regression now writes partial bytes to `cp` argument 3 and asserts the source is unchanged.
- Extend the same SoftEther workflow with runtime copy/chmod/rename fault injection, symlink rejection, private-stage mode and cleanup checks. Exact Actions pending; hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Require root process identity before OpenSSH PID-file reload

- OpenSSH reload previously validated the PID file, `comm == sshd`, and process start time, but not the process UID. Linux `comm` is mutable by the process owner; after a stale PID is reused, an unprivileged process can impersonate the name and be HUP-signalled by the root service wrapper.
- Require exactly one well-formed `Uid:` record in `/proc/<pid>/status` and all four real/effective/saved/filesystem UIDs to be root before accepting the PID. Missing or malformed status data fails closed. Add regressions for a non-root process spoofing `sshd` and malformed UID records; ensure this shell test triggers the process-lifecycle workflow on either push or pull request.
- OpenSSH-only PID identity change; no change to normal root sshd reload semantics. Exact Actions pending. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Preserve last-good SoftEther configuration on save failures

- `func_save_config_if_present()` deleted the existing `/etc/storage/softethervpn/*.config` before copying the runtime file. A partial `cp` failure or later chmod error therefore destroyed the last-good persistent configuration and could leave a truncated or unprotected replacement.
- Stage each supported config in a bounded exclusive `mkdir` directory below the same persistent parent under `umask 077`; copy, enforce mode 0600, then publish with same-filesystem `mv`. The old target remains untouched until the complete staged file is ready. Reject symlink/non-regular targets and report cleanup failures without deleting unrelated stage contents.
- Extend the existing SoftEther workflow regression with successful atomic publication, mode-0700 stage verification, partial-copy/chmod/rename fault injection, last-good preservation, symlink-victim protection, missing-source no-op and 32-name exhaustion. Parent main `5f25b27904fa1cb56b926661542b52d8ff5fae01`; exact SoftEther/Process/AI/XY-C1 Actions pending. OpenVPN exact workflow #46637409336 and AI handoff #46637409256 PASS on that parent; no L3/L4 claim.

---

## 2026-12-01 — Correct escaped find grouping in OpenVPN DH leak assertion

- OpenVPN exact run #46637219134 on `265dfbc8e54dff03a09d77cd3ecb9170d61ce9de` passed the production shell syntax check and reached the helper tests, then Bash rejected the DH staging leak assertion: the committed test contained two literal backslashes before each grouped `find` expression, making the shell parse the parenthesis as an unexpected token.
- Reduce each grouping escape to one shell backslash so `find \( ... \)` is parsed correctly. No production code change; exact OpenVPN rerun pending.
- Firmware hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Match OpenVPN collision fixtures to the subshell PID

- OpenVPN exact run #46637007400 on SHA `9635f315a922ba3c54b2dbaf22b8e11c172de283` reached the collision test, but the fixture still planted its symlink and checked cleanup using `$$`. The test executes in a subshell, where `$$` remains the parent shell PID while `/proc/self/stat` correctly reports the subshell PID used by the allocator.
- Make both fixture paths use the PID read from `/proc/self/stat`, aligning the collision target, selected stage directory and cleanup assertion. Production allocator logic remains unchanged; exact OpenVPN rerun pending.
- Firmware hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Read OpenVPN staging PID without shell-dollar substitution

- OpenVPN exact run #46636584567 on `fa1aa517ab8212fae6459be8e6ec3bac0fe8dfed` confirmed the helper-extraction repair but the PID collision case still failed: the generated source blob lost one literal dollar from `$$`, so the staged path did not include the real process ID.
- Avoid shell-dollar interpolation entirely: read the first field of `/proc/self/stat` with the shell's builtin `read`, create the stage directory directly in the caller (not command substitution), and return the selected path through the caller's local state. The fixture now obtains its own PID the same way, exercising the exact same path construction.
- Exact OpenVPN rerun pending. Firmware hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Correct PID scoping for OpenVPN DH staging collision test

- OpenVPN exact run #46636584567 on SHA `fa1aa517ab8212fae6459be8e6ec3bac0fe8dfed` passed script syntax and helper extraction but the collision assertion showed the generated shell PID assignment had been truncated to a lone dollar sign while constructing the Git blob; the allocator therefore chose candidate 0 instead of skipping the planted candidate.
- Restore the literal shell `$$` in both the allocator and test fixture. The directory allocation remains exclusive `mkdir` under `umask 077`, with bounded collision retries and no `mktemp` dependency.
- Exact OpenVPN rerun pending. Firmware hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Repair OpenVPN DH staging regression harness extraction

- The exact OpenVPN certificate workflow #46636321562 on SHA `fe1549181f2770d493435f88fd30eba281f0ff5a` passed Bash syntax validation but the new helper unit test failed before exercising production logic: its `sed` range selected a function-name line without the opening brace, producing an empty helper file. The first implementation also lacked PID scoping in the candidate prefix.
- Correct the extractor to match the complete function-definition line and make candidate directories process-specific while preserving bounded exclusive `mkdir` collision handling. This is test/source follow-up to the BusyBox `mktemp` compatibility fix; exact rerun pending.
- Firmware hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Remove the unavailable BusyBox mktemp dependency from OpenVPN DH generation

- `openvpn-cert.sh` used `mktemp ./dh1024.pem.XXXXXX` to stage new DH parameters, but the target BusyBox configuration explicitly has `CONFIG_MKTEMP` disabled. The existing host regression inherited the Ubuntu runner's `mktemp` and therefore did not expose the router-side failure.
- Replace that dependency with bounded exclusive `mkdir` allocation of a same-directory hidden staging directory under `umask 077`; create the DH file within it, retain atomic same-filesystem rename, skip pre-existing symlink/name collisions without touching them, and clean the private directory on every success/failure path. Keep an older valid DH file until a replacement is generated and validated.
- Extend the existing OpenVPN certificate workflow regression with a failing `mktemp` stub, direct 32-candidate collision/umask/mode/victim-preservation tests, and leak checks for the new staging directories. Exact OpenVPN Actions pending; firmware hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Reject attacker-controlled SoftEther runtime staging paths

- `softethervpn.sh` previously used predictable `/tmp/softethervpn` with `mkdir -p`. A local user could pre-create that pathname as a symlink or user-owned directory; the root launcher would then copy persistent VPN configuration and execute runtime files through the shared temporary path. The save action also consumed runtime config through the same unchecked path.
- Add exclusive private-directory creation with `umask 077`, reject symlink/non-directory paths, require root:root ownership, tighten only the legacy root-owned 0755 directory to 0700, and reject group/other-writable or non-root-owned directories. Validate the directory again before stop/save; check read-only executable sources and config source/target types, recreate trusted binary links, and copy configuration files with mode 0600.
- Add a shell regression covering fresh creation, safe legacy upgrade, attacker-owned and writable directories, symlink victim preservation and regular-file collisions. Exact SoftEther Actions pending. Firmware hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Correct compact return-token expectations in the Samba fastpath checker

- Samba run #46633068767 on `b1e2e8501bae24fdb6864847abb08ad345f83dff` passed the full Samba share-config/lifecycle source contract, then the standalone fastpath checker failed its new final error-return assertion.
- The checker removes all whitespace before matching source tokens, so its return expectations must be `returnselector_status;` and `returnpublish_status;`, not strings containing a space after `return`. The production function already returns both statuses in the correct order; this is solely a normalization error in the regression checker.
- Exact Samba rerun pending. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Update standalone SMB fastpath checker for separate selector and publish statuses

- Samba run #46632856665 on SHA `b4a138cef2164ef584cb275089b87c7315bc66c8` passed the full Samba configuration/lifecycle inline source contract, then failed in `scripts/check_samba_fastpath_status.py`. The standalone checker still expected the old local variable `status` to be returned immediately after the proc write, while the new production flow deliberately keeps the earlier selector-read error separate from the later proc-publication error.
- Require explicit `publish_status = samba_fastpath_config_status(write_status)`, the publish failure gate, and both first-selector-error and publish-error returns. The compile/runtime policy step and inline checker had passed; this is test-contract alignment, not a production behavior change.
- Exact Samba and AI handoff reruns are pending; XY-C1 on production SHA 05b still requires Build/TRX/artifact completion. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Propagate SMB fastpath selector NVRAM read failures

- `config_smb_fastpath_status()` used `nvram_match("st_samba_fp", "1")`, which collapsed backend read failures into false. A transient NVRAM error therefore silently wrote a disabled fastpath state and returned success, hiding the configuration failure from Samba startup/reload.
- Read the selector via `storage_read_integer_status()`, validate strict boolean 0/1 semantics, and retain a selector error as the first returned failure. Even when the selector is unreadable or malformed, still publish the safe disabled state to `/proc/net/netfilter/nf_fp_smb`; a later publication error cannot mask the selector error. Added GNU89 policy cases for EIO, EACCES, negative status, malformed values and NULL output, plus both standalone and workflow source contracts.
- Production behavior only changes for failed/malformed selector reads; normal 0/1 configuration and optional-proc ENOENT behavior remain compatible. Exact Samba/Process/AI/XY-C1 Actions pending; hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Align USB storage caller graph checker with first-error stop aggregation

- USB storage workflow #46631282801 on SHA `27b7089d063fb0400c8c725370c652d20b76d9a7` passed every compiled GNU89/Werror/ASan/UBSan test, shell syntax, Optware ash runtime regressions, storage/NFS checks and filesystem lock tests, then failed only at inline source-checker stdin line 1445.
- The NFS assertion had been updated to require `group_stop_status` capture and first-error merge, but the following shared loop still expected all non-FTP stop call sites to use the old `if (stop_*_locked(...))` form. Align every daemon entry in that loop with the explicit result capture and `storage_service_stop_status_merge()` call.
- This is a checker-only correction; production group-stop implementation was already covered by storage stop C tests. Exact USB storage rerun pending; AI handoff #46631282776 PASS. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Load the Adbyby private-stage cleanup helper in SmartDNS integration tests

- Exact DNSMasq lifecycle run #46630240785 on parent `b4beb67d9632b98ee3b0193734c0520d6bb20558` passed the SmartDNS policy regressions and Adbyby NVRAM checks, then failed in the integration fixture because `add_dns()` called `adbyby_discard_private_stage_dir()`, but the fixture extracted only the allocator and omitted its paired cleanup helper.
- Extend the fixture to source the cleanup helper from production `adbyby.sh` beside the allocator, and pin both extraction commands in `scripts/check_smartdns_dnsmasq_config.py`. Test harness only; no production behavior changes.
- Parent b4beb exact AI handoff #46630240691 and Process inventory #46630240684 PASS. Exact DNSMasq rerun on this corrected SHA is pending; the unrelated storage stop-status continuation on f51ea080 and its exact Actions were pending when this commit was prepared. Hardware L4 is NOT VERIFIED.

---

## 2026-12-01 — Extract the VPN PPP stop helper definition after its prototype

- Exact VPN workflow #46614116654 on source SHA `5135fa159af30973ea1c8fc726f6fc55c96a79d1` passed every GNU89/Werror/sanitizer policy binary and the detached-pppd rollback source check, then failed only at the final lifecycle contract. Its function-body extractor matched the new forward declaration of `stop_vpn_client_ppp()`, then accidentally inspected the next function body instead of the actual PID-file-bound definition.
- Add a definition-specific extractor that selects the last typed signature, plus a self-regression fixture where an earlier prototype precedes an unrelated function and the real definition. Keep the production PID-file check requiring `kill_services_with_pidfiles()` and the exact `pppd` identity.
- Checker-only correction; no production behavior changed. Exact VPN rerun is pending on the corrected SHA; hardware L4 is NOT VERIFIED.

---

## 2026-12-01 — Propagate ZeroTier Moon-removal cleanup failures

- `remove_moon()` committed the empty NVRAM identity and deleted the signed Moon file/JSON before removing its private `.moon-remove.*` directory. A failed final `rm -rf` only logged an error and the function unconditionally returned success.
- Change final cleanup to a checked branch returning nonzero while leaving the committed removal in place and retaining hard-link snapshots for recovery. Add a distinct `rm -rf` fault injection and assert the nonzero result, committed file/NVRAM state, and retained `moon-file.previous` / `moon-json.previous` links. Static source contract pins the failure propagation.
- Parent main `1228845fee9cdb7d6a5febedbc2ddca74df6572d`; exact-head workflow results pending after commit. Prior planet cleanup lifecycle #46618240040 and AI #46618240013 passed on their own SHA. Hardware L4 NOT VERIFIED.

---
## 2026-12-01 — Normalize wireless MLME log-source contract

- The exact wireless workflow #46619994320 on source/test SHA `9dbe27efe9e3076271c2449d8065c7d7c86a5074` passed the GNU89 runtime/policy test but its guest-schedule checker failed on one newly added log-string assertion: `nmi` is whitespace-compacted, whereas the assertion searched for a string containing spaces.
- Correct the checker to inspect raw `rt` source for the diagnostic string. Production status aggregation and the other checker assertions passed up to this final contract.
- AI #46619994785 and the listed MiniUPnP/watchdog/iNIC/802.1x workflows PASS; Process/NVRAM/XY-C1 still running at the checkpoint. Exact wireless rerun pending; no L3/L4 claim.
---

## 2026-12-01 — Propagate wireless AP MLME NVRAM publication failures

- `mlme_state_wl()` and `mlme_state_rt()` return `nvram_set_int()` status. The 5GHz AP startup and non-RT3352 2.4GHz AP startup paths ignored those returns, allowing a failed `mlme_radio_*` state write to be reported as successful startup.
- Both paths now log and aggregate the MLME write outcome into the sticky startup result while continuing independent interface startup. RT3352 iNIC publication was already checked and remains unchanged.
- Added a GNU89 regression for sticky NVRAM-publication failure and source contracts pinning both callers; exact-head Wireless/Process/AI/XY-C1 Actions pending. Parent `b0222a89528b1a7cecf4b03d742a8c24f6faba5e`; no L3/L4 claim.
---

## 2026-12-01 — Verify ZeroTier planet-import cleanup status propagation

- Exact source/test SHA `b585247600a815618ef1d040dd2a5f48083a093a`: ZeroTier lifecycle #46618240040 PASS, including the injected private transaction-directory cleanup failure; AI handoff #46618240013 PASS.
- Process inventory #46618239997 and WAN route #46618239992 remain IN_PROGRESS. XY-C1 #46618240325 is IN_PROGRESS before Build XY-C1; TRX and artifact are not yet verified.
- VSFTPD ptrace source SHA `41fc5b70a2d630cb89f870d2026e96ea24177bd9` has separate exact-SHA L3 evidence: VSFTPD #46616480447, Process #46616480619, NVRAM #46616481327 and XY-C1 #46616480702 Build/TRX/artifact all PASS. Do not transfer that result to the ZeroTier SHA.
---

## 2026-12-01 — Propagate ZeroTier planet import EXIT cleanup failures

- `zerotier_planet_import_cleanup()` correctly changed its return status when private `.planet-import.*` removal failed, but calling it as an EXIT trap did not propagate that return value: POSIX shell retains the original exit status unless the trap exits explicitly. A successful file/NVRAM publication could therefore return success while leaving the private recovery directory behind.
- The EXIT handler now executes `exit "$zt_planet_exit_status"`. Added a regression that faults only the final private-directory `rm -rf`, requires a nonzero import result, checks the already-committed file/NVRAM remain paired, and confirms old snapshots remain in the retained private recovery directory. The static checker locks the EXIT-status contract.
- Parent main `6a6e1af5b40acd483a19306594b5c4cd195d11d3`; exact-head ZeroTier/AI/Process/NVRAM/XY-C1 Actions pending. No L3/L4 claim.
---

## 2026-12-01 — Record the VSFTPD L2 pass and current XY-C1 boundary

- VSFTPD ptrace ECHILD ownership regression #46616480447, Process inventory #46616480619 and NVRAM audit #46616481327 PASS on production/test SHA `41fc5b70a2d630cb89f870d2026e96ea24177bd9`.
- AI handoff docs #46616817515 PASS on docs descendant `74afdf80d83f5d8512588de1f7dd44a1a29f0bee`; the roadmap remains below the 131072-byte hard cap after adding the verified L2 record.
- XY-C1 #46616480702 was still building that source SHA; TRX verification and artifact upload were pending. Do not claim L3 until those exact steps pass.
---

## 2026-12-01 — Bring roadmap under mandatory handoff byte limit

- Exact main SHA `41fc5b70a2d630cb89f870d2026e96ea24177bd9`: VSFTPD #46616480447 and Process inventory #46616480619 passed. AI handoff #46616480759 failed at its first guard because `REFACTOR_ROADMAP.md` was 131099 bytes, 27 bytes above the 131072-byte hard limit.
- Shortened the VSFTPD P1 summary without changing the production source or the regression coverage. The revised roadmap is 130963 UTF-8 bytes, below the guard.
- NVRAM #46616481327 completed PASS. XY-C1 #46616480702 remained IN_PROGRESS in Build XY-C1, with TRX and artifact upload pending; no L3/L4 claim.

---
## 2026-12-01 — Add executable VSFTPD ptrace ECHILD PID ownership regression

- `ptrace_sandbox_get_event()` already invalidated `p_sandbox->pid` on `waitpid(ECHILD)`, preventing later cleanup from signalling a recycled PID. The existing workflow only asserted the source assignment and had no executable coverage of the mutation.
- THIS SLICE extracts the wait-result/error/PID transition into `vsf_ptrace_wait_error_forgets_child()`, used by production, and adds GNU89/Werror regression cases for ECHILD invalidation, EIO/EINTR and successful-wait preservation, plus NULL-pointer handling. The VSFTPD workflow runs the test with ASan/UBSan and checks that cleanup returns before any kill when PID ownership is absent.
- Local GNU89/Werror and UBSan compile/run both PASS. Parent main SHA `c6b7cebb34f7f76161d20cbbb2387f0e17c421b9`; exact-head VSFTPD/Process/NVRAM/XY-C1 Actions pending. No L3/L4 claim.
---

## 2026-12-01 — Align UDPXY wait checker with shared EINTR policy

- Exact main SHA `79433650e462ea792c719b4f1000e6474a5a46a9` changed the IPTV proxy and XUPnPD daemon wait callbacks to use `service_wait_seconds()`, preserving unslept time and bounding repeated EINTR.
- WAN route run #46615323018 compiled and passed its host policy regressions, then failed at `scripts/check_udpxy_startup.py:58` because the source checker still expected the previous direct `sleep(seconds)` / `errno = EINTR` implementation. Update the checker to verify shared-helper delegation and the underlying policy/test contract; no production change is needed for this failure.
- Parent main SHA `79433650e462ea792c719b4f1000e6474a5a46a9`; THIS COMMIT exact-head WAN rerun pending. NVRAM #46615323055 and XY-C1 #46615324838 were running at the checkpoint; no L3/L4 claim.
---

## 2026-12-01 — Keep the VPN lifecycle checker bound to stop-helper definition

- Exact VPN run #46614116654 on `5135fa159af30973ea1c8fc726f6fc55c96a79d1` passed the new GNU89/ASan/UBSan detached-pppd rollback regression and `check_vpn_client_pppd_start.py`, then failed at `check_vpn_server_lifecycle.py` because a new `stop_vpn_client_ppp()` forward declaration shadowed the real function for the checker's simple body extractor.
- Remove the exact-signature stop helper prototype, move `vpn_client_pppd_start_rollback()` after the real stop helper, and keep only a split-line callback declaration ahead of its use. This preserves C declaration order while allowing both source contracts to extract the intended function bodies.
- Parent main `5135fa159af30973ea1c8fc726f6fc55c96a79d1`; exact-head VPN rerun pending. No product behavior change beyond the already-committed failure rollback.

---
## 2026-12-01 — Roll back detached PPTP pppd after readiness failure

- The detached PPTP startup added in `b32ca8792e590b87416207cbe44090e31cfecfaf` verified the link PID/start-time identity but returned immediately when readiness timed out, process inventory was UNKNOWN, or the probe wait failed. A detached pppd could therefore remain running after startup reported failure.
- Added `vpn_client_pppd_start_policy_wait_for_identity_with_rollback()`: on any post-launch readiness failure it invokes a callback exactly once, preserves the original failure status/errno, and reports rollback status separately. The production callback validates the exact configured link PID-file context and uses only `stop_vpn_client_ppp(0)`; that existing path validates process PID/start-time identity before signalling.
- Host regression covers timeout with failed cleanup, UNKNOWN with rollback failure, wait interruption rollback, successful RUNNING confirmation without rollback, and invalid callback inputs without cleanup. Exact-head Actions pending after commit; hardware L4 NOT VERIFIED.

---
## 2026-12-01 — Rebuild malformed handoff checkpoint section

- AI handoff #46612444018 on `5e5bbd51d15a351a88f968e765de2893cdef5737` and #46612806815 on `b6d595c2530ccece035309c795280393259a96ba` failed because a prior splice duplicated the verification heading and truncated the mandatory checkpoint heading.
- Rebuild the active-to-operating-constraints section in one contiguous splice, restore the canonical checkpoint heading and required sentence, and refresh the exact current source/CI status for VSFTPD, HTTPD and VPN work.
- Parent main SHA `${main}`. This is a handoff-only correction; target build/hardware validation claims remain bounded by exact Actions and L4 evidence.

---
## 2026-12-01 — Rebuild malformed handoff checkpoint section

- AI handoff #46612444018 on `5e5bbd51d15a351a88f968e765de2893cdef5737` and #46612806815 on `b6d595c2530ccece035309c795280393259a96ba` failed because a prior splice had duplicated the verification heading and truncated `## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)` to its trailing text.
- Replace the entire active-to-operating-constraints block in one deterministic splice, restoring the complete mandatory heading and required sentence, with exact current source/CI facts for VSFTPD, HTTPD and VPN slices.
- Parent main SHA: `${main}`. This is a handoff correction only; the latest HTTPD/VPN host, Process, NVRAM and XY-C1 workflows remain pending as listed in `SESSION_HANDOFF.md`.

---
## 2026-12-01 — Bring roadmap back under the handoff checker size limit

- Exact SHA `6faa7a0d3720b6b1060ad5bc56e1055c974e54c5`: VSFTPD #46612130033 passed. AI handoff #46612129762 stopped at its first guard because `REFACTOR_ROADMAP.md` was 131286 bytes, 214 bytes over the 131072-byte limit; no later handoff assertions ran.
- Shortened the FTP module row and the new ptrace ECHILD priority bullet while preserving the security finding and exact validation IDs. This is documentation-only; the source PID-owner reset remains unchanged.
- At the last poll Process #46612129874 and XY-C1 #46612130006 were still running. Exact AI/Process/XY-C1 results on the corrected docs SHA are pending; no L3 or hardware L4 claim.

---
## 2026-12-01 — Clear VSFTPD ptrace PID ownership after ECHILD

- `ptrace_sandbox_get_event()` previously returned `PTRACE_SANDBOX_ERR_DEAD` for `waitpid()` ECHILD while retaining the old numeric child PID. Its caller routes DEAD through `kill_out`; generic cleanup could consequently send SIGKILL to a different process if the PID had been reused.
- Clear `p_sandbox->pid` inside the ECHILD branch before returning DEAD, making the subsequent `ptrace_sandbox_kill_processes()` call a no-op. The VSFTPD workflow source contract verifies the clear occurs before the DEAD return.
- Parent main SHA `4d137fa8b8e7c294633cc026e3f1108746408dfb`. On the preceding ptrace reaper SHA `5893026f45f4c9d9aec401b858638b8d731d28ba`, VSFTPD #46610850241, Process #46610850263 and AI #46610850788 passed; XY-C1 #46610850268 was still in progress. Exact-head checks for this ECHILD correction are pending; hardware L4 NOT VERIFIED.

---
## 2026-12-01 — Align VPN lifecycle checks with bounded rp-L2TP startup rollback

- Exact main SHA `34ed2e2f28e311fdb94f30af40097bcd0220d60f`: VPN server lifecycle run #46611074004 passed all compiled GNU89 and sanitizer regressions, then failed at the source checker because it still required the old unguarded `xl2tpd_start_policy_wait_full_delay(1, sleep);` statement.
- The production update now bounds repeated sleep interruptions, rejects an invalid remainder, and stops the newly launched `l2tpd` before returning when the mandatory settle delay cannot complete. The source contract now checks the bounded policy, rollback order, and errno preservation.
- No product source changed in this checker correction. Exact-head VPN rerun pending; XY-C1 #46611074047 and NVRAM #46611074038 were still running at the last observation. No new firmware or hardware validation claim.

---

## 2026-12-01 — Restore canonical active-task handoff heading

- Exact Adbyby host/config #46602147484, Process inventory #46602147601 and DNSMasq lifecycle #46602147610 passed on `6cc048050ca076415b56fd49146659ad61d1134f`.
- AI documentation #46602147608 failed because the handoff replacement used `## Active task — ...` rather than the canonical standalone `## Active task` required by `scripts/check_ai_handoff_docs.py`. Restore the exact heading and keep the task name as a subordinate heading; the earlier replacement also removed the active heading due to reusing an index after a variable-length splice.
- No production source changed in this follow-up. Exact AI handoff rerun pending; hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Fail closed when Adbyby cannot remove an invalid anti-AD include

- `anti_ad()` previously logged but ignored an unlink failure for an invalid destination, then reported success and wrote a zero rule count. Its caller `add_dns()` always treated anti-AD failure as optional, so a stale symlink/directory could survive while dnsmasq config was regenerated.
- The wrapper now returns failure if the invalid persistent include cannot be removed. `add_dns()` continues on ordinary optional anti-AD failures only after the include path is absent; a remaining file, symlink (including dangling), or directory aborts regeneration before the other generated fragments are rewritten.
- The shell regression injects `rm -f` failure for the anti-AD symlink, verifies failure propagation, no referent modification and no counter publication, and changes the unexpected-directory case to require failure. The Python source checker enforces the cleanup propagation, caller gate, and test markers. Exact Adbyby/AI/Process Actions pending.

---

## 2026-12-01 — Test modem metadata EINTR retry reset after short-write progress

- The bounded writer calls `rc_io_retry_progress(&write_retries)` after every positive write. Existing tests proved the eight-interruption success and ninth-consecutive-interruption failure boundaries, but did not prove a positive short write resets the budget.
- The mock now supports a positive partial write. The new test scripts eight EINTRs, one byte of progress, eight more EINTRs, then a real write and verifies successful publication and exactly `2 * max_retries + 2` calls. The USB workflow static contract checks the fixture and test.
- Test-only coverage change; no production source changed. Exact-head USB modem, Process, AI documentation and XY-C1 results pending.

---

## 2026-12-01 — Align USB modem bounded-I/O regression banner contract

- Exact USB modem run #46599538774 on SHA `9bf245e38ad82fd708e1dc22d7cdafee6038a552` compiled and passed every GNU89/ASan/UBSan host binary, including the new modem-node write regression. The final source checker failed only because it still expected the old output string “bounded metadata reads”, while the test correctly now prints “bounded metadata I/O”.
- Update only the workflow's expected PASS marker. The production macro-order correction is in parent `a3cceba280480766da91167d23575bc275b1bae7`; exact follow-up Actions pending.

---

## 2026-12-01 — Place modem metadata writer default macro before its inline use

- Post-commit review of `9bf245e38ad82fd708e1dc22d7cdafee6038a552` found that `MODEM_NODE_FILE_WRITE`'s production default definition was located below `modem_node_file_write()`. The host regression predefines the test hook before including the header, so this ordering defect could evade the host compile while leaving production source with an undeclared function-like identifier.
- Move the default `write` macro above the inline writer and add an exact static contract that its definition precedes the writer body. No retry behavior or runtime policy changed. Follow-up USB modem / XY-C1 Actions pending.

---

## 2026-12-01 — Bound USB modem metadata write interruptions

- Review of the root-run USB modem identity writer found a liveness gap: `modem_node_file_write()` retried every `write(2)` `EINTR` forever. The adjacent identity reader already uses the shared eight-consecutive-interruption retry policy; the writer did not.
- The writer now routes each partial write through the test-injectable `MODEM_NODE_FILE_WRITE`, caps consecutive `EINTR` retries at `RC_IO_MAX_EINTR_RETRIES`, and resets on positive progress. The regression injects eight interruptions followed by a real write, then nine interruptions; it verifies bounded failure preserves the previous identity before the success path proves publication still works.
- Updated the existing USB modem identity stability workflow's inline contract. Exact-head USB modem/Process/AI Actions are pending; prior XY-C1 #46598413199 on `5fa1d48` remained IN_PROGRESS at the last poll. Hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Restore required handoff verification boundary

- Exact ZeroTier lifecycle #46598413312, WAN route #46598413055, Process inventory #46598413100, 802.1x #46598413026 and MiniUPnP select/NFQUEUE/UDP #46598413238/#46598413132/#46598413042 all PASS on `5fa1d48a6cb2bc3a55bada72bfbd28e14f31d464`.
- AI handoff check #46598413119 failed because the prior active-section replacement accidentally removed the mandatory `## Verification boundary` heading. The production and ZeroTier shell/source tests had passed; restore the exact-SHA verification summary and retain the AI checker’s required structure.
- XY-C1 #46598413199 is still running on `5fa1d48`; do not infer its Build/TRX/artifact result yet. Hardware L4 remains NOT VERIFIED.

---

## 2026-12-01 — Preserve ZeroTier route inventory errors during legacy cleanup

- Parent main SHA `ce1c638b9b6dd37cb908faebd540e2692f412d9b` includes the final WAN VLAN static-checker correction; exact WAN route, Process and AI checks were pending at this slice start.
- New ZeroTier defect: POSIX shell pipeline status loss made `ip route | awk` report success when `ip route` failed. On legacy no-checkpoint cleanup this could become a false empty source segment, skip source-NAT deletion and then remove the daemon/config recovery context.
- This change captures the route command status before parsing, bypasses live lookup when a validated firewall checkpoint is authoritative, and fails closed in legacy `stop_zero()` / `del_rules()`. Injected `TEST_ROUTE_DUMP_STATUS=1` cases prove no firewall deletion, process signal, checkpoint fabrication or identity loss. Exact-head ZeroTier/Process/WAN/AI Actions pending.

---

## 2026-12-01 — Bind runtime WAN PHY restore contract to the correct policy header

- Exact SHA `404445c513eea80256d83690d1868c69add51827`: WAN route #46597531462 completed all host C policy tests and earlier source contracts before failing at the final runtime WAN restore assertion. The next main checker correction `b9f8b22b00392ec1f7fd2ed0459ae0170600b88c` fixed the assertion's test fixture variable but left the production policy lookup bound to `bridge_policy` (`bridge_config_policy.h`). The helper is defined in `bridge_init_policy.h` and loaded as `bridge_init_policy`.
- Update all three policy-function checks to read `bridge_init_policy`. This is the final stale checker reference; no production source or test fixture change.
- Exact-head WAN route, Process, AI, XY-C1 and NVRAM results are pending/follow up on the relevant source SHA. No new hardware L4 claim.

---

## 2026-12-01 — Fix WAN VLAN checker binding for runtime restore regression

- Exact main SHA `404445c513eea80256d83690d1868c69add51827`: the bridge/VLAN C regression compiled and passed with GNU89/Werror plus ASan/UBSan; Process lifecycle #46597531545, WAN DHCP callback #46597531687 and AI handoff #46597531351 also PASS.
- WAN route #46597531462 failed only in the final Python source contract. The assertion looked for `test_runtime_vlan_restore_reenables_wan_only_after_success` in `bridge_test`, which is the unrelated shared bridge-membership test; the correct file text had already been loaded as `bridge_init_test` from `trunk/user/rc/src/tests/bridge_init_policy.c`. Bind that assertion to `bridge_init_test`.
- XY-C1 #46595867949 completed L3 PASS on production switch-topology source SHA `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283`: firmware input detection, Build XY-C1, TRX verification and artifact upload all SUCCESS. Artifact ID 15462161438, name `XY-C1-firmware-0c3b52b30c7b2a7acf8ba421ab9329ae3c275283`, 12,882,352 bytes. That run does not contain the later runtime WAN restore code.
- XY-C1 #46597531501 for source SHA `404445c513eea80256d83690d1868c69add51827` was IN_PROGRESS at last poll. Exact-head WAN route checker rerun pending; physical L4 remains NOT VERIFIED.

---

## 2026-12-01 — Restore WAN PHY after successful runtime VLAN reconfiguration

- Tracing the fail-closed VLAN transaction into `restart_switch_config_vlan()` exposed a runtime availability regression: `switch_config_vlan()` powers the WAN PHY down before programming, but the successful runtime path had no power-on callback. Startup later re-enables all PHYs; runtime reconfiguration therefore left WAN down.
- MTK and RTL8367 `phy_ports_wan_power(int power_on)` pass the boolean directly into their switch ioctl. Add a checked policy helper that permits power-on only after successful topology apply; propagate power-on failure, retry WAN quiesce and skip PVID-triggered WAN restart on error.
- Parent SHA `36be4c21d628ab0876d7c9bff07fc0c7b5118af0` includes the Process lifecycle inline checker alignment. Exact Process umbrella #46597033999 was IN_PROGRESS at the last poll; WAN route #46596464935 on predecessor `c020161` was PASS.
- XY-C1 #46595867949 on production source SHA `0c3b52b30c7b2a7acf8ba421ab9329ae3c275283` remained IN_PROGRESS (Build running; TRX and artifact pending). New runtime restore host/source contracts pending; hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Align Process VLAN integration assertions with shared topology policy

- Main `c020161c556c9fb177c3aaa0bf31d0cb55c66c9b` updated `scripts/check_wan_vlan_setup.py`; exact WAN route #46596464935 and AI handoff #46596465025 PASS on that SHA.
- Process fail-closed umbrella #46596106850 on parent `edb1adf75ebea71679d18c77e7f24b6aa90df61c` passed its GNU89/Werror/ASan/UBSan policy executables (including bridge/VLAN), then failed in the duplicate inline source assertion at stdin line 476. That assertion expected direct `phy_vlan_rule_set()` / `phy_bridge_mode()` calls inside `switch_config_vlan()`, but the production code delegates through `rc_bridge_vlan_topology_apply()`.
- The workflow contract now verifies the ops table wiring and the helper's WAN-quiesce → ordered rule loop with first-error return → bridge-mode-last sequence, while retaining the existing initialization/runtime gates and checking both first-rule failure and switch-PHY fail-closed regression cases.
- No production source changed. Exact-head Process Actions rerun is pending; XY-C1 #46596106884 was host-only (Build/TRX/artifact skipped), and production-source build #46595867949 on `0c3b52b` was still in progress at the last check. No L3/L4 claim.

---

## 2026-12-01 — Align WAN VLAN checker with the ordered topology transaction

- Exact SHA edb1adf75ebea71679d18c77e7f24b6aa90df61c: the bridge/VLAN C policy regression compiled under GNU89/Werror with ASan/UBSan and passed all fail-closed ordering/fault-injection cases; WAN DHCP callback #46596106985 also PASS.
- WAN route #46596106798 then failed later at scripts/check_wan_vlan_setup.py: the checker still searched for phy_vlan_rule_set() directly inside switch_config_vlan(), but the production call now intentionally lives behind rc_bridge_vlan_topology_apply(). This is a stale source checker, not a production or C-test failure.
- Update it to verify WAN quiesce precedes ordered VLAN writes, first-rule failure aborts before bridge mode, init aggregates switch-only errors before power reconciliation, and runtime failure skips PVID-triggered WAN restart.
- XY-C1 #46596106884, Process #46596106850 and NVRAM audit #46596106810 were still in progress. No Build/TRX/artifact claim; hardware L4 NOT VERIFIED.

---

## 2026-12-01 — Correct switch VLAN policy regression mock rule indexing

- Exact main SHA 0c3b52b30c7b2a7acf8ba421ab9329ae3c275283: WAN route #46595867847 and WAN DHCP callback #46595867747 compiled the bridge/VLAN policy test, then both failed at the VID/priority/tag assertion.
- The mock stored VLAN arguments by total callback index, which includes the preceding WAN-quiesce callback; the action-order trace was correct, but rule 1 was therefore stored in slot 2 instead of slot 1. Store values by the supplied rule_id and retain callback-order indexing separately.
- Other observed completed exact-SHA checks passed; Process inventory, DNSMasq lifecycle, watchdog, HTTPD security, NVRAM audit and XY-C1 Build were in progress at last observation.
- This is a test-harness-only correction. The fail-closed production code remains unchanged; rerun exact-head host contracts and XY-C1 Build/TRX/artifact.

---

## 2026-12-01 — Fail closed on partial switch VLAN/bridge topology updates

- A caller/driver trace found three related fail-open edges in `net_lan.c`: `switch_config_vlan()` continued applying VLAN rules after a write error and still changed bridge mode; `init_bridge()` later unconditionally powered every PHY up even when one of VLAN/bridge/base/storm/link setup stages failed; and runtime VLAN restart could perform a PVID-triggered WAN restart after a failed table update.
- Add a topology transaction that powers the WAN PHY down before touching VLAN rules, stops immediately on the first failed rule, and calls `phy_bridge_mode()` only after all rules succeed. At init, aggregate switch-specific setup status (not unrelated bridge/interface errors); keep WAN down on any switch-configuration error and only power all PHYs up after a complete successful sequence. On runtime failure, retry WAN quiesce and skip PVID/full-WAN restart.
- Host regression covers successful call order, WAN-quiesce failure, first/middle rule failure, bridge-mode failure, incomplete callback rejection, and startup power reconciliation. Static source contracts are added to the WAN route workflow.
- Parent SHA `5330e733ed3c41fd58cd765910c14242368cfdee`: DHCPv6 IA #46594582449, MiniUPnP select/NFQUEUE/UDP #46594582404/#46594582570/#46594582524, 802.1x #46594582528 and AI docs #46594582494 PASS. XY-C1 #46594307289 on product source SHA `427edd82b54ef04fa091864272539a6b6224e9d9` remained IN_PROGRESS at the last poll.
- Exact-head bridge/WAN host checks and XY-C1 Build/TRX/artifact for this switch change are pending. No hardware L4 claim.

---

## 2026-12-01 — Bind the DHCPv6 cleanup-order contract to the shared failure label

- Exact DHCPv6 run #46594307336 on `427edd82b54ef04fa091864272539a6b6224e9d9` compiled and passed all GNU89/Werror ASan/UBSan policy fixtures, including IA, DUID and packet-info ancillary coverage. It failed only in the final source checker.
- `client6_recv()` intentionally frees `a` once in the unexpected-message early return and again in the final shared `fail:` cleanup. The new checker used `.index("free(a);")`, which selected the early free before option parsing and made the ordering assertion invalid.
- Require two free sites and use `.rindex()` to select the shared cleanup after option parsing. Production `char *a = NULL;` fix is unchanged.
- Corrected exact-head DHCPv6 and XY-C1 status pending. Run #46594307336 is a confirmed checker-only FAIL; no target firmware or hardware result is inferred.

---

## 2026-12-01 — Initialize DHCPv6 receive peer-name cleanup pointer

- `client6_recv()` declared the peer-name pointer `a` without initialization, but malformed option parsing can jump directly to the shared `fail:` label, where `free(a)` is unconditional and the allocation had not happened yet. This allows a malformed inbound DHCPv6 packet on the bound interface to pass an indeterminate pointer to `free()`, potentially terminating the DHCPv6 client.
- Initialize `a` to NULL so every early cleanup path is valid; preserve the existing allocation/free ownership for normal packets. Extend the source-order contract to require NULL initialization before option parsing and the shared cleanup.
- Parent SHA `9ef6507b5abe114594e058b62fbd1259197fd510`: WireGuard #46593818937, Process #46593819144, AI #46593818861, MiniUPnP select/NFQUEUE/UDP #46593819082/#46593818926/#46593818888 and 802.1X #46593818844 all PASS.
- Exact-head DHCPv6 policy/checker and XY-C1 Build/TRX/artifact validation pending. No local daemon execution or hardware L4 result is claimed.

---

## 2026-12-01 — Seed WireGuard interface identity in direct helper fixtures

- After the parser-global reset, the exact-head WireGuard test reached the direct `add_addr()` regression and failed because the preceding overlength-interface parser fixture left `INTERFACE=abcdefghijklmnop`. The direct helper assertion expected `dev wg0` but did not initialize its own independent interface state.
- Set `INTERFACE=wg0` before the address/MTU helper argv assertions. Keep parser resets independent and leave production `add_addr()` unchanged; its direct argv contains the current interface as expected.
- Parent SHA `79bd032fa2507718b5d2204c9cfaab8a638b6f1b`: WireGuard #46593472431 FAILED at the unseeded test interface; Process #46593472306, AI #46593472367, MiniUPnP select/NFQUEUE/UDP #46593472330/#46593472338/#46593472359 and 802.1X #46593472363 PASS.
- Exact corrected WireGuard validation pending; this is a test-only fixture correction. XY-C1 Build/TRX/artifact is not claimed on the test-only SHA.

---

## 2026-12-01 — Reset WireGuard parser globals between executable fixtures

- The exact-head parser workflow on `e9fe81ea17db428710effa8162c8a32f42d71bcd` passed the corrected whitespace-path assertion, then failed at `wg+1.conf`: the preceding parser call had left global `MTU=1420`, so the next fixture was rejected as a duplicate MTU.
- Production launches one wg-quick process per config; repeated invocations in the same shell belong only to the regression harness. Add one reset helper for all parser globals and run it before every fixture to model fresh process state.
- Exact parent SHA `e9fe81ea17db428710effa8162c8a32f42d71bcd`: WireGuard #46593286158 FAILED at the leaked test MTU; Process #46593286130, AI #46593286189, MiniUPnP select/NFQUEUE/UDP #46593286105/#46593286172/#46593286107 and 802.1X #46593286173 PASS.
- Corrected exact-head WireGuard result pending. This remains a test-only correction; no target build or hardware result is claimed.

---

## 2026-12-01 — Match the whitespace-path regression to the complete Address list

- The WireGuard parser fixture now contains three mixed IPv4/IPv6 Address values, but the later config-path-with-spaces assertion still expected only the first value. The production parser was reading the quoted path correctly; the exact-head workflow failed only because the assertion was stale.
- Require the full three-address list on the whitespace-containing path. This keeps the regression aligned with the main valid-config fixture and verifies path handling does not drop any address.
- Parent SHA `7524c4303311a02c139a585859d0f36caec23552`: WireGuard #46592976852 FAILED at that stale assertion after shell syntax, private-key staging and resolver staging passed; Process #46592976946 PASS; AI #46592976893 PASS; MiniUPnP select/NFQUEUE/UDP #46592976899/#46592976878/#46592976814 PASS; 802.1X #46592976823 PASS; XY-C1 #46592976891 was IN_PROGRESS.
- Corrected exact-head Actions are pending. This is a regression-test-only correction; no XY-C1 or hardware result is inferred.

---

## 2026-12-01 — Correct Address-list shell pattern and preserve multi-address configs

- The first exact-head run of the Address/MTU/Table hardening caught a shell parse error: an unquoted `#` at the start of a `case` pattern was parsed as a comment (`syntax error near unexpected token `newline'`). The Address-list empty-member guard also used an overly broad two-separator pattern that would have rejected three or more valid addresses.
- Quote literal delimiter patterns, stop squeezing comma separators so malformed empty entries remain visible, and reject only leading/trailing or consecutive separators. Extend the valid parser fixture to three mixed IPv4/IPv6 addresses and add an empty-middle-member rejection case.
- Parent SHA `846e96daf8686fa862021b49d9e62ccbeb0cbca6`: WireGuard host #46592708801 FAILED at `bash -n` line 98 for the unquoted `#` case-pattern token; Process #46592708633 PASS, AI #46592708635 PASS, MiniUPnP select/NFQUEUE/UDP #46592708705/#46592708703/#46592708676 PASS, 802.1X #46592708724 PASS; XY-C1 #46592708636 remained IN_PROGRESS.
- Corrected exact-head WireGuard/Process/AI and XY-C1 verification is pending; no target build result is claimed.

---

## 2026-12-01 — Remove Address and MTU configuration from WireGuard eval commands

- `Address` values were appended without character validation and later interpolated into `cmd()`/eval by `add_addr()`; a malicious address string could execute shell syntax with root privileges. `MTU` was also appended without validation and interpolated into `set_mtu_up()`'s evaluated command. A custom `Table` value was interpolated into route commands and had no syntax guard.
- Validate comma-separated Address tokens against the IP/prefix/optional-zone character set, pass the resulting address as a single `ip` argv item and preserve IPv4/IPv6 selection. Add a strict decimal MTU validator (1–65535, including safe leading-zero normalization) and invoke `ip link set` directly. Restrict Table to `off`, `auto` or a bounded decimal table identifier; duplicate MTU/Table settings fail closed.
- Extend the extracted production regression to require mixed IPv4/IPv6 Address parsing, direct address/MTU argv shape, MTU boundaries and sentinel-safe rejection of shell-shaped Address/MTU/Table values.
- Parent SHA `6ad762c9304c5f9b94cc1334746617f9fd5152d0`: WireGuard host #46592274846 PASS, Process #46592274819 PASS, AI #46592274760 PASS, MiniUPnP select/NFQUEUE/UDP #46592274782/#46592274907/#46592274935 PASS, 802.1X #46592274908 PASS; XY-C1 #46592274941 remained IN_PROGRESS.
- Exact-head WireGuard/Process/AI and XY-C1 Build/TRX/artifact verification for this new slice is pending.

---

## 2026-12-01 — Keep WireGuard no-eval regression focused on executable code

- The route installer now passes kernel-derived route fields directly to `ip` as positional arguments, but the first exact-head regression run failed at a broad static `grep -Eq 'eval'` because its new explanatory comment literally mentioned `cmd()/eval`. The extracted production functions contained no executable `eval`; the match was comment-only.
- Remove the misleading token from the explanatory comment and retain the static no-eval guard unchanged. The route argv regression still verifies individual destination/device/metric/table arguments, IPv4/IPv6 selector preservation and the non-execution sentinel.
- Parent SHA `b8eaabd80db48f7a46378eccd9c1af919aa13c53`: WireGuard host #46591714118 FAILED only at the comment-sensitive static check; Process #46591713964 PASS, AI handoff #46591714061 PASS, MiniUPnP UDP/NFQUEUE/select #46591714173/#46591714091/#46591713993 PASS, 802.1X #46591714115 PASS. XY-C1 #46591714007 was IN_PROGRESS at last poll.
- Corrected exact-head WireGuard/Process/AI and XY-C1 validation remains pending; no target or hardware result is claimed.

---

## 2026-12-01 — Install WireGuard route data with direct argv

- `ip_ro_line()` tokenizes kernel route output without evaluating it, but `ip_ro_add()` rebuilt destination/gateway/device/metric/table into `cmd "ip route add ..."`; `cmd()` executes that string with `eval`. A command-substitution-shaped route-device token therefore remained executable after parsing. The helper also discarded the caller's `-4`/`-6` family selector.
- Replace shell-string construction with a validated family selector and a positional argument list passed directly to `ip "$@"`. Keep destination, gateway, device, metric and table as separate arguments; reject invalid families and empty destinations before invoking `ip`.
- Extend the production-function regression to stub `ip()`, assert the full argv (including a shell-shaped device token), preserve both IPv4 and IPv6 selectors, and require the sentinel to remain absent. Invalid family/destination must fail before the stub is invoked.
- Parent SHA `f1078370f657fa5c662a40fbde413780759677be` exact Actions at last poll: #46591456775 XY-C1 Firmware Validation=in_progress; #46591456744 WireGuard private configuration staging security=completed/success; #46591456717 MiniUPnP select descriptor bounds regression=completed/success; #46591456696 802.1x event-loop signal and descriptor safety=completed/success; #46591456713 MiniUPnP NFQUEUE SSDP packet framing regression=completed/success; #46591456739 AI handoff documentation contract=completed/success; #46591456778 Process lifecycle inventory - f1078370f657fa5c662a40fbde413780759677be=completed/success; #46591457015 MiniUPnP UDP datagram receive framing regression=completed/success.
- Exact-head route host/Process/AI and XY-C1 Build/TRX/artifact verification for this follow-up is pending.

---

## 2026-12-01 — Initialize per-line resolver nameserver removal state

- A post-edit code review of the exact-token AWK filter found the nameserver branch tested `keep` without initializing it for each input record. AWK initializes an unseen variable to numeric zero, so the first unrelated nameserver line would be dropped even though its address did not match.
- Changed the branch to initialize `drop=0` for each `nameserver` record, set it only on exact address equality, and print when `!drop`. The overlap regression already requires unrelated `1.1.1.10` to survive removal of `1.1.1.1`.
- Parent SHA `487cbc6e19c8b53d22d5a2aae9f87fd1c5c9e66c` had WireGuard host #46591364980, Process #46591364905, AI #46591364921, other userland tests and XY-C1 all in progress at last poll. The corrected exact-head Actions are pending.

## 2026-12-01 — Remove only exact WireGuard DNS/search tokens on teardown

- `unset_dns()` used substring search for nameserver and search entries. Removing `1.1.1.1` could also remove the unrelated static resolver `1.1.1.10`; removing one configured search-domain substring discarded the complete search line, including unrelated domains.
- AWK now compares the nameserver's second field for exact equality and filters each domain token from `search` directives individually. Unrelated nameservers, search domains, options and other resolver lines remain.
- Extended the executable production-function regression with an overlapping nameserver and a combined search directive containing both configured and unrelated domains. Exact-head WireGuard/Process/AI checks are pending for this correction.
- Parent `ec97057843b6786b21504b9781aa03615deecc29`: WireGuard host #46591002769, Process #46591002748, AI #46591002825, MiniUPnP UDP/NFQUEUE/select #46591002977/#46591002863/#46591002830 and 802.1X #46591002828 PASS; XY-C1 #46591003110 remained IN_PROGRESS.

## 2026-12-01 — Remove WireGuard DNS command evaluation

- `parse_options()` classified DNS values with `if [ $? ]`; since both `[ "0" ]` and `[ "1" ]` are true, IPv4 servers, IPv6 servers and search domains were all placed in the nameserver list. The IPv4-only regular expression also misclassified IPv6.
- `set_dns()` interpolated config-derived values into `cmd()`, whose implementation is `eval`. A DNS/search field containing shell quotes and a semicolon could therefore execute a second root command during interface setup.
- Split comma-separated DNS values as data; classify colon-containing numeric/hex values as IPv6 servers, plain numeric/dot values as IPv4 servers, and domain-shaped values as search domains; reject characters outside these accepted forms. Publish resolver lines with fixed-format `printf` and quoted file redirection, returning the first write failure.
- Extend the extracted production regression to execute `set_dns()`, assert mixed IPv4/IPv6/search output and confirm a quote/semicolon/redirection payload remains inert. Parent SHA `006078b3f2d9e6b29b637a2993fffdba7b264fdb` exact Actions: #46590600712 MiniUPnP NFQUEUE SSDP packet framing regression=completed/success; #46590600670 Process lifecycle inventory - 006078b3f2d9e6b29b637a2993fffdba7b264fdb=completed/success; #46590600615 XY-C1 Firmware Validation=in_progress; #46590600652 MiniUPnP select descriptor bounds regression=completed/success; #46590600769 MiniUPnP UDP datagram receive framing regression=completed/success; #46590600563 AI handoff documentation contract=completed/success; #46590600506 802.1x event-loop signal and descriptor safety=completed/success; #46590600487 Redsocks lifecycle stability regression=completed/success.
- Exact-head WireGuard/AI/Process/XY-C1 checks for this security and compatibility slice are pending.

---

## 2026-12-01 — Correct the literal PID token in Redsocks staging path follow-up

- The first Redsocks fix commit attempt `8671dac2f21779de5850b9a49bfef3ba104a88f9` did not change source or checker: JavaScript's replacement-string semantics converted a replacement `$$` to a single `$`. The runtime test expected the same incorrect single-dollar path. This commit is explicitly superseded and is not considered a production fix.
- Rebuilt source, checker and the lifecycle test with callback replacements and asserted the literal `$$` token survives in all three files before commit. The corrected path is `.cn.zone.stage.$$.$attempt`.
- Exact Redsocks lifecycle/Process/AI checks are pending on the resulting SHA. No XY-C1 runtime coverage claim because the target disables Redsocks.

## 2026-12-01 — Include process identity in Redsocks country-zone staging names

- `redsocks_create_zone_stage()` used `.cn.zone.stage.$.$attempt`; the shell expands that to a literal dollar plus the retry number, not the process ID. Exclusive `mkdir` prevents symlink-following, but concurrent invocations and stale directories share one predictable 16-name namespace and can collide or exhaust bounded retries.
- Corrected the stage directory to `.cn.zone.stage.$$.$attempt`, retaining exclusive creation, restrictive umask and mode-0600 staging. Updated the checker so it no longer codifies the typo.
- Extended the actual lifecycle regression to capture both failed-download and successful-retry `wget -O` stage paths and require the current PID-qualified path. Existing checks still cover partial download cleanup, old firewall-policy preservation, retryability, no mktemp dependency and atomic cache publication.
- Parent SHA `77620e86b99aa8c064cb696ffeadb10459c2e7ec`: WireGuard host #46590145386, Process #46590145307 and AI #46590145312 PASS; XY-C1 #46590145324 IN_PROGRESS. Redsocks is disabled in the XY-C1 board config, so its script-level lifecycle workflow is the direct test.


## 2026-12-01 — Match WireGuard interface names exactly

- `is_wg_interface()` used unanchored, regex-based `grep $1`, but parser validation intentionally permits the upstream-supported `.` and `+` characters. A request for `wg.foo` could therefore match a different interface such as `wgXfoo`; `wg+1` could match `wgggg1`, and a substring could pass the existence gate.
- Fetch the interface inventory once, fail closed if `wg show interfaces` fails, normalize whitespace to line boundaries and use fixed-string exact-line matching. Extend the extracted production regression to assert positive exact matches, dot/plus false-positive rejection, substring rejection and an unavailable inventory.
- Parent SHA `fc90dc4216a9defe5bd4073c8599307132868fee` exact Actions at last poll: #46589898173 XY-C1 Firmware Validation=in_progress; #46589898036 AI handoff documentation contract=completed/success; #46589898172 MiniUPnP NFQUEUE SSDP packet framing regression=completed/success; #46589898160 WireGuard private configuration staging security=completed/success; #46589898082 Process lifecycle inventory - fc90dc4216a9defe5bd4073c8599307132868fee=completed/success; #46589898318 802.1x event-loop signal and descriptor safety=completed/success; #46589898155 MiniUPnP select descriptor bounds regression=completed/success; #46589898166 MiniUPnP UDP datagram receive framing regression=completed/success.
- Exact-head verification for this production and test change is pending; no XY-C1 result is inferred.

---

## 2026-12-01 — Preserve dots in valid WireGuard interface names

- `parse_options()` extracted the interface by piping the basename through `cut -d'.' -f1`. That truncated legal interface names such as `wg.foo` even though the filename validator explicitly permits internal dots and Linux permits them; the resulting interface did not match the requested config.
- Derive the interface from the resolved config path with shell parameter expansion and remove only the required trailing `.conf` suffix. Add an executable regression for `wg.foo.conf` and assert the resulting interface remains `wg.foo`.
- Parent SHA `dc63cbd985f79385e1d2cee8ee359865e72b55e3` exact push checks at last poll: #46589555866 XY-C1 Firmware Validation=in_progress; #46589555950 Process lifecycle inventory - dc63cbd985f79385e1d2cee8ee359865e72b55e3=completed/success; #46589555911 WireGuard private configuration staging security=completed/success; #46589555919 MiniUPnP UDP datagram receive framing regression=completed/success; #46589556040 802.1x event-loop signal and descriptor safety=completed/success; #46589555945 MiniUPnP NFQUEUE SSDP packet framing regression=completed/success; #46589556124 MiniUPnP select descriptor bounds regression=completed/success; #46589555893 AI handoff documentation contract=completed/success. WireGuard host, AI, Process and XY-C1 are being checked against that source SHA; Build/TRX/artifact remain unclaimed while XY-C1 is in progress.
- THIS commit is a focused source/test fix; exact-head host/AI/Process/XY-C1 verification is pending.

---

## 2026-12-01 — Quote WireGuard config-file redirection paths

- `parse_options()` quoted the config path in both existence checks but still used `done < $CONFIG_FILE` for the actual read. A valid `wg0.conf` under a parent directory containing spaces therefore undergoes shell word splitting/ambiguous redirection and cannot be loaded.
- Quote the loop redirection and add an executable production-parser regression which copies the same valid config beneath `config path with spaces`, resets parser state, and requires the interface, Address and SaveConfig values to remain unchanged. The test also pins the quoted redirection in the extracted source.
- Parent SHA `f6278635ddb64b44cf3d729ca51e8f3ea24da81d` exact push checks at last poll: #46589464780 MiniUPnP UDP datagram receive framing regression: in_progress; #46589464934 AI handoff documentation contract: in_progress; #46589465260 MiniUPnP NFQUEUE SSDP packet framing regression: completed/success; #46589464891 MiniUPnP select descriptor bounds regression: in_progress; #46589464936 802.1x event-loop signal and descriptor safety: completed/success; #46589464801 WireGuard private configuration staging security: completed/success; #46589464909 Process lifecycle inventory - f6278635ddb64b44cf3d729ca51e8f3ea24da81d: in_progress; prior production-source XY-C1 #46589088291 remained IN_PROGRESS at last observation.
- This follow-up has not yet run on an exact SHA; no new target-build or hardware result is claimed.

---

## 2026-12-01 — Extend WireGuard eval regression to every changed helper

- During correction of the failed route-parser workflow, extend the extracted source set beyond `parse_options()`, `read_bool()` and `ip_ro_line()` to include `get_min_rule_pref()`, `get_dev_ip()` and `get_ro_table_fwmark()`. Those fixed-variable helpers were also changed to remove eval, so checking only the route tokenizer would leave their safety contract unpinned.
- Make the AWK selector accept optional whitespace before each function brace, require exactly six complete production functions, and emit a direct extraction failure rather than falling through to a command-not-found/unset-variable error.
- Parent SHA `531719a1ef84789da6cf2396bb1b36c8a689d2d1` has the route-helper regression repair queued; exact host result is pending. This commit extends its static no-eval boundary across all six changed functions; no production source changed in this slice.

---

## 2026-12-01 — Fix WireGuard route-helper regression extraction

- The new production route parser is declared as `ip_ro_line(){` (without a space before the opening brace), while the test's AWK selector required exactly `ip_ro_line() {`. The extractor therefore collected only two functions and silently returned failure; because the test starts a separate Bash process, the workflow step's outer `set -e` did not make that failure fatal, and the first visible error was `ip_ro_line: command not found` followed by an unset `NET`.
- Make the selector accept optional whitespace and explicitly fail the test with a focused diagnostic unless all three production functions were extracted. This repairs the harness; it does not change route runtime behavior.
- Parent SHA `a72312dca0d8e0f60826e6b0d3a25390710be51b`: WireGuard host #46589088337 FAILED at the missing extracted route function; Process inventory #46589088426 PASS and AI handoff #46589088363 PASS. MiniUPnP select/NFQUEUE/UDP and 802.1x checks #46589088364/#46589088344/#46589088300/#46589088306 PASS. XY-C1 #46589088291 was IN_PROGRESS (Build/TRX/artifact not yet confirmed).
- Corrected exact-head WireGuard/AI/XY-C1 checks are pending; no L3/L4 result is claimed.

---

## 2026-12-01 — Remove remaining data-driven eval from wg-quick route helpers

- The WireGuard route-copy helper rebuilt positional fields as shell variables with `eval` (E2, E3, …), then used more eval to assign VIA/DEV/METRIC. The input comes from the routing table, so it should be parsed as data rather than reparsed by the shell.
- Replaced route parsing with bounded shell parameter extraction and literal assignments. Also removed eval-based writes to fixed internal variables WG_PREF, IP and TABLE; the only remaining eval in this script is the central command runner used to execute explicitly assembled operations and configured hooks.
- Added route parsing assertions for network/gateway/device/metric and a command-substitution-shaped device token. The test asserts the token is preserved literally and cannot create a sentinel file.
- Parent SHA `7818448bc5f81d6620102568a9c0e70d74b16e05`: WireGuard host #46588835130 PASS; Process #46588835202 PASS; AI #46588835023 PASS; XY-C1 #46588835015 IN_PROGRESS. Exact-head verification pending for this helper slice.

## 2026-12-01 — Validate WireGuard interface identifiers before command construction

- `wg-quick.sh` derives `INTERFACE` from the config filename, then interpolates it into privileged `cmd()` command strings that are evaluated by the shell. A crafted filename containing shell metacharacters could therefore become shell syntax; names outside Linux's 15-byte limit also produce invalid/ambiguous device operations.
- Parse the config extension with a shell case statement, quote filesystem existence checks, allow only conservative ASCII alphanumeric/underscore/dot/hyphen interface names, reject empty/dot aliases and leading dash, and enforce the 15-byte limit before config parsing or command execution.
- Extended the production parser regression with a `bad;touch.conf` filename and asserts that it is rejected while the earlier config-value sentinel stays intact. First host run #46588624681 failed because the test die() stub exited on this expected failure; the corrected fixture records the error instead. The allow-list was expanded to match upstream wg-quick `+`/`=` compatibility and an overlength-name case. Exact-head host/AI/XY-C1 verification is pending.
- Parent SHA `a5f2733f3fd8134a447811b41df5f89ac96305b9`: WireGuard host #46588422927 PASS, AI handoff #46588422919 PASS and Process inventory #46588422697 PASS; XY-C1 #46588423014 remained IN_PROGRESS.

## 2026-12-01 — Remove eval-based WireGuard config parser assignments

- `wg-quick.sh:parse_options()` evaluated config-controlled variable names and values to populate dynamic shell variables. These assignments were unused except by a commented diagnostic loop; config content is carried separately in `WG_CONFIG`. A crafted config value could close the generated assignment quote and execute shell commands as root.
- Removed the dynamic eval assignments and the dead eval-based variable dump. Config key/value extraction now uses quoted `printf`; the sole boolean caller sets fixed `SAVE_CONFIG` directly without eval. Normal Address, SaveConfig and peer passthrough behavior remain covered.
- Added an executable parser regression that injects shell redirection into an otherwise unknown peer setting, checks that a sentinel remains untouched, and verifies common settings/peer passthrough. Initial host run #46588014276 progressed past shell syntax but failed the parser fixture because the new grep-based value extractor was over-escaped and returned an empty SaveConfig value. Replaced the fragile regex with safe shell parameter expansion; corrected host/AI/XY-C1 results are pending.

## 2026-12-01 — Remove predictable resolver temporary file from wg-quick teardown

- `wg-quick.sh:unset_dns()` used root redirection into fixed `/tmp/resolv.tmp.conf`; a symlink planted in world-writable `/tmp` could redirect the resolver-cleanup write. DNS/search values were also concatenated into `eval` command strings and grep expressions.
- Use an exclusive PID-scoped directory under `umask 077`, mode 0700, and a private staged file. Filter all configured nameserver/search entries in one AWK pass with configuration values passed as data, then publish only after staging succeeds and remove the private directory.
- Added a regression that extracts and executes the production function, verifies filtering and preservation of unrelated resolver lines, tests a pre-planted symlink and confirms sentinel integrity, and checks that 32 occupied candidates fail closed with umask restoration. Added it to the dedicated WireGuard workflow.
- Parent SHA `6e7e9ca15d9711c1ba4b72495949bf172f6082ff`: Process lifecycle inventory #46587290016 PASS and AI handoff docs #46587290121 PASS; Process umbrella #46587289972 was IN_PROGRESS. Prior WireGuard host regression #46586639231 PASS on `8a7a1692ea5be220384592885bf81279e49d5dbd`. Resolver and current-source XY-C1 validation are pending on this commit.

## 2026-12-01 — Update WireGuard lifecycle fixture for mkdir-based key staging

- Process run #46586639411 failed at `wireguard_lifecycle.sh`: the production launcher had moved private-key staging from `mktemp` to a private directory allocated with `mkdir`, but the legacy lifecycle fixture still stubbed `mktemp` to capture the key path. This was a stale test harness, not a runtime source regression.
- Replaced the old mktemp stub with a narrow mkdir shim that records the candidate's `privatekey` child while delegating all other mkdir calls to `/bin/mkdir`. Existing lifecycle assertions continue to verify the file is removed after successful use and every rollback path.
- Exact parent SHA `8a7a1692ea5be220384592885bf81279e49d5dbd`: WireGuard host #46586639231, Process inventory #46586639324 and AI docs #46586639402 PASS; Process umbrella #46586639411 failed at the stale lifecycle fixture; XY-C1 #46586639335 was IN_PROGRESS. Rerun on this follow-up SHA required.

## 2026-12-01 — Remove unavailable mktemp dependency from WireGuard launcher

- `trunk/user/wireguard/wireguard.sh` required `mktemp` and invoked it to stage the private key, but the XY-C1 BusyBox board config has `# CONFIG_MKTEMP is not set`. This makes the configured target's WireGuard startup fail its required-command preflight when no external implementation is installed.
- Replaced the applet dependency with a bounded 32-slot PID-scoped exclusive-`mkdir` directory under `umask 077`; enforce directory 0700 and key file 0600, and remove both during normal cleanup and startup rollback. The caller now preflights `mkdir`/`rmdir`, not `mktemp`.
- Added a host regression which executes the production staging/cleanup functions, plants a symlink in the first candidate slot, checks modes and cleanup, and tests fail-closed exhaustion. Its first run #46586340641 reached the second test and exposed a candidate name using a literal dollar instead of the shell PID; corrected the production path to include `$`. Rerun on this follow-up is pending. The wg-quick test, Process inventory #46586340521 and AI handoff #46586340736 passed on parent SHA `8b8d26920fd211cc6a180c01b9aef344e3188e9e`; XY-C1 #46586340564 was IN_PROGRESS. No L3/L4 claim.
- Existing wg-quick private-config regression #46585986787, Process inventory #46585986777 and AI handoff #46585986848 PASS on parent SHA `61aa7b567144313495034f07230de2a0d2a884ff`; XY-C1 #46585986763 was IN_PROGRESS at last observation.

## 2026-12-01 — Protect WireGuard private-key staging from /tmp symlink and disclosure attacks

- `wg-quick.sh:set_config()` placed the complete stripped WireGuard configuration (including `PrivateKey`) at predictable `/tmp/${INTERFACE}.tmp.conf` with the inherited umask and truncating redirection. A permissive mode exposed private-key data to other local users; a pre-planted symlink in world-writable `/tmp` could redirect the root write.
- Target BusyBox disables `CONFIG_MKTEMP`. Use atomic PID-scoped `mkdir` candidates instead, under `umask 077`; enforce a 0700 directory and 0600 file, fail closed after 32 collisions, and remove staged data on both setconf success and failure.
- Added a shell regression that extracts and executes the actual production function, verifies symlink-collision handling, permissions, umask restoration, failure cleanup and exhaustion behavior. The first exact-head run #46585772773 failed before runtime assertions because the legacy-path grep matched a harmless comment mentioning the absent helper; narrowed the assertion to actual command syntax and removed that comment in this follow-up. Corrected host/Process/AI/XY-C1 results are pending on the follow-up SHA; no L3/L4 claim yet.
- IGMPproxy source compile correction remains separately tracked: exact host workflow #46584612451 PASS on `66936d135407f8c03bdcbdcc4fce07db37756472`; XY-C1 #46584612497 was IN_PROGRESS at last observation. AI handoff checkpoint #46584832918 PASS on docs descendant `7a7e2c429eca634b74fb93aa303d5b352c9da827`.

## 2026-12-01 — Correct IGMPproxy buildIfVc declaration and compile the patched daemon

- Exact XY-C1 run #46582206402 on `c786c0327c412a3d6a2588d434037778a33a4b98` failed in Build XY-C1: patch 101 added an `int buildIfVc(void)` declaration but left upstream's `void buildIfVc(void)`, producing conflicting declarations in `igmpproxy.h`; TRX and artifact steps were skipped. Later checker-only commits did not change this production patch.
- Replaced the upstream declaration instead of inserting a duplicate. Added a source-contract assertion that pins the exact `void`-to-`int` replacement and an actual checksum-pinned IGMPproxy 0.3 autoreconf/configure/production-source compile to the dedicated host workflow.
- Exact IGMPproxy run #46584612451 PASS on product-source SHA `66936d135407f8c03bdcbdcc4fce07db37756472`, including checksum-pinned patch application, autoreconf/configure, production daemon compilation, GNU89 ASan/UBSan boundary tests and source contract. AI handoff #46584612464 failed solely because the handoff heading did not contain the required contiguous literal `Mandatory handoff checkpoint`; the canonical heading is restored in this checkpoint follow-up. XY-C1 #46584612497 for the same product-source SHA remains IN_PROGRESS; Build/TRX/artifact are not yet claimed. FRP effective-UID slice is closed on descendant `06f05488fba4c02565909d2532a0be2a55e74d65`: FRP #46579807247, Process #46579807355 and AI #46579807012 PASS; XY-C1 #46579807194 Build/TRX/artifact PASS.

