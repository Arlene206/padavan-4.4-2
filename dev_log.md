## 2026-12-06 — Align DHCPv6 and WAN source contracts with staged cleanup helper

- Exact code tree `26b10ab0f49ea978abf3a87f0be68624b9a573b1` (retained by docs-only descendant `e9386ce01bd727e5e1a9b47094f674a480605fb0`): DHCPv6 config publication, DUID safe-file, hardware-identity errno and boolean-flag GNU89/ASan/UBSan test steps all PASS. Its final checker failed only because it searched for `config_file_unlink_staged(path)`; the actual helper declaration is `config_file_unlink_staged(const char *path)`.
- WAN DHCP callback tests on the same code tree all passed before its last source-contract step hit stale literals for raw `fdopen(fd, "w")` and `unlink(staged_path)`. Production deliberately uses the injectable `DHCP6C_CONFIG_FILE_FDOPEN(fd, "w")` wrapper and three bounded `config_file_unlink_staged(staged_path)` cleanup calls. Corrected only those workflow expectations; no production source or test logic changed in this checker follow-up.
- Exact `26b10ab`: AI handoff #47647171275 PASS, HTTPD #47647171223 PASS and MiniUPnP NFQUEUE #47647171324 PASS. DHCPv6 #47647171352 and WAN callback #47647171374 FAILED only at stale integration-checker strings after their compiled regression steps succeeded. Require exact-head reruns for both workflows.

## 2026-12-06 — Validate Firefly config directory before creating it

- \`run_itunes_with_enable_state()\` called \`mkdir("/etc/storage/firefly", 0755)\` and accepted \`EEXIST\` before the INI publisher performed its own no-follow parent validation. A symlinked \`/etc/storage\` could therefore redirect this preliminary privileged directory-creation side effect even though later config publication would reject the parent.
- Added \`firefly_config_directory_status()\` and \`firefly_config_directory_prepare()\` using \`lstat()\`, exact owner validation and rejection of group/world-writable directories. Startup now verifies \`/etc\` and \`/etc/storage\`, creates or validates the Firefly leaf, and only then proceeds to configuration publication.
- Added GNU89/ASan filesystem regression coverage for normal creation, owner mismatch, writable parent, final-component symlink and symlinked parent; extended the existing source-contract workflow to enforce preflight ordering and removal of raw \`mkdir(conf_path)\`. Exact-head Firefly host and XY-C1 firmware Actions pending; router hardware L4 NOT VERIFIED. Parent main: \`e9386ce01bd727e5e1a9b47094f674a480605fb0\`.

## 2026-12-06 — Verify DHCPv6 DUID bounds regression on exact commit

- Exact source SHA `2b6ca5d211816f08b4bad15eddffa07838fe57fa` completed DHCPv6 client configuration durability workflow #47646651820 with SUCCESS. Its integrated GNU89 AddressSanitizer/UndefinedBehaviorSanitizer DUID safe-file regression and source-contract assertions passed.
- RFC 9915 total DUID length is 3..130 octets; parser and safe-open file size limits were updated together. Firmware hardware L4 remains NOT VERIFIED.

## 2026-12-06 — Retry interrupted cleanup of staged DHCPv6 configurations

- DHCPv6 config staging bypassed the shared bounded cleanup helper: `fdopen()` failure, file flush/fsync failure and rename failure each called raw `unlink()` once, silently leaving a private stage behind if interrupted. `config_file_sync.h` already provides `config_file_unlink_staged()` with bounded EINTR retries and idempotent ENOENT handling.
- Routed all three cleanup paths through the shared helper and preserved the original operation errno. Added injectable `fdopen()`/unlink regressions for failed stream setup + FD closure, bounded cleanup retries after file sync and rename failures, and a persistent unlink error that must not replace the primary EIO. Exact-head DHCPv6 ASan/UBSan and source-contract Actions required.
- Parent main `5eb4922fa72ba50fee394d751ece41571a0b7826`: DNSMasq static-host directory/lifecycle workflow #47646774291 PASS; firewall branch gate #47646774286 PASS; HTTPD #47646774490, MiniUPnP select #47646774414/NFQUEUE #47646774338/UDP #47646774393, LAN bridge #47646774618, AP/router #47646774342, Samba #47646774368, miniupnpd atomic config #47646774287, Inadyn #47646774274, WAN DHCP callback #47646774336, WAN route #47646774441, AI #47646774329, process inventory #47646774433, workflow-size #47646774339 and 802.1x #47646774506 PASS. NVRAM #47646774208, XY-C1 #47646774349 and process umbrella #47646774404 were IN_PROGRESS at last read.

## 2026-12-06 — Reject symlinked or writable DNSMasq static-host directory components

- `fill_static_ethers()` previously ignored `mkdir_if_none("/etc/dnsmasq/dhcp", "755")`. That helper uses `stat()` while walking the path, so an existing symlink to a directory was accepted; the subsequent unique stage and atomic rename could publish DHCP host data through the redirected parent.
- Replaced the recursive helper call with two checked one-level directory preparations (`/etc` → `/etc/dnsmasq` → `/etc/dnsmasq/dhcp`). Each parent and result is verified with `lstat()`, required to be a directory owned by the effective service UID, and rejected if group/world writable. The gate runs before any staging file is opened; failures preserve the existing outputs.
- Added host filesystem regression coverage for a valid hierarchy, missing-path policy, writable directories, a final-component symlink and a symlinked parent. The DNSMasq source-contract workflow now pins validation-before-staging. Exact-head host Actions and XY-C1 Build/TRX/artifact are pending; physical-router L4 remains NOT VERIFIED. Parent main: `2b6ca5d211816f08b4bad15eddffa07838fe57fa`.
## 2026-12-06 — Correct DHCPv6 DUID total-length bounds to RFC 9915

- Review found `get_duid()` interpreted the RFC's 128-octet maximum identifier as the maximum total DUID size. It therefore accepted invalid 1- and 2-octet DUIDs and rejected legal 129- and 130-octet DUIDs. The safe-open path independently capped on-disk payload size at 128 bytes.
- RFC 9915 section 11.1 defines a DUID as a 2-octet type code followed by a 1..128-octet identifier, so the complete DUID is 3..130 octets. Added one shared length predicate and aligned both `get_duid()` and safe-open prefix+payload file-size bounds to it.
- Added GNU89 regressions for invalid 0/1/2 and 131/65535 values, valid 3/130 boundaries, a too-short 2-octet persisted DUID, the maximum legal 130-octet DUID, and a 131-octet on-disk payload. Adjusted the existing fixture to use a minimally valid 3-byte DUID; extended the DHCPv6 source contract.
- Parent `9ccf414cba51809839970896de800cb0604068f5`; LAN bridge #47646217914 PASS on `2f5896cb`. Firewall startup branch run #47646446254 was IN_PROGRESS before this change. Exact-head DHCPv6 ASan/UBSan and source-checker run pending. Firmware L3 verified on `50a42fe`; physical-router L4 NOT VERIFIED.

## 2026-12-06 — Pin firewall failure branch against unconditional WAN start

- Review of the broad firewall startup source contract found that it asserted `firewall_startup_status` is evaluated before `start_wan()`, but did not explicitly pin the branch relationship. That left a narrow fail-closed regression gap: moving the one `start_wan()` call outside the successful `else` branch could satisfy the old ordering assertion.
- Added an exact source contract requiring the only `wan_start_status = start_wan()` call to live inside the success branch, absent from the firewall failure branch, while the failure branch disables IPv4 forwarding. No product source changed.
- Exact `2f5896cb8d72f55bb7384afab728a712fa17c0fa`: LAN bridge #47646217914 PASS with GNU89/ASan/UBSan bridge and EINTR wait tests; MiniUPnP NFQUEUE #47646217938, select #47646217951, UDP #47646218000, HTTPD #47646217927, 802.1x #47646217891 and AI handoff #47646217837 PASS. XY-C1 #47645108979 on product source `50a42fe36957c60317ef6f0649f3819c1b385f08` has Build/TRX/artifact all PASS; L3 VERIFIED on that SHA, physical-router L4 NOT VERIFIED. This firewall workflow contract needs exact-head validation.

## 2026-12-06 — Require the Single-MAC WAN-readiness regression to execute

- The new `65cae68d` bridge source contract correctly pins VLAN2 create → record → guarded WAN-readiness accumulation and keeps that failure out of required LAN bridge setup. The exact LAN bridge workflow #47645935339 passed, as did the exact-commit HTTPD, MiniUPnP UDP/select/NFQUEUE, 802.1x and AI handoff jobs.
- Tightened one final test-source guard: it previously matched the single-MAC readiness test's function name, which could still match if a future edit removed its invocation from `main()`. It now requires the exact `test_single_mac_wan_vlan_provisioning_is_part_of_wan_readiness();` call, so the compiled GNU89/ASan/UBSan test must actually execute that policy case.
- XY-C1 #47645108979 on product source `50a42fe36957c60317ef6f0649f3819c1b385f08` has now completed successfully: Build, TRX verification and artifact upload all PASS on that same SHA. Firmware L3 is VERIFIED for that source; physical-router hardware L4 remains NOT VERIFIED. The new invocation-only checker commit needs its own exact-head LAN workflow result.

## 2026-12-06 — Pin Single-MAC CPU VLAN2 result into WAN readiness

- Review found a caller-coverage gap, not a confirmed production logic defect: the GNU89 bridge policy test covered `rc_bridge_init_wan_readiness_accumulate()` error precedence, and `init_bridge()` currently feeds the CPU VLAN2 creation result into `switch_wan_status`, but the source checker only required the VLAN2 operation to be recorded as optional. It would not catch a regression that removed the actual readiness accumulation.
- Extended `scripts/check_bridge_init_waits.py` to require router-mode Single-MAC VLAN2 create → bridge diagnostic record → guarded `switch_wan_status` accumulation in that order, and to ensure this WAN-only prerequisite is not incorrectly added to the required LAN bridge status. The existing helper error-precedence test is also pinned by the checker. Production code is unchanged.
- Validation baseline: exact MTD workflow #47645404337 PASS on `c8d4caf0552b8c4de8c0343df586f9c6ee9f0d91`; exact HTTPD #47645450105 PASS on `f324b8df1294daea7c0b615cae1519599425735d`, as did MiniUPnP UDP/select/NFQUEUE, 802.1x, AI handoff and workflow-size guard. New LAN bridge workflow requires exact-head validation. XY-C1 #47645108979 on product source `50a42fe36957c60317ef6f0649f3819c1b385f08` was still building; TRX/artifact pending. Firmware L3 for that source is not yet claimed; router hardware L4 remains NOT VERIFIED.

## 2026-12-06 — Align HTTPD Samba ACL trust-boundary check with checked reader

- Exact HTTPD run #47645191276 on main `54c83205402d93508f59a64731cbfc8703e4e924` passed its preceding storage/NVRAM/PPP/FTP and HTTPD policy checks, then failed at the Samba folder-writer contract: it still required exactly one direct `get_permission()` call and assignment, although the production writer now routes account lookups through `samba_read_acl_permission_status()` and propagates real metadata failures before publishing config.
- Updated only the HTTPD workflow contract to inspect a whitespace-normalized folder writer, require exactly one checked account ACL snapshot call, and reject direct account `get_permission()` calls in that writer. The Samba-specific workflow on the same parent passed (#47645191304).
- Concurrent MTD checker-order fix is `c8d4caf0552b8c4de8c0343df586f9c6ee9f0d91`; exact current MTD validation is pending. Hardware SMB/router L4 NOT VERIFIED.

## 2026-12-06 — Fix MTD source-checker declaration order

- Exact main `50a42fe36957c60317ef6f0649f3819c1b385f08` ran the MTD ASan/UBSan exact-read/NAND mapping regression, GNU89 policy regression, and atomic EEPROM file publication regression successfully. The final integration checker failed only with `UnboundLocalError`: `write_close = write_body` appeared before `write_body = function_body(...)`.
- Moved the existing write-function extraction immediately before close-result assertions and removed its later duplicate assignment. No source behavior or regression expectation changed.
- On descendant `54c83205402d93508f59a64731cbfc8703e4e924`, Samba #47645191304 PASS; HTTPD #47645191276 exposed a separate stale assertion expecting direct `get_permission()` rather than the new checked ACL reader. That is the next independent checker repair. Flash MTD ioctl cleanup #47645109031 PASS. Router hardware L4 NOT VERIFIED.

## 2026-12-06 19:54 CST (UTC+8) — Remove cross-step helper dependency from Samba checker

- Exact Samba run #47645032005 on `b8df7ba1` passed the GNU89 compile/regression stage, staging/service assertions, and fastpath checks. Its final ACL contract Python step failed with `NameError: function_body is not defined`; each YAML `run:` block is a separate Python process, so it cannot call the helper defined in the preceding step.
- Replaced those helper calls with step-local `str.split()` extraction bounded by the known C function signatures and unindented closing braces. The same errno/guest/user/staging/test assertions remain in place. This is another checker-only correction; exact-head Samba rerun pending.
- Concurrent MTD close-diagnostic correction `50a42fe3` is now main. Samba hardware L4 remains NOT VERIFIED; do not infer firmware L3 from an in-progress XY-C1 run.
## 2026-12-06 — Correct MTD close-failure diagnostic newline escapes

- A post-commit source read found three new MTD close-failure diagnostics contained two backslashes before `n` in the C source, which would print a literal backslash-n rather than terminate the log line.
- Corrected the source strings to use the normal C `\n` escape and hardened the Python integration checker to require the read/write diagnostic strings and reject doubled backslash escapes. The operation-status and errno behavior is unchanged.
- Exact parent `7509cb060fc5a66e983196d83b843b340a146090` had MTD read/mapping #47644876887, MTD ioctl cleanup #47644876777 and XY-C1 #47644876847 IN_PROGRESS. Fresh exact-head validation is required. Firmware L3 remains verified on `a67b4cb` and `ac7341e1`; hardware L4 NOT VERIFIED.

## 2026-12-06 19:47 CST (UTC+8) — Update Samba ACL writer contract for checked reader

- Exact Samba run #47644923699 on `79348afe` compiled and ran the host regression stage before failing in the older source checker. Its line-233 assertion still required `write_smb_conf_unlocked()` to call `get_permission()` directly and line 234 required assigning that raw result; the implementation now correctly routes account reads through `samba_read_acl_permission_status()` and keeps the underlying `get_permission()` call inside that checked helper.
- Updated the legacy workflow assertion to require exactly one checked per-account reader call and zero direct `get_permission()` calls in the writer. No product source or host test behavior changed. Exact-head Samba workflow rerun is required.
- The same `79348afe` libdisk share-list output safety workflow #47644923576 PASS. XY-C1 #47644923739 was pending at last read; prior XY-C1 #47644489772 on `39961a3b` was still building. Hardware SMB/WINS behavior and L4 NOT VERIFIED.
## 2026-12-06 19:42 CST (UTC+8) — Keep last-good Samba config on ACL metadata errors

- `write_smb_conf_unlocked()` consumed guest and per-user `get_permission()` results as ACL rights without distinguishing an absent folder record from a failed metadata read/parse. Duplicate/malformed records and EACCES/EIO could therefore be converted to right 0 and a fresh deny-all/partially denied config could replace the last-good smb.conf.
- Added an explicit status policy: valid rights pass; `-1/ENOENT` remains a no-grant deny; other errors and out-of-range results abort staged publication. Both guest and account call paths now release the folder/account lists, preserve errno, log the failure and reach the existing staged-file discard path.
- Added GNU89 host regression cases for normal rights, missing record, EACCES/EIO/EEXIST, unset errno and invalid rights, plus Samba workflow source contracts proving both ACL reads use the checked helper and the writer has no direct `get_permission()` call. Parent main: `2ff07be4221c7d2cd9490813328fcfbbafecb993`. Exact-head Samba host CI and XY-C1 are pending; hardware SMB/WINS L4 NOT VERIFIED.
## 2026-12-06 — Preserve MTD read/write failures reported by close()

- Review found both `flash_mtd_read()` and `flash_mtd_write()` ignored `close(fd)` and returned the preceding I/O status unconditionally. On Linux, close can report delayed I/O/flush errors; for a firmware/EEPROM MTD transaction, returning success despite a failed close hides the final device error.
- Added an explicit close-result status policy: successful reads now return `FLASH_MTD_READ_STATUS_CLOSE` (-7) on close failure; successful writes return `FLASH_MTD_WRITE_STATUS_CLOSE` (-8). If an earlier read/write operation failed, its status and errno remain primary and a secondary close failure is logged separately.
- Added GNU89 policy regressions for success, close-only failure, and primary-error precedence for both read and write. Extended the production source checker to require close-result handling in both functions. Exact-head MTD workflow pending.
- Concurrent parent `2ff07be4221c7d2cd9490813328fcfbbafecb993` corrected the AliDDNS lifecycle-checker selector after #47644489752 exposed a test-variable mismatch; the shell lifecycle suite and hostname-default regressions passed. Its exact-head AliDDNS #47644735594 and related docs/HTTPD/802.1x/MiniUPnP runs were still pending at last read. Firmware L3 remains verified on `a67b4cb` and `ac7341e1`; physical router L4 NOT VERIFIED.

## 2026-12-06 — Correct AliDDNS hostname-default regression source contract

- Exact parent `39961a3b9b7cac2622c8392173d123305e9c2e43`: AliDDNS push run #47644489752 reached shell syntax and every host regression; the new hostname-default lifecycle case itself passed. The final Python source contract then failed because its new assertion searched the API transport test variable (`test`) instead of the lifecycle test variable (`lifecycle_test`).
- Corrected only the checker’s test-source selector; all three injected backend-failure cases, logging assertions, in-memory `www` fallback and production source requirements remain unchanged. This is a validation-contract correction, not a product-source behavior change.
- On exact parent SHA, process inventory #47644489817 PASS; process inventory/lifecycle #47644489759 and XY-C1 firmware #47644489772 were IN_PROGRESS at last inspection. AliDDNS #47644489752 FAILED solely at the misplaced marker lookup after the lifecycle shell suite passed. Revalidate the corrected checker on the new exact main SHA; firmware hardware L4 remains NOT VERIFIED.

## 2026-12-06 — Make AliDDNS hostname-default persistence observable

- Startup defaults missing hostnames to `www` in memory for the current update run, but the three persistent writes (`aliddns_name`, `aliddns_name2`, `aliddns_name6`) called `nvram set` directly and silently discarded backend failures. This was inconsistent with the same file’s checked/logged default writes for interval and TTL.
- Replaced those direct calls with `aliddns_nvram_write_checked ... || :`. The fallback remains deliberately nonfatal after the in-memory variable is set, so a transient NVRAM write failure does not suppress the current DNS update; the checked writer now emits the backend error instead of hiding it.
- Added lifecycle coverage for successful writes, injected status-65 failures across all three keys, logging, and preservation of the current in-memory `www` value; the Python source contract pins assignment-before-persist and the explicit nonfatal fallback.
- Before this change: current main `b7972ae102e682c26b6516011d83cae1ad6590e1` had exact-head DHCPv6 #47643385826, AI #47643385412, file-size guard #47643385456, 802.1x #47643385425, MiniUPnP select #47643385506, NFQUEUE #47643385328, UDP #47643385365 and HTTPD #47643385330 all PASS. Production `ac7341e1` DHCPv6/WAN/NVRAM/process checks PASS and XY-C1 #47643303124 passed Build/TRX/artifact. Production `a67b4cb` XY-C1 #47642662373 and AliyunDrive QEMU/lifecycle #47642662402 also PASS. Frozen backup unchanged. Exact-head AliDDNS validation for this change pending; router hardware L4 NOT VERIFIED.

## 2026-12-06 19:19 CST (UTC+8) — Correct DHCPv6 cleanup checker delimiters

- The production DUID cleanup change is in `ac7341e170d9b2d64233517ecb2876d915e1337f`. A review of the added workflow checker found its Python `.split()` delimiters were over-escaped and would search for literal backslash sequences rather than the real C source boundaries.
- Replaced those delimiters with unique source sentinels (`duid_write_status = 0;` and `errno = duid_error;`) to isolate the two cleanup blocks without embedded newline/tab escape ambiguity. No production source or test expectation changed in this checker-only correction.
- On exact ac7341, DHCPv6 publication #47643303139 and the related regression matrix were IN_PROGRESS at last read; fresh exact-head validation is required. XY-C1 #47643303124 also remained IN_PROGRESS. Hardware L4 NOT VERIFIED.

## 2026-12-06 19:18 CST (UTC+8) — Report DHCPv6 DUID cleanup failures without losing the primary error

- Review of `start_dhcp6c()` found both DUID setup failure paths (`fdopen()` failure and short/failed `fwrite()`/`fclose()`) ignored the return value of cleanup `close()`/`unlink()`. A failed unlink could leave an incomplete file at `/tmp/dhcp6c_duid`; the caller did fail startup, but the leftover artifact and cleanup failure were not reported, making subsequent safe-file rejection difficult to diagnose.
- Both branches now capture cleanup statuses/errno, report non-ENOENT removal failures, and route the result through the shared `dhcp6c_duid_failure_errno()` policy so cleanup cannot replace the original operation error. The DHCPv6 publication workflow's source contract now verifies both paths; the shared DUID policy regression already covers primary-vs-cleanup errno precedence and runs under GNU89, ASan and UBSan.
- Parent main `a67b4cb0d1dba9899ea5fada914f25140d9b50d7`. Exact a67 AliyunDrive #47642662402 PASS (QEMU, lifecycle and source/RC); process inventory #47642662399 PASS; AI #47642662403 PASS; HTTPD #47642662407 PASS; 802.1x #47642662408 PASS; MiniUPnP NFQUEUE #47642662362, select #47642662386 and UDP #47642662392 PASS. XY-C1 #47642662373 remained IN_PROGRESS at Build, TRX/artifact pending. De576 AliDDNS #47642372114 and process inventory/lifecycle #47642372179 PASS. Exact-head DHCPv6 publication Actions pending. Router hardware L4 NOT VERIFIED.

## 2026-12-06 19:11 CST (UTC+8) — Exclude kernel threads and zombies from AliyunDrive executable inventory

- The AliyunDrive procfs fallback treated every same-UID PID with an unreadable `/proc/PID/exe` as UNKNOWN. On the root-run Padavan service this includes normal Linux kernel threads (PF_KTHREAD) and zombie/dead tasks, which have no userspace executable and must not poison a userspace daemon inventory.
- Extended the existing right-parsed `/proc/PID/stat` snapshot to capture state (field 3), flags (field 9) and starttime (field 22). `ald_pid_has_no_userspace_image()` skips Z/X tasks and PF_KTHREAD (`0x00200000`) before executable lookup in both procfs scanning and pidof-visible validation; all other inaccessible/malformed candidates remain UNKNOWN.
- When `pidof` returns only zombies/kernel tasks, the successful-output branch now reconciles the full procfs executable inventory and reports RUNNING only for a validated userspace image; an empty complete inventory returns confirmed ABSENT. Added synthetic kthreadd/zombie fixtures, normal fallback coverage, and zombie-only pidof regression plus checker contracts.
- Parent `de57648de059d86511c421155b3a868c172c0265`; on exact de576 process lifecycle #47642372092 PASS and AI handoff #47642372310 PASS; AliDDNS #47642372114 and process inventory #47642372179 remained IN_PROGRESS. XY-C1 #47642051642 on production source `4a498130` remained IN_PROGRESS at Build, TRX/artifact pending. Exact AliyunDrive workflow required. MIPS/uClibc runtime and hardware L4 NOT VERIFIED.

## 2026-12-06 19:08 CST (UTC+8) — Correct the new-lock retry test to avoid reading a missing file

- Exact 4a run #47642051513 proved the symlink, secrecy, oversized, multiline and valid-19 lock-reader cases passed, then failed with `AliDDNS new-lock cooldown split a pathname containing spaces`. The implementation correctly returns the dedicated missing-lock status before calling `cat`; the test's expected one read was stale and impossible for this branch.
- Updated the newly-created-lock case to require zero reads before creation, then retain the direct assertion that the full path containing spaces contains countdown `18`. The existing-lock branch still records exactly one `cat` invocation with one quoted path. This strengthens the expected no-read-before-create behavior without weakening path preservation.
- Exact 4a process-lifecycle workflow #47642051554 failed at the same embedded AliDDNS assertion; 4a XY-C1 #47642051642 was still building with TRX/artifact pending. The source-checker variable-order fix is in parent `fb69c7985ce0c5225b385ff108b8230a0cc4c3e3`; this test correction needs exact-head AliDDNS and process-lifecycle reruns. Hardware L4 NOT VERIFIED.

## 2026-12-06 19:07 CST (UTC+8) — Fix AliDDNS retry-lock checker ordering and expansion contract

- Main `4a4981304c91fabb089464f6bdc49ec6b3a7b787` corrected the retry-lock reader's two escaped shell parameter expansions after exact run #47641844191 failed the planted-symlink regression.
- Follow-up review found `scripts/check_aliddns_api_transport.py` referenced `lock_reader` before assigning it. If execution reached the source-contract block after shell tests, Python would raise `NameError`. Moved extraction before first use and added explicit assertions for the correctly expanded parent/basename plus rejection of literal backslash-prefixed forms.
- No test assertions were weakened and no production source changed in this checker correction. Exact-head AliDDNS, process lifecycle/inventory and XY-C1 workflows on 4a were still pending at inspection; this commit requires a fresh exact-head AliDDNS/source-checker run. MIPS/uClibc runtime and hardware L4 NOT VERIFIED.

## 2026-12-06 19:06 CST (UTC+8) — Fix retry-lock reader path expansion after the first host failure

- Exact SHA `356d419c95acfff8a11b11e24e53b8d1fa7ecd0b`: AliDDNS #47641844191 passed shell syntax and all preceding API/address/DNS/custom-script/lifecycle checks, then failed the new lock-read regression with `symlinked retry lock was not rejected explicitly`.
- Root cause: the generated helper had a backslash before each shell `${...}` parameter expansion. The quoted parent directory remained the literal text `${aliddns_lock_path%/*}`, so the reader rejected the unresolved directory before reaching the symlink-specific check. Removed those two backslashes; the parent directory and basename now expand normally, and the reader reaches its no-follow checks.
- No test expectations were weakened. The existing tests still require symlink rejection without target-content disclosure, reject oversized/multiline values, and accept a valid 19-minute countdown. Exact-head AliDDNS rerun required on this source correction.
- On exact 356d, AI handoff #47641844125 PASS; XY-C1 #47641844217 was IN_PROGRESS before Build/TRX/artifact; HTTPD, process-inventory and other regressions were still running when first inspected. MIPS/uClibc runtime and hardware L4 NOT VERIFIED.

## 2026-12-06 19:04 CST (UTC+8) — Fail closed when reading the existing AliDDNS retry lock

- Review of `aliddns_restart x` found the existing-lock fast path used only `[ -f "$relock" ]` followed by `cat "$relock"`. This follows symlinks before reaching the hardened lock writer. Because the writer explicitly supports sticky writable lock directories, another user could plant a symlink at the predictable lock pathname; a failed keeper start then read a root-readable target and copied its contents into syslog. The branch also accepted arbitrary regular-file contents and unbounded lengths as a countdown.
- Added `aliddns_restart_lock_read()` to validate the parent directory owner/mode/sticky policy, reject symlinks and special files, require a current-UID single-link regular file with no group/world write bits and at most three bytes, then accept only countdown values 0–19. Missing lock is a distinct status; unsafe/unreadable lock fails closed and prevents restart. The post-write log uses the already validated loop counter rather than rereading the path.
- Added lifecycle regressions for a planted symlink (including no target-content log disclosure), oversized and multiline contents, and valid value 19; extended the source checker. Parent main `b010b6dc887c23e451ddae16892c7c614e46fce8`; on exact ancestor b010, AliDDNS #47641358664 PASS, HTTPD #47641358660 PASS, AI handoff #47641358669 PASS, process inventory #47641358655 PASS, process lifecycle #47641358607 PASS, 802.1x #47641358672 PASS, MiniUPnP UDP #47641358640 PASS, NFQUEUE #47641358662 PASS and MiniUPnP select #47641358735 PASS. Exact d64 XY-C1 #47641236892 was still in progress at Build, TRX/artifact pending; exact 9c XY-C1 #47640600702 passed Build/TRX/artifact on that earlier production SHA. This new read-path change needs exact-head Actions; MIPS/uClibc runtime and hardware L4 NOT VERIFIED.

## 2026-12-06 18:59 CST (UTC+8) — Correct shell newline escapes in retry-dispatch regressions

- Follow-up to `d64b302d`: the new dispatch tests had double-escaped `printf` format strings, so they wrote literal backslash+n instead of a line terminator and the exact `x` comparison would fail. Corrected both test format strings to one shell printf newline escape.
- Replaced the dispatch checker’s escaped-newline substring test with anchored regular expressions that reject no-argument `aliddns_restart` calls in `aliddns_check()` or `aliddns_keep()`, while requiring both explicit `x` calls.
- No production source changed in this test-only correction. Exact-head AliDDNS run #47641236934 on d64 was still IN_PROGRESS when last fetched; XY-C1 #47641236892 also remained IN_PROGRESS with Build/TRX/artifact steps pending. These need fresh exact-head validation on this correction SHA.

## 2026-12-06 18:57 CST (UTC+8) — Route production AliDDNS recovery callers through bounded retry mode

- Follow-up to `9c44e3a5`: the new retry-counter normalizer/cooldown was implemented inside `aliddns_restart()`'s explicit `x` branch, but both real production failure callers invoked `aliddns_restart` without an argument. `aliddns_check()` (missing keeper) and `aliddns_keep()` (missing curl) therefore bypassed the increment, lock and bounded 19-minute cooldown and relaunched immediately. The earlier host test exercised `aliddns_restart x` directly but did not verify that production dispatch reached it.
- Changed both failure call sites to `aliddns_restart x`. Added runtime lifecycle regressions proving missing-keeper and missing-curl paths pass the explicit `x` selector; the source contract rejects regressions to the no-argument calls.
- Parent main `9c44e3a5f83bcba7ed403f392f8dc90a61b1a756`; exact-parent Actions on 9c: AliDDNS transport #47640600750 PASS, HTTPD #47640600809 PASS, AI handoff #47640600654 PASS, process inventory #47640600629 PASS, 802.1x #47640600700 PASS, MiniUPnP UDP #47640600688 PASS, NFQUEUE #47640600775 PASS and select #47640600726 PASS. XY-C1 #47640600702 was still IN_PROGRESS with Build/TRX/artifact pending at last inspection. This caller-wiring slice's exact-head Actions are pending; hardware L4 NOT VERIFIED.

## 2026-12-06 18:50 CST (UTC+8) — Clamp corrupt AliDDNS retry counters into the cooldown

- Review of `aliddns_restart()` found that its persistent `aliddns_renum` NVRAM value was passed unvalidated to unquoted `expr $aliddns_renum + 1`. Although the key is internally maintained, damaged or externally modified NVRAM could make `expr` fail or receive extra words; the resulting empty/non-numeric value then failed the numeric threshold comparison and skipped the 19-minute retry cooldown.
- Added a bounded normalizer that accepts only the canonical pre-backoff values 0, 1 and 2 (empty retains the old default 0). Any other value is logged and clamped to 2. A three-way case increments to 1, 2 or 3 without evaluating raw NVRAM as shell arithmetic; 3 forces the existing lock-file cooldown.
- Extended `aliddns_lifecycle.sh` with direct normalization cases (including whitespace, oversized digits, and shell metacharacters) plus an end-to-end `aliddns_restart x` test that confirms corrupt state writes counter 3, creates the 19-minute cooldown lock, and executes no injected command. Added source contracts and required test markers to `check_aliddns_api_transport.py`.
- Parent main `cca3008a3ce179350244126c59d620e2336ecb81`; this logical source/test/checker slice is committed in THIS COMMIT. AliDDNS Actions exact-head validation is pending. Storage hotplug #47639853769, HTTPD #47639853777 and AI handoff #47639950261 passed on ancestor `278bd8bc`/`cca3008a`. XY-C1 #47639227121 on production-source SHA `8201f145` had all host regression steps pass, Build in progress, TRX/artifact pending; the later documentation/checker-only XY run skipped firmware Build/TRX/artifact, so L3 remains NOT VERIFIED. Physical router L4 NOT VERIFIED.

## 2026-12-06 18:43 CST (UTC+8) — Match the mandatory handoff section heading

- Exact main `278bd8bc0058d6c80c307f1626e23fb546a38020`: AI handoff #47639853725 failed with `handoff missing required section: ## Exact first action for the next GPT`. The content existed, but its heading omitted the required words `the next`.
- Corrected only the heading to the validator's exact required section title. The prior commit already restored the full-tree one-atomic-main-commit, context-exhaustion, and mandatory conditional-checkpoint clauses.
- Exact-head AI rerun pending. USB storage #47639853769 and HTTPD #47639853777 are running; XY-C1 #47639853826 is at cache setup, Build/TRX/artifact still pending.

## 2026-12-06 18:41 CST (UTC+8) — Match the eject errno checker to the partition-header fallback

- Exact SHA `736ee48be1cf292db6b9ef8ab3c644e592b0d468`: USB storage hotplug #47639503172 failed only in `scripts/check_storage_safe_remove.py`'s source-order requirement for `storage_stage_ejected_partitions()`. The checker required the literal `saved_errno = EIO;`, but the implementation correctly differentiates an absent `/proc/partitions` header as EINVAL and a malformed inventory after a valid header as EIO via `saved_errno = header_seen ? EIO : EINVAL;`.
- Relaxed only the source assertion to accept either the common EIO fallback or this explicitly classified header-sensitive EIO/EINVAL fallback for the partition collector. Ordering, EINVAL parse classification, ENOMEM allocation classification, read/close errno capture and restored errno assertions remain mandatory.
- This is a checker correction; no production code changed. Exact-head storage hotplug GNU89/source regressions must rerun. Exact 736 HTTPD #47639503095 and workflow syntax validator #47639503166 passed; AI docs on 70af #47639623774 failed the literal cross-session governance phrase, restored in `ddd03e4d` and awaiting rerun.

## 2026-12-06 18:40 CST (UTC+8) — Restore exact atomic-main and context-exhaustion handoff rules

- Exact SHA `70af0618ab27ee86140d6806165a66a0dc2b3c0c`: AI handoff #47639623774 passed the checkpoint phrase after the preceding correction, then failed the next checker gate because `SESSION_HANDOFF.md` lacked the literal `one atomic main commit` and `Before context exhaustion` requirements.
- Restored both in the cross-session execution section, including full-tree creation and non-forced expected-SHA update. This is a documentation-only correction; no production or workflow file changed.
- The AI handoff check therefore remains FAIL on 70af until the exact-head rerun. Prior 736 HTTPD #47639503095 and YAML validator #47639503166 passed; USB storage hotplug #47639503172 was still pending at last status read.

## 2026-12-06 18:39 CST (UTC+8) — Restore the mandatory handoff accuracy-checkpoint clause

- Exact SHA `736ee48be1cf292db6b9ef8ab3c644e592b0d468`: AI handoff #47639503173 failed `scripts/check_ai_handoff_docs.py` because `SESSION_HANDOFF.md` omitted the exact required sentence `The checkpoint is mandatory; a document edit is conditional.`. The preceding workflow-only change had shortened the checkpoint section and dropped this governance clause.
- Restored the literal sentence and clarified that each session inspects live main/exact-head CI but makes no no-op documentation commit when the checkpoint facts and first action remain accurate. No firmware or workflow source changed.
- On 736ee48, YAML validator #47639503166 PASS, HTTPD #47639503095 PASS and workflow-size guard #47639503179 PASS; USB storage hotplug #47639503172 remained IN_PROGRESS. The AI documentation failure is repaired in this commit and needs exact-head rerun.

## 2026-12-06 18:37 CST (UTC+8) — Restore YAML indentation of errno-order assertions

- The initial multi-line correction in `2be53aebefcb8a0489a17ffecca9d182ed3cc91e` replaced the stale lock-order assertion but left the continuation lines with insufficient YAML block indentation. Exact workflow runs HTTPD #47639365212 and storage-hotplug #47639364146 ended as failures with zero jobs; these are workflow parse failures, not source/test assertion failures.
- Replaced the entire assertion region with six consistently ten-space-indented Python statements in both `.github/workflows/httpd-security.yml` and `.github/workflows/storage-hotplug-stability.yml`. The contract explicitly checks errno snapshot → unlock → retry → errno restore.
- No firmware source changed. Exact workflow/validator reruns and XY-C1 check required on this follow-up SHA. Hardware L4 NOT VERIFIED.

## 2026-12-06 18:36 CST (UTC+8) — Align storage CI with physical-eject errno snapshot order

- Exact main `91203969c54a8c43c69c39735405db40a439c5f4`: USB storage hotplug #47638998915 failed in the full caller-graph test at Python line 217; HTTPD #47638999014 failed in “Verify storage safe-eject failure gates spindown” at Python line 73. Both failed at the same stale contract: expecting `file_unlock(storage_lock)` before the first result gate.
- The public wrapper fix in `2872b83a8e8402d5139849c34ca017802e026edd` intentionally snapshots the locked operation errno before unlock, then unlocks, schedules retry, and restores errno. The old assertion contradicted that required save-before-cleanup ordering; the observed failures were stale CI assertions, not a demonstrated source/runtime defect.
- Updated both copied workflow assertions to verify snapshot → unlock → retry → restore. No production source changed in this test-only correction.
- Parent main `8201f145020e1e0b1f4bf44c93ca6643d3fb1744` already includes the later physical-eject inventory normalization `8201f145020e1e0b1f4bf44c93ca6643d3fb1744`: swap, partition and mount snapshots now classify parse/open/allocation/read/close errors deterministically, with EINVAL/ENOMEM/EIO fallback as appropriate. Exact USB storage #47639227032, HTTPD #47639227074 and XY-C1 #47639227121 were IN_PROGRESS at handoff; this correction requires fresh exact-head reruns. Hardware L4 NOT VERIFIED.

## 2026-12-06 18:31 CST (UTC+8) — Preserve physical-eject errno across lock release and retry scheduling

- The storage errno series added first-error preservation to safe remove (`1ab8d649`), physical eject (`3a7af8c1`), and per-disk unmount (`2e80077c`). Review of the public `umount_ejected()` caller found one remaining boundary: `umount_ejected_locked()` correctly returned with the operation errno, but the wrapper unlocked the storage lock and queued a retry before returning, so descriptor cleanup or retry-marker NVRAM writes could overwrite errno while status stayed `-1`.
- Snapshot the failing operation errno immediately, release the lock, schedule the retry, then restore the saved errno. Successful cleanup behavior is unchanged.
- Extended `check_storage_safe_remove.py` to require save → unlock → retry → restore ordering. Existing GNU89/ASan/UBSan policy test still covers first-error precedence and errno-less EIO. No local firmware checkout is available to execute the host workflow locally.
- Exact 1ab8 storage hotplug #47638261620 and process lifecycle #47638261771 passed; XY-C1 #47638261798 was still building at last inspection. On parent `2e80077c41b64f1ce0775be90756d92ffb946996`, storage hotplug #47638748383, Process lifecycle #47638748459 and XY-C1 #47638748326 were pending/in progress. This source commit's exact-head host and XY-C1 validation is pending; hardware L4 NOT VERIFIED.

## 2026-12-06 UTC — Correct the start_wan aggregation regression count after APCLI recovery

- Exact SHA `8448cac09fc1e2304a167394cc3e5d3826078fbe` passed WAN-route #47637685714 (including `check_wan_firewall_status.py`'s IPoE APCLI recovery contract), WAN IPv4 #47637685485 and AI handoff #47637685546. XY-C1 #47637685527 and process-lifecycle #47637685552 both stopped at `scripts/check_modem_wan_start_status.py:702`: its literal expected aggregate call count remained 56.
- Independently counted the C-aware `start_wan(void)` body against the same `vlan_result`/`rc_first_service_start_status` regex: 57 matches. The new IPoE APCLI failure recovery contributes exactly one new aggregate result. Update the checker expectation and comment to 57; production code is unchanged by this follow-up.
- Parent SHA `8448cac09fc1e2304a167394cc3e5d3826078fbe`; exact checker reruns and XY-C1 build/TRX/artifact are pending. Hardware L4 NOT VERIFIED.

## 2026-12-06 18:04 CST — Preserve UNKNOWN in the legacy PDNSD status hook

- The final legacy `pids()` call in `web_ex.c` was inside the registered `pdnsd_status` ASP hook. `pids()` deliberately treats incomplete procfs inventory as present for fail-closed launch guards; a status hook must instead return the tri-state projection so an inventory failure cannot be displayed as RUNNING.
- Changed the hook to `httpd_process_status_code(pids_presence("pdnsd"))` and extended the existing HTTPD Security source contract to require this mapping and reject legacy `pids()`. The default `Shadowsocks.asp` does not currently call `pdnsd_status`; this keeps the registered legacy hook safe without claiming a current page/UI change.
- Parent main SHA `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`; resulting SHA: THIS COMMIT. Exact HTTPD/AI/workflow-size/XY-C1 validation pending. PPP WAN regression and full HTTPD suite passed on parent `f481bb85f7d8193da7429e56e7c50f8c2d0b3cf5`; its XY-C1 #47636385017 was still in progress. Hardware L4 NOT VERIFIED.

## 2026-12-06 UTC — Align radio aggregate assertions with main/guest/APCLI/WDS coverage

- Wireless #47634186280 on source SHA 5f44539161a30d6edcfccabbb488319b1a4efc3a compiled and ran the expanded seven-slot C policy test successfully, but the following Python contract step failed because it still required the former WDS-only loop (i=3..6) and the old “WDS3 at index six” comment.
- The runtime loop now intentionally covers every production position 0..6, including main AP, guest AP, AP-client and WDS0–WDS3. Updated the checker to assert the new all-slot loop and exact seven-entry aggregate call; no production source behavior changed.
- On 5f445391, AI handoff #47634186331 and workflow-size #47634186281 passed. XY-C1 #47634186261 remains in progress; the source-equivalent MLME build #47633450798 on 7a56680 is still in progress at Build. The later 52d2567 XY run completed successfully with Build/TRX/artifact skipped (test/workflow/docs-only delta), so it is not L3 evidence. Hardware L4 NOT VERIFIED.

## 2026-12-06 UTC — Cover all seven radio interface positions as sole active VIFs

- Corrected Wireless #47633945311 on 52d25677c3299ad354c088962e941c5d081c7274 now PASS: GNU89 policy build/runtime, updated seven-slot assertion and both-band VIF array contract all succeeded. AI handoff #47633945278 and workflow-size #47633945270 also PASS.
- Tightened the aggregate regression to exercise all seven production positions as the sole known-UP interface: main AP, guest AP, AP-client and WDS0–WDS3. This closes missing primary/guest/APCLI coverage while retaining each WDS case.
- Removed a duplicate copy of the seven-interface source contract from the Wireless workflow; the single retained check asserts all 14 2.4/5 GHz interface constants.
- XY-C1 #47633945310 on 52d25677 remains in progress at dependency installation; the source-equivalent MLME production build #47633450798 on 7a56680 remains in progress at Build. No fresh L3 claim for MLME display change. Hardware L4 NOT VERIFIED.

## 2026-12-06 UTC — Repair the seven-VIF wireless aggregate source contract

- The seven-slot C regression compiled and ran successfully in Wireless #47633780093 on 04f764767d70c887d48c291e7bf644aad4ab4da9, but the following static contract failed because it still asserted the old “main AP down” / “WDS0 active” four-snapshot fixture. The failure was in stale test expectations, not production behavior or the new C runtime test.
- Updated the source contract to check the WDS0–WDS3 loop and seven-snapshot call, and extended the board-guard step to verify all seven exact VIF identifiers appear in both 2.4 GHz and 5 GHz production arrays.
- AI handoff #47633780043 and workflow-size #47633780063 PASS on 04f7647. The corrected Wireless rerun is pending. The WDS selector XY-C1 #47632605309 is L3 PASS; MLME LED source XY-C1 #47633450798 remains in progress at Build on 7a56680. Hardware L4 NOT VERIFIED.

## 2026-12-06 UTC — Exercise all seven wireless VIFs in the aggregate regression

- The WDS selector firmware source is now L3 verified: exact XY-C1 run #47632605309 on e1c9598829175dd731116ad6b4f8bf076d00b4fc completed Build XY-C1, TRX verification and artifact upload PASS. Artifact #15980399215 is 12,953,769 bytes, digest be6d4dccbff6e1b931722034f85d6a211df9f9d89eedbbe20cfb1a61a9a03d1e. This evidence applies to the WDS selector source, not the later LED-display change.
- The MLME display accessor source fix passed exact Wireless #47633450791 on 7a56680cef167907a6422c32f5e811c8c7427e41; its GNU89 host regression covers fail-closed display projection and the source contract ties both accessors to rc.c LED_SW2G/LED_SW5G.
- Expanded aggregate host regression to test each of the seven main/guest/APCLI/WDS0–WDS3 positions as the sole UP VIF, and extended the workflow contract to ensure both band arrays contain every expected interface.
- XY-C1 #47633450798 on 7a56680 remained in Build at last inspection; no L3 claim for the MLME display source yet. Hardware L4 NOT VERIFIED.

## 2026-12-06 UTC — Make MLME display and front-panel state use all-VIF snapshots

- Caller review found a remaining WDS-only false-OFF path: legacy is_radio_on_wl()/is_radio_on_rt() required the primary AP interface to be UP before reading MLME state, although the checked wireless_radio_power_status() already aggregates main, guest, APCLI and WDS0–WDS3. rc.c consumes these booleans for LED_SW5G/LED_SW2G, so WDS1–WDS3-only operation could show an OFF LED while the MLME radio was ON.
- Both MLME display branches now use the checked all-VIF status API and a fail-closed boolean projection. Non-MLME branches retain their current all-VIF OR semantics. Added GNU89 policy regression for ON/OFF and positive/negative query errors, plus a Wireless source contract linking both accessors to the actual LED consumer.
- Previous main 119b8b2122223ca892aefbc2bba1d05899fed377 had Wireless #47632956039 PASS, AI handoff #47632956050 PASS and workflow-size #47632956125 PASS. Its XY-C1 #47632956088 passed overall with firmware Build/TRX/artifact SKIPPED (docs/workflow-only delta). WDS source XY-C1 #47632605309 on e1c9598829175dd731116ad6b4f8bf076d00b4fc remained IN_PROGRESS at Build; do not claim WDS L3 yet. Current source/hardware validation pending; L4 NOT VERIFIED.

## 2026-12-06 UTC — Complete Wireless WDS lookup PR coverage and restore full handoff contract

- Exact AI handoff run #47632776603 on e45b1ebe9eca3c1c33e05b467bc5992c01d7fe35 failed because SESSION_HANDOFF.md still lacked the required cross-session mandate and checker-recognized section headings. This checkpoint restores the exact required headings and complete mandate/checkpoint wording.
- Wireless all-VIF lookup paths already triggered push validation, but pull_request filters and the static workflow path-contract tuple omitted rtutils.c, wlan_ifname_lookup_policy.h and wlan_ifname_lookup_policy.c. Added those paths symmetrically so future PRs cannot skip the regression.
- WDS host regression #47632337617 PASS on source-equivalent tree 506c2784e71d75adb547aa4ff21f9360d37f7465. XY-C1 #47632605309 was still building on e1c959; WDS L3 is not yet claimed. Hardware L4 remains NOT VERIFIED.

## 2026-12-06 UTC — Restore cross-session execution and required handoff sections

- The exact AI handoff contract run #47632776603 on `e45b1ebe9eca3c1c33e05b467bc5992c01d7fe35` passed the mandatory checkpoint wording but then failed because a concurrent handoff rewrite had removed `# Cross-session execution mandate` and the four required level-two section headings.
- Restored `## Current repository state`, `## Active task`, `## Verification boundary`, `## Exact first action for the next GPT`, and the cross-session execution mandate. The checkpoint remains mandatory; a document rewrite is conditional on accuracy.
- XY-C1 run #47632605309 remains IN_PROGRESS on `e1c9598829175dd731116ad6b4f8bf076d00b4fc`, currently at Build XY-C1; TRX and artifact upload have not run yet.

## 2026-12-06 UTC — Restore mandatory end-of-session handoff checkpoint

- Exact AI handoff run #47632605436 on `e1c9598829175dd731116ad6b4f8bf076d00b4fc` failed because a concurrent handoff rewrite removed the required statement that the checkpoint is mandatory and document edits are conditional.
- Restored the mandatory checkpoint section with the exact required contract language. No source behavior changed.
- WDS radio-control host regression #47632337617 passed on `506c2784e71d75adb547aa4ff21f9360d37f7465`. XY-C1 run #47632605309 is in progress on `e1c9598829175dd731116ad6b4f8bf076d00b4fc`; Build/TRX/artifact are not yet verified.

## 2026-12-06 UTC — Correct WDS interface lookup regression and add XY-C1 coverage

- The main-branch WDS radio-control slice (fix commit b8e77570e20f77b503aec49a992c936b4323947b, followed by test commit 2413fccb81f07233902e1f036d3680fc2bed0bf8) extends shared find_wlan_if_up() selection to main, guest, AP-client and WDS0–WDS3 interfaces on each supported band.
- Exact Wireless run #47632288773 failed only in test_null_entries_are_skipped: the selector correctly skips a NULL slot before invoking the probe callback, so an active wds2 produces one callback, not two. The assertion is corrected; production selection behavior is unchanged.
- The XY-C1 workflow path filter omitted the production rtutils.c object and its lookup-policy header. Add those paths plus the shared host-test path, and add detector coverage proving production paths require firmware validation while the test-only path remains host-only.
- Wireless/XY-C1 exact-head verification for this follow-up is pending. Do not claim L3 until Build XY-C1, TRX verification and artifact upload all PASS on the same production SHA. Hardware L4 remains NOT VERIFIED.

## 2026-12-06 UTC — Make radio control find WDS1-WDS3-only interfaces

- Follow-up review of the radio false-OFF fix found that `wireless_radio_power_status()` now aggregated all seven VIFs, but `find_wlan_if_up()` in shared `rtutils.c` still searched only main, guest, AP-client and WDS0. On WDS1/2/3-only operation, the radio could be detected ON while MLME RadioOff control had no target interface and silently skipped.
- Expanded both band lists to main, guest, APCLI and WDS0-3. Added testable `wlan_ifname_find_first_up()`; `find_wlan_if_up()` now shares the seven-interface order with the state snapshot.
- New GNU89 host regression covers primary-interface priority, each WDS-only case, WDS3 as the last candidate, no active interface, NULL inputs and NULL entries. Added the source/header/test to the Wireless workflow's path filters.
- First exact run #47632288773 exposed an incorrect test expectation (NULL entries are skipped without invoking the probe); corrected the count in `506c2784e71d75adb547aa4ff21f9360d37f7465`. Exact Wireless run #47632337617 then PASS, including the new test step.
- XY-C1 previously passed on `58061d724a41bd5e51f0ea3d1cd4b8b241c51729` (#47631492078), before the shared `rtutils.c` change. Found XY-C1's push path filter omitted `rtutils.c` and the new helper; the follow-up workflow change adds these paths and should trigger a firmware validation for the current source snapshot. Do not mark L3 until exact-current-SHA Build, TRX and artifact upload pass.

## 2026-12-06 UTC — Sanitize PPP peer DNS without taking the WAN down

- `ipup_main()` previously copied PPPD's peer-controlled `DNS1`/`DNS2` into the runtime WAN DNS tuple with unchecked formatting; malformed values could enter resolver state and oversized input could be truncated.
- `050ef2886b9c53952f847e94e849b92b4157b3b7` introduced `ppp_wan_ipup_dns_build()`, strict IPv4 validation, duplicate suppression and bounded output. Its first caller policy aborted PPP ip-up on malformed optional DNS; review corrected that behavior in `fa632c5481caa1a84c1cf2b74d17613e40e14e17`: malformed entries are dropped individually, any valid sibling remains, and PPP interface/address/route setup continues. The existing resolver fallback handles an empty peer list.
- GNU89 regressions cover absent/optional values, duplicate servers, malformed/non-IPv4 values, zero/out-of-range values, leading whitespace, tab/newline injection, retention of a valid sibling and exact output bounds. Checker-only `88453ae2ff0384c0e4309ad611a910096e81c7e8` asserts that the EINVAL warning branch has no early return.
- Exact `fa632` WAN DHCP callback #47630269143 PASS, including PPP IPv4 callback compile/run; PPP options #47630269056, Process lifecycle #47630269062, Process inventory #47630269021, NVRAM #47630269091, HTTPD #47630269012, VPN server #47630269036, WAN route #47630269086, AP/router #47630269106, IPv6 #47630269070, workflow-size #47630269140 and AI handoff #47630269082 also PASS. XY-C1 #47630269064 completed PASS: Build XY-C1, TRX verification and artifact upload all succeeded. L3 is verified for the PPP peer-DNS source SHA fa632c5481caa1a84c1cf2b74d17613e40e14e17.

## 2026-12-06 UTC — Correct the Shadowsocks probe-guard source assertion

- Review of the generated HTTPD inline Python found that the new guard assertion had escaped newline/tab literals twice, so it would compare backslash characters instead of the C source's actual whitespace.
- The assertion now builds the expected C indentation and line separator from `chr(9)` and `chr(10)`. This is a checker-only correction; the process-probe short-circuit source is unchanged.
- Exact-head HTTPD Security remains to be checked before considering the optimization slice complete.

## 2026-12-06 UTC — Short-circuit confirmed Shadowsocks status probes

- After tri-state aggregation was introduced, the status hook queried all six alternative proxy processes on every page load, even when an earlier probe had already confirmed RUNNING. Each query scans process inventory, making the normal active-service path do unnecessary repeated `/proc` work.
- The hook now skips later probes after RUNNING is confirmed. ABSENT and UNKNOWN do not stop the scan, so a later confirmed-running alternative still wins and incomplete inventory is not mistaken for absence.
- HTTPD Security source integration asserts all five guards; the existing GNU89 policy regression covers RUNNING dominance and UNKNOWN/ABSENT aggregation. Exact-head Actions pending.

## 2026-12-06 UTC — Preserve UNKNOWN in DNS Forwarder WebUI status

- `dnsforwarder_status_hook()` used the legacy Boolean `pids()` adapter, so a failed process inventory appeared as confirmed RUNNING. The `dns-forwarder.asp` page styled every nonzero value green despite its Unknown text fallback.
- The hook now maps `pids_presence("dns-forwarder")` to RUNNING=1 / ABSENT=0 / UNKNOWN=-1. The page renders UNKNOWN neutrally and uses green only for confirmed RUNNING.
- HTTPD Security asserts the hook/page pair and path-filter coverage in addition to SCUT/MentoHUST, Shadowsocks, SmartDNS, Adbyby, ZeroTier, DDNSTO, FRPC/FRPS and AliyunDrive. Exact-head Actions pending.

## 2026-12-06 UTC — Preserve UNKNOWN in AliyunDrive WebUI status

- `aliyundrive_status_hook()` serialized legacy `pids()`, which converts process-inventory UNKNOWN into a positive Boolean. The AliyunDrive page displayed the text Unknown but colored the status green for every nonzero code.
- The hook now maps `pids_presence("aliyundrive-webdav")` to RUNNING=1 / ABSENT=0 / UNKNOWN=-1. `Advanced_aliyundrive.asp` styles UNKNOWN neutrally and reserves green for confirmed RUNNING.
- HTTPD Security checks the hook/page contract and event path filters. Exact-head Actions pending.

## 2026-12-06 UTC — Preserve UNKNOWN in FRP client/server status

- Both `frpc_status_hook()` and `frps_status_hook()` used legacy Boolean `pids()` results, while `Advanced_frp.asp` displayed unrecognized values with a green status label.
- Both hooks now map `pids_presence()` through the shared RUNNING/ABSENT/UNKNOWN adapter. Their two page renderers now reserve green for confirmed RUNNING, warning for confirmed ABSENT and neutral styling for UNKNOWN.
- HTTPD Security checks both hooks, both renderers and path-filter coverage. Exact-head Actions pending.

## 2026-12-06 UTC — Preserve UNKNOWN in DDNSTO WebUI status

- `ddnsto_status_hook()` used legacy `pids()`, mapping process-inventory failure to a positive status. `Advanced_ddnsto.asp` consequently colored Unknown green.
- The hook now maps `pids_presence("ddnsto")` to RUNNING=1 / ABSENT=0 / UNKNOWN=-1. The page uses neutral styling for UNKNOWN and green only for confirmed RUNNING.
- HTTPD Security asserts the DDNSTO hook/page pair and path-filter coverage alongside SCUT/MentoHUST, Shadowsocks, SmartDNS, Adbyby and ZeroTier. Exact-head Actions pending.

## 2026-12-06 UTC — Preserve UNKNOWN in ZeroTier WebUI status

- `zerotier_status_hook()` used the legacy Boolean `pids()` adapter, so a failed process inventory appeared as a confirmed running ZeroTier daemon. `Advanced_zerotier.asp` colored all nonzero states green despite displaying Unknown for an unrecognized value.
- The hook now maps `pids_presence("zerotier-one")` to RUNNING=1 / ABSENT=0 / UNKNOWN=-1. The page uses a neutral label for UNKNOWN and reserves green for confirmed RUNNING.
- HTTPD Security now verifies the ZeroTier hook/page pair and workflow path coverage alongside the earlier status contracts. Exact-head Actions pending.

## 2026-12-06 UTC — Preserve UNKNOWN in Adbyby WebUI status

- `adbyby_status_hook()` serialized the legacy Boolean `pids()` result, which made an unreadable process inventory look like a confirmed running daemon. `Advanced_adbyby.asp` rendered every nonzero result green despite its Unknown text fallback.
- The hook now maps `pids_presence("adbyby")` to RUNNING=1 / ABSENT=0 / UNKNOWN=-1. The page renders UNKNOWN neutrally and uses green only for confirmed RUNNING.
- HTTPD Security now asserts the Adbyby hook, renderer and path-filter coverage in addition to the earlier SCUT/MentoHUST, Shadowsocks and SmartDNS paths. Exact-head Actions pending.

## 2026-12-06 UTC — Preserve UNKNOWN in SmartDNS WebUI status

- `smartdns_status_hook()` used legacy `pids()`, which turns a failed process inventory into a positive Boolean. The SmartDNS page treated every nonzero status as green Running despite showing the text Unknown for unexpected values.
- The hook now maps `pids_presence("smartdns")` to RUNNING=1 / ABSENT=0 / UNKNOWN=-1. The page uses a neutral label for UNKNOWN, warning for confirmed ABSENT and green only for confirmed RUNNING.
- HTTPD Security now compiles the tri-state policy regression and asserts the hook, renderer and path-filter coverage for `Advanced_smartdns.asp`. Exact-head Actions pending.

## 2026-12-06 UTC — Preserve UNKNOWN in Shadowsocks aggregate status

- The Shadowsocks status hook used the fail-closed Boolean `pids()` adapter across six alternative proxy processes. An unreadable process inventory could stop the scan early and be rendered as confirmed Running. dns2tcp and dnsproxy status used the same Boolean adapter.
- Added a tri-state reducer: any confirmed RUNNING candidate wins; ABSENT is returned only when every candidate is confirmed absent; otherwise the aggregate remains UNKNOWN. The tunnel, dns2tcp and dnsproxy hooks also use `pids_presence()` without changing runtime lifecycle gates.
- Shadowsocks, dns2tcp and dnsproxy WebUI rows now use a neutral label for UNKNOWN and reserve green for confirmed RUNNING. GNU89 aggregate-policy cases and source/UI/path-filter assertions are wired into HTTPD Security; exact-head Actions pending.

## 2026-12-06 UTC — Repair HTTPD process-status path-filter checker

- On exact SHA `3b2f50700387f905dc09b26b900e26c46a2ebd73`, the new GNU89 tri-state mapping regression passed, as did earlier HTTPD checks. HTTPD Security failed only in its source/UI integration step: its Python checker searched for literal `\\n` text when delimiting YAML `push`/`pull_request` path blocks, then incorrectly reported `web_ex.c` uncovered.
- Corrected the checker to split on actual newline delimiters and verified both event filters cover all five changed source/test/UI paths. No production source behavior changed in this follow-up.
- Exact-head Actions for the follow-up SHA must be checked before marking this CI slice complete.

## 2026-12-06 UTC — Preserve UNKNOWN in SCUT and MentoHUST WebUI status

- The legacy `pids()` adapter maps process-inventory UNKNOWN to true for fail-closed duplicate-launch guards. SCUT and MentoHUST status hooks reused it, so an unreadable `/proc` inventory appeared as a confirmed running daemon.
- Their HTTPD hooks now expose RUNNING=1 / ABSENT=0 / UNKNOWN=-1. Both pages render UNKNOWN neutrally instead of green Running; confirmed states retain their old values.
- Added GNU89/`-Werror` host coverage and a source/UI/workflow integration check. Exact-head Actions pending.

## 2026-12-06 UTC — Gate single-MAC WAN startup on CPU VLAN2 provisioning

- `init_bridge()` recorded failures creating the router-mode `IFNAME_MAC.2` WAN-side CPU VLAN only in the general bridge result. PID 1 gates `start_wan()` on the separate `switch_wan_status`, so it could start WAN after VLAN2 creation failed.
- Added first-error-preserving readiness accumulation; VLAN2 provisioning now feeds the existing WAN gate. Earlier switch/PHY failures remain authoritative, and AP/non-single-MAC builds are unchanged.
- Extended bridge policy fault-injection tests and the WAN VLAN source checker. Exact-head Actions pending.

## 2026-12-06 UTC — Preserve hard DHCPv6 hardware-address probe failures

- The DHCPv6 DUID inventory walked SIOCGIFCONF interfaces and silently discarded every SIOCGIFHWADDR failure. If no usable interface remained, permission/backend failures were misreported as ENODEV.
- Each probe now clears errno; expected interface churn/unsupported-device errors are ignored, while the first hard error (or EIO for an errno-less failure) is returned only when no later interface provides a usable link-layer address.
- Extended the GNU89 ASan/UBSan HWID regression and added semantic checks plus symmetric DHCPv6 host / XY-C1 production triggers. Exact-head Actions pending at this source checkpoint.

## 2026-12-06 UTC — Reject non-boolean DHCPv6 autoconfiguration flags

- DHCPv6 startup and lease callbacks transactionally read `ip6_wan_dhcp`, `ip6_dns_auto` and `ip6_lan_auto`, but previously treated every parsed nonzero integer as enabled. Corrupt values such as `-1` or `2` could request IA-NA/IA-PD or publish automatic DNS/LAN state.
- Added strict 0/1 validation immediately after the complete checked snapshot is parsed. Missing keys retain the legacy zero default; backend/parse errors propagate; an out-of-domain flag clears and rejects the entire tuple before caller side effects.
- Added GNU89 ASan/UBSan coverage for the two-flag callback and three-flag startup tuples, invalid values in every slot, full-tuple clearing and invalid arguments. DHCPv6 durability and XY-C1 path filters now include the policy/test. Exact-head Actions pending.

## 2026-12-06 UTC — Enforce RFC3442 option-121 precedence over legacy option 33

- Follow-up inspection found the previous route-selection fix still allowed legacy Static Routes option 33 to be validated and installed alongside RFC3442 option 121. This violated option 121's authoritative precedence and could reject an otherwise valid lease due to malformed ignored option-33 data.
- Added `dhcp_lease_effective_legacy_route_list()`. WAN and IPTV bound callbacks now read/validate option 121 before normalizing option 33; when option 121 is present, including present-empty, option 33 is suppressed. If option 121 is absent, option 33 is still validated and used normally.
- WAN/IPTV renewals now compare the effective normalized option-33 string only after checking option 121, preventing changes to ignored legacy data from triggering needless lease reapplication. `control_dhcp_routes()` also suppresses stale option-33/249 values when an RFC option-121 route inventory is present.
- Added C regression cases for valid/malformed ignored option 33 with option 121 present, and for retaining option-33 behavior when option 121 is absent. Updated the dedicated Python source checker, WAN callback Actions contract and HTTPD static source contract.
- Atomic six-file source/test commit: `2e1d51345a8b71342d99ef96a966dcf30b95a1d0`.
- Exact-head CI: WAN DHCP #47621589916 PASS; HTTPD #47621589999 PASS; WAN route #47621589788 PASS; workflow-size guard #47621589765 PASS; WAN IPv4 #47621589795 PASS; WAN sysfs counter #47621589806 PASS; AI handoff validator #47621589824 PASS. Exact XY-C1 #47621589933 was still in progress at last check, with Build running and TRX verification/artifact upload pending. No L3 or physical-router L4 claim yet.

## 2026-12-06 UTC — Keep DHCP option 249 out of an authoritative option-121 route inventory

- Follow-up source review found `control_dhcp_routes()` chooses `rt_rfc` only when the string is nonempty, otherwise falls back to `rt_ms`. WAN/IPTV bound callbacks stored the raw option-249 value even when RFC3442 option 121 was present-but-empty; the default gateway was withdrawn correctly but the ignored option-249 route inventory could still be installed.
- Added `dhcp_lease_effective_ms_route_list()`: when option 121 is present it returns an empty effective option-249 list. WAN and IPTV bound callbacks now validate option 121 first, ignore option 249 when 121 is present, and snapshot/pass the normalized route inventory. Both renewal callbacks compare the same normalized option-249 value, so changing an ignored option 249 does not cause a spurious rebind.
- Added GNU89 policy regressions for suppressing populated and malformed option-249 lists when option 121 is present, while retaining option-249 fallback when option 121 is absent. Strengthened WAN/IPTV bound and renew source contracts.
- Exact-head Actions are pending for this production change. The previous `fec328e` XY-C1 #47620156643 was host-only: Build, TRX verification and artifact upload were skipped because that checker-only SHA did not alter firmware production inputs. The new `net_wan.c` production change should trigger a real firmware build. No physical-router L4 is claimed.

## 2026-12-06 UTC — Update XY-C1 firewall checker for policy-based DHCP gateway selection

- XY-C1 run #47619933370 on exact SHA `dda7d93a447c234b57a56cec4df68ccdae369386` failed at `scripts/check_wan_firewall_status.py`, not at a compiler or firmware step. The checker asserted that `udhcpc_bound()` still had an inline `foreach(route, routes_rfc_parse, value)` scan.
- The production scanner was intentionally replaced by `dhcp_lease_gateway_option_select()` and `dhcp_lease_classless_default_gateway()`, which validate and apply option 121/249 precedence. Updated the existing source contract to assert the shared policy, route-list validation and default-route extraction instead of requiring the removed duplicate inline parser.
- Current exact-head WAN and XY workflows for `5848907` were running/queued when recorded; this checker-only follow-up triggers a fresh exact-head XY run. No firmware L3 or physical-router L4 result is claimed until that exact run succeeds.

## 2026-12-06 UTC — Keep absent option 33 as an empty renewal value

- Follow-up review found the new renewal preflight treated a missing legacy option 33 (`routes`) as an unsafe value. Since DHCP commonly omits option 33, that would unnecessarily route every such renewal through the full bound callback.
- Restored the intended distinction: NULL means absent/empty, while a present unsafe value triggers bound preflight and rejection. Applied to WAN and IPTV and strengthened the checker to pin the behavior. Also normalized the WAN local declaration indentation and replaced a vacuous checker assertion with an exact test-marker assertion.

## 2026-12-06 UTC — Enforce DHCP classless-route gateway precedence

- Fixed a protocol mismatch in WAN and IPTV DHCP bound/renew callbacks: Router option 3 was used even when RFC3442 Classless Static Routes option 121 was present. Option 121 is authoritative; its first default-route next hop becomes the stored gateway, and a present list without /0 withdraws the gateway instead of falling back to option 3. Microsoft option 249 is used only when option 121 is absent.
- Added reusable classless /0 gateway selection in `dhcp_lease_policy.h`, integrated it after all route-option preflights in WAN/IPTV bound callbacks, and changed both renewal paths to compare the effective selected gateway after route-option stability checks.
- Added regression cases for 121 over Router 3 and 249, present-empty/no-default 121, 249 fallback/no-default behavior, invalid option 3 being ignored when 121 is present, and legacy Router fallback.
- Updated the WAN DHCP source checker to enforce validation-before-selection and matching effective-gateway renewal order. Exact-head callback and XY-C1 validation are pending. No local build or physical-router L4 result is claimed.

## 2026-12-06 UTC — Preserve DHCPv6 interface ioctl errno; repair DHCP socket source contract

- Exact run #47618868832 on DHCPv4 source SHA `477605c04f21521fd2674d0073096b3153828bf5` completed FAILURE at the Python checker only; the GNU89/`-Werror`/ASan/UBSan host regression completed PASS. The checker predicate was overstrict because it rejected the required syntactic `if (` / `result =` between errno reset and syscall.
- Found the same error-propagation defect in DHCPv6 `ifaddrconf()`: SIOCSIFADDR/SIOCDIFADDR failure could have its primary errno overwritten by `close(sk)` before the caller received it. Captured the syscall errno with EIO fallback, supplied it to the existing IA completion policy and restored it after close on the error return.
- Added a regression for the ioctl cleanup boundary and source-order assertions; the socket workflow now watches `dhcp6c_socket.c` on push/PR. Existing DHCPv6 IA publication and XY-C1 workflows already watch that production source.
- Exact-head Actions for the combined checker/DHCPv6 commit are pending. The older XY-C1 run #47618868844 is tied only to `477605c`; it cannot validate this extra DHCPv6 change. No physical-router L4 is claimed.

## 2026-12-06 — Exact-main CI checkpoint and next DHCP source slice

- Main SHA read at checkpoint: `477605c04f21521fd2674d0073096b3153828bf5`.
- #47618868844 XY-C1 Firmware Validation: SHA `undefined`, status `in_progress`, conclusion `pending`.
- #47618868767 Process lifecycle inventory - 477605c04f21521fd2674d0073096b3153828bf5: SHA `undefined`, status `completed`, conclusion `success`.
- Next source task: LAN DHCP / WAN DHCP runtime callback integration. Focus on checked configuration reads, gateway/lease metadata publication ordering and deconfig state transitions; existing parser/retry policy coverage should not be duplicated.
- No new firmware/runtime or physical-router claim is made by this checkpoint.

## 2026-12-06 14:45 CST (UTC+8) — Preserve DHCP packet send errno across descriptor cleanup

- Found a concrete error-reporting defect in `udhcp_send_raw_packet()` and `udhcp_send_kernel_packet_impl()`: failed `bind`/`connect`/`sendto`/`safe_write` paths closed the socket before logging, allowing `close(2)` to overwrite the primary operation errno.
- Added `udhcp_socket_operation_errno()` to preserve the original positive errno and map an errno-less failed operation to EIO. Both packet-send paths now clear errno before the syscall, snapshot it before close, and restore the selected error before diagnostics. The SO_BINDTODEVICE close path uses the same fallback helper while retaining its explicit error restoration.
- Added a GNU89 regression for cleanup-error masking and EIO fallback, plus a source checker that verifies the production call ordering and workflow path coverage. The workflow runs the test with `-Werror`, ASan and UBSan.
- Exact-head Actions are pending at commit creation. No local compilation, MIPS build, hardware L4 or router flash is claimed.

## 2026-12-06 14:32 CST (UTC+8) — Align AliDDNS CA contract with staged bundle validation

- The CA installer extracts into a bounded private sibling stage, validates the staged bundle and every top-level regular CApath file / relative hash link, preflights live destinations, then atomically publishes regular files before links. The live `/etc/ssl` directory metadata is preserved.
- Exact AliDDNS run #47618052171 on `67c56a219da7b5ea81601379924f0ab8ff2fdbfa` passed shell syntax, signed API, IPv4/IPv6, DNS, custom-script, lifecycle lock, configuration fingerprint, CA bootstrap, CA status and HMAC privacy tests, but failed the final source contract. The remaining stale assertion checked `$copyscripts_ca_bundle` as the extracted file; production correctly validates `$copyscripts_ca_stage_bundle` before publication.
- Update the static contract to pin the staged bundle's symlink/regular-file/nonempty/readable gate while retaining the separate live-destination symlink check and existing ownership, CApath-link, atomic-publish, cleanup and RC status assertions. Exact-head Actions for this correction are pending.
- No local test, target firmware build, router flash or physical L4 result is claimed.

## 2026-12-06 14:20 CST (UTC+8) — Restore caller glob mode after DNS Forwarder procfs scan

- Source review found `dns_forwarder_scan_executable_pids()` temporarily enables pathname expansion when its caller entered with `set -f`, but its exit path also used `set +f` instead of restoring `set -f`. This silently changed the parent service script shell options; later pathname patterns could expand against caller intent.
- Corrected the restore branch to `set -f` only when globbing was originally disabled. The normal-globbing path is unchanged.
- Added an isolated test-only entry point to the existing synthetic-procfs lifecycle fixture. It enters the real scanner with `set -f`, requires a successful scan and verifies the flag is still present after return. The source checker pins both the restore command and executable regression.
- The DNS Forwarder workflow already watches the production launcher, lifecycle test and checker for push and pull_request. Exact Actions for this commit are pending; no router firmware or L4 claim is made.

## 2026-12-06 14:12 CST (UTC+8) — Fix MTD no-retry regression compile and source contract

- Exact MTD workflow #47615877133 on SHA `b8c2062be01c549e632076183d3461f9f41ce684` failed at step 17, compiling the newly added host test with `-Werror`. The test includes the shared policy header in a translation unit that does not call `mtd_io_retry_progress()`; its header-local `static void` declaration triggered `-Wunused-function`. The earlier isolated harness did not include the complete policy header, so it did not reproduce this exact warning.
- Changed the header-local utility to `static inline void`, consistent with the other header helpers. No retry behavior or production call sequence changed.
- Also caught a stale source-check assertion that still expected raw `ioctl(context->fd, MEMERASE, ...)`; update it to require the new `mtd_io_ioctl_no_retry(...)` call. That checker had been skipped after the compile failure, so no checker PASS was claimed.
- All earlier MTD workflow steps on `b8c2062be01c549e632076183d3461f9f41ce684` (shell syntax, save/load/restore, BusyBox archive safety, backup integrity, numeric parsing, image read/seek, erase, rollover, offset, buffer and unlock tests) passed before this first failure. The new regression compile failed as above; checker and later steps were skipped.
- XY-C1 run #47615877138 on `b8c2062be01c549e632076183d3461f9f41ce684` was still in progress at first inspection. The correction commit triggers fresh exact-head MTD and XY-C1 validation; do not combine statuses across SHAs.
- No local target build or hardware validation is claimed.

## 2026-12-06 14:05 CST (UTC+8) — Normalize errno for non-retryable MTD erase ioctls

- Base `main` SHA: `a33656a4480600c302feec7efb7a5f06c298684d`.
- Both production `MEMERASE` call sites intentionally avoid EINTR retries because an interrupted destructive erase may already have completed. They nevertheless called raw `ioctl()`, leaving errno normalization to the libc boundary and allowing an errno-less failure to inherit a preceding best-effort `MEMUNLOCK` error.
- Added `mtd_io_ioctl_no_retry()`: validates arguments, clears errno immediately before exactly one ioctl call, preserves a real kernel error, and maps an errno-less failure to EIO. Both the legacy erase helper and partition erase callback now use it; destructive operations remain single-shot.
- Added a GNU89 regression for stale errno, ENOSPC preservation, one-call EINTR behavior, success-state clearing and invalid arguments. An isolated local GNU89/-Werror/ASan/UBSan harness using the same helper and test cases passed; the exact repository MTD workflow and XY-C1 Actions are pending for this commit.
- The MTD host workflow now compiles/runs the regression and watches its path on both push and pull_request. The existing XY-C1 trigger already watches `mtd.c` and `mtd_io_retry_policy.h`, so the production source change requires a full firmware build.
- No local full repository build, target MIPS runtime or physical-router validation is claimed.
- Resulting commit: THIS COMMIT.

## 2026-12-06 UTC — Preserve MTD metadata ioctl errno through close

- `mtd_dev_open()` previously closed its file descriptor and returned after `MEMGETINFO` failed without saving/restoring errno or clearing errno before the ioctl. A driver path that failed without setting errno could expose a stale caller errno; cleanup could also obscure the original failure.
- Clear errno before `MEMGETINFO`, save the ioctl errno before close, then restore the positive errno or use EIO when the ioctl supplied none. Keep the existing `-1` return ABI.
- Add a GNU89 sanitizer policy regression and a source-order contract for the clear/save/close/restore sequence.

---

## 2026-12-06 UTC — Align board templates with the 23-byte firmware product ID

- The producer and HTTPD consumer now use the 23-byte Ralink product-ID field, but all 56 board configuration templates still told users the selector was limited to 12 symbols.
- Update the selector guidance in every board template and extend the mkimage regression to fail if any template reintroduces the old limit or omits the 23-byte wording. Trigger the regression when templates change, not just when mkimage source files change.
- This is a configuration-guidance/test change; firmware source and image layout are unchanged.

---

## 2026-12-06 UTC — Scope netutils errno assertions to the ioctl failure branch

- The exact MTU workflow for `23579603c5f5cba3d53e1833f37582a3ba48abd4` passed the sanitizer-backed output regression but failed the source checker because it banned `status = errno ? errno : EIO;` across the entire checked-reader function. That expression remains valid for a separate `close()` failure after a successful ioctl.
- Restrict the stale-errno assertion to the ioctl branch (from the SIOCGIFMTU/SIOCGIFHWADDR check up to descriptor close), while still requiring the normalized `interface_probe_ioctl_errno_status(-1, errno)` call and the prior `errno = 0` reset.
- Re-run exact MTU and hardware-address checks on this checker-only correction SHA; no production implementation change is required.

---

## 2026-12-06 UTC — Clear stale errno before network interface mutators

- Follow the checked-reader cleanup by clearing errno before every remaining interface mutator/probe ioctl in `netutils.c`: MTU/MAC setters, VLAN operations, bridge create/delete and membership operations, bridge inventory, and bridge-port teardown.
- These paths preserve the first ioctl error across `close()` and use EIO as the no-errno fallback. Without the pre-call clear, an errno-less syscall failure could retain an unrelated previous errno and misreport the failed operation.
- Extend the interface errno workflow's source contract to require the reset immediately before all covered calls. Keep each bridge cleanup operation's existing first-error and ownership semantics.
- Run exact-head interface IRQ, WAN route and XY-C1 Actions; watch for static-contract regressions.

---

## 2026-12-06 UTC — Clear stale errno in checked interface readers

- Extend the fail-safe ioctl errno rule to `get_interface_mtu_status()`, `get_interface_hwaddr_status()` and `get_interface_addr4()`. These readers previously trusted a positive `errno` after ioctl without clearing it first, so an errno-less failure could inherit an unrelated caller error instead of reporting EIO.
- Clear errno immediately before each read ioctl and normalize the failure through `interface_probe_ioctl_errno_status()`. Keep existing status/legacy return conventions and output initialization unchanged.
- Extend the MTU, hardware-address and interface IRQ source contracts to enforce the ordering; the shared sanitizer regression already covers positive errno preservation, success, zero and negative errno fallback.
- Re-run the exact interface IRQ, MTU status, hardware-address, WAN route and XY-C1 checks on the new SHA.

---

## 2026-12-06 UTC — Preserve every PATH component when the value ends in a colon

- `mwan_command_available()` checked the trailing-colon case before the general PATH split. With a valid multi-component PATH such as `/empty:/sbin:/bin:`, it treated `/empty:/sbin:/bin` as one directory, then checked only the final empty component; required applets in the middle directories could be reported missing.
- Parse one component at a time with the general `*:* ` split. A trailing colon naturally leaves one final empty component, preserving the documented current-directory meaning without swallowing preceding entries.
- Add a regression that places an empty directory first, the mock applet directory second, the host PATH after it, and a trailing colon, then requires the full PPPoE-MWAN launch to succeed.

---

## 2026-12-06 UTC — Align WAN VLAN checker with cleared interface-probe errno

- Exact WAN route status run #47611023447 on `d7f2a6cbab8f50be74db0be75e797e02073ec6b9` passed its compiled C regressions but failed in `scripts/check_wan_vlan_setup.py`: the static contract still expected the old inline `errno > 0 ? errno : EIO` assignment in `get_interface_flags()`.
- Update the contract to require an explicit errno clear immediately before SIOCGIFFLAGS and the shared `interface_probe_ioctl_errno_status()` mapping. Production code and the dedicated interface IRQ regression are unchanged.
- Re-run the WAN route workflow on this checker correction SHA; verify the exact-head XY-C1 build separately.

---

## 2026-12-06 UTC — Fix DNS hidden-peer regression fixture newline

- Exact DNS lifecycle run #47610836623 on `c318203d50e72469d2b6c158d1c4cd6a00f1d1f5` passed the source checker and all C regressions but failed in the shell lifecycle test.
- The added partial-`pidof` fixture used a double-escaped `printf` format, writing a literal backslash-n into the fake running-PID file instead of a line terminator. Restore the single-escape format used by neighboring fixtures.
- No production-source change in this correction. Re-run exact DNS lifecycle, process umbrella and XY-C1 firmware Actions.

---
## 2026-12-06 UTC — Keep DNS procfs scan compatible with shell source checker

- Exact DNS Forwarder run #47610734651 on SHA `4caacfd47e411b1318ffea487b7d56266a38193b` failed in the static checker before lifecycle tests: its C-like function-body parser interpreted the shell glob pattern `*/*` as the start of a C block comment, so it could not find the closing function brace.
- Replace the unnecessary slash-containing comm validation pattern with an explicit non-empty check. The command name is compared exactly to `dns-forwarder`; no slash filter is needed.
- Re-run source-contract, lifecycle regression and XY-C1 checks on the corrected SHA.

---
## 2026-12-06 UTC — Reject hidden same-name DNS processes outside partial pidof output

- Follow-up review of the successful DNS Forwarder regression #47610620866 found a remaining gap: the executable scan skipped nonmatching executables without inspecting their procfs command name. A partial successful `pidof` result could therefore hide a second `comm=dns-forwarder` process backed by a different executable.
- Validate field 22 and extract the command name for every same-UID procfs PID. If a same-name process has no verifiable executable or its executable inode differs from the configured daemon, mark the inventory UNKNOWN. Continue to include renamed processes only when their executable inode matches. Malformed same-UID stat records also keep the inventory UNKNOWN.
- Add a partial-pidof regression that omits a spoofed same-name/different-executable PID and verifies neither start nor stop signals or launches anything.
- This is an additional fail-closed case beyond the existing renamed-comm test; exact DNS host and XY-C1 Actions must pass on the new SHA.

---
## 2026-12-06 UTC — Reconcile DNS executable scan with incomplete procfs names

- Exact DNS Forwarder regression #47610447204 on SHA `197f17a22ed58d94d9aba334e8fe25bed1b1cff9` exposed that the executable scan could report RUNNING from one verified PID while ignoring a second same-name PID whose `/proc/PID/stat` was malformed or whose executable could not be verified. The test expected UNKNOWN but start was incorrectly allowed.
- Always run the shared comm-based procfs completeness check after executable enumeration. If it sees a same-name process while pidof said ABSENT, treat the combined state as UNKNOWN; accept a renamed same-binary process only when the comm scan independently confirms no hidden same-name peer. A complete verified executable snapshot is RUNNING; an empty snapshot plus complete absence is ABSENT.
- Re-run DNS host tests and firmware validation on the new exact SHA.

---
## 2026-12-06 UTC — Repair DNS Forwarder procfs inventory shell syntax

- Exact-head DNS Forwarder Action #47610250097 on `6ceea557c7b82c9bbf94320769606f9f8c83b89a` failed at the static shell syntax check: the new `DNS_FORWARDER_SCAN_TOKENS` concatenation lacked its closing double quote.
- Close the assignment before the `else` branch. The workflow stopped before the source contract and lifecycle regression, so no tests are counted as passing for the faulty SHA.
- Re-run DNS Forwarder host validation and XY-C1 firmware validation on the repaired production source SHA.

---
## 2026-12-06 UTC — Fix SSHD executable identity fixture setup

- The process-lifecycle fixture follow-up `0d61abcd694da6e44d3fb23d83a3a0a496a7411c` accidentally joined the executable `chmod` line with the `dir_storage` assignment, passing a bogus third chmod pathname and leaving `dir_storage` unset.
- Restore the missing newline so the fake daemon executables are made executable and the storage-path metadata stub uses the intended test directory.
- The SSHD source fix itself is unchanged. Exact process lifecycle and SSHD Actions must be checked on this correction SHA.

---
## 2026-12-06 UTC — Model configured sshd executable in PID lifecycle regression

- Exact process lifecycle run #47609577432 on SHA `ff6067c4d2533edfc0e63e9f5e43697c87684d06` failed after `sshd_process_start_time()` began requiring `/proc/PID/exe` to match the resolved configured `sshd_bin` path.
- The test extracts functions from `sshd.sh` without executing its top-level global assignments, so its `sshd_bin` variable was unset and its fake `/proc` tree did not contain an `exe` link. This was a fixture gap exposed by the stronger production identity check.
- Define executable fixtures explicitly, create `/proc/PID/exe` links for fake sshd processes, and add a regression proving a root process with a spoofed `comm=sshd` but a different executable is rejected without a signal.
- Re-run the exact process lifecycle workflow on the new main SHA; this commit changes tests only, not daemon behavior.

---
## 2026-12-06 UTC — Include renamed DNS Forwarder processes in lifecycle snapshots

- DNS Forwarder validated every PID returned by `pidof`, but treated a successful partial `pidof` result as a complete inventory. A second instance with the same executable and a changed `comm` name could be omitted from stop/restart, leaving a live daemon after success.
- Add a comm-independent procfs field-22 parser and scan numeric procfs entries for the exact configured daemon inode and service UID. Recheck PID generation, UID and executable around observations; merge the full scan with the `pidof` snapshot and reject conflicting generations or uncertain procfs.
- Add a regression where `pidof` exposes only PID 123 while PID 456 runs the same binary as `renamed-worker`; stop must signal both exact validated PIDs and confirm both are gone.
- Exact DNS Forwarder host Actions are required on the committed SHA. Target ash/BusyBox and router L4 remain unverified.

---
## 2026-12-06 UTC — Bind SSH reload PID identity to the OpenSSH executable

- `sshd_process_start_time()` previously accepted a PID after checking only `comm=sshd`, root UIDs and the process start time. A different root process can adopt that comm value, so a stale or replaced PID file could cause reload to send SIGHUP to the wrong daemon.
- Resolve the configured `sshd_bin` and require `/proc/PID/exe` to identify the same executable before returning a process identity. The existing second PID-file read and start-time recheck now repeat executable validation immediately before the signal.
- Add a fake-proc regression proving that a symlinked configured sshd path resolves correctly while a different root executable with the same comm and a deleted executable are rejected. Extend the exact SSHD Actions path filter and source contract.
- Exact SSHD host workflow is required for the new source SHA; no router runtime result is assumed.

---

## 2026-12-06 UTC — Enable atomic no-clobber rename on router writable filesystems

- Auditing the first BusyBox `mv -n` fix against the bundled Linux 4.4 VFS exposed a compatibility boundary: `renameat2(RENAME_NOREPLACE)` was rejected by JFFS2's flag mask, while UBIFS/ext2/VFAT/YAFFS2 exposed only legacy `.rename` callbacks. The new applet would therefore fail closed on these writable router filesystems.
- Keep the VFS's locked destination check as the single no-replace authority, then add narrowly-scoped `.rename2` adapters that accept only `RENAME_NOREPLACE` and delegate to the existing local-filesystem rename operation. JFFS2 accepts the VFS-checked flag directly. Exchange/whiteout behavior remains unsupported by legacy adapters.
- Add a source-contract regression and trigger the XY-C1 cross-build for BusyBox plus each affected kernel filesystem implementation.
- Exact host and firmware Actions are required for the resulting main commit; no filesystem runtime result is claimed.

---

## 2026-12-06 UTC — Trigger XY-C1 firmware validation for BusyBox mv changes

- The BusyBox `mv -n` implementation changed in `trunk/user/busybox/busybox-1.24.x/coreutils/mv.c`, but the XY-C1 workflow path filter did not include this source path. The storage workflow compiled the firmware BusyBox and passed the dangling-symlink and atomic destination-race regression, but no exact-head XY-C1 build was triggered by that source change.
- Add `coreutils/mv.c` to the firmware build path filter and include the workflow file itself so future trigger-contract edits also execute the build. The next commit will cause the current main source tree to receive an exact XY-C1 firmware build.
- Storage host/BusyBox no-clobber regression on SHA `b0048f8722d0f0130e237f7878973592fac5f90b` completed SUCCESS; XY-C1 is pending a run triggered by this change.

---
## 2026-12-06 UTC — Make Optware stage exhaustion regression deterministic

- The exact Storage run #47608405870 on source SHA `58d02be3b3d49263ce7a0bfaefe261254d8307d1` reached the new regression but failed because its initial fixture formed a literal `$` suffix instead of the helper's runtime PID path; it did not exercise the 16-collision guard.
- Replace PID-name guessing with an injected `mkdir` wrapper that creates and records a real directory at each of the helper's 16 exclusive attempts. Assert the helper fails, all sentinels remain unchanged, and no staged `content` is created. The production guard itself is unchanged.
- Re-run exact Storage host and BusyBox ash suites, then verify the descendant XY-C1 build separately.

---
## 2026-12-06 UTC — Make BusyBox mv -n atomic against dangling links and raced targets

- The firmware BusyBox 1.24 `mv -n` used `cp_mv_stat()` (which follows symlinks) and then plain `rename()`. A dangling destination symlink was misclassified as absent, and a regular target created between the stat and rename checks could be silently overwritten.
- Use `lstat()` to recognize dangling destination links and Linux `renameat2(RENAME_NOREPLACE)` for the final atomic publication. On MIPS O32, provide the Linux 4.4 syscall-table number if the older uClibc headers do not expose it. If the syscall is unavailable, fail closed rather than falling back to a racy rename; likewise refuse the cross-filesystem copy fallback for `-n`.
- Add BusyBox-built regressions for dangling links in both single- and multi-source forms and a deterministic `LD_PRELOAD` race injector that creates a destination after the lstat check but before publication.
- Exact storage-host/BusyBox and XY-C1 firmware Actions are required; no result is assumed before the commit's workflows complete.

---

## 2026-12-06 UTC — Fail closed when Optware default-hook stage names are exhausted

- `optware_lifecycle_create_default_file()` tried up to 16 predictable private sibling directory names and set `_optware_default_stage_created` on successful exclusive `mkdir`, but never checked that flag after the loop. If all candidates already existed as real directories, it fell through and wrote `content` into the last directory even though the helper did not create or own it.
- Check the ownership flag before opening the stage file. Exhaustion now fails without modifying any colliding directory.
- Add a startup regression that pre-creates all 16 candidate directories, verifies publication fails, verifies every sentinel remains unchanged and no `content` file appears, then removes the fixtures. The same test script runs under host shell and firmware BusyBox ash in the Storage workflow.
- Exact Storage hotplug and XY-C1 firmware workflows are the verification gates.

---
## 2026-12-06 UTC — Preserve OpenVPN CA serial state across client signatures

- `sign_cert()` passed `-CAcreateserial`, which creates or advances the CA's persistent `.srl` counter, then removed `ca.srl` after every successful certificate. Subsequent signatures therefore restarted from a fresh serial state instead of advancing the CA sequence; OpenSSL's documented behavior is to read the existing serial, increment it, and write it back.
- Keep the CA serial file persistent and validate the leaf before OpenSSL writes it, rejecting symlinks, non-regular files, unsafe ownership/modes and hard links through the existing checked-target helper.
- Extend the fake OpenSSL signer to model serial creation/increment. Sign two separate client CSRs and assert the counter advances `01` → `02`; also plant a serial symlink and verify signing fails without touching its victim or replacing the last-good certificate.
- Exact OpenVPN certificate workflow and XY-C1 firmware gates are required.

---
## 2026-12-06 UTC — Restore batched log rotation and source handoff checkpoint

- Exact-head AI handoff workflow #47607787480 failed because `dev_log.md` had 122 records, exceeding the 20–119 record window. Archive the oldest 100 complete records losslessly and retain the newest records in their original newest-first order; update the archive index with byte count and Git blob SHA.
- Refresh the single live handoff and OpenVPN module row with the current source baseline and exact-head evidence so the next GPT does not resume the already-completed RStats slice.
- This documentation-only milestone restores the required CI/recovery contract; no firmware source or historical archive content changed.

---

## 2026-12-06 UTC — Repair DH publication branch after exact-target race guard

- The initial DH destination-race patch retained the obsolete tail of the previous mv -fT error branch after inserting the new absent/existing publication split. The resulting extra else was identified during source review before the exact Action result was accepted.
- Remove the obsolete branch tail and correct the new regression shell line continuations so the file-race case executes as one command. Re-run the OpenVPN shell syntax and full fault-injection suite on this complete tree.
- No test result is inferred from the earlier malformed intermediate SHA.

---
## 2026-12-06 UTC — Reject raced regular-file DH parameter destinations

- `make_dh()` staged and verified generated parameters but unconditionally used `mv -fT` after its initial destination check. A regular file created at `dh1024.pem` while expensive DH generation ran could therefore be silently overwritten; the existing regression covered only a raced directory.
- Snapshot the original leaf identity before reading/generating. Revalidate the destination after generation; when initially absent, publish with `mv -nT` and check the stage postcondition, while weak existing parameters are replaced only if their identity is unchanged.
- Extend the fake `mv` race injector with a regular-file case. The regression requires the concurrently created file contents to survive, the generator to fail closed, and the private stage directory to be removed.
- Exact OpenVPN certificate Actions and XY-C1 firmware validation are required.

---
## 2026-12-06 UTC — Clean up newly generated OpenVPN keys that fail RSA inspection

- After key generation, `make_cert()` distinguishes new from reused key files for mode-hardening failures, but RSA metadata parse/strength failures still returned without discarding a newly generated untrusted key.
- Remove the key on RSA inspection or minimum-strength failure only when this invocation created it. Preserve pre-existing keys on the same failures so the caller can repair or inspect them.
- Add generated-key regressions for OpenSSL metadata failure and a reported 1024-bit key; both must leave no CA key or certificate. Existing tests verify reused keys remain intact.
- Exact OpenVPN certificate Actions and XY-C1 firmware validation are required.

---
## 2026-12-06 UTC — Stage OpenVPN CSR and CA certificate generation

- `make_cert()` passed the persistent `$2` destination directly to `openssl req -out`. A failed request then unconditionally removed `$2`; a successful-but-empty response did the same. On an existing CA certificate this destroyed the last-good certificate during a failed renewal, and direct output could truncate it before the failure was reported.
- Generate into a private sibling staging directory, verify non-empty output, preserve the prior destination mode, revalidate destination identity, and atomically publish only after successful generation. Any OpenSSL, mode, validation or rename failure leaves an existing CSR/certificate untouched and cleans the private stage.
- Add fake-OpenSSL failure and empty-output regressions with a pre-existing CA certificate, asserting contents/mode remain intact and no staging directory leaks.
- Exact OpenVPN certificate Actions and XY-C1 firmware validation are required.

---
## 2026-12-06 UTC — Preserve reused OpenVPN TLS keys on chmod failure

- `make_ta_tc2()` had the same destructive cleanup pattern as `make_cert()`: a failed `chmod 600` removed an already-existing TLS Auth or TLS-Crypt-v2 key.
- Track whether each TLS key was generated by the current action and delete only newly generated material when its permission hardening fails. Existing key files are retained unchanged while the action fails closed.
- Add separate fake-chmod regressions for reused `ta.key` and `stc2.key`, including original mode and contents, while retaining existing tests that require failed newly generated TLS keys to be removed.
- Exact OpenVPN certificate Actions and XY-C1 firmware validation are required.

---
## 2026-12-06 UTC — Preserve reused OpenVPN private keys on chmod failure

- `make_cert()` removed `$1` whenever `chmod 600` failed, even when that path was a pre-existing CA, server or client key reused by the current invocation. The cleanup is appropriate for a newly generated partial key, but destructive for persistent key material.
- Track whether the key was created in this invocation. On mode-protection failure remove only the newly generated key; retain an existing key and fail the action without proceeding to CSR/certificate generation.
- Add a fake-chmod regression using a pre-existing CA key: injected chmod failure must leave its contents and original mode unchanged and must not create the CA certificate. Existing tests continue to require failed newly generated keys to be removed.
- Exact OpenVPN certificate Actions and XY-C1 firmware validation are required.

---
## 2026-12-06 UTC — Validate OpenVPN certificate lifetime in direct shell entry point

- `vpn_openvpn.c::ovpn_server_expcli_main()` already validates profile-export lifetimes with `openvpn_cert_days_valid_parse()` (1–36500 days), but direct invocations of `openvpn-cert.sh` accepted arbitrary `-d` text and passed it to OpenSSL's `-days` arguments.
- Validate a canonical positive decimal lifetime before creating the certificate-store lock or invoking any certificate action. Check digit count before numeric comparison to avoid shell integer overflow.
- Extend the fake-OpenSSL certificate workflow with invalid zero, negative, malformed, over-range, oversized and non-canonical leading-zero cases; assert no storage tree is created. Exercise exact accepted boundaries 1 and 36500 and assert both CSR and signing commands receive the unchanged value.
- This is a production shell validation fix plus host regression. Exact OpenVPN certificate workflow and XY-C1 firmware build are required.

---
## 2026-12-06 UTC — Correct the MTD fill regression case label

- Review of the new cleanup-retry regression found that `test_case="required directory creation failure"` was immediately overwritten by the directory-race case label, while the actual required-directory failure test had no label. Move the label to the test it describes; no test behavior or production source changes.

---
## 2026-12-06 UTC — Propagate raced MTD default-stage cleanup failures

- A no-clobber publication that loses to a regular user file intentionally preserves that file. However, `func_fill_publish_file()` ignored `func_fill_abort_file()` failure and returned success even when the unused private stage could not be removed.
- `func_fill_abort_file()` also cleared its tracked stage path before cleanup, preventing `func_fill_write_file()` from retrying after the publish helper reported the failure.
- Retain the stage reference until cleanup succeeds, propagate the first cleanup failure, and add an injected one-shot `rm` failure on the regular-file race path. The caller must retry cleanup, preserve the raced user file and stop before generating later defaults. Host and firmware BusyBox ash both run this regression.
- Production MTD shell and test/checker updates are atomic in this commit; exact Storage Actions and XY-C1 firmware validation are the verification gates.

---
## 2026-12-06 UTC — Align MTD storage checker with exact-target move helpers

- The Storage hotplug job on the corrected checker tree passed the generated-hook/Optware checks and reached `scripts/check_storage_safe_remove.py`. That checker still expected the old MTD `mv -n`/`mv -f` file publications and direct `mv` directory transactions.
- Match file publications to `mv -nT` and `mv -fT`; match load/restore backup, install and rollback calls to `func_move_directory_exact()`. Add an explicit source-contract assertion for the helper's `mv -nT` operation and source-absence postcondition.
- Re-run the exact Storage host and firmware BusyBox regressions after this checker-only update. No production shell source changed.

---
## 2026-12-06 UTC — Match MTD fill contract to exact-target publication

- The Storage hotplug run on `53dfea8252cbeb64230c5fc204266ad51d0fcebd` passed the embedded caller graph, then failed in `scripts/check_storage_safe_remove.py`: its MTD fill contract still expected `mv -n`.
- The production publisher uses `mv -nT` so a target created as a directory after preflight cannot receive the staged file as a child. The checked publisher also verifies the stage/target postconditions and cleanup.
- Change the source-contract expectation to `mv -nT`. Test/checker-only change; re-run Storage on the resulting SHA.

---
## 2026-12-06 UTC — Align HTTPD security source contract with MTD move helper

- Exact HTTPD security run on `1109ebd8a76d1c93f78cf2dccc1e2128876763f8` passed the preceding upload/auth checks and failed at the MTD restore wiring assertions.
- Production restore now routes previous-tree backup, staged-tree publication and rollback through `func_move_directory_exact()`; the workflow still expected the old direct `mv` strings.
- Assert the shared `mv -nT` helper, source-absence postcondition, and all three exact restore callsites. Test-only change; rerun the HTTPD security workflow on the new source SHA.

---

## 2026-12-06 UTC — Finish Optware checker repair and trigger coverage

- The clean Storage workflow restoration removed the invalid duplicated heredoc, and the YAML validator now passes. A redundant first `for optware_file` line remained above the new checked-publisher loop; remove it so the embedded Python block has a valid body.
- The lifecycle checker still had three stale string expectations: the helper's stage suffix is `$$`, its bounded allocator is written as `while ...; do`, and the stale-candidate fixture also uses `$$`. Match those exact source strings.
- Add the checker path to both Storage push and pull-request filters. This ensures edits to the Python checker actually invoke Storage caller-graph validation; current workflow-size/YAML checks are already green.

---
## 2026-12-06 UTC — Align Storage workflow with checked Optware hook publisher

- Exact Storage caller-graph run on `39a32299fb4d5369229e5c0b3c5479533ac115df` failed only in the inline source contract: it required each generated-hook callsite to invoke the path validator directly.
- The production callers correctly use `optware_lifecycle_create_default_file`; the shared helper performs component-by-component parent and target validation before creating and atomically publishing a default.
- Update the contract to require the checked publisher for all four hook callsites and separately require the helper's target-path validation. No production behavior changed; re-run exact Storage and Process workflows.

---

## 2026-12-06 UTC — Repair Optware source-contract checker fragments

- Exact Process/Storage startup runs passed the runtime Optware shell cases through host-link rollback, but the Python source checker still contained two orphaned generated-hook expression tails (four malformed lines) from an earlier edit.
- Remove those orphaned fragments and explicitly require PID-scoped bounded staging plus the stale-candidate recovery regression. Existing complete generated-hook publisher checks remain intact.
- Re-run exact Process and Storage Actions. No firmware behavior changed.

---
## 2026-12-06 UTC — Seed a live source tree for the restore destination-race test

- The new restore race case follows the existing intentional double-rename failure, which leaves `/etc/storage` absent and the rollback snapshot retained. Recreate a minimal previous tree before injecting the raced destination so the test exercises the real backup → install → rollback sequence and verifies the previous tree remains available.
- This is regression-fixture setup only; production code is unchanged.

---
## 2026-12-06 UTC — Make MTD storage-directory transactions race-safe

- MTD load and restore moved private directory trees with plain `mv`. If `/etc/storage` or a rollback pathname appeared as a directory after the preceding existence check, `mv` could treat it as a container and relocate the staged tree underneath it, while returning success.
- Add one checked directory publisher using BusyBox-supported `mv -nT`; after the move, require the private source path to be absent. `-T` prevents container semantics, `-n` preserves a destination raced into existence (including an empty directory), and the source postcondition detects the no-op success reported by no-clobber mode.
- Route load backup, install and rollback moves plus restore backup, install and rollback moves through the helper. The existing rollback flow now retains the previous tree if an external destination reappears.
- Add dispatch-time destination-directory race injections to both load and restore transaction regressions; verify marker preservation, no misplaced new content, rollback snapshot retention and recovery. Existing move-failure counters remain in sequence.
- Exact MTD, Storage host/BusyBox ash, Process and XY-C1 Actions are required after this change. No physical-router validation is claimed.

---
## 2026-12-06 UTC — Match stale Optware hook regression to the full generated script

- After fixing stale staging candidate selection, the exact Process/Storage startup checks advanced past the expected-collision mkdir and then exited during the stale-candidate test. The generated hook writes both `#!/bin/sh` and the `echo` command, but the test compared the complete file to only the echo payload.
- Compare the complete two-line script with `printf '%s\n'` so the regression checks actual generated bytes rather than an impossible one-line expectation.
- Re-run exact Process and Storage workflows; firmware build on the same source SHA remains the acceptance gate for target BusyBox compatibility.

---
## 2026-12-06 UTC — Prevent MTD default-file publication into raced directories

- `func_fill_publish_file()` used `mv -n` after checking the final path. A directory created after that check can be treated as a container by `mv`, moving the staged file under `target/file` before later validation notices the path changed.
- Use BusyBox-supported `mv -nT` to preserve no-clobber semantics while forcing a single exact destination. Use `mv -fT` for both single-file storage-hash checkpoint publications for the same directory-race guarantee.
- Extend the MTD fill host/BusyBox ash test with an `mv` wrapper that creates a destination directory at dispatch; assert that the directory and marker survive, no child `file` is written, and the private stage is cleaned.
- Exact Storage workflow must pass after this source/test change. No hardware validation is claimed.

---
## 2026-12-06 UTC — Skip stale Optware hook staging candidates before mkdir

- Exact Storage run `#47604533898` and Process lifecycle run `#47604422983` reached the generated-hook stale-stage regression but failed on the pre-created `.optware-default.$$.0` candidate. The allocator attempted `mkdir` on a known existing directory; the helper then exited before reaching the next candidate under the ash/bash test environments.
- Check candidate existence before `mkdir`: skip only an existing real directory, reject symlinks and non-directory leaves, and retain exclusive `mkdir` for the race between the check and creation. Suppress only the expected mkdir diagnostic; unrelated mkdir errors still fail closed.
- The stale-collision test now directly exercises the no-clobber candidate selection. Re-run exact Process, Storage (including BusyBox ash), and firmware build after this correction.

---
## 2026-12-06 UTC — Reject mkimage product IDs that cannot fit the firmware header

- Producer/consumer review found that HTTPD rejects product IDs longer than the 23-byte U-Boot tail field, but `mkimage` still used `strncpy(..., MAX_STRING)` and silently truncated an overlong `-n` value. This can make a generated image's embedded identity differ from the selected board ID. An omitted or empty `-n` also generated a blank identity.
- Validate non-empty `-n` and the `MAX_STRING` byte limit immediately after argument parsing and before opening the destination with `O_TRUNC`. Listing an existing image with `-l` remains unaffected.
- Add a command-level host regression that compiles the real mkimage source, checks exact 23-byte field output and short-ID zero padding, then verifies overlong, empty and omitted IDs fail without truncating an existing output. A focused Actions workflow runs the test; XY-C1 firmware validation also triggers on `trunk/tools/mkimage/src/**` for the same-SHA build/TRX/artifact gate.
- Exact-head CI is pending after publication. No local firmware image or physical router L4 test is claimed.

---
## 2026-12-06 UTC — Make reset_ss publication directory-race safe

- `reset_ss.sh` preflighted the final target, but published with plain `mv -f`. A directory created after the check could turn that move into a successful container move and place the staged file inside `start_script.sh/`.
- Publish with `mv -fT` so the final component is always treated as the exact destination. Also correct the private stage name from the literal-dollar `.stage.$.<attempt>` to a PID-scoped `.stage.$$.$attempt` namespace, reducing cross-invocation collisions and stale-stage exhaustion.
- Add a PATH-injected `mv` race regression that creates the destination directory immediately before the real move, then requires publication failure, marker preservation, no misplaced `file`, and stage cleanup. The existing Storage workflow runs this test on host and firmware BusyBox ash.
- Exact Storage workflow and XY-C1 build on the new production SHA are required. No router hardware validation is claimed.

---
