# Cross-session execution mandate

## Current repository state

- Live `main` base for this checker correction: `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77`.
- Product commit `a3a642f2f960251a7534aff3143c3dfe121cd9d7` introduced the RT3352 iNIC configuration snapshot pairing `inic_disable` and `rt_auth_mode`. Product code and test files have not changed since that commit.
- Checker-only descendants: `1d596203a9e0d5ad883d1f838d66201de9255c3f` fixed duplicate wireless/USB MAN checker assertions; `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77` fixed the remaining direct-auth-mode source contract.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` = `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- No local checkout, target cross-toolchain or physical router is available.

## Active task

### Update the wireless radio errno checker for the shared RT3352 startup snapshot

- Exact Wireless radio run #53179570416 on `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77` passed all steps through the 802.1X br0 readiness gate, then failed at step 26, `Verify wireless radio-control errors retain their backend cause`.
- Full job log identifies a checker-only failure in `scripts/check_wireless_radio_control_error.py` line 785: `ValueError: substring not found`. The checker still expected two removed errors in `start_wifi_ap_rt_internal()`: `policy_status / cannot read inic_disable` and `auth_mode_status / cannot read authentication mode`.
- The current function intentionally reads both selectors via `wireless_inic_start_config_snapshot_read(&inic_snapshot)`; that single snapshot failure is reported through `operation_status` and diagnostic `iNIC startup aborted: cannot read coherent startup configuration`, with `rc_service_lifecycle_restore_errno(operation_status)` and `return -operation_status`. Updated the checker to validate this real failure path, while keeping the separate guest-schedule and non-iNIC 2.4GHz checks.
- This commit changes only the checker plus handoff/log; no production C change. The snapshot's GNU89/Werror/ASan/UBSan test already passed on product SHA `a3a642f2f960251a7534aff3143c3dfe121cd9d7` in Wireless 802.1X boot rollback run #53178833192 (the explicit step `Compile and run coherent 802.1X startup NVRAM snapshot regression`).
- USB modem checker repair in #1d596203 was validated PASS by run #53179398628. Exact-head Wireless checker needs fresh validation.

## Verification boundary

- On `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77`: Wireless radio #53179570416 failed only at checker step 26; steps 3–25 passed, including the updated selector contract, guest-schedule regression, auth-mode policy regression, probe checks, radio transitions and br0 readiness. The failure was `ValueError` in the Python source checker, not a C compile/test failure.
- On `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77`: AI handoff docs #53179570468 PASS; workflow-size #53179570456 PASS; 802.1x event-loop/RADIUS #53179570407 PASS; HTTPD #53179570431 PASS; all listed MiniUPnP runs #53179570403/#53179570409/#53179570432/#53179570472/#53179570486/#53179570524 PASS.
- XY-C1 workflow #53179570414 on `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77` concluded success, but its Build XY-C1, TRX verification and artifact steps were skipped after the production-input detector found no new product-input delta in this checker-only descendant. Do not count it as a fresh firmware build for `e3627d64c492b7cfbe497e2ad2c507dd0c81cc77`.
- Snapshot policy GNU89/Werror/ASan/UBSan regression passed in run #53178833192 on product SHA `a3a642f...`; USB modem identity checker #53179398628 PASS on `1d596203...`. These SHA-scoped results remain valid because the product C/header/test blobs are unchanged.
- Local host tests NOT RUN (no checkout). No new target firmware build or L4 physical-router validation is claimed.

## Exact first action for the next GPT

1. Inspect exact-head Wireless radio, workflow-size, AI handoff and relevant source Actions for the checker-fix commit. Confirm step 26 no longer fails and all remaining wireless source/error checks complete.
2. Recheck any in-progress XY-C1/DBDC runs on their original production SHA before using them as L3 evidence; do not attribute skipped build steps to a firmware PASS.
3. Once the Wireless checker is green, continue a distinct unfinished P1 service-lifecycle/network-state source task in `REFACTOR_ROADMAP.md`, with a caller-backed regression. Do not reopen the iNIC or WAN snapshot slices without new evidence.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every GPT must inspect live main and exact-head relevant Actions before ending. Record material CI transitions and the next unfinished implementation task. Before context exhaustion, finish the current safe slice and leave a precise SHA-scoped validation boundary. If checkpoint facts and first action remain accurate, explicitly conclude with no file change and no commit.

## Continuous execution rules

- Each logical task uses one atomic main commit: create all blobs, one complete tree and one commit, then update main using the expected SHA with a non-forced compare-and-swap. Never publish per-file partial commits. Preserve unchanged tree entries.
- PENDING is not a blocker for independent work. FAIL requires full-log diagnosis. Never claim unrun local tests, target builds, artifacts or hardware checks.
- Recover once, then execute. Do not ask the user what to do next or request repeated authorization. Preserve the frozen backup and historical handoff archives byte-for-byte; do not create routine snapshots or no-op commits.
