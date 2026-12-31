## 2026-12-31 — repository continuation status

Startup recovery was completed once. Only `main` is authorized. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged.

Current parent: `3f79241e2385e7819f728fc9fb7009793b0442db`. Recent changes on main: (1) hard-pin MentoHUST production executable and isolate host test fixtures, (2) validate bridge wireless mode selectors with shared 0..4 policy, and (3) align WAN VLAN checker with the new strict PCP 0..7 validation. The MentoHUST fixture-scope correction is present in `a122455...`; its Process fail-closed run #52952888728 was still in progress at last poll. On `a122455...`, HTTPD, 802.1x, LLTD, AI handoff and all listed MiniUPnP test workflows completed PASS; Process was still running.

WAN route run #52952661807 failed at the static checker because it still required PCP bitmask truncation, which production intentionally removed in favor of EINVAL for values outside 0..7. That checker has been updated in `3f79241...`; the three workflow runs returned for that exact commit were queued, and no WAN-route rerun result is claimed. The strict VLAN filter source change below also modifies the production net_lan snapshot and is expected to exercise the WAN route checker on the exact next SHA.

Confirmed source defect: the WAN UI `Advanced_WAN_Content.asp` uses only radio values `vlan_filter=0` and `vlan_filter=1`. The LAN switch snapshot previously compared only against `1`; every other successfully read string (including malformed `2`, `-1`, or `01`) silently became disabled and allowed switch topology setup to continue. This slice now accepts empty/missing (legacy disabled), exact `0`, and exact `1`; malformed values fail with EINVAL before per-port settings or hardware operations. Same-transaction read failure and null cases are covered by policy tests and both WAN/LAN checker contracts.

Parent `a122455...` still had Process fail-closed #52952888728 in progress at last poll. LAN bridge and wireless regression #52952661871 on its ancestor passed; WAN route #52952661807 failed only in its stale PCP source contract. Local shell/Python tests NOT RUN (no local checkout/runtime); physical router L4 NOT VERIFIED.

## Latest continuation handoff — reject malformed persisted VLAN filter values

- Parent: `3f79241e2385e7819f728fc9fb7009793b0442db`.
- Runtime defect: `lan_switch_vlan_nvram_snapshot()` previously used exact-match-to-`1` as a boolean, so arbitrary readable values were treated as disabled. WAN UI defines only `0` / `1`; corrupt selectors can no longer disable VLAN filtering implicitly.
- Use `rc_wan_nvram_copy_value()` within the same open NVRAM transaction; `rc_bridge_init_vlan_filter_value_status()` permits empty, exact `0`, exact `1` only. Backend errors propagate; malformed text is EINVAL. Failure exits through the transaction close/error path before switch/PHY changes.
- Added policy tests for empty/0/1, 2, -1, 01, true, backend EACCES, null value and null output. Updated LAN bridge and WAN route source checkers to validate read/selector ordering and reject the removed permissive match.
- Next: inspect exact-SHA Actions for WAN route and LAN bridge; re-poll MentoHUST/Process #52952888728 from a122 and inspect any failure. Continue other bridge/VLAN readiness defects only after current slice Actions.
- Frozen backup untouched; no local or router hardware tests claimed.

## 2026-12-31 — repository continuation status

Startup recovery was completed once. Only `main` is authorized. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged.

Current `main`: `a122455dd074f8269e4bfdc69075d3f30c829ac1`. Commit `a122455...` relocates the MentoHUST temporary executable fixture into `check_mentohust()`; exact-head process regression is queued and needs verification. The bridge wireless selector validation from `7112628...` is present; its LAN bridge regression and companion jobs passed on that SHA.

WAN route operation status #52952661807 failed only at the static `scripts/check_wan_vlan_setup.py` check: it still expected the removed three-bit truncation of VLAN PCP. Production now explicitly rejects PCP outside 0..7 before switch/PHY writes, with boundary tests. This follow-up updates the stale checker; no production behavior is changed by this slice. Parent `a122455...` exact-head Actions include Process and companion suites queued/in progress; re-poll all exact-SHA runs after the checker adjustment.

Known next code issue, not yet fixed: WAN UI `Advanced_WAN_Content.asp` exposes only `vlan_filter` values `0` and `1`, but runtime snapshot compares only against `1` and treats malformed values such as `2`, `-1` or `01` as disabled rather than aborting. Implement strict canonical selector validation before switch/PHY effects after this checker is green. Local shell/Python tests NOT RUN (no local checkout/runtime); physical router L4 NOT VERIFIED.

## Latest continuation handoff — align WAN VLAN checker with strict PCP validation

- Parent: `a122455dd074f8269e4bfdc69075d3f30c829ac1`. The exact WAN route run #52952661807 failed at job #163945867323, step 50 `Verify WAN VLAN and bridge error propagation`.
- The failure is stale source-contract logic: `scripts/check_wan_vlan_setup.py` required `vlan_pri[...] &= 0x07`, but the production fix intentionally removed lossy masking and calls `rc_bridge_init_vlan_priority_status()` for each read value. Invalid values (negative, >7, extremes) now abort before hardware writes. The bridge regression already covers those values.
- Updated the WAN VLAN checker to enforce checked read before range validation, no three-bit masking, an explicit fail-closed diagnostic, and the regression marker.
- Next: inspect exact-head Actions for this checker repair and MentoHUST checker relocation. Then implement strict `vlan_filter` radio-value validation (exact empty/0/1 only; reject other strings).
- Preserve concurrent bridge wireless selector change; frozen backup untouched. No local or hardware tests claimed.

## 2026-12-31 — repository continuation status

Startup recovery was completed once. Only `main` is authorized. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. PR #1 remains closed/unmerged.

Latest bridge selector fix: `7112628e331bb269845128f2a515c545c513b49f`. It applies the existing 0..4 Ralink mode_x resolver to both bridge radio mode selectors; invalid values abort and clear the snapshot before bridge side effects. Added negative selector regression tests and source-checker coverage.

The new bridge fix's exact-head Actions at last poll: LAN bridge #52952661871 and AP/router mode #52952661848 in progress; Wireless radio #52952662105 queued; Wireless DBDC cross-build #52952661975 queued; XY-C1 #52952662124 in progress. MiniUPnP select #52952661913 and UDP receive framing #52952661841 passed; remaining listed jobs were queued/in progress.

An independent MentoHUST lifecycle-checker run on parent `41413581fb013c21fd3fa84c3aaa6156178cff1f` failed in `check_scutclient()`: MentoHUST's temporary binary fixture had been inserted into the SCUT test function, where its source was SCUT's wrapper and therefore did not contain the hard-pinned MentoHUST executable path. The fixture also left `test_script` undefined in `check_mentohust()`. This repair moves the private wrapper fixture and launch-path assertion into the MentoHUST test, removes both from SCUT coverage, and writes a valid executable fixture using real newline characters.

Prior VLAN PCP fix `b5a3496d820e1f6871c94b5a9851c28f3c20aef7` exact-head passes: LAN bridge #52952184784, Wireless radio #52952184565, RTL8367 VLAN apply #52952184614, Firewall Startup #52952184657, process lifecycle inventory #52952184603, NVRAM audit #52952184780, DNSMasq #52952184533, detect_link #52952184539, detect_internet #52952184596 and 802.1x #52952184715. Process fail-closed #52952184604 was cancelled after superseding work; XY-C1 #52952184704 was still pending at last poll.

No local checkout/runtime: shell/Python tests NOT RUN outside Actions. No physical router validation claimed.

## Latest continuation handoff — repair MentoHUST lifecycle test fixture scope

- Parent: `7112628e331bb269845128f2a515c545c513b49f`; failure source: Process regression #52952304678, job #163944786141.
- The failing assertion looked for `mentohust_binary=/usr/bin/bin_mentohust` inside `SCUT_SCRIPT`, because the temporary MentoHUST fixture block had landed in `check_scutclient()`. The MentoHUST test used `test_script` but never defined it in its own scope.
- Moved temporary executable creation and private-wrapper substitution into `check_mentohust()`; the real production wrapper remains pinned to `/usr/bin/bin_mentohust`. Removed Mento-specific launch assertion/fixture from SCUT tests and put the absolute `-x` assertion after successful MentoHUST start. The fixture now contains actual newline bytes.
- Parent bridge regression #52952661871 / AP-router #52952661848 / XY-C1 #52952662124 were in progress; Wireless radio #52952662105 and DBDC cross-build #52952661975 queued. Exact-head check all runs after this repair.
- Local tests not run; no hardware validation claimed.

## Previous continuation status — 2026-12-31

Startup recovery was completed once. Only `main` is authorized. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 remains closed/unmerged.

Current parent: `41413581fb013c21fd3fa84c3aaa6156178cff1f` (`test(mentohust): update lifecycle source contract`). It updates the stale MentoHUST lifecycle checker and uses a private wrapper copy in tests while production keeps its hard-pinned executable. Exact-head Actions: Process inventory/fail-closed #52952304678 in progress at last poll; ten companion jobs (MiniUPnP variants, HTTPD, 802.1x, AI handoff and LLTD lifecycle) completed success.

The previous VLAN PCP fix `b5a3496d820e1f6871c94b5a9851c28f3c20aef7` has exact-head PASS for LAN bridge #52952184784, Wireless radio #52952184565, RTL8367 VLAN apply #52952184614, Firewall Startup #52952184657, process lifecycle inventory #52952184603, NVRAM audit #52952184780, DNSMasq #52952184533, detect_link #52952184539, detect_internet #52952184596 and 802.1x #52952184715. Process fail-closed #52952184604 was cancelled after the checker-repair commit superseded it; XY-C1 #52952184704 was still running at last poll.

New bridge review found that `rc_bridge_wireless_state_read()` checked NVRAM read errors but copied `rt_mode_x`/`wl_mode_x` without applying the shared 0..4 Ralink selector validator, although these fields steer AP-client/WDS cleanup. This change uses `wireless_radio_mode_x_resolve()` for both modes. Invalid values return EINVAL and clear the entire snapshot before bridge side effects. Tests cover -1, 5, INT_MIN and INT_MAX for each band.

No local checkout/runtime: local shell/Python tests NOT RUN. No physical router validation claimed.

## Latest continuation handoff — 2026-12-31 (validate bridge wireless mode selectors)

- Parent: `41413581fb013c21fd3fa84c3aaa6156178cff1f`.
- Shared `wireless_radio_mode_x_resolve()` now validates both `rt_mode_x` and `wl_mode_x` in the bridge snapshot. Invalid values cannot fall through AP-client/WDS cleanup checks.
- Added tests for -1, 5, INT_MIN, INT_MAX per band; both invalid paths verify early abort and all snapshot fields reset. Updated `check_bridge_init_waits.py`; existing workflow includes all changed test/source paths.
- Parent MentoHUST checker repair exact-head Process #52952304678 was pending; ten companion jobs passed. Prior VLAN-PCP SHA b5a3496: LAN bridge, wireless, RTL VLAN, firewall, process inventory, NVRAM audit, DNSMasq, detect_link, detect_internet and 802.1x passed; its process fail-closed was cancelled; XY-C1 was pending.
- Next: inspect exact-SHA LAN bridge, Wireless radio and firmware actions. Local tests/hardware not claimed.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` unchanged; PR #1 closed/unmerged.

## Previous continuation status — 2026-12-31

Startup recovery was completed once. Only `main` is authorized. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 remains closed/unmerged.

Current `main`: `b5a3496d820e1f6871c94b5a9851c28f3c20aef7`. The last commit rejects persisted VLAN PCP values outside 0..7 before any switch/PHY mutation, replacing silent bit-mask truncation; boundary/overflow regression and source checker were added in the same commit. Its exact-head Actions are still running at last poll.

The Process fail-closed workflow on `5619fc1d462f4cf9d6c8c9d36687ba39ebd6616d` FAILED in `scripts/check_optional_app_start_status.py`: the MentoHUST source contract expected the removed `mentohust_exec` variable even though production now correctly separates `mentohust_process_name=bin_mentohust` from hard-pinned `mentohust_binary=/usr/bin/bin_mentohust`. The preceding checked-NVRAM test passed on that SHA. This continuation updates the stale source contract and moves the checker’s full lifecycle test to a private wrapper copy with a temporary executable, preserving the production path. The Process workflow already filters this checker file.

After parent `b5a3496d820e1f6871c94b5a9851c28f3c20aef7`, exact-head runs observed in progress: Process fail-closed #52952184604, XY-C1 firmware #52952184704, process inventory #52952184603, plus several independent network/service tests. Check each current run on the exact SHA; do not carry forward pending parent status as PASS. Local shell/Python tests are NOT RUN because no local checkout/runtime is available. Physical router L4 remains NOT VERIFIED.

## Latest continuation handoff — 2026-12-31 (repair MentoHUST lifecycle checker)

- Parent: `b5a3496d820e1f6871c94b5a9851c28f3c20aef7`; no startup/backup re-audit.
- Root cause: stale contract in `check_mentohust()` asserted `pl_stop_named "$mentohust_exec"` and `pl_wait_started "$mentohust_exec"`; current production wrapper uses `mentohust_process_name` for procfs identity and `mentohust_binary` for `start-stop-daemon -x`. The Process job failed in this assertion after the checked-NVRAM auth-client regression itself passed.
- The checker now asserts the split identity, fixed executable path, no environment override, and absolute launch argument. The lifecycle tests create an executable in their temporary directory and execute a private wrapper copy where only `/usr/bin/bin_mentohust` is substituted. All eleven checker invocations use this test copy; the successful start asserts the mock receives `-x <temporary binary>`.
- The Process workflow already watches `scripts/check_optional_app_start_status.py`; exact-head Actions for this repair must validate the full lifecycle suite.
- The preceding `b5a3496...` VLAN-PCP validation source change is a separate logical slice: it rejects invalid persisted priorities instead of truncating them, with boundary tests. Its exact-head CI was in progress at last poll.
- Next: inspect exact-head Process/XY and related Actions; then resume targeted `init_bridge()` / switch VLAN and WAN-PHY readiness review, followed by another distinct code defect only when reproducible.
- Frozen backup remains untouched; no local tests or physical-router result claimed.

## 2026-12-31 — repository continuation status

Startup recovery was completed once. Only `main` is authorized. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 remains closed/unmerged.

This slice starts from `5619fc1d462f4cf9d6c8c9d36687ba39ebd6616d`. The current source review found a checked-configuration gap in `lan_switch_vlan_nvram_snapshot()`: six persisted VLAN PCP values were silently truncated with `& 0x07`. Invalid values (for example 8 or -1) could therefore be accepted as a different valid hardware priority, bypassing the MTK/RTL backend's explicit 0..7 validation. The snapshot now rejects out-of-range priorities with EINVAL before it closes the NVRAM transaction and before switch/PHY changes. Added boundary/overflow regression coverage and source-contract assertions.

Parent exact Actions at last poll: MentoHUST #52951683793 PASS; Legacy wrapper #52951683792 PASS; HTTPD #52951683878 PASS; 802.1x #52951683925 PASS; MiniUPnP #52951683814, #52951683777, #52951683801, #52951683839, #52951683775 and #52951683830 PASS; AI handoff #52951683869 PASS; workflow-size guard #52951683773 PASS. Process inventory and lifecycle fail-closed #52951683822, USB storage #52951683798, and XY-C1 #52951683821 were in progress at last poll. The earlier `c18efc9...` process-inventory run failed at checked-NVRAM auth-client fixture; `5619fc1...` added an isolated source-copy fixture, and that exact-head process run still needed its final result.

No local checkout/runtime is available: local shell/Python tests NOT RUN. No physical router/hardware validation is claimed.

## Latest continuation handoff — 2026-12-31 (reject truncated persisted VLAN priorities)

- Parent: `5619fc1d462f4cf9d6c8c9d36687ba39ebd6616d`; only main may be advanced. No startup/backup re-audit.
- Source defect: `lan_switch_vlan_nvram_snapshot()` masked persisted `vlan_pri_*` values with `& 0x07`, silently aliasing invalid values (8 -> 0 and -1 -> 7) before the MTK/RTL 3-bit range validators could see them.
- The snapshot now checks each value against 0..7 and returns EINVAL before any switch/PHY side effect. Added a GNU89 policy helper, regression boundaries (0, 7, -1, 8, 256, INT_MIN, INT_MAX), and checker assertions that integration no longer masks the value.
- Parent `5619fc1d462f4cf9d6c8c9d36687ba39ebd6616d` exact-head MentoHUST, Legacy wrapper, HTTPD, 802.1x, AI handoff, workflow-size guard, and six MiniUPnP checks completed PASS. Process fail-closed #52951683822, USB hotplug #52951683798 and XY-C1 #52951683821 were pending at last poll; inspect the new source commit's exact runs.
- Local tests and hardware validation are not claimed. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.

## Previous continuation status — 2026-12-31

Startup recovery was completed once. Only `main` is authorized. Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it. PR #1 remains closed/unmerged.

Current `main` before this hardening slice: `c18efc969e24edc75e2a1addee530e9956f5fbf1`. The absolute ROMFS daemon path is `/usr/bin/bin_mentohust`; the process identity remains `bin_mentohust`. On this parent, MentoHUST path regression #52951421046 and Legacy wrapper #52951420956 PASS, as do AI handoff, workflow-size guard, HTTPD, 802.1x and all listed MiniUPnP runs (12 completed PASS total). Process inventory regression #52951421011 and process lifecycle inventory #52951420949, USB storage #52951420960, and XY-C1 #52951421136 were still in progress at last poll.

The prior `100848ad...` process workflow failure was a fixture mismatch: the auth-client NVRAM harness lacked the fixed ROMFS binary, so the production wrapper correctly returned 127 before the injected NVRAM failure could return 47. The first fixture-repair commit used a production environment override to exercise preflight failures. This slice removes that override so daemon selection is immutable, while using test-only wrapper copies with temporary executable paths in both test harnesses. It retains absent, directory and non-executable preflight cases.

No local checkout/runtime is available: local shell/Python tests NOT RUN. No physical router/hardware validation is claimed.

## Latest continuation handoff — 2026-12-31 (pin MentoHUST production executable path)

- Parent: `c18efc969e24edc75e2a1addee530e9956f5fbf1`; this atomic slice hardens the executable path and test fixtures only.
- Production `trunk/user/mentohust/scripts/mentohust.sh` once again hard-pins `/usr/bin/bin_mentohust`; the environment variable override has been removed to prevent inherited environment from selecting a different executable.
- Host tests create a temporary executable and a private copy of the wrapper with only the literal ROMFS path replaced. The three negative tests still exercise missing, directory and non-executable paths and require status 127 before config publication or daemon launch. The auth-client NVRAM regression now uses the same isolated-copy method.
- `scripts/check_mentohust_binary_path.py` asserts the fixed production path and both test-fixture contracts. Its workflow triggers when either fixture changes. The legacy-wrapper checker also requires the private-copy fixture.
- Parent exact-head Actions: 12 completed PASS including the MentoHUST and Legacy wrapper workflows; process inventory regression, process lifecycle, USB hotplug and XY-C1 were in progress at last poll. Inspect exact-head Actions for this commit; do not assume pending parent jobs passed.
- Next after exact-head CI: continue the targeted `init_bridge()` / switch VLAN + WAN PHY readiness handoff review, which is the next item recorded by the prior handoff. Do not repeat the completed OpenSSH lock/start review or startup/backup recovery.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; PR #1 remains closed/unmerged.

## Previous continuation status — 2026-12-31

Startup recovery was completed once. Only main is authorized. Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; do not touch. PR #1 remains closed/unmerged.

Current main parent: fce9da9f1a3547dba895ae2ff20600b3cd128330. Source SHA 36a98961d8f049994fae10322a2064603c9ecd88 has 17/17 exact-head Actions PASS, including PPPoE, WAN route/teardown/DHCP, process inventory, VPN, IPv6, 802.1x, MiniUPnP, HTTPD, AI handoff and XY-C1 build/TRX verification. Artifact id 18323437387 (13,083,258 bytes). This is CI evidence, not physical router validation.

No local checkout/runtime is available; local shell tests NOT RUN. The MentoHUST-specific workflow added in this commit is pending exact-head Actions.

## Latest continuation handoff — 2026-12-31 (MentoHUST executable path hardened)

- Parent: fce9da9f1a3547dba895ae2ff20600b3cd128330. Main only; do not repeat startup/backup/PR recovery.
- Package Makefile installs the daemon at /usr/bin/bin_mentohust. BusyBox start-stop-daemon sets startas=execname and calls execvp(startas, argv), so the previous relative bin_mentohust depended on inherited PATH.
- Script now separates mentohust_process_name=bin_mentohust (used for procfs/comm lifecycle identity) from mentohust_binary=/usr/bin/bin_mentohust (used by start-stop-daemon -x). It verifies the installed path is a regular executable after the already-running check but before generating or publishing config credentials.
- Added scripts/check_mentohust_binary_path.py and .github/workflows/mentohust-binary-path.yml to guard the ROMFS destination, launch path, process identity, preflight order, BusyBox execvp semantics and RC caller. Local sh/checker execution NOT RUN here; exact-head workflow pending.
- Next: inspect this SHA's workflow. On PASS, continue OpenSSH func_start idempotence/concurrency and process identity; on FAIL, inspect logs and repair.
- Frozen backup backup/pre-plugin-overhaul-2026-11-14 remains 72f4f157a084f8184b9597ca5bf334b8080e5807; do not touch. PR #1 remains closed/unmerged.

## Previous handoff — 2026-12-31 (PPPD regular-file preflight)

- Current main parent: `2a2b45087791eed3740fe52c36707062bf79e764`; this commit strengthens the absolute PPPD check to require both a regular file and execute permission, with a directory-path regression (result SHA: THIS COMMIT).
- Normal PPPoE-MWAN startup now validates `/usr/sbin/pppd` with `-f` and `-x` before checked NVRAM reads and destructive old-session cleanup. Cleanup-only remains before the check.
- Tests cover absent PPPD, executable-directory path, preservation of old macvlan and credentials on normal-start preflight failure, and successful cleanup-only operation with PPPD absent. Source contract asserts the order and test labels.
- Exact parent `2a2b45087791eed3740fe52c36707062bf79e764`: PPPoE #52922148773 PASS; WAN DHCP #52922148850 PASS; WAN route #52922148744 PASS; Process #52922148908 PASS; AI handoff #52922148819 PASS. XY-C1 #52922148788 still `in_progress` at last poll. Check exact-head Actions for THIS COMMIT.
- Older 8bee checker-fix exact WAN route #52921873174 PASS; its XY-C1 #52921873194 was still running. The earlier 6f run had PPPoE #52921607517 and WAN DHCP #52921607285 PASS; WAN route failed from stale checker label, corrected in 8bee.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. PR #1 remains closed/unmerged.
- No local test runtime, shell/C test, firmware/TRX build artifact or hardware/router validation is claimed.
- Next: poll exact-head PPPoE, WAN DHCP, WAN route, Process and XY-C1 Actions; inspect any failures. Continue separate PPPoE-MWAN lifecycle review; do not re-audit the completed peer inventory and PPPD preflight fixes.

## Previous handoff — 2026-12-31 (PPPD preflight fixture correction)

- Current main before this test-only commit: `c92cb0aed8619aac389f4ce658aeaba3f71e697e`; this commit corrects the test fixture newline and covers cleanup-only operation while PPPD is missing (result SHA: THIS COMMIT).
- Production preflight `c92cb0aed8619aac389f4ce658aeaba3f71e697e`: normal `mwan.sh` checks executable `/usr/sbin/pppd` before checked NVRAM reads or deleting old macvlans/options. Cleanup-only branch remains before the PPPD check.
- Test fixture issue found before CI result: the new line wrote two literal backslashes, causing the file-content comparison to fail. Corrected to one newline escape. Added a test to hide the fixture PPPD, preserve old state on normal-start failure 127, then successfully remove the stopped-session interface/options in cleanup-only mode without NVRAM or PPPD.
- Source-contract checker now requires both assertions. Check exact-head Actions for THIS COMMIT.
- Previous checker fix `8beec75e1c11f5de2a8229ba9bb444472c884c55`: WAN route #52921873174 PASS; AI handoff #52921873206 PASS; MiniUPnP SSDP M-SEARCH #52921873246 PASS; other MiniUPnP jobs #52921873192/#52921873179/#52921873149/#52921873148 PASS. XY-C1 #52921873194 was still in progress at last poll.
- On `6f32c20c...`: PPPoE multi-WAN #52921607517 PASS, WAN DHCP #52921607285 PASS, Process #52921607333 PASS, AI handoff #52921607268 PASS, MiniUPnP and 802.1x runs listed in dev_log PASS. WAN route #52921607215 failed only due to stale checker label, corrected in 8bee.
- On prior `787f0a...` the CI fail was only the obsolete duplicate test expecting partial route policy; removed in 6f32.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. PR #1 remains closed/unmerged.
- No local checkout/test runtime, local shell/C test, firmware/TRX build result or router/hardware result is claimed.
- First action next: poll exact-head PPPoE, WAN DHCP, WAN route, Process and XY-C1 runs for this commit; inspect any failed step logs. Then continue independent PPPoE-MWAN lifecycle audit without repeating completed peer inventory or PPPD preflight work.

## Previous handoff — 2026-12-31 (PPPoE-MWAN PPPD preflight)

- Current main base before this commit: `8beec75e1c11f5de2a8229ba9bb444472c884c55`; the current logical slice preflights the absolute `/usr/sbin/pppd` binary before NVRAM reads and destructive PPP session cleanup (result SHA: THIS COMMIT).
- New source change in `trunk/user/pppoe/mwan.sh`: after the cleanup-only branch and generic required applet checks, normal startup now requires `-x /usr/sbin/pppd` or returns 127 before old macvlan interfaces/options are removed. Cleanup-only remains usable without PPPD.
- Regression in `trunk/user/pppoe/tests/mwan_lifecycle.sh`: hide the fixture PPPD binary; require status 127, no command/NVRAM side effects, and preservation of old macvlan and credential-bearing options file. Restore the fixture binary before subsequent tests.
- Added `scripts/check_pppoe_mwan_status.py` source contract for this ordering. Check exact-head WAN route, WAN DHCP, PPPoE multi-WAN and XY-C1 Actions for THIS COMMIT.
- Immediately preceding checker repair `8beec75e1c11f5de2a8229ba9bb444472c884c55` updates the route lifecycle contract from the retired test label to the new fail-closed peer inventory regression and asserts the guard's position before first route publication. At last poll, XY-C1 run #52921873194 was in progress; WAN route #52921873174 and multiple other jobs were queued. Verify their exact outcomes.
- On source/test SHA `6f32c20c14dd916628ab61b5586be75112dafa29`: PPPoE multi-WAN #52921607517 PASS; WAN DHCP callback #52921607285 PASS; Process inventory #52921607333 PASS; AI handoff #52921607268 PASS; MiniUPnP UDP #52921607376 PASS; MiniUPnP NFQUEUE #52921607271 PASS; 802.1x #52921607287 PASS. WAN route #52921607215 failed only because its checker retained the obsolete test label; this was updated in 8bee.
- Earlier checker fix `6e9b3967af3d13a37a9aab2fd482561c8c9a05fd`: Process #52921123950, HTTPD #52921123900, LLTD #52921123936, Service ESRCH #52921123941 all PASS.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not touch. PR #1 closed/unmerged.
- No local checkout/test runtime, local shell/C tests, firmware/TRX result or hardware result available; use exact-head Actions only.
- Next: poll exact-head Actions; resolve any real failure from its job logs. Continue PPPoE-MWAN launch/cleanup review after this preflight slice, without repeating earlier audits.

## Previous handoff — 2026-12-31 (PPPoE-MWAN checker contract repair)

- Current development branch is `main`; this atomic checker/docs commit is based on `6f32c20c14dd916628ab61b5586be75112dafa29` (result SHA: THIS COMMIT).
- Source fix `787f0a905c54883ab1f1f17414b445cdb42b2416`: `detect.sh` fails closed after probing all peers if any still-present PPP interface cannot be inspected. No new private routes, fwmark selectors, classifier or NAT policy is emitted for an incomplete snapshot.
- Test repair `6f32c20c14dd916628ab61b5586be75112dafa29` removed an obsolete duplicate test that expected the now-forbidden partial policy. Exact-head results on `6f32c20c...`: PPPoE multi-WAN #52921607517 PASS; WAN DHCP callback #52921607285 PASS; Process lifecycle inventory #52921607333 PASS; AI handoff #52921607268 PASS; MiniUPnP UDP #52921607376 PASS; MiniUPnP NFQUEUE #52921607271 PASS; 802.1x #52921607287 PASS. WAN route #52921607215 failed only because `scripts/check_pppoe_mwan_status.py` still expected the old removed test label, after the new source regression passed. Its checker contract has now been updated and strengthened; check exact-head Actions on THIS COMMIT.
- XY-C1 Firmware Validation #52921607270 was still `in_progress` on `6f32c20c...` at last poll. Recheck its exact outcome and job logs. On prior `787f0a...`, XY-C1 had reached the PPPoE regression but failed on the duplicate stale test, not on a reported compiler error.
- Earlier exact-head Process and HTTPD checks on checker-only SHA `6e9b3967...`: Process #52921123950 PASS, HTTPD #52921123900 PASS, LLTD #52921123936 PASS, Service lifecycle ESRCH #52921123941 PASS.
- On source SHA `dbef5c22...`: WAN DHCP #52920518881 PASS, Process inventory #52920518866 PASS, NVRAM audit #52920518856 PASS. XY-C1 #52920519113 and Wireless DBDC #52920519099 were still in progress at last check; recheck exact IDs.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify. PR #1 remains closed/unmerged.
- No local checkout or local test runtime is available. No local shell/C tests, firmware/TRX result or hardware result is claimed.
- Next: poll exact-head WAN route, WAN callback, PPPoE-MWAN, Process and XY-C1 workflows for this checker commit; address any real failures by logs. Then continue the separate PPPoE-MWAN startup preflight/lifecycle audit.

## Previous handoff — 2026-12-31 (PPPoE-MWAN regression repair)

- Live development branch: `main`; source/test base before this commit `787f0a905c54883ab1f1f17414b445cdb42b2416`; this commit removes two stale duplicate assertions in `trunk/user/pppoe/tests/detect_status.sh` (result SHA: THIS COMMIT).
- Source fix `787f0a905c54883ab1f1f17414b445cdb42b2416` is sound against its focused new regression: the first `FAIL_PPP0` case passed in both PPPoE multi-WAN #52921333389 and WAN DHCP callback #52921333261. Both Actions then failed later at a second duplicate legacy case still expecting PPP1's address to be installed into routes after PPP0's probe failure. That old expected behavior contradicts the fail-closed source change. The duplicate legacy `FAIL_PPP0` and absent-PPP1 cases have been removed; the earlier stronger test remains.
- Parent Actions #52921333389 (PPPoE multi-WAN) and #52921333261 (WAN DHCP callback) are FAIL due only to the duplicate stale assertion described above. Recheck corresponding runs for this test-only repair SHA and inspect complete results.
- Current SHA `787f0a905c54883ab1f1f17414b445cdb42b2416` other Actions at last poll: Process inventory #52921333260 in progress; XY-C1 Firmware Validation #52921333204 in progress; multiple unrelated MiniUPnP and lifecycle jobs queued/in progress. Older checker predecessor #52921123950 remains pending. LLTD #52921123936, Service lifecycle ESRCH #52921123941 and HTTPD #52921123900 passed on checker-only SHA `6e9b3967...`.
- Prior source SHA `dbef5c22...`: WAN DHCP callback #52920518881, Process inventory #52920518866, and NVRAM audit #52920518856 passed; XY-C1 #52920519113 and DBDC #52920519099 remained in progress at last poll. Continue checking exact SHA; do not transfer build evidence.
- PPPoE-MWAN source fix details: after probing all configured peers, `detect.sh` now exits on a still-present peer probe error before publishing any new private route, fwmark selector, classifier or NAT rule; refreshes cache and preserves first error. Consolidated test verifies PPP1 still probed, error 44 preserved and policy remains unpublished.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; never update. PR #1 remains closed/unmerged.
- No local checkout, shell/C tests, firmware/TRX build or hardware test was performed. All test claims must be tied to exact-head Actions.
- First action for the next continuation: resolve this commit SHA and poll exact-head PPPoE multi-WAN, WAN DHCP, Process and other Actions; fix any real failure by its own log. Then continue remaining PPPoE-MWAN launch/cleanup review without re-auditing the completed peer-inventory fix.

## Previous handoff — 2026-12-31 (PPPoE-MWAN incomplete-inventory guard)
## Previous handoff — 2026-12-31 (PPPoE-MWAN audit)

- Current `main` before this documentation checkpoint: `cdce75fcdb4eca4cd2bf42c9140d491e65bfb3f1`; latest production-source commit remains `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`.
- Exact-source Actions on `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`: WAN DHCP callback #52919387239 PASS (includes compiled and executed PPP IPv4 callback publication regression); NVRAM transaction boundary audit #52919387238 PASS (all 24 job steps); Process inventory #52919387180 PASS; HTTPD #52919387173 PASS; AP/router #52919387188 PASS; workflow-size #52919387226 PASS; AI handoff #52919387248 PASS.
- Still running at this checkpoint, exact same source SHA: XY-C1 Firmware Validation #52919387179 and Wireless DBDC production cross-build #52919387121. Both were last observed `in_progress`, with no failure recorded. Recheck their exact run IDs; do not infer L3 or DBDC success.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged.
- Continued read-only PPPoE-MWAN inspection: `trunk/user/pppoe/detect.sh` owner-tagged process lock/recovery guard, iptables-save rule tokenization and exact comment ownership, reserved policy-table discovery, route flush-before-rule-delete ordering, rollback/retry behavior; `mwan.sh` and `net_ppp.c` private options staging, partial-start rollback/callback fence, 0600/root-owned options/PID-file identity validation, and PPPD start verification. Existing fault-injection tests cover command failures, cleanup retry, stale/orphan tables, PID reuse/live owner, invalid NVRAM and address handling. No additional production defect was confirmed, so no source patch was fabricated.
- This continuation performed remote source inspection only. No local checkout/runtime is available; no local tests, local C compile, firmware/TRX/MIPS build, or physical-router test was performed. The CI PASS claims above are only the named exact-SHA Actions.
- First action for the next GPT: recheck XY-C1 #52919387179 and DBDC #52919387121 for source SHA `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`; then continue source review of the PPPoE-MWAN callback/lifecycle interaction and the remaining `mwan.sh` launch/cleanup failure boundaries. Only implement a concrete reproduced or source-proven defect with a focused regression.

## Previous handoff — 2026-12-31 (PPP IPCP endpoint validation)

- Live development branch: `main`; latest source commit: `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7` (parent `c7eeb05926f126eb1073b329cf5309f68241c372`).
- Confirmed defect fixed: PPPD IPCP `IPLOCAL` / `IPREMOTE` values were checked only for IPv4 syntax/nonzero, then configured on the WAN interface and published to NVRAM. This admitted class-zero, loopback, multicast and class-E literals. `ppp_wan_ipup_apply_address()` now requires `wan_ipv4_literal_is_usable_unicast()` for both endpoints before any interface or NVRAM side effect. Private and link-local unicast remain valid.
- Regression adds invalid endpoint cases for `0.1.2.3`, `127.0.0.1`, `224.0.0.1`, `240.0.0.1`, and `255.255.255.255` in both local and peer positions, verifies no callback side effects, and confirms link-local IPCP values remain accepted.
- Exact-source WAN DHCP Actions run #52919387239 completed SUCCESS. Its “Compile and run PPP IPv4 callback publication regression” step completed SUCCESS; the entire `wan-dhcp-callback` job completed SUCCESS. The workflow also completed all its later PPP callback, DHCPv6 and LAN DHCP checks.
- Other exact-source Actions at this checkpoint: HTTPD #52919387173 PASS; Process inventory #52919387180 PASS; workflow-size #52919387226 PASS; AP/router #52919387188 PASS; AI handoff contract #52919387248 PASS. XY-C1 #52919387179, Wireless DBDC #52919387121, and NVRAM audit #52919387238 were still IN_PROGRESS. No failure was observed. Recheck these exact SHA runs before making any L3 claim.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it. PR #1 remains closed/unmerged.
- No local checkout was available. Do not claim local C compilation, firmware/TRX/artifact validation, MIPS runtime, or router/hardware testing. The C regression was compiled and run by the exact-source GitHub Actions job above.

## Current source task / next actions

1. Poll the three still-running exact-source Actions listed above. Investigate any genuine FAIL by its own job logs; do not treat PENDING as failure or infer results from another SHA.
2. Continue the partial PPPoE-MWAN / multi-WAN policy-routing slice from the current source. The PPP ip-up trust boundary is now covered; do not re-audit the fixed IPCP endpoint validation. Look for a concrete remaining failure/rollback/identity defect, implement only when evidenced, and add a focused regression.
3. Keep the current firmware boundary honest: XY-C1 L3 requires successful Build, TRX verification and artifact upload on the same production source SHA. Wireless DBDC and physical-router L4 are separate evidence.

## This session's source commit

- `a9e8c71fe15a44ed92b7652332ba5fd1ceaf5df7`: `fix(ppp): reject non-unicast IPCP WAN endpoints`.
- Atomic source/test/workflow tree contains exactly:
  - `trunk/user/rc/src/ppp_wan_ipup_policy.h`
  - `trunk/user/rc/src/tests/ppp_wan_ipup_policy.c`
  - `.github/workflows/wan-dhcp-callback-stability.yml`
- Commit was created from complete blobs/tree and moved `main` with non-force expected-SHA update. No per-file intermediate commits and no backup-branch mutation.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; default/development branch `main`.
- Current parent before this continuity checkpoint: `b449a6c82704f5d6653349dce502726d2c9d003c`; its tree SHA was `b722842ecad679086d137e9edea59912345ddcbf`.
- Production source baseline includes the multi-WAN PPPD exact `argv[2]` identity validation and the IPv6 PPP teardown generation fence documented below. This checkpoint adds continuity records only.
- Canonical continuity files: `SESSION_HANDOFF.md`, `REFACTOR_ROADMAP.md`, root `dev_log.md`.

## Active task — Firewall / NAT / Netfilter

Continue the partial Firewall/NAT/Netfilter roadmap slice from the live production source. The current core restore path uses table snapshots, reverse-order rollback, persistent snapshot cleanup tracking, private rule-file staging, lifecycle serialization around `start_firewall_ex()`, checked rp_filter snapshot/compare-and-restore, and private hook staging.

This session reviewed the transaction state machine, snapshot file helpers, rule-file creation/flush/cleanup, hook staging/cleanup registry, lifecycle lock, rp_filter policy, and the boot default-table restore callers. No new production defect was confirmed, so no product-source change was made. Do not invent a code change merely to create a commit.

Relevant live source blobs at the reviewed parent:
- `firewall_ex.c`: `01ca66630514fa95935fd940274832d1eacfc6eb`
- `firewall_restore_transaction.h`: `b4a1476e9682713df4de086c8134cd1ae081efe8`
- `firewall_snapshot_file.h`: `b557af82139bbe414a7718e4ad9ff50f8ece7231`
- `firewall_rule_file.h`: `0e90c23e554d48fcee04848c38cf88ea870ffa8a`
- `firewall_hook_file.h`: `fc88a354a0f6308f8cef573bbf57a38e05fec0ee`
- `firewall_lifecycle_lock.h`: `64cc73555f45186a5af1cda9ab139549ff4ed849`
- rp_filter policy/test were inspected; exact production code includes guarded interface presence, a complete 0..2 parser, compare-and-restore, and fail-closed forwarding behavior.

## Exact first action for the next GPT

1. Fetch live `main` and inspect push-triggered Actions for that exact SHA; never assume it is still `b449a6c82704f5d6653349dce502726d2c9d003c`.
2. Continue the Firewall/NAT/Netfilter audit at `firewall_ex.c`: verify the boot-time standalone default restores in `rc.c` remain sequenced safely against the locked full rebuild path, using actual call paths/process execution rather than assuming an unproven race. Then continue any remaining unreviewed firewall rule/hook call paths and implement only a concrete defect with a focused regression.
3. Use the established atomic Git data transaction for any multi-file fix; update the dev log and this handoff with actual tests and exact-SHA Actions. Pending runs do not block independent work.

## Verification boundary for this session

- The exact parent Actions listed above are observed as completed SUCCESS; this includes the Process inventory/lifecycle workflow that was previously pending/stale in the prior handoff.
- This session performed remote source inspection only. It did not run C host tests, a local firmware build, XY-C1 cross-build/TRX verification, or router/hardware tests.
- No new production-source defect was confirmed in the reviewed firewall slice; there is no product-source commit from this session.
- Next session must update this checkpoint only when task, SHA, validation boundary, blocker, or first action materially changes.

## Prior production fix — PPP IPv6 teardown

`ipv6down_main()` first validates the PPP callback's generation token while holding the PPP session-state lock. It then used to check the current global `ip6_wan_if` selector and return without teardown if the current config no longer selected PPP. The selector is mutable and may already describe the next WAN config, while the authenticated callback still belongs to the old PPP generation. That early return could strand the old IPv6 runtime state.

Removed only the down-callback selector gate. After a valid callback-session admission, `ipv6down_main()` now always calls `wan6_down(ppp_ifname, unit)`; that teardown selects the persisted `ifname6` owner and probes interface presence before cleanup. The IPv6-up callback deliberately retains its checked selector read and fails closed when interface ownership is unknown; this change does not authorize stale callbacks because generation validation remains first.

The source-contract checker now requires the down callback order:
`ppp_wan_callback_session_enter()` → `wan6_down()` → resolver refresh,
and rejects any `is_wan_ipv6_if_ppp` gate in `ipv6down_main()`. It continues to require the checked selector gate for `ipv6up_main()`.

## Verification boundary — historical source SHA `7dca3a6df241cad5e7d86f29c060399325771268` (not current)

Completed successfully:
- IPv6 service-type checked-read #52893983153; job `ipv6-service-type` completed PASS. It includes the PPP WAN IPv6CP checked-read regression, IPv6 teardown optional-name regression, transactional IPv6 startup and DHCPv6 snapshots, IPv6 cleanup wait-status, and the integration source checker.
- WAN route operation status #52893983131; job `wan-route-status` completed PASS. All listed steps passed, including PPPoE relay checked-interface, DHCP route input/ownership, static-route teardown, WAN teardown selection, WAN/interface cache route flush, conntrack cleanup, WAN IPv6 identity/teardown, and result propagation.
- WAN DHCP callback #52893983266; job `wan-dhcp-callback` completed PASS. Includes DHCPv6 callback generation/stop fencing, PPP callback state-file locking/atomic publication, PPP IPv4 publication, WAN IPv6 identity/teardown and callback-order regressions.
- Process lifecycle inventory #52893983189, Process inventory/lifecycle fail-closed #52893983441, NVRAM transaction audit #52893983093, VPN server lifecycle #52893983235, PPP options file #52893983473, PPP option value policy #52893983167, HTTPD security #52893983141, AP/router checked-consumer #52893983245 also completed PASS on the exact same SHA.
- The latest run query returned 13 runs for this SHA: 11 completed success, 2 still running.

Still pending when last polled:
- XY-C1 Firmware Validation #52893983151; job `Cross-build XY-C1 firmware` was in progress. TRX verification and artifact upload had not completed.
- Wireless DBDC cross-build #52893983182; both JCG-Q10Pro / BOARD_MT7915_DBDC and JCG-836PRO / BOARD_MT7615_DBDC firmware builds were in progress. TRX verification and artifact upload had not completed.
- Pending is not PASS or FAIL. Poll those exact runs; inspect logs if either fails. No local host compilation was run directly in this session. No firmware/TRX/artifact success or physical-router L4 is claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. This is a cross-conversation engineering handoff and every session MUST inspect the live repository state before ending, then reconcile the exact current source SHA and relevant Actions state.

Before context exhaustion, preserve the first actionable task, source SHA, test evidence and unresolved CI boundary. Use one atomic main commit for each logical source/test or justified documentation repair. Do not create a no-op commit. If the checkpoint facts and first action are already accurate, leave the file untouched. A relevant exact-head Action moving from PENDING to PASS/FAIL is checkpoint information and must be reconciled before handoff.

# Cross-session execution mandate

This repository is one continuous development stream across GPT conversations. Continue implementation rather than stopping at analysis or documentation. A pending Actions run is not a stop condition.

- One logical source/test task per atomic commit. For multi-file work, create every blob, create one complete Git tree, create one commit with the current main parent, and then update main using `force:false` and `expected_sha`.
- Never force-push, alter the frozen backup, or expose a multi-file half-commit. If expected-SHA update fails, inspect live main and rebuild against it; do not force.
- For each source or documentation commit, add a newest-first `dev_log.md` record with Beijing time, parent/result SHA (or THIS COMMIT), changed paths, defect/fix, tests actually run, exact Actions head SHA/status, remaining risks and next action.
- Keep `SESSION_HANDOFF.md` exact and actionable. Update in place only when task, SHA, validation boundary, blocker or first action materially changes. Do not chase documentation-only SHAs with repeated handoff commits. The checkpoint edit in this session is itself logged as THIS COMMIT; resolve its SHA during the next recovery.
- Preserve historical log records. Archive only when the development protocol's batch thresholds are reached; current `dev_log.md` is far below its 384 KiB early trigger and 512 KiB hard limit.
- Do not claim tests, local compilation, firmware artifacts, or hardware results that were not observed.

## Completed work to avoid repeating

- WAN PPP custom-option and TTY command-option hardening is closed; validation blocks unsafe TTY command hooks/transport overrides while allowing normal LCP tuning. See historical `dev_log.md` entries.
- PPPoE-MWAN private route/rule ownership cleanup is closed with exact XY-C1 firmware L3 evidence for its own source SHA; do not conflate that historical evidence with this checkpoint's code SHA.
- WAN DHCP remote-listener readiness, WAN route result/ownership checks, IPv6 SIT endpoint-route ownership and startup/teardown status policies have dedicated prior regression suites. The current session inspected their relevant call paths without confirming another defect.
- Process lifecycle ESRCH rescan, networkmap partial-ESRCH refresh, PID 1 startup errno propagation and the other work recorded in `dev_log.md` remain historical completed slices; do not reimplement them absent new failing evidence.

## Historical PPP custom-option checkpoint

WAN custom options reject TTY channel execution hooks (`init`, `connect`, `disconnect`, `welcome`, `pty`) and transport overrides (`notty`, `socket`). The scope is the WAN custom-options writer; serial/USB modem option files do not use that validator. Regressions include bare and key-value spellings, quoted fragments reassembled by PPPD `getword()`, and allowed ordinary LCP tuning. This task is closed; detailed source/Actions history remains in `dev_log.md`.
