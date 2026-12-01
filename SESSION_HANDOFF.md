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

## Active task — Constrain WireGuard configuration-derived shell inputs

- `wg-quick.sh:parse_options()` no longer evaluates config-controlled key/value strings. The old dynamic assignments were only consumed by a commented debug loop; the parser now stores intended settings directly and carries peer settings in `WG_CONFIG`. A crafted peer field containing quote/semicolon/redirection syntax is exercised by the production-parser regression and must not modify its sentinel.
- Interface identifiers are derived from the requested config filename and then interpolated into many command strings consumed by the script's `cmd()` evaluator. Filenames containing shell metacharacters, whitespace, a leading dash, empty/dot names, or names longer than the Linux 15-byte interface limit could turn into shell syntax or invalid device operations. The parser now accepts only conservative alphanumeric/underscore/dot/hyphen names, rejects leading dash and dot aliases, enforces the 15-byte limit and quotes config path existence checks.
- The regression additionally supplies a config file named `bad;touch.conf` and asserts parsing fails before an interface name can reach any command. Host, Process, AI docs and XY-C1 exact-SHA checks are pending for the new validation slice.


## Verification boundary

- Exact SHA `a5f2733f3fd8134a447811b41df5f89ac96305b9`: WireGuard host #46588422927 PASS; AI handoff #46588422919 PASS; Process inventory #46588422697 PASS. XY-C1 #46588423014 was IN_PROGRESS at last poll.
- Exact SHA `5b3755574cf2ea58da893082cd77a4067cbf3262`: WireGuard host #46588624681 FAILED only because the parser test die() stub terminated the job while testing the intentionally rejected `bad;touch` filename. The follow-up makes die() return an error for assertions, accepts upstream-supported `+` and `=` characters, and tests the 15-byte limit.
- On `5b3755574cf2ea58da893082cd77a4067cbf3262`, Process lifecycle inventory #46588624757 and AI docs #46588624785 were still IN_PROGRESS; XY-C1 #46588624749 was also IN_PROGRESS.
- IGMPproxy patched upstream production compile #46584612451 PASS on `66936d135407f8c03bdcbdcc4fce07db37756472`; no L3 claim without current exact-SHA Build, TRX and artifact success.
- No WireGuard tunnel runtime, router runtime or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main`; inspect the corrected exact-SHA WireGuard host regression, including shell-metacharacter and overlength interface rejection, plus AI docs and Process.
2. If host tests fail, inspect the exact job log and repair compatibility; inspect XY-C1 and require Build, TRX verification and artifact upload on one exact source SHA.
3. Continue another userland stability/security fix while checks are pending.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
