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

## Active task — Harden WireGuard parser and route-helper inputs

- `wg-quick.sh:parse_options()` no longer evaluates config-controlled key/value strings. The old dynamic assignments were only used by a commented diagnostic loop; intended config fields are handled explicitly and peer settings stay in `WG_CONFIG`. A crafted peer value containing redirection is covered by a sentinel regression.
- Config filenames are checked before device commands: only conservative ASCII interface names up to 15 bytes are accepted, with upstream-supported `+` and `=` retained. Empty/dot aliases, leading dash and shell metacharacters are rejected. The parser also now quotes the actual `done < "$CONFIG_FILE"` read redirection and tests a valid config beneath a path containing spaces. Interface derivation now removes only the trailing `.conf` suffix, preserving legal internal dots such as `wg.foo` (covered by the parser regression). The `is_wg_interface()` gate now uses fail-closed fixed-string exact token matching, avoiding regex/sub-string false positives for legal `.` and `+` names.
- The resolver teardown and private-key staging paths now use exclusive PID-scoped directories, umask 077, private file/dir permissions and collision/failure cleanup. Exact host tests on `a5f2733f3fd8134a447811b41df5f89ac96305b9` passed before the interface validation addition; the interface-name host fixture is being rerun.
- Remaining non-hook eval helpers in `wg-quick.sh` were also unnecessary: route-output parsing created dynamic variables via eval, and helpers used eval merely to assign fixed internal variables `WG_PREF`, `IP` and `TABLE`. This slice replaces them with literal assignments and an inert route-token parser; the only intentional eval remaining is the command executor for explicit wg-quick operations and configured hooks.
- Regression executes the actual parser/route functions, verifies standard route fields, preserves a command-substitution-shaped route token without executing it, and keeps existing config-injection and interface-name tests. The extractor now covers all six functions changed by this eval-removal slice (`parse_options`, `read_bool`, `ip_ro_line`, `get_min_rule_pref`, `get_dev_ip`, `get_ro_table_fwmark`), accepts either brace spacing, and fails clearly if any function is absent. It also checks quoted config-file input redirection, successfully parses a valid config under a directory containing spaces, and preserves legal dotted interface names; exact interface-existence checks reject regex and substring collisions.


## Verification boundary

- Exact SHA `a5f2733f3fd8134a447811b41df5f89ac96305b9`: WireGuard host #46588422927 PASS, AI handoff #46588422919 PASS, Process inventory #46588422697 PASS; XY-C1 #46588423014 was IN_PROGRESS.
- Exact SHA `5b3755574cf2ea58da893082cd77a4067cbf3262`: WireGuard host #46588624681 FAILED because the parser fixture's die() stub exited during the expected invalid-name test. Process inventory #46588624757, AI #46588624785 and XY-C1 #46588624749 were still IN_PROGRESS.
- Exact SHA `7818448bc5f81d6620102568a9c0e70d74b16e05`: WireGuard host #46588835130 PASS; Process inventory #46588835202 PASS; AI handoff #46588835023 PASS. XY-C1 #46588835015 was IN_PROGRESS; unrelated MiniUPnP and 802.1x regressions PASS.
- This slice removes nonessential eval usage from route parsing and fixed-variable helpers and adds an inert-token route regression. Exact SHA `a72312dca0d8e0f60826e6b0d3a25390710be51b`: WireGuard host #46589088337 FAILED only because its function extractor did not recognize the no-space `ip_ro_line(){` declaration; Process #46589088426 and AI #46589088363 PASS; XY-C1 #46589088291 remained IN_PROGRESS. Descendant `531719a1ef84789da6cf2396bb1b36c8a689d2d1` repairs the extractor and its error handling; THIS commit extends no-eval source coverage to all six changed helpers. Exact host/AI results remain pending. Descendant `f6278635ddb64b44cf3d729ca51e8f3ea24da81d` adds no-eval coverage for all six functions; at last poll its WireGuard/AI/Process Actions were QUEUED. THIS commit additionally quotes config-file redirection and exercises a space-containing parent path.
- IGMPproxy patched upstream production compile #46584612451 PASS on `66936d135407f8c03bdcbdcc4fce07db37756472`; no L3 claim without current exact-SHA Build, TRX verification and artifact upload.
- No WireGuard tunnel runtime, router runtime or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main`; verify the WireGuard regression passes path-with-spaces, dotted names and exact-token interface matching (including dot/plus/sub-string collisions) alongside parser injection and route-data checks.
2. Inspect AI/Process and XY-C1 on this exact production SHA; diagnose failures from job logs and require Build/TRX/artifact before L3.
3. Continue another independent stability/security fix while relevant checks are pending.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
