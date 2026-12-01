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

## Active task — Make WireGuard resolver teardown match exact DNS tokens

- The current `unset_dns()` uses a private PID-scoped stage directory and AWK, but the filter tests substring presence with `index($0, "nameserver " dns)` and `index($0, "search " domain)`. Removing DNS `1.1.1.1` therefore also removes an unrelated static nameserver `1.1.1.10`; matching one search-domain substring also drops the entire search line and any unrelated domains on it.
- This slice changes nameserver removal to exact first-field address equality and filters configured domains as individual tokens from `search` directives, preserving unrelated domains and other resolver options. Other resolver lines are left unchanged.
- The regression now includes overlapping address `1.1.1.10` and a combined search directive containing both configured and unrelated domains; it asserts only exact DNS tokens are removed and unrelated entries survive.
- The preceding WireGuard DNS parser/publication hardening is committed on `ec97057843b6786b21504b9781aa03615deecc29`: host workflow #46591002769 PASS, Process inventory #46591002748 PASS, AI handoff #46591002825 PASS, MiniUPnP UDP/NFQUEUE/select #46591002977/#46591002863/#46591002830 PASS, 802.1X #46591002828 PASS. XY-C1 #46591003110 was IN_PROGRESS at last poll; no L3 claim yet.


## Verification boundary

- Exact source SHA `ec97057843b6786b21504b9781aa03615deecc29`: WireGuard private config/parser/DNS host #46591002769 PASS; Process inventory #46591002748 PASS; AI handoff #46591002825 PASS; MiniUPnP UDP #46591002977 PASS, NFQUEUE #46591002863 PASS, select #46591002830 PASS; 802.1X #46591002828 PASS. XY-C1 #46591003110 is still IN_PROGRESS at last poll with Build active; TRX/artifact are pending.
- The current exact-token resolver cleanup change and expanded regression have not run on the resulting SHA. Require exact-head WireGuard host and AI/Process checks; if XY-C1 completes, check Build, TRX verification and artifact upload, but do not infer WireGuard runtime from host tests.
- Redsocks correction SHA `006078b3f2d9e6b29b637a2993fffdba7b264fdb`: Redsocks lifecycle #46590600487 PASS, Process #46590600670 PASS, AI #46590600563 PASS; XY-C1 #46590600615 remained IN_PROGRESS and the board disables Redsocks.
- No WireGuard runtime, router runtime or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main` and inspect the exact-SHA WireGuard resolver regression for overlapping nameserver tokens and multi-domain search lines.
2. Inspect host, Process and AI handoff results on that SHA. Check XY-C1's Build/TRX/artifact status separately; do not claim router runtime or hardware L4.
3. Continue an independent userland stability/security fix while other Actions are pending.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
