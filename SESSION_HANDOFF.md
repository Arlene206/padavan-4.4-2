# SESSION HANDOFF

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; continue on `main` only. Current parent for this checker repair is `e2355cbda73644039a1bc932dd746da6d0158699`.
- Completed storage/startup work: `567a1f84` and `828290d9` factory seeding; `a22c14fc` autostart publication; `24adf614` AP script migration race; `d55777f2` executable migration helper; `5677e04e` AdGuardHome default-config no-replace publication; `5f989580` AdGuardHome DNS resolver leaf-only publication/rollback. Do not repeat those audits.
- Direct production `storage_file` callers are Aria2 and Transmission; their path/durability audits are complete.
- Backup branch `backup/pre-plugin-overhaul-2026-11-14` remains frozen at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 is historical, closed and unmerged.
- Multi-file commits require one complete Git tree and one parented commit, then an expected-SHA update of `main` with `force:false`. Never create partial commits or force-push.
- L3 full MIPS/uClibc firmware/TRX and L4 router/mounted-filesystem validation remain NOT VERIFIED.

## Active task

### WAN6 SIT integration checker

- `dbabc53d` added exact-once C test registration and removed a duplicate test invocation. `e2355cbd` corrected the regex literals but did not complete checker validation.
- The checker at parent `e2355cbd` still lacked `import re` although `main()` invokes `re.findall`, and its function-body scanner compared newline and escape characters against over-escaped Python string values. This could break C brace parsing around comments and escaped literals.
- This slice fixes those runtime defects and adds a scanner self-regression covering braces in string/comment content, escaped quotes, a character literal and a following function.
- Exact workflow: `.github/workflows/wan6-sixrd-relay-stability.yml`, which includes `scripts/check_wan6_sit_identity_rollback.py` in its push path filter and invokes it after GNU89 ASan/UBSan builds/runs for the sixrd and SIT policy C tests.
- Parent exact run #47900299081 (MiniUPnP select) ended `startup_failure`; no WAN6 workflow run appeared in the parent exact-SHA query. This provides no test result. Verify the new exact SHA. No firmware/TRX L3 or router L4 claim.


## Exact verification history
- Exact parent `e2355cbda73644039a1bc932dd746da6d0158699`: MiniUPnP select #47900299081 concluded `startup_failure`; no WAN6 sixrd/SIT workflow run was returned in the exact-head push query. Source inspection then found missing `re` import and over-escaped newline/backslash literals in the checker scanner. This commit adds the import, repairs those literals, and adds scanner self-tests; only exact-new-SHA Actions can validate it.


- Exact parent `dbabc53de604ae8a3f6e7f66af9eeb300d995a7e`: AI handoff #47900226989 and NVRAM transaction audit #47900226930 were QUEUED. The commit query returned no WAN6 workflow runs, so the new C test-registration guard and its checker were not verified on that SHA. The checker initially contained doubled Python regex backslashes; this commit corrects the raw regexes to the intended single escapes.
- Exact parent `3c592a76a5029e886604c675043c3513cc81874a`: AdGuardHome config #47899916845 and MiniUPnP NFQUEUE #47899914906 concluded `startup_failure` with empty job lists; no test steps executed. Parent `5f9895800d8d3028040bc6e3d1c0fc0239e462cb` config #47899793002, AI handoff #47899793065, MiniUPnP select #47899793115 and XY-C1 #47899793042 were still queued at the last observation.
- The preceding commit removes a duplicate SIT regression invocation and adds an exact-once test-registration guard. The WAN6 compile/sanitizer workflows on the corrected checker SHA are the verification gate; no local cross-compiler or router test is claimed.


- Exact parent `3c592a76a5029e886604c675043c3513cc81874a`: AdGuardHome config #47899916845 and MiniUPnP NFQUEUE #47899914906 concluded `startup_failure` with empty job lists; no test steps executed. Parent `5f9895800d8d3028040bc6e3d1c0fc0239e462cb` config #47899793002, AI handoff #47899793065, MiniUPnP select #47899793115 and XY-C1 #47899793042 were still queued at the last observation. These statuses do not verify the current head.
- This commit fixes a duplicated test invocation and makes the SIT integration checker reject duplicate or missing `test_*` registrations. The WAN6 compile/sanitizer workflows on this commit are the verification gate; no local cross-compiler or router test is claimed.

- Exact head `0091b055c3be1036f8a6722d9290abb324cd360e`: static checker now matches production's exact PID-prefix expression `index($0, expected_pid " (") != 1`. Initial push-run listing showed NFQUEUE #47899475165, 802.1x #47899474995 and HTTPD #47899474727 queued; the config-security run was not returned. Verify current exact-head Actions.

- Exact head `dad75ae00294172909b6333b8e692e7871f501e5`: AdGuardHome process identity #47898595733 PASS; config shell tests PASS but config security #47898595761 failed only in the static checker because field-20 `/proc/PID/stat` validation was extracted from the wrong function body. Process inventory #47898596093, MiniUPnP #47898596017/#47898596025/#47898596168, AI handoff #47898595879, 802.1x #47898596027 and XY-C1 #47898595867 PASS; HTTPD #47898596040 remained IN_PROGRESS when checked. This commit points the assertion at `adg_read_process_snapshot()`; verify exact new SHA.

- Exact head `13457f10d3e2213205289fc496d66421e0d1a2e1`: config shell suite PASS; config static contract #47898008406 failed on stale `comm != "AdGuardHome"` assertion that contradicted process identity's mutable-comm design. Process identity #47898008823 failed the no-command procfs scan; the host stat adapter no longer used `command`, but its foreign-UID fixture emitted literal backslash-n instead of a numeric UID line. Process inventory #47898008765, MiniUPnP #47898008643/#47898008576/#47898008882 and AI handoff #47898008505 PASS; HTTPD #47898008318, 802.1x #47898008704 and XY-C1 #47898009081 were IN_PROGRESS at inspection. This slice updates the stale checker and UID fixture; exact new-SHA Actions required.


- `79b0f5830f4592c22039e4f5671af62c72485a02`: parent-directory walker and nested output host regression PASS (Aria2 run #47829475481).
- `adaf4dde9a4e71da6a778dc24109a6ae43905923`: fixed global `::close(fd)` call; Aria2 build and progress/session metadata symlink tests PASS (run #47835397466).
- `177aee26dbd03ae220fd1afbf1f3964b133ed406`: plain/gzip sessions, legacy resume, progress metadata and BitTorrent-triggered DHT confinement PASS (run #47839891882, job #146700449151).
- `24afc226cc975ee9fda6c2d2d3cbde7082270268`: nonblocking FIFO leaf regression and build PASS (run #47840405646).
- `a585f77959d9b3635026adfa2fc3acbacc56fc4d`: merged DHT patch section and unmanaged-cache compatibility PASS (run #47841486854). The earlier `c92b9c3c24ac21c0b1b9d15ad70e15c6e6fd4910` failed at patch application due a duplicate DHT hunk; this was corrected in `a585...`.
- Parent `6d7beca8e517a82af08c8788f0e5df0d47ddc989`: added a compressed input-list symlink regression; Aria2 run #47842008526 was still running at checkpoint creation (process lifecycle workflow #47842008497 passed).
- Source baseline for the writable-hardlink slice: ba1e1c00d3604765d8b113ed46a68eabf3c67f01. Its exact-head Aria2, handoff-contract, process inventory and related project Actions all passed. This extension rejects hardlinks on read-only as well as writable managed opens and adds a read-only regression; check its own exact-head Actions.
- `e4389a192985e9eb7952ca9c5b6ede922dbbc91c`: Aria2 patch application and upstream 1.37.0 compilation passed; the host suite then failed only at the fd9 metadata fixture (run #47858965867, job #146767543739). The deterministic futimens-boundary hardlink-replacement probe runs before that later metadata case and passed.
- `f11287f428b64f14f7ba209ab8b62ed1ece325c7`: corrected fd9 metadata arguments by inserting the missing separator after `/proc/self/fd/9/.`. Exact-head Aria2 run #47859314769 (job #146768788623) passed patch application, compilation and the complete host suite. All six sibling exact-head workflows passed: #47859315058, #47859315236, #47859315087, #47859315253, #47859315182, #47859315172.
- `0853834e22b2049d3ac444aee0dbaa2ea735320a`: added Android stat64 guards and source-contract assertions. Exact-head Aria2 host run #47859844692 passed; all six sibling workflows passed: #47859844675, #47859845306, #47859844813, #47859844795, #47859845068, #47859844838. This was Linux host CI/source-contract validation, not an Android SDK or MIPS target build.
- Toolchain audit: the checked-in `toolchain/samples/mipsel-linux-uclibc/crosstool.config` selects uClibc-ng 1.0.51, MIPS32r2 little-endian and Linux 4.4 headers. uClibc-ng 1.0.51 implements `futimens()` through `utimensat(fd, NULL, times, 0)`; the MIPS 4.4 syscall header defines `__NR_utimensat`. Aria2's `AC_USE_SYSTEM_EXTENSIONS` enables the X/Open 2008 declaration. The new cross-link job checks these symbols against the published toolchain artifact.
- The earlier run #47857990916 on `0c857087164a2b1b7f85a44fb6da238658ab0d99` had the same missing fd9 separator and is superseded by the passing `f11287f` exact-head run.
- Exact head `f17ec0fd9050fa4652e53eea69e7f43037ac8ab5`: Aria2 run #47862450164 PASS (patch application, upstream 1.37.0 compile, full host download/path-confinement suite, and the published MIPS/uClibc helper link); Process inventory #47862450078 and AI handoff #47862450158 PASS, as did the MiniUPnP and 802.1x siblings.
- Exact head `f2207cbc85f7d367b1454e35603e7b66e34983cd`: root-alias normalization; Aria2 run #47863606899 FAILED in the fd7/fd9 managed metadata probe with exit 22. The exact `/proc/self/fd/9/.` spelling did not match the slash-terminated descendant prefix; the explicit fd9 root-alias case was added in `944a7a6`.
- Exact head `944a7a693d92382ba752db046a1c153598b250d0`: Aria2 run #47863798915 FAILED at compile because `PinnedPath.h` contained 421 added lines but the new-file hunk declared 419; corrected by `472d02d5a00f5eec934605faba2d9da38aa0a935`.
- Exact head `472d02d5a00f5eec934605faba2d9da38aa0a935`: corrected the hunk count; Aria2 run #47864256676 PASS (patch application, upstream 1.37.0 compile, full host confinement suite and published MIPS/uClibc helper link). All six sibling workflows passed (#47864256511, #47864257022, #47864256655, #47864256533, #47864256567, #47864256670).
- Exact head `745f811a11d5076435b74bd9c0d9d4469caa3a56`: atomic `O_CLOEXEC` / `F_DUPFD_CLOEXEC` conversion; Aria2 run #47864871945 remained IN_PROGRESS during the following regression extension. All six sibling workflows passed (#47864872158, #47864872074, #47864872007, #47864872176, #47864872075, #47864872036).
- Exact head `29314362c9a26cad81caba57cca7789b18e7ad0c`: extended the CLOEXEC regression to check the directory fd returned by `openParent()`; Aria2 run #47865243077 remained IN_PROGRESS at this checkpoint. All six sibling workflows passed (#47865243358, #47865243241, #47865243142, #47865242937, #47865243323, #47865243029). This commit adds the independent `mkdirat(EINTR)` retry regression.
- Exact head `ce0dea19e8006744a8457e957558bd5f69f82acd`: added a deterministic one-shot `mkdirat(EINTR)` injection and asserted retry/creation under fd7. AI handoff run #47866370323 FAILED on the part-065 archive count; correction commit `373f3f0124190c4ef1218e8df9c52d9e252d2bca` fixed the count and its AI run #47867160672 PASSed. Aria2 run #47866370326 completed PASS on the exact ce0dea SHA.
- Exact parent `373f3f0124190c4ef1218e8df9c52d9e252d2bca` also passed MiniUPnP select/UDP/NFQUEUE and 802.1x siblings (#47867160628, #47867160777, #47867160674, #47867160724). It repaired only the incorrect part-065 record count; the indexed byte count and Git blob SHA were already correct.
- L3 MIPS/uClibc firmware build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.

- Exact head `34b1fdd03a6e4e57baddff18ea2138fa3500d302`: bounded storage-file copy EINTR regression #47867876453 PASSed under C99/`-Werror`/ASan/UBSan, and AI handoff #47867876834 PASSed. USB storage hotplug run #47867876772 FAILED only at an Aria2 static source check that still expected the old `dirFd` local name; the actual descriptor-relative `current` walker remained intact. Process inventory, AP/router mode, 802.1x and MiniUPnP siblings passed; HTTPD, NVRAM and XY-C1 runs were in progress when inspected.
- Exact head `e620b55657101951748627bbf0b68449759f87d3`: the USB hotplug Aria2 pinned-directory source regression passed after correcting the stale `dirFd` expectation, but the next Transmission/Aria launcher lifecycle step's CLI-test link failed because the new fault-injection wrappers were visible to the unrelated `storage_file_ops_test_cli.c` translation unit. `STORAGE_FILE_OPS_TEST_IO` now isolates that seam. AI handoff #47868459391, Process #47868459307, 802.1x #47868459396 and MiniUPnP siblings #47868459433/#47868459475/#47868459386 passed; Aria2 path run #47868459296 was still in progress at observation time.

- Exact head `983e5db80d0fab0f71a5405da5bd579433e3ff15`: storage-file leaf regression #47869032834 PASS; AI handoff #47869032804 PASS; USB storage hotplug #47869032699 PASS; NVRAM transaction audit #47869032755 PASS; Process inventory #47869032946 PASS; HTTPD #47869032926 PASS; AP/router mode #47869032896 PASS; 802.1x #47869032849 PASS; MiniUPnP runs #47869032792/#47869032985/#47869032803 PASS. XY-C1 run #47869032992 was IN_PROGRESS when last checked; do not infer its final state.

- Exact head `f4d1332e5eee344f73e18a50a7d89e3eb428d4a4`: storage-file leaf no-follow regression #47869971853 PASS; USB storage hotplug #47869971904 PASS including all 61 test/build steps (Aria2, Transmission, Optware, MTD rollback and storage caller audits); AI handoff #47869971876 PASS; Process inventory #47869971793 PASS; HTTPD #47869971770 PASS; AP/router #47869971821 PASS; 802.1x #47869972018 PASS; MiniUPnP #47869971846/#47869971710/#47869971954 PASS. XY-C1 #47869971749 and NVRAM #47869971816 were IN_PROGRESS when checked; their final results are not inferred.
- Exact head `80e330ff6fd0eebb6ed41b795b7af477d1c27e18`: added partial-output-write coverage to the storage-file host suite. Storage-file ASan/UBSan #47870553662, AI handoff #47870553610, Process #47870553531 and sibling workflows were still IN_PROGRESS at observation time; the full USB hotplug workflow did not appear in this exact-head run list.

- Exact head `7bd88bd6a2ecb1983ffb0f4e7fe32bc9c71f3f3c`: storage-file regression #47870955018 PASS; USB hotplug #47870954821 PASS; AI handoff #47870954932 PASS; Process inventory #47870954908 PASS; NVRAM audit #47870954902 PASS; HTTPD #47870955024 PASS; AP/router #47870954850 PASS; 802.1x #47870955014 PASS; MiniUPnP #47870954927/#47870954913/#47870954982 PASS. XY-C1 firmware build #47870955009 was still IN_PROGRESS at last check.

- Exact head `39e04de8c270edada4e2f99b52945826bf238371`: adds a test-only execvp shim and asserts that a descriptor allocated into a closed temporary slot remains open after failed exec cleanup. At handoff, exact-head storage-file #47872263704, USB hotplug #47872263512, AI handoff #47872263426 and sibling jobs were IN_PROGRESS; no result is carried forward from the parent SHA.

- Exact parent `03bcf88fb499f45410e326a01b46a01fa6871175`: Process inventory #47876729662 PASS; Aria2 path confinement #47876729409 and USB storage hotplug #47876729654 were IN_PROGRESS at the last observation.

- Exact parent `778a6d745d5bc8392a64fe033b0d5792c09014ff`: storage-file #47877559761 PASS; AI handoff #47877560062 PASS; USB hotplug #47877559949 FAIL only at the Transmission publish-failure scenario. Root cause: `storage_file_ops_test_injected_status()` ignored every name except `aria2.conf`, so `STORAGE_TEST_MV_STATUS=9` was not injected for Transmission's `settings.json`; the launcher then correctly saw no simulated publish failure. This commit scopes the same fixture injection to both supported settings leaves. Process #47877559872, HTTPD #47877561233, AP/router #47877560280, 802.1x #47877562432 and MiniUPnP #47877567358/#47877560947/#47877560433 PASS; NVRAM #47877560118 and XY-C1 #47877559939 were still running at last check.
- Exact parent `8df82b7d4719bf1aed6fbd1f53611cc24d3568ca`: AI handoff #47878202100, Process inventory #47878202026, USB hotplug #47878201769, NVRAM #47878202103, HTTPD #47878201967, AP/router #47878201836, 802.1x #47878201886 and MiniUPnP #47878201917/#47878201970/#47878201770 PASS; XY-C1 #47878201957 was still IN_PROGRESS at last observation.

- Exact parent `42231b78a953036faa85d74573c90d7a0b983252`: storage-file #47879682633, USB hotplug #47879682540, AI handoff #47879682586, NVRAM #47879682576, Process #47879682458, HTTPD #47879682411, AP/router #47879682647, 802.1x #47879682539 and MiniUPnP #47879682515/#47879682548/#47879682621 PASS; XY-C1 #47879682421 was still IN_PROGRESS at last observation.

- Exact parent `d14b2c5485beca80de54477c6ba939e5d7cbdc6a`: storage-file #47878995832, AI handoff #47878995585, USB hotplug #47878995732, NVRAM #47878995876, Process #47878995706, HTTPD #47878995648, AP/router #47878995627, 802.1x #47878995521 and MiniUPnP #47878995466/#47878995621/#47878995696 PASS; XY-C1 #47878995592 PASS.

- Exact parent `b7deabd8e0041c752b0950e4cd950a60425dae03`: storage-file #47881861150 and Transmission process identity #47881861422 PASS; USB hotplug #47881861166 and Process lifecycle #47881860974 FAIL only at the Transmission EEXIST fixture's duplicate ensure log; AI handoff #47881861453 FAIL because `dev_log.md` had 143 records (fixed by part-066 rotation in this commit). 802.1x #47881861161, MiniUPnP NFQUEUE #47881861046, UDP #47881861102, select #47881861221 and Aria2 process identity #47881861194 PASS. Aria2 path build #47881860917 and XY-C1 #47881861098 were IN_PROGRESS at observation.

- Exact parent `565ace90cdb01416abb3f26ccf8e8939a05c6599`: AI handoff #47882715968 PASS; MiniUPnP select #47882716086, UDP #47882715841, NFQUEUE #47882715930 and 802.1x #47882715976 were IN_PROGRESS at last observation.

- Exact parent `897365701077f21c1b88e0b30cee36aca0cbdf08`: AI handoff #47883787927, process inventory snapshot #47883788088, MiniUPnP NFQUEUE #47883788104, UDP #47883788071, select #47883787745 and 802.1x #47883787742 PASS. Process lifecycle #47883787886 was IN_PROGRESS at the last check, already past the Transmission storage-path and checked-NVRAM fixture steps and running the iperf3 lifecycle group; do not infer its final conclusion.

- Exact parent `0dbae2b5d05cdaa20d70c34d0a59f3caca585c6f`: AI handoff #47884538072 and process inventory #47884538007 PASS; MiniUPnP UDP #47884537858, NFQUEUE #47884538026, select #47884538039 and 802.1x #47884537947 PASS. Process lifecycle #47884537810 was IN_PROGRESS at last observation, already beyond Transmission checked-NVRAM and running the checked WLAN NVRAM publication regression; final conclusion not inferred.

## Verification boundary

- L1/L2 CI validates upstream Linux Aria2 1.37.0 patch application, compilation and the listed host regressions; the cross-link smoke checks that the published MIPS/uClibc toolchain can compile and link the pinned helper API.
- L3 full MIPS/uClibc firmware image/TRX build: NOT VERIFIED. L4 physical router and mounted-filesystem behavior: NOT VERIFIED.
- This implementation is a path-confinement layer, not a complete filesystem sandbox. Pre-existing multiply-linked regular-file leaves are rejected by managed fd7/fd9 read/write opens, metadata queries, and timestamp opens. Timestamp mutation is applied to the validated open inode, not a re-resolved pathname. Concurrent hardlink creation after descriptor validation, privileged mount changes and privileged filesystem replacement races remain outside this slice.

## Exact first action for the next GPT

1. Inspect live `main` and ## Exact first action for the next GPT

1. Read live `main` and inspect exact-SHA Actions for this checker repair. Confirm `WAN 6rd multiple border-relay stability regression` executes both GNU89 ASan/UBSan test binaries and the Python SIT integration checker.
2. If the workflow is absent, inspect its enabled state and exact path-filter behavior; do not treat a missing run as PASS. If it fails, inspect the job log and repair only the demonstrated cause.
3. After validation, continue with a separate caller-backed service/storage issue. Do not repeat completed Aria2/Transmission, AdGuardHome publication, factory seed, autostart or AP migration audits.
4. L3 full MIPS/uClibc firmware/TRX and L4 physical-router/mounted-filesystem remain NOT VERIFIED.

ot repeat completed audits, do not ask what to do next, and do not stop at planning. On PASS continue; on FAIL investigate and repair; on PENDING continue independent work. Never claim local MIPS/uClibc or physical-router validation without corresponding evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Before context exhaustion, inspect live main and the exact-head Actions for the latest commit, then verify that this handoff still names the correct first action and CI state. If those facts remain accurate, make no documentation edit and no no-op commit; otherwise update the checkpoint in the same atomic commit as useful work where possible. Complete this check before context exhaustion.

This work uses one atomic main commit per logical source/test slice. Before context exhaustion, the next GPT must check the new exact-SHA CI and continue independent fixes while unrelated checks are pending.
