# Current handoff — 2026-12-01

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Engineering baseline before this IGMPproxy build correction: `9965fb67d306cb36bf27e5970935b2f1277db8f7`; continue on live `main` only.
- Frozen backup branch `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable, read-only, never modify or delete.
- Startup protocol recovery is complete. Use complete Git-tree commits and one atomic main commit, then update `main` with `force:false` and exact `expected_sha`. No development branches, PRs or force pushes.
- RStats bounded speed-ring catch-up `d065152c0ef5b1646cacf339e874185a21247d1c` passed exact RStats, Process, AI handoff and XY-C1 Build/TRX/artifact checks. Do not repeat it.

## Closed slice — NFS startup mount revalidation

- Production change `7de46354c1081bbac302b4ab4ee588c23c9bffa5` revalidates reserved nfsd/rpc_pipefs mount tuples before startup state setup and before truncating etab, rmtab and xtab; conflicting or unreadable inventory aborts before the next destructive write.
- The regression injects an unexpected rpc_pipefs mount after initial preflight. Xtrace confirmed the guard detects the conflict and exits before truncation; the newline sentinel fixture and workflow checker binding were corrected.
- Exact NFS lifecycle #46575912680 and AI handoff #46575912726 passed on descendant `71d81d1e703dc97a94eabfa23a9d1658c1d10c6c`. XY-C1 #46574625239 on the NFS production source SHA passed Build, TRX verification and artifact upload. No router hardware L4 claim.

## Closed slice — FRP daemon effective-UID identity

- `trunk/user/frp/frp.sh:frp_process_matches()` now checks the `Uid:` row in `/proc/<pid>/status` after exact executable and NUL-delimited argv validation, validates all four numeric UID fields, and requires effective UID 0. A non-root lookalike is a definite mismatch; missing/unreadable/malformed metadata while the proc directory exists remains UNKNOWN and blocks signals.
- Regression fixtures cover non-root exact-argv impostors, missing status metadata, and no-signal behavior.
- On exact descendant SHA `06f05488fba4c02565909d2532a0be2a55e74d65`: FRP lifecycle #46579807247 PASS, Process inventory #46579807355 PASS, AI handoff #46579807012 PASS, and XY-C1 #46579807194 PASS including Build, TRX and artifact upload. No physical-router L4 claim.

## Active task — Verify the IGMPproxy target firmware build

- The production compile defect was fixed on `66936d135407f8c03bdcbdcc4fce07db37756472`: patch 101 now replaces upstream's `void buildIfVc(void)` prototype with `int buildIfVc(void)` instead of inserting a conflicting second declaration. The checker pins that exact replacement.
- Dedicated IGMPproxy push run #46584612451 PASS on the product-source SHA `66936d135407f8c03bdcbdcc4fce07db37756472`, including checksum-pinned patch application, autoreconf/configure, compilation of the patched production `src/igmpproxy`, GNU89 ASan/UBSan boundary tests and the source-contract checker.
- Prior XY-C1 run #46582206402 on ancestor `c786c0327c412a3d6a2588d434037778a33a4b98` FAILED because of the now-corrected duplicate prototype. Exact post-fix XY-C1 run #46584612497 on `66936d135407f8c03bdcbdcc4fce07db37756472` is still IN_PROGRESS; require Build, TRX verification and artifact upload before claiming L3.
- AI handoff run #46584612464 failed only because this file did not contain the checker's exact contiguous literal `Mandatory handoff checkpoint`; this heading is restored in the current documentation follow-up.

## Verification boundary

- The source-patch correction and production host compile are verified by exact IGMPproxy run #46584612451 PASS on `66936d135407f8c03bdcbdcc4fce07db37756472`.
- XY-C1 run #46584612497 for that same product-source SHA is IN_PROGRESS at the last check. Do not infer target success from the host build; require its Build, TRX verification and artifact upload steps to pass before claiming L3.
- No IGMPproxy router runtime, multicast forwarding or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main` and inspect exact-SHA XY-C1 run #46584612497 for product-source SHA `66936d135407f8c03bdcbdcc4fce07db37756472`. If it failed, inspect the exact build-job log and repair; if it passed, verify Build, TRX and artifact upload before closing this slice.
2. The dedicated IGMPproxy production host compile #46584612451 already PASS; do not repeat it unless its inputs change.
3. Continue another independent userland stability/security fix while XY-C1 is pending; do not repeat the completed NFS, FRP or RStats work.

## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
