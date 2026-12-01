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

## Closed slice — Make WireGuard resolver teardown match exact DNS tokens

- The AWK filter now initializes per-record `drop=0`, removes a nameserver only when its second field exactly equals one of the configured addresses, and removes configured domains token-by-token from a multi-domain `search` line. Overlapping resolver addresses and unrelated domains remain intact.
- Exact descendant `f1078370f657fa5c662a40fbde413780759677be`: WireGuard host #46591456744 PASS; Process inventory #46591456778, AI handoff #46591456739 and XY-C1 #46591456775 were IN_PROGRESS at last poll. Follow-up exact-head results are required before calling this fully verified.

## Active task — Remove WireGuard route data from eval execution

- The resolver filter has been changed to exact nameserver token matching and per-token search-domain filtering. A code review immediately after the first patch found its AWK `keep` flag was never initialized before the nameserver branch, which would suppress unrelated nameservers; this follow-up uses a per-record `drop=0` flag and checks `!drop`.
- This slice changes nameserver removal to exact first-field address equality and filters configured domains as individual tokens from `search` directives, preserving unrelated domains and other resolver options. Other resolver lines are left unchanged.
- The regression includes overlapping address `1.1.1.10` and a combined search directive containing configured and unrelated domains. The follow-up explicitly initializes nameserver filtering state per record; all exact-head test Actions must pass before closure.
- The preceding WireGuard DNS parser/publication hardening is committed on `ec97057843b6786b21504b9781aa03615deecc29`: host workflow #46591002769 PASS, Process inventory #46591002748 PASS, AI handoff #46591002825 PASS, MiniUPnP UDP/NFQUEUE/select #46591002977/#46591002863/#46591002830 PASS, 802.1X #46591002828 PASS. XY-C1 #46591003110 was IN_PROGRESS at last poll; no L3 claim yet.


## Verification boundary

- Exact SHA `487cbc6e19c8b53d22d5a2aae9f87fd1c5c9e66c`: WireGuard private configuration staging host workflow #46591364980, Process inventory #46591364905, AI handoff #46591364921, MiniUPnP UDP/NFQUEUE/select #46591364975/#46591364910/#46591364931, 802.1X #46591365026 and XY-C1 #46591365021 were IN_PROGRESS at last poll.
- The first exact-token AWK patch used an uninitialized `keep` variable in the nameserver branch; per-record `drop=0` now makes retention explicit. Re-run WireGuard resolver/host, Process and AI exact-head checks on this follow-up.
- Previous WireGuard parser/DNS staging and data-eval hardening passed on `ec97057843b6786b21504b9781aa03615deecc29`: WireGuard host #46591002769, Process #46591002748 and AI #46591002825 PASS; XY-C1 #46591003110 was in progress.
- No WireGuard router runtime or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main`; verify the exact-head route regression passes the route-parse-to-install path with literal argv entries, both `-4`/`-6`, and no sentinel execution.
2. Inspect WireGuard/Process/AI exact-head host checks and XY-C1 Build/TRX/artifact for the same production SHA; diagnose failures using exact job logs.
3. Continue another independent userland stability/security fix while unrelated Actions remain pending.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
