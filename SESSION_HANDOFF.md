<!-- SESSION-UPDATE-2026-12-11-R13 -->
# 2026-12-11 Session Handoff (R13; Storage Hotplug Device Identity)

# Cross-session execution mandate
- This repository is one continuous development effort across GPT conversations. Recover once, then execute; do not repeat closed audits.
- All engineering work stays on main. No development branches, no pull requests, no force-push.
- Each logical change uses one complete Git tree and one atomic main commit. Move main only through a non-forced expected-SHA compare-and-swap.
- Before context exhaustion, finish the current safe slice, record exact commit/CI state, and leave the next concrete task. Do not ask the user what to do next.

## Mandatory handoff checkpoint
- Every session must inspect live main, this handoff, the roadmap and relevant exact-head Actions before ending.
- The checkpoint is mandatory; a document edit is conditional.
- If the facts and first action remain accurate, leave the files untouched; do not create no-op commits.

## Current repository state
- Repository: Arlene206/padavan-4.4-2; active development branch: main.
- Current production/test source baseline: `fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405` (`fix(storage): validate canonical mount source paths`). This handoff is a documentation-only checkpoint after that source SHA; fetch live main before any write.
- Frozen archival branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Owner-designated read-only; never modify, delete, rename, recreate, rebase, merge or prune it.
- Startup recovery and main/backup confirmation were completed earlier in this conversation. Do not repeat the broad startup audit; on takeover, inspect this handoff, live main and relevant exact-SHA Actions.
- Legacy PR #1 is closed and unmerged. Do not resume it or create another PR.
- No local checkout or host compiler was available in this environment. Do not claim local compilation or tests.

## Active task
Storage hotplug mount/swap identity fixes completed in this source slice, with the final source/test commit at `fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405`.

The defect chain and source commits:
- `ae297144967aab43d151378ebe26cb9e9570866c`: initial deepest-mount swap-file association and source regression contract. This first version contained a malformed multi-character empty-string literal; it was corrected before validation.
- `16ffa1b2b9c4869565eb64ce2cf6c6ee1bcf622e`: corrected the empty-string guard to `!current[0]`.
- `6aff16d6f77022129c63d1725c1d0e217e19df47`: made swap-file classification use the selected mount's device source.
- `1c6be7b7fba0dde4eda95e402f22080db45c64ed`: aligned the workflow source contract with the selected-mount guard.
- `0e7ab62616dadb78578ca805bdc5b0d68a28c9c5`: rejected non-canonical device aliases in swap-file mount lookup.
- `fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405`: added shared complete-path validation to both storage mount filtering and swap-file mount lookup.

Behavior now present:
- A swap file belongs to the deepest matching mountpoint, not an ejected ancestor whose directory is hidden by a nested mounted filesystem. `storage_ejected_mountpoint_is_more_specific()` and its regression cover nested, parent, root and equal-depth cases.
- `storage_hotplug_device_path_is_valid()` requires a complete `/dev/` path and a canonical kernel name. It accepts supported `sd*` names and `mmcblk*` only when the caller enables MMC; malformed suffixes, prefix lookalikes, UUID/mapper aliases and unsupported NVMe names are rejected by the current sd/mmc hotplug policy.
- `services_stor.c::is_valid_storage_device()` previously accepted any `/dev/sd` prefix. A lookalike such as `/dev/sda-backup` cannot match a `/proc/partitions` row and could be misclassified as a removed disk while its real backing device remained mounted. It now delegates to the complete-path validator.
- `storage_ejected_mount_device_partition_name()` uses the same complete-path validator, preventing divergent source normalization between mount inventory and swap-file classification.
- Regressions: `tests/storage_hotplug_name_policy.c` covers valid SCSI/MMC paths and malformed aliases; `tests/storage_ejected_inventory_policy.c` covers deepest-mount selection and swap-file ownership. `.github/workflows/storage-hotplug-stability.yml` asserts both production call sites and test coverage.

## Verification boundary
For exact source SHA `fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405`:
- USB storage hotplug stability #48749314895: PASS, including storage hotplug name/path regression, storage eject inventory regression, persistence gate, mount-link/media-link policy, daemon-stop postcondition and checked eject/persistence source contracts.
- NVRAM transaction boundary #48749315152: PASS.
- Process inventory/lifecycle fail-closed #48749314906: PASS.
- Storage workflow syntax #48749315357: PASS.
- GitHub Actions workflow file-size guard #48749315095: PASS.
- AI handoff documentation check #48749315011: PASS on the previous R12 files; this documentation checkpoint must be validated again on its own commit.
- XY-C1 Firmware Validation #48749314912: IN_PROGRESS on the exact source SHA. All host/source-contract steps completed PASS, including storage/name/eject tests. Build XY-C1 was IN_PROGRESS at last observation; TRX verification and artifact upload were PENDING.
- Do not claim L3 for `fa22a4c` until Build, TRX verification and artifact upload all PASS on that exact source SHA. Physical-router L4 remains NOT VERIFIED.
- Earlier BCrelay L3 on `1a264be6348dd8881caca20840970dcfadacb0e6` does not transfer to later storage source changes.

## Exact first action for the next GPT
1. Fetch live main; it should be a documentation-only descendant of `fa22a4c7dbbe03cf0c4ecf1ea67c32ae302e6405`. Re-check XY-C1 run #48749314912 and inspect all three gates: Build XY-C1, Verify TRX output, and artifact upload. Record artifact ID/size/digest only from actual run output.
2. If Build/TRX/artifact fails, inspect the first causal job step and logs, repair the underlying source/build issue on main, add a focused regression, and validate the new exact source SHA.
3. If all three firmware gates pass, mark L3 VERIFIED for `fa22a4c` only; keep L4 NOT VERIFIED. The storage regression, Process and NVRAM checks above are already PASS.
4. After the L3 gate, continue a distinct caller-backed P1 issue from `REFACTOR_ROADMAP.md`. Do not repeat completed BCrelay, storage nested-mount/canonical-path, RC LAN restart, WDS/APCLI/DBDC, WAN6, PID1 setsid or `start_services_once()/init_router()` audits without new evidence.
5. For each repair: source → focused regression → one complete Git tree/one atomic commit → non-forced expected-SHA main update → exact-head push Actions. A PENDING workflow does not block independent safe work.
6. At session end, perform the mandatory handoff checkpoint. Update documents only when facts or the next actionable step materially change.

## Whole-repository status pointer
- `REFACTOR_ROADMAP.md` remains the module dashboard and priority queue; preserve its complete status matrix and hard size limit.
- `dev_log.md` is newest-first. This checkpoint adds two records and keeps the root log below the 120-entry rotation threshold. Do not archive or copy old records during routine edits.
