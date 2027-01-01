# Cross-session execution mandate

## Current repository state

- Live `main` base for this checker-repair slice: `a3a642f2f960251a7534aff3143c3dfe121cd9d7`.
- The owner-added commit `a3a642f2f960251a7534aff3143c3dfe121cd9d7` snapshots the RT3352 iNIC enable selector (`inic_disable`) and 802.1X selector (`rt_auth_mode`) in one NVRAM transaction. The coherent pair is consumed before guest-schedule, radio or bridge work.
- Detect-internet MAN snapshot checker fixes are committed at `f784d518dcbd187dcfd39c9a6df396ce5e4dde11` and `34478229aa3de49de3256d36a249bb770f5a8364`; exact-head detect-internet run #53178493683 PASS. All 11 push workflows on `3447822...` passed.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Repair two stale workflow contracts exposed by the iNIC snapshot commit

1. Wireless radio state run #53178833254 on `a3a642f2f960251a7534aff3143c3dfe121cd9d7` failed only in its late embedded Python source contract (line 1673). An earlier contract block had already been updated for the snapshot, but a duplicate later block still expected the removed `nvram_get_checked("inic_disable")`, `rc_wan_nvram_read_int_status()` and `wireless_inic_start_enabled()` calls directly inside `start_wifi_ap_rt_internal()`. The C function now calls `wireless_inic_start_config_snapshot_read(&inic_snapshot)`, captures both `inic_enabled` and `requires_8021x` from that candidate, and fails closed before starting the iNIC. Updated the duplicate contract to enforce those current semantics and reject the old independent readers.
2. USB modem identity run #53178833235 on the same SHA passed its compiled policy tests (steps 3–18) and failed only at an outdated MAN teardown source assertion (embedded Python line 827). `man_down_internal()` no longer calls `get_usb_modem_wan_status()` directly; it obtains protocol, modem and DNS selectors from `wan_man_gateway_route_snapshot_read(unit, &snapshot)`, following monitor-pause/status accumulation, and resolves the tuple using `wan_teardown_man_dns_route_remove_options_resolve()`. Replaced the old scalar-getter checks with ordering and field-consumption assertions. No USB modem production source change is included.
- Both observed failures were stale source-contract checks, not C compiler/regression failures. The current commit is a workflow-checker correction plus refreshed handoff/log; fresh exact-head Actions must validate the corrections.

## Verification boundary

- On `a3a642f2f960251a7534aff3143c3dfe121cd9d7`, exact-head Wireless radio state #53178833254 failed at the obsolete duplicate iNIC scalar-read assertion; earlier wireless policy and integration checks passed. The new iNIC snapshot host regression was not reached in that run.
- On `a3a642f2f960251a7534aff3143c3dfe121cd9d7`, USB modem identity #53178833235 passed compiled regression steps 3–18, then failed at the obsolete `get_usb_modem_wan_status(unit, &is_modem_active)` assertion in `man_down_internal()`. The failure occurred before later workflow contracts.
- On `a3a642f2f960251a7534aff3143c3dfe121cd9d7`, AI handoff docs #53178833239, workflow-size guard #53178833285, iNIC signal stability #53178833318, wireless 802.1X rollback #53178833192, AP/router checked consumers #53178833371, NVRAM transaction audit #53178833315 and the other completed runs shown green passed.
- Process lifecycle fail-closed #53178833390, XY-C1 firmware validation #53178833451 and Wireless DBDC cross-build #53178833264 were still in progress at the last poll. Recheck each against its original SHA; pending does not block independent work.
- Local host tests NOT RUN (no checkout). Exact-head workflow checks and their embedded GNU89 regressions are required for the new commit. Target firmware / L4 physical-router validation NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact push-SHA Actions for the checker-repair commit. In particular, confirm Wireless radio state now reaches and passes the GNU89 ASan/UBSan iNIC snapshot regression, USB modem identity passes the MAN teardown snapshot contract, and AI handoff docs plus workflow-size guard pass.
2. Recheck the outstanding process lifecycle, XY-C1 and DBDC runs on their original SHA; diagnose any failures from complete job logs.
3. Once this slice is green, continue the next unfinished P1 service-lifecycle or network-state task in `REFACTOR_ROADMAP.md`; do not reopen the iNIC snapshot or MAN snapshot work without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live main and exact-head relevant Actions before ending. Record material CI transitions and the first unfinished task. Before context exhaustion, finish the current safe slice and leave an explicit SHA-scoped validation boundary. If checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed local tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and all historical handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
