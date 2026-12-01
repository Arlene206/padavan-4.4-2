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

## Active task — Make WireGuard private-key staging compatible with target BusyBox

- `wg-quick.sh:set_config()` now stages the complete stripped configuration inside a PID-scoped directory created with exclusive `mkdir`, under `umask 077`, enforcing directory mode 0700 and file mode 0600. Its exact-head host regression #46585986787 PASS on source SHA `61aa7b567144313495034f07230de2a0d2a884ff`; the earlier test-only false positive #46585772773 is superseded.
- Independent production review of `trunk/user/wireguard/wireguard.sh` found that startup required and called `mktemp` to stage `PrivateKey`, but `trunk/configs/boards/busybox.config` explicitly disables `CONFIG_MKTEMP`. On this firmware target the helper is absent, so WireGuard startup would fail at command preflight. The launcher now uses the same exclusive PID-scoped private-directory strategy, with 0700 directory, 0600 key file and cleanup of both file and directory; it no longer depends on `mktemp`.
- A second host regression extracts and executes the real launcher helper, plants a symlink in the first candidate slot, verifies 0700/0600 permissions, safe collision handling and cleanup, then confirms all 32 occupied slots fail closed without altering the victim. Its first run #46586340641 exposed that the candidate path accidentally omitted the PID expansion; the production helper now uses the exact process-ID expansion. The later host run passed its staging tests, but the broader Process lifecycle fixture still assumed the old mktemp shim. The dedicated WireGuard workflow covers both launchers and both regressions; XY-C1 now watches both production scripts.


## Verification boundary

- Exact source SHA `8a7a1692ea5be220384592885bf81279e49d5dbd`: WireGuard private staging #46586639231 PASS; Process lifecycle inventory #46586639324 PASS; AI handoff #46586639402 PASS.
- Process inventory/fail-closed regression #46586639411 FAILED only in its WireGuard lifecycle shell fixture: production now creates the key using exclusive `mkdir`, but the fixture still intercepted `mktemp` to record the temporary key path. The fixture is updated in this follow-up to observe the private directory allocation instead; production source is unchanged for this repair.
- XY-C1 #46586639335 remained IN_PROGRESS at last observation, with Build active and TRX/artifact pending. Require Build, TRX verification and artifact upload on the resulting source SHA before claiming L3.
- IGMPproxy patched upstream production compile #46584612451 PASS on source SHA `66936d135407f8c03bdcbdcc4fce07db37756472`; newer exact-head XY-C1 remains the L3 gate.
- No WireGuard tunnel runtime, router runtime or hardware L4 result is claimed.

## Exact first action for the next GPT

1. Refresh live `main` and inspect exact-SHA WireGuard host and Process fail-closed regressions after the lifecycle fixture update, plus AI docs and XY-C1.
2. If the launcher regression fails, inspect its exact job log. If XY-C1 fails, diagnose the target build log; require Build, TRX verification and artifact upload before claiming L3.
3. Continue another independent userland stability/security fix while checks are pending; do not wait on Actions.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
