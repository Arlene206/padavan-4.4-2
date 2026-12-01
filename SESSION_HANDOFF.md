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

## Active task — Harden WireGuard private staging and resolver teardown

- `wg-quick.sh:set_config()` stages the stripped WireGuard configuration, including `PrivateKey`, inside a private PID-scoped directory created by exclusive `mkdir` under `umask 077`; directory mode is 0700 and staged file mode is 0600. The old predictable `/tmp/${INTERFACE}.tmp.conf` symlink-write path is removed.
- `wireguard.sh` no longer depends on BusyBox `mktemp`, which is disabled in the XY-C1 board config. It now uses the same private-directory allocation for the private key, and removes the key and staging directory on success/rollback.
- The launcher private-key test originally failed because the production candidate path lacked PID expansion; the correct PID-qualified candidate is now present. A later umbrella Process run exposed a stale lifecycle fixture that still intercepted mktemp. That fixture now observes the new mkdir-created key path; Process run #46587289972 is pending on parent SHA `6e7e9ca15d9711c1ba4b72495949bf172f6082ff`.
- Newly confirmed remaining privileged-writer defect: `wg-quick.sh:unset_dns()` previously truncated predictable `/tmp/resolv.tmp.conf`. A pre-planted symlink could redirect the root write. This slice replaces it with exclusive PID-scoped directory staging under `umask 077`, private permissions, one AWK filtering pass and cleanup. DNS/search values are treated as data, not reparsed shell commands.
- The resolver regression executes the actual function with a temporary resolver fixture, tests all DNS/search removals and preservation of unrelated entries, plants a symlink in the first temporary slot, verifies sentinel preservation and checks 32-slot exhaustion fails closed. Dedicated host workflow and exact-source validation are required on the resulting SHA.


## Verification boundary

- Exact SHA `8a7a1692ea5be220384592885bf81279e49d5dbd`: WireGuard staging #46586639231 PASS; Process lifecycle inventory #46586639324 PASS; AI handoff #46586639402 PASS. Process inventory/fail-closed #46586639411 FAILED only because the WireGuard lifecycle fixture still expected a mktemp-created path; its correction is committed on parent descendant `6e7e9ca15d9711c1ba4b72495949bf172f6082ff`.
- On parent SHA `6e7e9ca15d9711c1ba4b72495949bf172f6082ff`: Process lifecycle inventory #46587290016 PASS; AI handoff docs #46587290121 PASS; Process inventory/fail-closed #46587289972 IN_PROGRESS at last observation. The old test failure #46586639411 is superseded once the umbrella rerun passes.
- XY-C1 #46586639335 for production source SHA `8a7a1692ea5be220384592885bf81279e49d5dbd` remained IN_PROGRESS at last observation, with Build active and TRX/artifact pending. The resolver source change in this slice requires a fresh exact-head XY-C1 Build/TRX/artifact run.
- IGMPproxy patched upstream production compile #46584612451 PASS on product-source SHA `66936d135407f8c03bdcbdcc4fce07db37756472`; no L3 claim until a later exact-SHA firmware run passes Build, TRX verification and artifact upload.
- No WireGuard tunnel runtime, router runtime or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main`; inspect exact-SHA WireGuard resolver-staging workflow and Process umbrella #46587289972 on parent SHA `6e7e9ca15d9711c1ba4b72495949bf172f6082ff`.
2. If the resolver regression fails, inspect its exact output; if Process fails, inspect its exact failing test/log. Check the new source SHA's XY-C1 run and require Build, TRX verification and artifact upload before claiming L3.
3. Continue an independent userland stability/security fix while checks are pending.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
