<!-- SESSION-UPDATE-2026-12-23-R44 -->
# 2026-12-23 Session Handoff (R44; exact-source xTun firmware L3 verified)

## Cross-session execution mandate
- This repository is one continuous development effort across GPT conversations. Recover once, then execute; do not repeat closed audits.
- All engineering changes and commits stay on `main`; keep the frozen backup immutable. Do not create development branches or pull requests, force-push, or merge the archive.
- Each logical change is one atomic main commit: create every changed blob and one complete Git tree first, create one commit, then perform a non-forced expected-SHA compare-and-swap of `main`. Never publish per-file intermediate states.
- Before context exhaustion, finish a safe slice, record its exact commit/tests/CI, and leave one concrete next action. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Inspect the live repository state, this handoff, the roadmap and relevant exact-head Actions before ending.
- A relevant exact-head Action changing from PENDING to PASS/FAIL must be reflected when it changes the next action or validation boundary.
- The checkpoint is mandatory; a document edit is conditional. Do not create no-op commits.

## Current repository state
- Repository: `Arlene206/padavan-4.4-2`; active development branch: `main`.
- Source baseline on entry: `9ac24af49f105b30208fbeb836efb154dfd01433` (`fix(xTun): snapshot blacklist without shell memory growth`).
- Its parent is `d464bc79f4d2d02b7914d180d3eda52bb360e4dc`. The main ref was re-read immediately before this checkpoint write and matched the source baseline above.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`; owner-designated read-only. Never modify, delete, rename, recreate, rebase, merge or prune it.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- This session made no firmware-source change because the bounded reviews below did not establish a reproducible source defect. No local target build or physical-router L4 test is claimed.
- The first handoff commit `9d5f13be411fb9fdfc2336a56cf0d2f51dfc5953` was rejected by its exact-head AI documentation contract because it omitted the required literal `one atomic main commit`; the validator log identified only that missing handoff phrase. This follow-up records the correction and is a new documentation-validation event.
- Before any subsequent write, the next GPT must refresh live `main` and its tree; the source baseline SHA above is not the current docs commit.

## Active task
- Current source baseline remains `9ac24af49f105b30208fbeb836efb154dfd01433`; this session's bounded PID1, networkmap, DNSMasq, Inadyn, WDS/APCLI and DBDC-policy reviews did not establish a reproducible source defect, so no firmware source was changed.
- Close the exact DBDC production compile boundary described in the next-task section. The wireless host-policy and static source-contract checks cover policy behavior but are not a substitute for compiling the DBDC-gated production code.
- The handoff validator failed on `9d5f13b` because the literal `one atomic main commit` was absent, then on `206e2b3` because the required headings `## Current repository state` and `## Active task` were missing. Both failures were documentation-contract failures, not firmware build failures; this commit repairs the required structure and triggers a fresh validation run.

## Closed exact-source xTun slice
- `378994b853edcff3849180670ea6f80ef6eb3d31` guards optional DNS route lookup/addition when `XTUN_DNS` is empty; the mandatory tunnel default route remains.
- `d464bc79f4d2d02b7914d180d3eda52bb360e4dc` detects full/partial blacklist read failures before applying any ACL entries.
- `9ac24af49f105b30208fbeb836efb154dfd01433` replaces the in-memory shell snapshot with a private PID-scoped temporary file, preserving bounded memory and cleaning the file on read/cleanup paths.
- Exact `push` Actions for source SHA `9ac24af49f105b30208fbeb836efb154dfd01433`:
  - xTun lifecycle and rollback #48786906217: SUCCESS; shell syntax and startup/rollback regression steps passed.
  - Process lifecycle inventory #48786906239: SUCCESS; exact-main inventory guard and artifact publication passed. This is an inventory workflow, not a claim that it ran the full process lifecycle regression suite.
  - XY-C1 Firmware Validation #48786906196: SUCCESS; the job's host regression steps, `Build XY-C1`, `Verify TRX output` and artifact upload all passed on this exact SHA.
- Firmware CI L3 is VERIFIED for source SHA `9ac24af...`. Physical-router L4 remains NOT VERIFIED. Do not rerun or re-audit this closed xTun slice absent new evidence.

## Previously closed slices
- DDNSTO executable identity: production `60d7d13e31eedf2a1fa4c4a308bf2f72b749b340`, test descendant `10d3833abde74925734764f267f21cff34cbe71d`; lifecycle #48260177231 and Process inventory #48260177245 passed on the test descendant; XY-C1 #48259889154 passed Build/TRX/artifact on the production SHA. L3 applies only to that production SHA; router L4 not verified.
- IPTV bridge readiness: production `1a9f74aec0aadae4cc0e21a6fa53d44b99f79515`; Process #48780261130 and AI handoff #48780442104 passed; XY-C1 #48778365064 passed Build/TRX/artifact on that production SHA. L3 applies only to that SHA; router L4 not verified.
- Do not repeat the closed IPTV, DDNSTO, xTun or previously completed wireless reviews absent new evidence.

## Bounded review completed in this session
- Traced `rc.c:init_router()` startup status aggregation: required early gates remain fatal; optional module/service and later boot-step results are accumulated with `rc_first_service_start_status()`; firewall/WAN gates block unsafe WAN startup. No new reproducible caller-backed defect was established in this bounded path.
- Checked the networkmap start/stop/restart call path in `services.c`: tri-state process inventory, bounded detached-child readiness probes, identity-bound refresh, and the networkmap lifecycle lock are present. No reproducible defect was established; do not repeat this review.
- Checked the DNSMasq consumers encountered in `net_wan.c` resolver refresh and `net_lan.c` LAN restart: both use `dnsmasq_process_status()` and distinguish UNKNOWN from ABSENT before destructive/reload follow-up.
- `services_ex.c:is_dns_dhcpd_run()` remains a legacy Boolean adapter over `pids("dnsmasq")`. Its underlying `pids_presence_legacy_boolean()` returns false only for confirmed ABSENT and true for UNKNOWN, so procfs/allocation failures cannot masquerade as a stopped daemon. No fail-open defect was established; no API change was made. GitHub code search is incomplete and is not used to claim that the helper has no callers.
- Traced Inadyn/DDNS start, rollback, regular update and manual-update flows in `services_ex.c` with `inadyn_daemon_policy.h` and its regression tests. UNKNOWN inventory aborts, signals are sent only to validated captured identities, config publication is snapshotted and rollback preserves the first error. No reproducible defect was established in this bounded path.
- Reviewed WDS/APCLI cleanup, APCLI WAN transition reconciliation and DBDC peer restore branches in `net_wifi.c`, plus `wireless_restart_policy.h`, its tests and the two wireless CI workflows. Interface teardown is confirmed before bridge detach, cleanup attempts all VIF classes, peer radio/authenticator restore is separately gated, and failure status is retained. No reproducible defect was established. The CI runs host policy binaries and source-contract assertions; this review did not establish a full cross-compile of both DBDC-only production branches.

## Exact first action for the next GPT
1. Validate the DBDC-only production branches in `net_wifi.c` for both supported compile-time families, `BOARD_MT7615_DBDC` and `BOARD_MT7915_DBDC`. First map the actual board configurations and available cross-build workflows; the current wireless host policy tests and source-contract assertions do not compile the full DBDC-gated production code. Run the real board cross-build(s), add a compile-matrix regression if the repository has no coverage, and fix any concrete compiler/runtime defect with tests.
2. Continue the next distinct P1 caller-backed item in `REFACTOR_ROADMAP.md` only after that compile boundary is closed. Do not repeat the bounded `init_router()`, networkmap, DNSMasq, Inadyn, or current WDS/APCLI source reviews without new evidence.
3. Before the next source write, refresh `main`, re-read the target files and use one full Git tree + one atomic main commit + non-forced expected-SHA update. Check Actions for the exact pushed SHA; pending jobs are not a reason to idle on independent work.

## Verification boundary
- Current product-source baseline: `9ac24af49f105b30208fbeb836efb154dfd01433`.
- Exact-head xTun lifecycle #48786906217, Process inventory #48786906239 and XY-C1 #48786906196 all completed SUCCESS on `main` with event `push` and that same head SHA.
- XY-C1 Build, TRX verification and artifact-upload steps were SUCCESS; firmware L3 verified for this SHA. Physical-router L4 NOT VERIFIED.
- No local checkout, independent local compile, MIPS/uClibc cross-compile or physical-router test was performed in this session.

## Project records
- `REFACTOR_ROADMAP.md` remains the dashboard and priority queue; preserve its module matrix and hard size limit.
- `dev_log.md` is newest-first. Follow its complete dated-entry and archive-index rules when appending a genuine engineering milestone.
