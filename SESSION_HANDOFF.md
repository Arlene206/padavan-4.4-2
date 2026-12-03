# Current session handoff — 2026-12-03

# Cross-session execution mandate

This repository is maintained as one continuous development effort across ChatGPT sessions. Resume from the live Git state and this checkpoint; do not repeat completed audits. For each independent logical defect, modify source, add regression coverage, validate, create one complete Git tree and one atomic commit, then update `main` only with `force=false` and an expected-head SHA. Never rewrite or force-push the backup branch. Continue independent work while Actions are pending. Before context exhaustion, leave the next exact task, commit SHA, test results, and CI state here.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`
- Live `main`: `cea62b99f601e860eedb1752e905a625aca8c3f5`
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807` (do not modify).
- Latest main commits:
- `cea62b99f601e860eedb1752e905a625aca8c3f5` — test(switch): preserve escaped C literals in source checks
- `42ca34f56adbdbc1d4f8eac8cdc5815de105789f` — fix(busybox): reject signed PAX record lengths
- `4f9a508d71d4ad52c01b66a7a4488949979e2a4c` — fix(switch): match diagnostics to unsigned values
- `ad2f8da3b1405075267ab1e28f49f53a6d1686ba` — test(switch): align HTTPD PVID source contract
- `7c87ec40d5fe4c3cccf8fa5a616c89e5bf78064c` — fix(switch): use unsigned PVID output format
- `5c1938ec1a8db554b3fff33ee198144e898ba0d7` — fix(busybox): validate PAX record lengths before narrowing
- `e701ad6f9262b827b7422527f785dc069749f611` — fix(switch): reject invalid static IGMP port indexes
- `4a8ba8657340d8c7ea5f4b56539af339ee9b2ac3` — fix(busybox): avoid redundant tar checksum range check
- Main was read from GitHub immediately before this checkpoint; all new writes must use its then-current SHA as `expected_sha`.

## Active task

- Current code slice: strict PAX record-length grammar. `process_pax_hdr()` now validates that the first record-length byte is an ASCII decimal digit before calling `bb_strtou()`; this rejects libc-accepted `+11 size=1\\n` forms. Added a policy unit regression for digits/signs/space/NUL and an archive-level malformed-record fixture that must not affect the next member.
- Commit: `42ca34f56adbdbc1d4f8eac8cdc5815de105789f`.
- Immediate validation status for that exact SHA: XY-C1 Firmware Validation: in_progress; AI handoff documentation contract: completed/success; MiniUPnP UDP datagram receive framing regression: completed/success; MiniUPnP select descriptor bounds regression: completed/success; MiniUPnP NFQUEUE SSDP packet framing regression: completed/success; BusyBox tar extended-header bounds regression: completed/success; 802.1x event-loop signal and descriptor safety: completed/success; Process lifecycle inventory - 42ca34f56adbdbc1d4f8eac8cdc5815de105789f: completed/success; USB storage hotplug stability regression: completed/success; NVRAM transaction boundary audit: completed/success.
- Related source-contract maintenance: `.github/workflows/httpd-security.yml` was updated in `ad2f8da3b1405075267ab1e28f49f53a6d1686ba` to require the new unsigned PVID diagnostic format `%u` rather than stale `%d`. Exact-head workflow status: MiniUPnP UDP datagram receive framing regression: completed/success; AI handoff documentation contract: completed/success; GitHub Actions Workflow File Size Guard: completed/success; MiniUPnP select descriptor bounds regression: completed/success; 802.1x event-loop signal and descriptor safety: completed/success; HTTPD Authentication and Security Regression: completed/success; MiniUPnP NFQUEUE SSDP packet framing regression: completed/success.
- The switch CLI source regression on earlier commit `4f9a508d71d4ad52c01b66a7a4488949979e2a4c` reported a failure; investigate its exact failing assertion/log before claiming the switch CLI slice is validated. Do not infer failure cause from the commit title.

## Verification boundary

- BusyBox TAR extended-header host regression passed on `5c1938ec1a8db554b3fff33ee198144e898ba0d7` (workflow run `#47218699356`), including fixed-width octal parsing, owner/device narrowing, mtime/time_t handling, checksum parsing, and oversized PAX length-before-narrowing regression.
- The signed-PAX-prefix follow-up is a newer change and is not considered validated until the exact `42ca34f56adbdbc1d4f8eac8cdc5815de105789f` Actions result is completed and green.
- The HTTPD contract update is not considered validated until its exact-head run for `ad2f8da3b1405075267ab1e28f49f53a6d1686ba` is green.
- Earlier verified slices: NDIS USB WAN failure rollback (`2e2b35843eb022157aedcc9588cd23383aea37fe`); UPnP lifecycle checker translation-unit correction (`087a8bf8b080755cdedceaa99f4db39a2179f8a2`); BusyBox negative base-256 mtime, strict octal, owner/device/time_t, character/block device, and checksum regression commits listed in history below.
- Host CI does not establish MIPS firmware build, hardware boot, USB modem operation, or physical-router runtime correctness. Record those separately when a firmware workflow completes or a device test is performed.

## Exact first action for the next GPT

1. Read live `main` and its exact-head Actions for `cea62b99f601e860eedb1752e905a625aca8c3f5`; first inspect the BusyBox TAR extended-header workflow for `42ca34f56adbdbc1d4f8eac8cdc5815de105789f`.
2. If that run fails, inspect the failing step log and fix only the demonstrated regression; if pending, work the independent switch CLI source-contract failure from `4f9a508d71d4ad52c01b66a7a4488949979e2a4c`.
3. Recheck the exact-head HTTPD PVID contract run for `ad2f8da3b1405075267ab1e28f49f53a6d1686ba`. Keep each fix atomic and refresh this checkpoint only when substantive state changes.

## Documentation anti-churn guard

Do not rewrite architecture documents for cosmetic reasons. Update the handoff only for a changed active task, commit SHA, test/CI boundary, branch state, or exact next action. Preserve historical sections below this live checkpoint.

---


## 2026-12-03 follow-up — TAR numeric parsing hardening

- Main before this handoff documentation commit: `49e4d0e37bf11f3d5e90a2b3c0bd4e2dfe2c6c0a`. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- GNU base-256 decoding now checks every signed/unsigned accumulation and uses `bb_tar_base256_first_byte_value()` to decode the 7-bit sign without left-shifting a negative signed value. This removes the previous signed-left-shift undefined behavior while preserving negative timestamp values. Unit coverage exercises signed/unsigned extrema, overflow, and first-byte sign-extension boundaries. Negative base-256 mtime extraction is covered by an archive integration test.
- Legacy octal fields now use `bb_tar_octal_field_to_ull()` instead of permissive `strtoull`: the entire fixed-width field is validated, only leading spaces, octal digits, and trailing NUL/space padding are accepted, and signs, invalid octal digits, and digits after padding are rejected. The parser no longer writes a NUL just beyond the field. Unit tests cover padding, exact ULLONG_MAX, overflow, sign, embedded junk, and invalid digits; archive integration covers `1 7` in a size field.
- The first base-256 source checker run for `b091dca` failed because Python interpreted the checker’s `\\xff` source-text pattern as a character; `26b57db` changed the assertion to a raw string. The following sign-extension source commit initially had a checker syntax error (missing conjunction separator); `d6e25a6` corrected it. Treat those as checker-only failures, not production parser validation.
- Confirmed earlier exact-head passes remain: `93f7473` BusyBox host regression #47210131023 PASS, NVRAM #47210131035 PASS, process inventory #47210131029 PASS, USB hotplug #47210131146 PASS. Base-256 host run #47211631519 on `98d8b96` was also polled PASS. The `b091dca` checker failure is not a passing run.
- Exact-head Actions for current main are reported below; pending means pending, not pass:
- #47214077076 USB storage hotplug stability regression: in_progress/pending — storage-hotplug: in_progress/pending
- #47214077047 MiniUPnP UDP datagram receive framing regression: completed/success — udp-receive: completed/success
- #47214077127 MiniUPnP select descriptor bounds regression: completed/success — bounds: completed/success
- #47214076930 MiniUPnP NFQUEUE SSDP packet framing regression: completed/success — NFQUEUE IPv4/UDP framing: completed/success
- #47214077289 AI handoff documentation contract: completed/success — validate-handoff-records: completed/success
- #47214077052 802.1x event-loop signal and descriptor safety: completed/success — Signal deferral and FD_SET bounds: completed/success
- #47214077014 BusyBox tar extended-header bounds regression: completed/success — host-regression: completed/success
- #47214077006 Process lifecycle inventory - 49e4d0e37bf11f3d5e90a2b3c0bd4e2dfe2c6c0a: completed/success — inventory: completed/success
- Earlier XY-C1 run #47213257251: in_progress/pending; Build XY-C1 / TRX verification / artifact upload: Build XY-C1=in_progress/pending; Verify TRX output=pending/pending; Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9=pending/pending.
- Physical MIPS/router runtime is still unverified. Preserve PID-1, DHCPv6, VPN lease, Redsocks, NVRAM, and USB hotplug invariants.

### First actions for the next session

1. Fetch live `main` and the frozen backup; preserve the expected-SHA non-force update rule for all writes.
2. Poll every current-head Actions run above. Fix any genuine compile, unit, source-contract, or integration failure before reporting PASS. Re-run the exact current head after fixes.
3. Finish XY-C1 Build, TRX verification, and artifact upload; do not infer firmware success from host tests.
4. Continue with another concrete archive/parser defect only after the current tar numeric-field slice is validated. Do not weaken global PAX path/linkpath or non-regular PAX size fail-closed behavior.

---


## 2026-12-03 current checkpoint — authoritative state

- Main before this checkpoint: `b091dca9d938cfd2affa98b293383b8eb0113c47`; frozen backup: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Keep the backup branch unchanged.
- PAX `size=` is now implemented for both per-file `x` and persistent global `g` headers. Local size overrides global size; global values persist and can be updated or removed. A valid empty/null local size record removes the previous global value too, matching POSIX extended-header deletion semantics. Malformed local/global headers do not partially mutate persistent global size state. Duplicate local size records are last-record-wins.
- Global PAX `path/linkpath` remain fail-closed. Nonzero PAX size on links, directories, and special entries remains fail-closed; zero-size hardlink behavior is explicitly tested.
- GNU base-256 tar numeric fields were another overflow boundary: the old 12-byte decoder accumulated into 64 bits with unchecked shifts, allowing positive `2^64+1` to wrap to `1` and negative `-2^64` to wrap to `0`. Commit `98d8b96b147899f275d853a330b4ea1ededf4c12` adds checked signed/unsigned byte accumulation and boundary unit tests. Commit `b091dca9d938cfd2affa98b293383b8eb0113c47` adds a negative-base-256-mtime compatibility regression.
- Relevant production/test commits: PAX size `d977f7ab655ebde9539f672a24cf19fe278c6482`; PAX global support `7ba45c66f9f33fc9a5e8b95a4f84aeb897d1dd1f`; POSIX empty-value deletion correction and malformed-header coverage `93f74737b1634bc1def7d31e47c802e57b3ac2ea`; duplicate local records `c9572cb06ad567e8da67695debd15394e4db8648`; base-256 overflow fix `98d8b96b147899f275d853a330b4ea1ededf4c12`; negative mtime test `b091dca9d938cfd2affa98b293383b8eb0113c47`.
- Confirmed exact-head CI on `93f7473`: BusyBox tar host regression #47210131023 PASS; NVRAM audit #47210131035 PASS; process inventory #47210131029 PASS; USB storage hotplug #47210131146 PASS. The earlier `7ba45c6` host run failed only because its local-empty regression expected the prior global value to reappear; the POSIX null-value deletion behavior was corrected and covered in `93f7473`.
- Exact-head CI for the latest base-256 fix `98d8b96` and its mtime regression `b091dca` has not yet been verified in this handoff. Do not claim these commits PASS until the matching Actions runs finish and their logs/steps are checked. The XY-C1 firmware build for the earlier `93f7473` source was still pending at the last confirmed poll (#47210131001, Build XY-C1); also inspect whether a newer build was triggered for `98d8b96`. Do not infer firmware success from host tests.
- Physical MIPS/router runtime is not covered by these host workflows. Preserve existing PID-1, DHCPv6, VPN lease, Redsocks, NVRAM and hotplug invariants.

### First actions for the next session

1. Fetch live `main` and frozen backup SHAs; abort writes if main moved from the expected parent or backup is no longer the recorded frozen branch.
2. Poll exact-head Actions for `98d8b96` and `b091dca`. Inspect all BusyBox host test steps, including the GNU89/ASan/UBSan accumulator unit, source contract, host build and archive integration tests. Fix any real failure with a regression test and an atomic expected-SHA commit.
3. Poll XY-C1 run #47210131001 and any newer exact-head firmware run. Require Build, TRX verification and artifact upload to pass before reporting a firmware build PASS.
4. After those checks, continue with the next concrete tar/archive parser defect; do not revisit already-passing PAX/GNU tests unless a new regression demonstrates a defect.

---


# Cross-session execution mandate

Continue the same main-only engineering job. For each logical slice, create all required blobs and one complete Git tree, then create one atomic main commit. Advance main only with a non-forced compare-and-swap using the exact parent SHA. Never force-push, create branches or PRs, and never modify the frozen backup. Inspect Actions by exact head SHA. While an Action is pending, continue independent work.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Before context exhaustion, inspect live repository state, exact-head Actions, active task, validation limits, blockers and the precise first action for the next session.
If checkpoint facts and first action remain accurate, explicitly conclude the check with no file change and no commit.

## Current repository state

- Main parent before this switch format-checker repair: `42ca34f56adbdbc1d4f8eac8cdc5815de105789f`.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (read-only).
- Product source includes PID 1 SIGUSR1 fail-closed initialization; DHCPv6 start rollback ownership with matching public prototype; VPN client VCL1 route-lease ownership, paired selector and contiguous netmask validation; VPN server bounded peer identity validation; Redsocks staged atomic ipset replacement.
- No force-push has been used. All recent main writes are fast-forward commits guarded by expected parent SHA.

## Active task

### Current task — repair switch diagnostic source-contract escaping

- Production unsigned format fixes are committed in 4f9a508d71d4ad52c01b66a7a4488949979e2a4c. The exact-head switch CLI check failed because the Python checker interpreted the literal C backslash-n as a newline; this commit changes the assertions to raw strings.
- Verify exact-head switch CLI and AI handoff docs before treating the checker as repaired. The PVID HTTPD checker fix passed on ad2f8da3b1405075267ab1e28f49f53a6d1686ba (#47219379763).

### Related current production work — TAR PAX record lengths

- Commit 42ca34f56adbdbc1d4f8eac8cdc5815de105789f rejects signed PAX record-length prefixes before calling bb_strtou. Exact-head BusyBox TAR #47219814424 passed on that commit.

### Historical task — BusyBox tar PAX/GNU extension parsing and extraction safety

- Baseline `b9c1be27a9db356cd6e6e1029a1285a9a7907abd`: BusyBox tar #47200046221, Process inventory #47200046344, USB hotplug #47200046222, HTTPD security #47200046225 and NVRAM audit #47200046414 PASS.
- Per-file POSIX `linkpath=` support is committed as `c83a2bbfc71099fdf6278b100860d77129c36d41`; exact-head BusyBox tar #47200805953 PASSed GNU89/ASan/UBSan size tests, source contract, safe-extract unit, host tar build and PAX/GNU archive integration.
- Global PAX `path=`/`linkpath=` strict rejection is committed as `d993738c00fdd91016ccd1787a8ad7edc8c2299a`; exact-head BusyBox tar #47201395240 PASSed after completing all the same build and integration steps, including rejection of global path/linkpath before following members and acceptance of unrelated global `comment=`.
- Exact-head c83 XY-C1 run #47200805689 later completed PASS, including Build, TRX verification and artifact upload. Its ancillary AI docs, MiniUPnP select/NFQUEUE/UDP, Process inventory, USB hotplug, NVRAM and 802.1x runs also PASSed.
- Ancillary exact-head d993 results at last poll: XY-C1 #47201395204, USB hotplug #47201395361, NVRAM #47201395327, MiniUPnP UDP #47201395326, MiniUPnP NFQUEUE #47201395316, MiniUPnP select #47201395270, AI docs #47201395271 and Process inventory #47201395235 were still IN_PROGRESS.
- Current extractor validates final member and hardlink source names, rejects absolute/parent/symlink-parent traversal, ignores `.`/repeated `./` directory entries so archive metadata cannot chmod/chown the caller's extraction root, and skips chmod/chown for hardlinks to symlink inodes.
- POSIX defines persistent global `path/linkpath` behavior, but this reader does not track it; the firmware policy explicitly rejects those two global member-identity overrides before extracting following members, while unrelated global `comment=` remains accepted. Per-file PAX linkpath and path are supported.
- Per-file POSIX `linkpath=` support is committed as `c83a2bbfc71099fdf6278b100860d77129c36d41`; global `path/linkpath` rejection is committed as `d993738c00fdd91016ccd1787a8ad7edc8c2299a`; zero-length per-file override deletion and last-record-wins are committed as `62d1b39ffc98d572bd182f94e9afcc13321df767`.
- The 62d source-contract run #47201777087 exposed a stale unconditional-`xstrdup` checker expectation. Checker-only repair `d9f4393d80424623e3169527e3cec0a00c287545` fixed it; exact-head BusyBox tar #47202071355 PASSed GNU89/ASan/UBSan policy tests, source contract, safe-extract unit, host tar build and malformed/oversized PAX integration.
- Exact-head embedded-NUL PAX path/linkpath guard and archive tests are committed as `dbf002c04c5ff3527ec3189fa685d74891965af4`. BusyBox tar #47202666223 PASSed GNU89/ASan/UBSan policy tests, source contract, safe-extract unit, host BusyBox tar build and archive integration; both NUL path and hardlink-target tests executed in the final integration step.
- Optional `RHT.security.selinux` PAX context values now reject embedded NUL before `xstrdup()`; exact-head a86 source contract covered that branch, but host runtime does not compile SELinux support.
- Both SELinux context application and reset now fail closed on nonzero return values. Exact-head #2c4938629e5af855a0c5960be42ad5645316659b BusyBox tar #47203686353 PASSed the complete GNU89/ASan/UBSan, source-contract, safe-extract, host-build and archive-integration workflow.
- The same code previously tested the local `sctx` pointer after freeing the per-file PAX context string. The pointer's value is no longer usable after the pointed allocation is freed; this slice records successful context application in an integer flag and uses that flag for the reset path, eliminating a post-free pointer test.
- Global `path/linkpath` remain explicitly unsupported and rejected; unrelated global `comment=` is accepted. Empty per-file path/linkpath values clear GNU/PAX overrides and fall back to ustar. Do not change legitimate symlink-target semantics.

- Per-file POSIX PAX `size=` support is implemented in source commit `d977f7ab655ebde9539f672a24cf19fe278c6482`: strict length-delimited decimal parsing, overflow rejection against `OFF_T_MAX`, last-record-wins, empty-value deletion, and a one-shot override applied to regular data members. PAX/global extension and member payload extents are checked against the signed archive-offset limit including 512-byte padding.
- Global PAX `size=` is deliberately rejected (`unsupported global PAX size attribute`); global persistent attributes are not tracked by this reader. Nonzero per-file PAX size on symlink, hardlink, directory or special entries is also rejected rather than misframing member data. Do not silently weaken either fail-closed boundary.
- PAX-size unit and integration coverage was added in `d977f7a` and expanded in `f03db72`: size larger/smaller than ustar, duplicate records/last wins, empty deletion, zero-byte member, malformed/oversized PAX header clearing pending state, invalid decimal/NUL/overflow values, unsupported global size and non-regular member size, with following-member framing checks.
- The first d977 exact-head BusyBox run #47205809170 failed only because the source-contract checker expected a one-line extent-guard expression although production source wrapped the call across lines. Checker repair `e99d82faf9575b40534c4a66011699e3925e39b2` fixed the formatting assumption; its exact-head BusyBox run #47205981588 passed. The later f03 checker uses the last production extent-guard occurrence and exact-head BusyBox run #47206236405 passed the complete host workflow, including all new archive tests.
- Exact-head f03 process-lifecycle inventory #47206236194 passed. USB storage hotplug run #47206236401 was still in progress at checkpoint; it is ancillary to the tar slice.
- XY-C1 firmware validation run #47205809221 was still in progress for source commit d977 (same production source as f03; later f03 changes are tests/checker only). Its `Build XY-C1` step was still running; TRX verification and artifact upload had not started. Do not report firmware build PASS until all three L3 steps succeed.


## Verification boundary

- Main before this checker repair: 42ca34f56adbdbc1d4f8eac8cdc5815de105789f; frozen backup remains 72f4f157a084f8184b9597ca5bf334b8080e5807.
- Exact-head 42ca: BusyBox TAR #47219814424 PASS; AI docs #47219814373 PASS; process inventory #47219814791 PASS; 802.1x #47219814374 PASS; MiniUPnP UDP #47219814509 PASS; select #47219814641 PASS; NFQUEUE #47219814771 PASS. USB storage #47219814427, NVRAM #47219814639 and XY-C1 #47219814437 were still in progress at last poll.
- Exact-head 4f switch CLI #47219685662 failed at the newly added Python source assertion because a normal Python string interpreted backslash-n; current checker repair uses raw literals. Exact-head 4f AI docs #47219685723 and HTTPD #47219685728 passed; process lifecycle #47219685685 and other MiniUPnP/network regressions passed.
- Exact-head ad2 HTTPD #47219379763 and AI docs #47219379771 passed after correcting the previous PVID checker expectation. L3 firmware status for production switch diagnostics remains pending; physical router L4 NOT VERIFIED.

- Main before the current switch diagnostic slice: `ad2f8da3b1405075267ab1e28f49f53a6d1686ba`; immutable backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- On ad2f8da, AI handoff docs #47219379771, HTTPD #47219379763, workflow size guard #47219379770, MiniUPnP UDP #47219379773, NFQUEUE #47219379934, select #47219379806 and 802.1x #47219379783 all PASS. The new production format correction has not yet been validated by exact-head Actions.
- HTTPD #47218985785 failed on the earlier 7c SHA due to a stale assertion expecting the old signed PVID conversion; commit ad2f8da corrected the checker and its own exact-head HTTPD run passed. No HTTPD runtime failure was observed.
- Firmware L3 for the current switch changes is pending exact-head XY-C1 Build + TRX + artifact results; hardware L4 remains NOT VERIFIED.

- Historical SELinux validation ancestor `2c4938629e5af855a0c5960be42ad5645316659b`: BusyBox tar #47203686353 PASSed context-set/reset source contracts and host archive tests. The subsequent sctx lifetime correction is covered by later exact-head BusyBox PASS runs.
- Current production source commit: `d977f7ab655ebde9539f672a24cf19fe278c6482`; current main before this handoff commit: `f03db72d1bbc20d5bf431d270251bb3c2cc61a95`; frozen backup remains `72f4f157a084f8184b9597ca5bf334b8080e5807`.
- Latest exact-head BusyBox tar run #47206236405 on f03: PASS. All steps passed: GNU89/ASan/UBSan policy unit; PAX/GNU boundary tests; production parser/source contract; safe-extract GNU89/ASan/UBSan unit; host BusyBox tar build; malformed/oversized GNU/PAX archive integration, including per-file PAX size override, zero-size and pending-state clearing tests.
- Exact-head source-contract correction run #47205981588 on e99 also PASSed the complete host workflow. d977 run #47205809170's one failure was checker-only (multiline source formatting), fixed in e99 and further hardened in f03.
- Exact-head XY-C1 production build #47205809221 (source d977) remains IN_PROGRESS at checkpoint: `Build XY-C1` not yet completed; `Verify TRX output` and artifact upload pending. No firmware PASS claim is made.
- Exact-head f03 Process lifecycle inventory #47206236194: PASS. Exact-head f03 USB storage hotplug #47206236401: IN_PROGRESS at checkpoint. The d977 NVRAM audit #47205809018 and USB hotplug #47205809054 both completed PASS.

- Exact-head a86 BusyBox tar run #47203102181 PASSed the complete host workflow: GNU89/ASan/UBSan policy, source contract, safe-extract unit, host BusyBox tar build and malformed/oversized PAX archive integration. SELinux-specific runtime behavior is not enabled in this host build; its branch is enforced by source contract only.
- XY-C1 production-source run #47185476702: PASS. Jobs: [{"name":"Cross-build XY-C1 firmware","status":"completed","conclusion":"success"}]. Relevant build steps: [{"name":"Detect firmware production input changes","status":"completed","conclusion":"success"},{"name":"Build XY-C1","status":"completed","conclusion":"success"},{"name":"Verify TRX output","status":"completed","conclusion":"success"},{"name":"Run actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9","status":"completed","conclusion":"success"},{"name":"Report host-only validation","status":"completed","conclusion":"skipped"}]. L3 requires Build XY-C1, TRX verification and artifact upload all SUCCESS.
- VPN lifecycle #47185295480 on `781db47` passed its policy/file/callback and source-contract tests. `add7ef` XY-C1 #47181921265 passed Build, TRX verification and artifact upload for the earlier DHCPv6 API + VPN client tree.
- The exact `6ec648` Redsocks lifecycle, workflow-size, MiniUPnP NFQUEUE/UDP/select, 802.1x and AI handoff runs were recorded PASS.
- Historical PID 1 SIGUSR1 source `67218c29a15e98cf6a9b81f1e4a1f4410486fbc6` retains XY-C1 Build/TRX/artifact PASS #47170529315.
- Physical-router L4, BusyBox/MIPS runtime and live VPN end-to-end behavior remain NOT VERIFIED. No local firmware checkout/build or physical device was available.

## DHCPv6 rollback ownership and CI contract repair

- Source commit `6047034b45ab26f858923ec6cff7b289922b9e9f` changes `start_dhcp6c()` to report whether this attempt still owns a live client after environment-cleanup compensation. `wan6_up()` rolls back only while `dhcp6_client_started` is true.
- The production build exposed the missing public declaration update: `net_wan6.c` used the two-argument API while `rc.h` still advertised the old one-argument prototype. Commit `e1350aa8d6345d59637942506cfd025a3f25c2dc` updated `rc.h`. The exact `add7ef` XY-C1 run later passed Build, TRX verification and artifact upload.

## VPN client route lease — selector hardening

- `add7ef178280b8345a700e9f0d88f6f63230fd1d` requires optional `vpnc_rnet`/`vpnc_rmsk` to be both empty or both valid IPv4 literals, returning `EINVAL` for partial/malformed pairs.
- This follow-up additionally requires remote netmasks to be contiguous prefix masks, both for current configuration and persisted VCL1 lease records. It also repairs the malformed-mask test so it exercises the validator rather than the NULL-output guard.

## Exact first action for the next GPT

Fetch current main and the frozen backup. Verify exact-head switch CLI and AI handoff documentation Actions for the raw-string assertion repair; then poll XY-C1 and NVRAM parent runs accurately. The production switch diagnostic fixes need exact-head XY-C1 Build, TRX verification and artifact upload before L3 can be claimed. Physical-router L4 remains NOT VERIFIED.
