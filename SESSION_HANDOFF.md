## Current repository state

- Live main: `ae1e573395472925ce58d8070106d9ba42367c2e`. This head includes the CheckPC recursive lock-directory fix and regression follow-up, IGMPproxy interface-ioctl fail-closed patch and hunk-count guard, MTD absolute/relative seek error handling, and MTD restore private-cleanup transaction fix.
- Exact-head MTD workflow #47663201248 completed SUCCESS on `ae1e573395472925ce58d8070106d9ba42367c2e`, including restore transaction cleanup fault injections, backup failure/integrity/cleanup, MTD writer seek errors and JFFS2 output failures.
- Exact-head AI handoff documentation contract #47663201214 completed SUCCESS on `ae1e573395472925ce58d8070106d9ba42367c2e`. HTTPD security #47663201355, process lifecycle #47663201203, GPIO button #47663201337, USB storage hotplug #47663201270, MiniUPnP select #47663201236 and MiniUPnP UDP #47663201229 completed SUCCESS on the same head.
- Exact-head XY-C1 #47663201213 targets production source `ae1e573395472925ce58d8070106d9ba42367c2e`; at the last live poll the firmware job was still in `Build XY-C1`, with TRX verification and artifact upload pending. Do not make an L3 claim until Build, TRX verification and artifact upload all pass on this exact SHA.
- The prior exact-head XY-C1 #47662505877 completed SUCCESS on ancestor `8657523ea7ebda58471da154c5bf1e532b15f584`. That result does not validate the later MTD restore source fix.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, read-only.

## Active task

1. Recheck exact-head XY-C1 #47663201213 for `ae1e573395472925ce58d8070106d9ba42367c2e`; verify Build, TRX output and uploaded artifact on the same source SHA.
2. Continue source-backed reliability work outside the already-validated MTD restore slice. Prefer a focused caller-backed fix with a host regression and an existing targeted Actions workflow.
3. Preserve the frozen backup.

## Verification boundary

- CheckPC production fix #47660294481 and expanded regression #47660874787 both PASS.
- IGMPproxy corrected patch exact run #47661584039 PASS, including patch application, patched production compilation, GNU89 sanitizer policy regression and source contract. Earlier malformed-hunk runs are superseded by that exact successful run.
- MTD writer absolute/relative seek error changes are covered by exact MTD workflow #47662680145 PASS on `f74bb214ecb3ba9edd19ad7608a8d5bf16475e45`; the later restore cleanup fault-injection changes are covered by #47663201248 PASS on the current `ae1e573395472925ce58d8070106d9ba42367c2e`.
- Firmware L3 for the current combined tree is PENDING until #47663201213 Build/TRX/artifact all pass on `ae1e573395472925ce58d8070106d9ba42367c2e`. Physical-router L4 remains NOT VERIFIED.

## Exact first action for the next GPT

Fetch live main and the frozen backup, confirm main still contains `ae1e573395472925ce58d8070106d9ba42367c2e` or identify its descendant, and poll XY-C1 #47663201213. If still running, continue an independent source fix; if failed, diagnose the exact Build/TRX job logs. If successful, record the artifact ID, filename and byte size against this exact production SHA before selecting the next task.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.
Every session MUST perform an end-of-session accuracy checkpoint against live main, branches and exact-SHA Actions before ending.
Every session MUST inspect the live repository state and exact-head Actions; record relevant PENDING to PASS/FAIL changes.
If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit.

## Cross-session execution mandate

Each logical task must produce one atomic main commit: create all blobs, one complete Git tree, one commit parented by the immediately observed main SHA, then update main with a non-forced expected-SHA compare-and-swap. Never split one logical change into per-file commits, never force-push and never modify the frozen backup.

Before context exhaustion, finish a safe implementation slice, commit it, inspect exact-SHA tests and Actions, and leave the next GPT an accurate first task, commit SHA, test result and CI status. Do not stop at analysis or ask the user to choose the next task.
