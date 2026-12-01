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

## Closed slice — Remove WireGuard route data from eval execution

- `ip_ro_add()` now validates `-4`/`-6` and destination, then invokes `ip "$@"` with distinct route destination/gateway/device/metric/table arguments. Its route token cannot be reparsed as shell syntax.
- Exact SHA `6ad762c9304c5f9b94cc1334746617f9fd5152d0`: WireGuard host #46592274846 PASS, Process #46592274819 PASS, AI handoff #46592274760 PASS, MiniUPnP select/NFQUEUE/UDP and 802.1X PASS; XY-C1 #46592274941 remained IN_PROGRESS.

## Active task — Seed the interface identity for direct WireGuard address/MTU helper tests

- The parser-state isolation correction at `79bd032fa2507718b5d2204c9cfaab8a638b6f1b` let all parser fixtures reach the address-command regression. The exact-head WireGuard run #46593472431 then failed at `IPv4 address was not passed as literal argv`.
- Root cause is test setup: the final parser fixture intentionally tests a 16-character interface name and leaves that parsed value in the global `INTERFACE`. The subsequent direct `add_addr()` regression expected `dev wg0` but never seeded its own interface name. The production helper correctly passes the current `INTERFACE` value.
- Initialize `INTERFACE=wg0` immediately before the independent direct address/MTU helper tests. Keep the per-parser-call reset helper; do not couple command-helper assertions to whichever parser fixture ran last.
- Exact SHA `79bd032fa2507718b5d2204c9cfaab8a638b6f1b`: WireGuard #46593472431 FAILED at the missing test fixture interface seed; Process #46593472306, AI #46593472367, MiniUPnP select #46593472330, NFQUEUE #46593472338, UDP #46593472359 and 802.1X #46593472363 PASS. XY-C1 is not run on this test-only descendant; the inherited production-source run #46592976891 on `7524c4303311a02c139a585859d0f36caec23552` was still IN_PROGRESS at last observation.

## Verification boundary

- No production source changed. The config parser regression now models fresh process state for each input, but the next exact-head WireGuard run must complete the following independent `add_addr()`/MTU, route, DNS and interface identity assertions.
- The inherited XY-C1 workflow is bound to product source SHA `7524c4303311a02c139a585859d0f36caec23552`; check its final Build, TRX and artifact status before making any L3 claim.
- Hardware L4 remains NOT VERIFIED.

## Exact first action for the next GPT

1. Refresh live `main`; inspect the exact-head WireGuard run after seeding `INTERFACE=wg0` for the direct helper regression.
2. Verify the remaining `add_addr()`, MTU, route, DNS and exact interface identity assertions all pass; inspect Process/AI and the inherited XY-C1 Build/TRX/artifact run.
3. Continue an independent stability/security fix while unrelated Actions are pending.


## Mandatory handoff checkpoint (end-of-session accuracy checkpoint)

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live repository state, source/test/build baseline, exact-head Actions, unresolved blockers, validation boundary and exact first action. A meaningful exact-head Actions transition from PENDING to PASS/FAIL is checkpoint information. If all facts and the next action are already accurate, explicitly conclude the check with no file change and no commit.

## Operating constraints

- For every logical change: modify source, add regression, run required validation, create all blobs and one complete Git tree/commit parented to refreshed `main` as one atomic main commit, then update main with `force:false` and exact `expected_sha`.
- Preserve security, architecture, compatibility, exact process identity, bounded waits and fail-closed UNKNOWN handling. Never publish partial multi-file commits or rewrite history.
- Do not claim hardware L4 or a target-build result without exact-SHA evidence.

# Cross-session execution mandate

Before context exhaustion, finish the safe slice, update exact-SHA verification state, and leave the next GPT a precise first action. Continue the same implementation stream across GPT conversations. Do not ask the user what to do next.
