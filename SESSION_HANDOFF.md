# Cross-session execution mandate

## Current repository state

- Current `main` base for this slice: `34478229aa3de49de3256d36a249bb770f5a8364`.
- The concurrent detect-internet MAN snapshot workflow correction is committed at `f784d518dcbd187dcfd39c9a6df396ce5e4dde11` and `34478229aa3de49de3256d36a249bb770f5a8364`; the latter repaired indentation and exact-head Detect-internet run `#53178493683` PASS.
- All 11 push-triggered Actions on base `34478229aa3de49de3256d36a249bb770f5a8364` completed PASS, including AI handoff docs `#53178493712`, workflow-size guard `#53178494086`, detect-internet `#53178493683`, HTTPD, 802.1X and MiniUPnP jobs.
- Product AP selector/service integration remains at `40f462963012c5adcab1de60bf2491b1a81b21ff`; UPnP source checker follow-up is `11d844e730b30dd87f887dc49cf16ac358e54bbf`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve byte-for-byte and read-only.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Read RT3352 iNIC enable and 802.1X selectors from one NVRAM generation

- `start_wifi_ap_rt_internal()` read `inic_disable` using `nvram_get_checked()`, then later read `rt_auth_mode` through a separate checked text getter. A concurrent configuration apply could mix generations for the iNIC enable gate and the 802.1X bridge-membership selector.
- Both selectors are now copied with one `rc_wan_nvram_copy_snapshot()` transaction, then parsed/resolved together. Read, parse, begin or close errors abort before guest schedule and radio/bridge changes.
- Missing keys preserve the prior defaults: absent `inic_disable` means enabled; absent/empty `rt_auth_mode` means no 802.1X bridge membership requirement.
- The fake transaction regression checks one begin/end for both keys, read order, legacy defaults, authentication read failure, malformed disable value, transaction begin failure and transaction close failure.

## Verification boundary

- Base SHA `34478229aa3de49de3256d36a249bb770f5a8364`: all 11 exact-head push workflows PASS. Detect-internet `#53178493683`, AI handoff docs `#53178493712`, and workflow-size guard `#53178494086` are among the passes.
- This slice changes the auth-start snapshot policy/test, RT3352 startup integration and wireless workflow source contract. The workflow already contains the GNU89 ASan/UBSan compile/run of `wireless_auth_start_snapshot_policy.c`.
- Local host tests NOT RUN (no checkout). Exact-head Actions on the resulting SHA are required.
- Target firmware build and physical-router L4 validation remain NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head Wireless radio state regression and AI handoff documentation Actions for the resulting SHA; diagnose any FAIL from the first causal step and complete job log.
2. If both pass, continue the next unfinished P1 service-lifecycle or network-state task in `REFACTOR_ROADMAP.md`; do not reopen iNIC snapshot logic without new evidence.
3. Preserve `backup/pre-plugin-overhaul-2026-11-14` unchanged; never claim unrun host tests, target builds or hardware validation.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect the live repository state and exact-head relevant Actions before ending. Record material changes such as a relevant exact-head Action changing from PENDING to PASS or FAIL. Before context exhaustion, finish the current safe slice, verify its exact commit SHA and relevant Actions, and leave the next task explicit. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unperformed tests, firmware artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and existing handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
