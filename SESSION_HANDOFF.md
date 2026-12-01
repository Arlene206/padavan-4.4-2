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

## Active task — Remove WireGuard config-parser eval injection and harden teardown staging

- `wg-quick.sh:set_config()` stages the stripped WireGuard configuration, including `PrivateKey`, inside a private PID-scoped directory created by exclusive `mkdir` under `umask 077`; directory mode is 0700 and staged file mode is 0600. The old predictable `/tmp/${INTERFACE}.tmp.conf` symlink-write path is removed.
- `wireguard.sh` no longer depends on BusyBox `mktemp`, which is disabled in the XY-C1 board config. It uses exclusive PID-scoped private-directory allocation for the private key and removes both key and directory on success/rollback.
- `wg-quick.sh:unset_dns()` no longer truncates predictable `/tmp/resolv.tmp.conf`. It stages in a private PID-scoped directory, filters resolver entries in one AWK pass and treats DNS/search values as data rather than eval source. Exact host workflow #46587549709 PASS on SHA `462aa840a65af418c5064007a22b9ac6def6fac3`.
- Newly confirmed parser injection: `parse_options()` interpolated config-derived key/value strings into `eval` to populate dynamic variables. These assignments were not used by runtime logic; they only supported a commented diagnostic loop. This slice removes the dead dynamic assignments/eval dump, parses key/value tokens with quoted `printf`, and makes the boolean setter assign only the fixed `SAVE_CONFIG` variable.
- The first exact-head parser regression #46588014276 failed after the parser began reading the fixture: the generated value-extraction regex in the previous commit was over-escaped, so SaveConfig parsed as an empty value. The key-initialization fix remains, and this follow-up replaces the regex pipeline with direct shell parameter expansion after the first equals sign. Rerun the full host workflow.


## Verification boundary

- Exact SHA `462aa840a65af418c5064007a22b9ac6def6fac3`: WireGuard host #46587549709 PASS (private-key, resolver staging, symlink collision and exhaustion); AI handoff #46587549591 PASS. XY-C1 #46587549723 remained IN_PROGRESS at last observation.
- Exact SHA `eb27dab15271b523ea9cb6e3dd7bf4e57f3d190a`: AI handoff #46588014264 PASS; Process lifecycle inventory #46588014281 PASS; XY-C1 #46588014312 IN_PROGRESS. WireGuard host #46588014276 FAILED because the value-extraction grep pattern was over-escaped, causing SaveConfig to receive an empty string; that expression is replaced with direct parameter expansion in this follow-up.
- Exact SHA `ed5c6d8b05d4c62810d88d74a9354b756e1ef2fa` also initialized NAME to make the parser test's nounset mode safe; the value parsing defect above is the remaining host test failure to resolve.
- Process lifecycle inventory #46587290016 and umbrella regression #46587289972 PASS on predecessor `6e7e9ca15d9711c1ba4b72495949bf172f6082ff`.
- IGMPproxy patched upstream production compile #46584612451 PASS on `66936d135407f8c03bdcbdcc4fce07db37756472`; no L3 claim until current exact-SHA XY-C1 Build, TRX verification and artifact upload all pass.
- No WireGuard tunnel runtime, router runtime or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main` and inspect the corrected exact-SHA WireGuard parser-injection regression and full host workflow.
2. If the parser test fails, inspect its exact output and repair compatibility; inspect current XY-C1 run and require Build, TRX verification and artifact upload before claiming L3.
3. Continue another independent userland stability/security fix while checks are pending.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
