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

## Active task — Fix Redsocks country-zone staging identity

- `redsocks_create_zone_stage()` currently constructs `.cn.zone.stage.$.$attempt`; this expands to a literal dollar plus the retry number, not the process ID. Exclusive `mkdir` still prevents symlink-following, but concurrent downloads and stale stages share the same predictable 16-name namespace and can collide or exhaust the bounded retry window.
- This slice changes the directory to `.cn.zone.stage.$$.$attempt`, preserves exclusive creation/umask 077/private file mode, and updates the checker so it no longer enshrines the broken name.
- The lifecycle regression records the actual `wget -O` output paths from failed download and retry and asserts both are under `.cn.zone.stage.<current-pid>.0/file`. Existing checks continue verifying partial-download cleanup, firewall-policy preservation, retryability and avoidance of disabled BusyBox `mktemp`.
- WireGuard parser/route-helper hardening is source-complete on descendant `77620e86b99aa8c064cb696ffeadb10459c2e7ec`; its host, Process and AI checks passed on that exact SHA. XY-C1 #46590145324 remained IN_PROGRESS at the last poll. Redsocks is disabled in the XY-C1 board config (`CONFIG_FIRMWARE_INCLUDE_REDSOCKS=n`), so the host lifecycle suite is the direct production-script regression gate.


## Verification boundary

- Exact SHA `77620e86b99aa8c064cb696ffeadb10459c2e7ec`: WireGuard private staging #46590145386 PASS; Process inventory #46590145307 PASS; AI handoff #46590145312 PASS; MiniUPnP UDP #46590145333 PASS; MiniUPnP select #46590145379 PASS; MiniUPnP NFQUEUE #46590145382 PASS; 802.1X #46590145381 PASS. XY-C1 #46590145324 was IN_PROGRESS at last poll.
- The Redsocks stage-name correction, checker and lifecycle regression have not yet run on the resulting commit SHA. Require Redsocks lifecycle, Process inventory and AI docs exact-head PASS. XY-C1's path trigger includes `trunk/user/redsocks/**`, but the board disables the package, so a firmware build cannot establish runtime coverage for Redsocks itself.
- WireGuard exact-interface matcher addition is part of `77620e86b99aa8c064cb696ffeadb10459c2e7ec`; its exact host regression #46590145386, Process #46590145307 and AI #46590145312 all PASS.
- IGMPproxy patched upstream production compile #46584612451 PASS on product-source SHA `66936d135407f8c03bdcbdcc4fce07db37756472`; no L3 or hardware L4 claim is made for the current active task.

## Exact first action for the next GPT

1. Refresh live `main` and inspect the exact-SHA Redsocks lifecycle workflow for the PID-qualified country-zone stage path regression.
2. Inspect Process inventory and AI handoff Actions on that SHA. If Redsocks host tests fail, use the exact job log; do not claim target runtime coverage because XY-C1 disables Redsocks.
3. Continue another independent userland stability/security fix while independent Actions are pending.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
