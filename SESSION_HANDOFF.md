<!-- SESSION-UPDATE-2026-12-11-R12 -->
# 2026-12-11 会话接力更新（R12；storage hotplug / nested swap mounts）

# Cross-session execution mandate
- This repository is one continuous development effort across GPT sessions. Recover once, then execute; do not repeat closed audits.
- All engineering work stays on main. No development branches, no pull requests, no force-push.
- Each logical slice uses one complete Git tree and one atomic main commit. Update main only with a non-forced compare-and-swap using the live expected SHA.
- Before context exhaustion, finish the current safe slice, record exact commit/CI state, and leave the next concrete action. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session must compare live repository state, this handoff, the roadmap and relevant exact-head Actions before ending.
- The checkpoint is mandatory; a document edit is conditional.
- If the facts and first action remain accurate, leave the files untouched; do not create no-op commits.

## Current repository state
- Repository: Arlene206/padavan-4.4-2; active branch: main.
- Current main at source-slice close: `16ffa1b2b9c4869565eb64ce2cf6c6ee1bcf622e` (`fix(storage): correct empty mountpoint guard`). It follows source/test commit `ae297144967aab43d151378ebe26cb9e9570866c` (`fix(storage): match swap files to deepest mounted filesystem`).
- Frozen archival branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. It is owner-designated read-only and must never be modified, deleted, renamed, recreated, rebased, merged, or pruned.
- Main/backup startup recovery was completed earlier; on takeover fetch live main and exact-head Actions only. Do not repeat broad startup audits.
- Legacy PR #1 is closed and unmerged; do not resume it or create a replacement PR.

## Active task — nested swap-file lookup during storage eject
The new defect was in `storage_ejected_swap_file_is_on_ejected_mount()` in `trunk/user/rc/src/services_stor.c`:
- A swap file under a nested mount was treated as belonging to any matching ancestor mount whose device had disappeared. For example, a swap file under an active `/media/usb/nested` mount could be matched to the ejected `/media/usb` parent and incorrectly passed to `swapoff()`.
- This could disable swap on an unaffected attached disk and make hotplug cleanup fail or leave storage applications stopped while the parent mount remained busy.
- The fix selects the deepest matching mountpoint first, then checks only that selected mount's block-device presence. The helper `storage_ejected_mountpoint_is_more_specific()` lives in `trunk/user/rc/src/storage_ejected_inventory_policy.h`; coverage was added to `trunk/user/rc/src/tests/storage_ejected_inventory_policy.c`.
- The inline source contract in `.github/workflows/storage-hotplug-stability.yml` now requires the deepest-mount selection in the production caller and its regression.
- Source/test/workflow commit: `ae297144967aab43d151378ebe26cb9e9570866c`. Immediate correction commit `16ffa1b2b9c4869565eb64ce2cf6c6ee1bcf622e` changes the helper's empty-string guard to `!current[0]`; use this final tree for testing. The first source commit contained a malformed multi-character C literal introduced while composing the guard; it was corrected in the follow-up before claiming validation.
- Changed files: `services_stor.c`, `storage_ejected_inventory_policy.h`, `tests/storage_ejected_inventory_policy.c`, and `.github/workflows/storage-hotplug-stability.yml`. No local checkout/host compile was available; no local test result is claimed.

## Verification boundary — exact-head status at last poll
For final source SHA `16ffa1b2b9c4869565eb64ce2cf6c6ee1bcf622e`:
- USB storage hotplug stability #48747114267: IN_PROGRESS. Job #149853457307 was running; `Compile and run storage eject inventory regression` was still PENDING at the last poll. This run is on the corrected final SHA, not the superseded `ae297...` commit.
- XY-C1 Firmware Validation #48747114159: IN_PROGRESS; Build XY-C1, TRX verification and artifact upload were still PENDING at the last poll. Do not claim L3 for this new source SHA until all three pass on this exact SHA.
- Process inventory/lifecycle #48747114265: IN_PROGRESS.
- NVRAM transaction boundary #48747114133: IN_PROGRESS.
- HTTPD authentication/security #48747114220: IN_PROGRESS.
- AP/router mode checked-consumer regression #48747114127: PASS.
- The earlier run #48747037369 on the superseded `ae297...` commit was cancelled after the immediate follow-up push; it does not validate the final code.
- Local host harness was NOT run. L3 is NOT VERIFIED for `16ffa1b...` yet. The prior BCrelay source SHA `1a264be6348dd8881caca20840970dcfadacb0e6` had exact-source XY-C1 Build/TRX/artifact PASS (artifact #16499734682, 13,001,337 bytes, SHA-256 `a726d2bf0f31e783b7862310dcd9d5ca5238f7acb6e1520c245781b2c782067a`), but that older L3 result must not be carried forward to this new storage source change. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT
1. Fetch live `main`; verify it still descends from `16ffa1b2b9c4869565eb64ce2cf6c6ee1bcf622e`. Re-check exact-head runs #48747114267 (storage), #48747114159 (XY-C1), #48747114265 (process lifecycle), #48747114133 (NVRAM), and #48747114220 (HTTPD). Inspect the first causal failing step/log if any; otherwise record the storage eject regression result and require Build + TRX + upload before declaring L3.
2. If the nested-mount policy or source-contract test fails, inspect the failing job log and fix the test/caller together; do not use the superseded `ae297...` tree as validation evidence.
3. After this validation gate, continue the next distinct caller-backed P1 RC/PID 1, service-lifecycle, or network/wireless defect from the roadmap. Do not re-audit completed RC LAN restart, WDS/APCLI/DBDC, WAN6, BCrelay, or the just-reviewed `start_services_once()/init_router()` aggregation without new evidence.
4. For each logical repair, add a focused GNU89 regression and source contract, make one complete Git tree/one atomic main commit, update main by non-forced expected-SHA compare-and-swap, and inspect exact-head push Actions. A PENDING workflow does not block independent safe work.
5. At session end perform the mandatory handoff checkpoint. Change these docs only when facts or the next actionable step materially change.

## Whole-repository status pointer
- `REFACTOR_ROADMAP.md` remains the module dashboard and priority queue. The nested swap-file mount-ownership defect is the current P2 storage slice; next continue the P1 caller-backed queue after exact-SHA validation.
- `dev_log.md` is newest-first; it remains below the 120-entry rotation threshold. Do not archive or bulk-copy old records during ordinary edits.
