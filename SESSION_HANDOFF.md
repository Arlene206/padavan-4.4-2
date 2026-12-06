# SESSION HANDOFF

## Latest active slice — Preserve unrelated files when MSD Lite mkstemp fails

- Parent main before this atomic slice: 1b7c341c76913b23dded022cb27e31886c5dadae.
- The MSD Lite publisher had the same stage-ownership defect as IGMPproxy: after a failed mkstemp(), it entered common cleanup with the possibly mutated template and unconditionally unlinked that pathname.
- The helper now clears its temporary path on allocation failure and only attempts cleanup unlink for a non-empty path. This leaves no unlink attempt for unowned paths and preserves the original allocator error.
- Added an injected GNU89 regression that mutates the template to an existing sentinel then returns EEXIST. It checks errno/status, sentinel content, unchanged live config, and no temporary files. The dedicated GNU89 ASan/UBSan workflow includes a static clear-before-cleanup contract.
- Parent SHA 1b7c341c76913b23dded022cb27e31886c5dadae: Process lifecycle #47713360186 and XY-C1 #47713360331 were IN_PROGRESS; AI handoff #47713360294, NVRAM #47713360251 and other triggered Actions were still pending/in progress at last poll. Process job had not yet reached IGMPproxy regression (step pending). New Actions on this parent must be checked separately.

## Cross-session execution mandate

Recover once, then execute. Use one atomic main commit per logical slice: create all blobs, one complete tree and one commit; update main only with force:false and expected_sha equal to the parent head. Never force-push. Before context exhaustion, close the active safe slice, commit it, and leave an accurate first task with exact SHA/test/CI state for the next session. Do not repeat the completed startup audit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2; parent main before this slice: 1b7c341c76913b23dded022cb27e31886c5dadae.
- Frozen backup branch backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; unchanged/read-only.
- Root dev_log.md had 71 dated records before this slice and has 72 after it, below the 120-record rotation threshold.

## Active task

1. P0 — Inspect exact-head MSD Lite config workflow for the collision sentinel regression and clear-before-cleanup source contract.
2. Inspect exact-head Process lifecycle for the IGMPproxy mkstemp ownership regression from commit 1b7c341c76913b23dded022cb27e31886c5dadae.
3. Poll the parent XY-C1, NVRAM and related Actions for completion, but keep all evidence tied to their source SHA.
4. Continue a concrete source-backed task while independent Actions remain pending.

## Verification boundary

- Current MSD Lite GNU89/ASan/UBSan local test NOT RUN because there is no local checkout. The exact-head dedicated workflow is the host-test gate.
- The parent IGMPproxy regression on 1b7c341c76913b23dded022cb27e31886c5dadae was pending when this slice began; no result is claimed.
- Firmware L3 remains NOT VERIFIED until Build, TRX and artifact all pass on one exact SHA. Physical router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and inspect the exact-head MSD Lite config-publication run. Confirm the injected EEXIST sentinel is preserved, the live destination remains unchanged, and the static assertion proves path clearing occurs before cleanup. Then inspect Process lifecycle for the prior IGMPproxy regression and same-SHA XY-C1 Build/TRX/artifact.

## Verification discipline

Report exact SHA/run evidence only. Never claim a test, build, TRX or artifact upload that did not complete successfully. Do not infer firmware L3/L4 from host-only checks.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state, exact-head Actions, root dev-log count and frozen backup branch before ending.

The checkpoint is mandatory; a document edit is conditional. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.
