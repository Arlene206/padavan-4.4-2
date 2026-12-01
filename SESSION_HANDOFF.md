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

## Active task — Close Redsocks verification and remove WireGuard DNS eval

- `redsocks_create_zone_stage()` should construct `.cn.zone.stage.$$.$attempt`; parent commit `8671dac2f21779de5850b9a49bfef3ba104a88f9` did not actually change the production source or checker, because a JavaScript replacement string collapsed `$$` to a single `$`. Its test expectation also contained only one dollar. Do not count it as a fix.
- This follow-up uses replacement callbacks and verifies the exact literal `$$` token in source, checker and lifecycle test. It retains exclusive `mkdir`, restrictive umask and mode-0600 staging.
- The lifecycle regression records actual failed-download and successful-retry `wget -O` paths and asserts each is under `.cn.zone.stage.<current-pid>.0/file`. Existing checks cover partial-download cleanup, firewall-policy preservation, retryability and disabled-BusyBox-`mktemp` compatibility. Exact Redsocks lifecycle #46590600487, Process inventory #46590600670 and AI handoff #46590600563 PASS on `006078b3f2d9e6b29b637a2993fffdba7b264fdb`; XY-C1 #46590600615 was IN_PROGRESS, but the target disables Redsocks.
- WireGuard parser/route-helper hardening is source-complete on descendant `77620e86b99aa8c064cb696ffeadb10459c2e7ec`; its host, Process and AI checks passed on that exact SHA. XY-C1 #46590145324 remained IN_PROGRESS at last poll. Redsocks is disabled in the XY-C1 board config (`CONFIG_FIRMWARE_INCLUDE_REDSOCKS=n`); the host Redsocks lifecycle suite is the direct production-script test. A further review found that `set_dns()` still sent config-derived data through `cmd()`/`eval`, and `parse_options()` used `[ $? ]`, which always tests true for both 0 and 1, misclassifying all values as nameservers. THIS slice replaces the sink with literal `printf`, separates IPv4/IPv6/search-domain entries and rejects shell/control characters.


## Verification boundary

- Parent SHA `8671dac2f21779de5850b9a49bfef3ba104a88f9` was a no-op for the intended Redsocks fix: source and checker still contained `.cn.zone.stage.$.$attempt`, and the runtime expectation also contained only one dollar due replacement-string handling.
- This follow-up writes literal `$$` via a replacement callback and checks it in source, checker and test before creating the commit. Exact Redsocks lifecycle, Process and AI Actions are pending on the resulting SHA.
- Exact pre-Redsocks-slice SHA `77620e86b99aa8c064cb696ffeadb10459c2e7ec`: WireGuard host #46590145386 PASS; Process #46590145307 PASS; AI handoff #46590145312 PASS; XY-C1 #46590145324 IN_PROGRESS at last poll. XY-C1 disables Redsocks, so it is not package runtime coverage.
- Exact Redsocks correction SHA `006078b3f2d9e6b29b637a2993fffdba7b264fdb`: Redsocks lifecycle #46590600487 PASS, Process #46590600670 PASS and AI handoff #46590600563 PASS. XY-C1 #46590600615 remained IN_PROGRESS; the board disables Redsocks, so no runtime L3 claim.
- No L3 or hardware L4 claim is made for Redsocks.

## Exact first action for the next GPT

1. Refresh live `main`; verify the exact-head WireGuard host regression classifies IPv4/IPv6/search domains correctly and writes DNS values literally without executing the sentinel payload.
2. Inspect exact-head WireGuard, Process and AI checks; require XY-C1 Build/TRX/artifact on the same production SHA before L3. Redsocks lifecycle/Process/AI are closed on `006078b3f2d9e6b29b637a2993fffdba7b264fdb`; target runtime is unavailable because that package is disabled.
3. Continue another independent userland stability/security fix while checks are pending.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
