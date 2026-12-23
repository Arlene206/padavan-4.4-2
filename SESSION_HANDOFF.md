# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Spend effort on source fixes, focused regression tests, validation, and small atomic commits rather than repeating completed audits or writing progress-only summaries.

- Recover the live repository state once at session start; do not replay completed audits.
- For each logical slice: inspect code, make the smallest safe source change, add regression coverage, run relevant tests, create all blobs and one complete Git tree, create one commit, then move `main` with a non-forced expected-SHA compare-and-swap.
- Never force-push, publish partial multi-file commits, or claim unobserved test/Actions/build/device results. A pending independent workflow is not a reason to stop.
- Before context exhaustion, leave one accurate handoff checkpoint and one atomic main commit.

## Mandatory handoff checkpoint

Inspect live repository state each session and record exact source SHA, observed Actions evidence, remaining verification boundary, and the first concrete task for the next session. Keep this file as one compact live checkpoint, not an archive of superseded summaries.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Current source base: `943fb85d21900adafb00427202b256cbcc62d63a`; the next committed checkpoint will advance main.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it.
- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`. Work on main only; no branches/PRs and no force pushes.

## Current repair

- Commit `943fb85d21900adafb00427202b256cbcc62d63a` initializes optional PCP output descriptions (parent commit) and adds fail-closed handling for all three `inet_n46top()` conversions in PCP address create/delete/validation paths. Failures preserve errno (EIO fallback), set `PCP_ERR_NETWORK_FAILURE`, and return before consuming the output buffer.
- Exact Actions showed config #51398367687 and nft callback #51398367610 both failed in `scripts/check_miniupnpd_pcp_peer_conntrack.py` at a Python `SyntaxError`: the redirect-description assertion was accidentally concatenated with the `pinhole_lookup` assignment. Earlier C policy/regression steps in the config job passed.
- AI handoff #51398367702 PASS; UDP receive #51398367679 PASS; network/lease text safety #51398367676 PASS.
- HTTPD #51398367577, XY-C1 firmware #51398367713, process inventory #51398368060 and NVRAM #51398367699 were IN_PROGRESS at the last poll. Recheck final states after the checker repair.
- This repair changes only the PCP checker, this handoff and `dev_log.md`; production PCP C source is unchanged. Three raw-string source checks now match the exact `desc[0] = '\\0';` source initializers without regex escape ambiguity.

## Recent MiniUPnP protocol work already present on main

- NAT-PMP lifetime-zero deletion stages owned mappings before applying firewall deletes, preserves non-owned entries, enforces protocol scope for wildcard requests, and attempts the full staged set after individual delete failures.
- NAT-PMP optional description buffers are initialized before indexed lookup; source-address `inet_ntop()` failure drops the packet immediately.
- PCP optional descriptions are initialized before indexed peer/redirect lookup and pinhole-info lookup. These slices have dedicated C regressions/source contracts; do not repeat them absent new evidence.

## First actions for the next session

1. Inspect exact-SHA config and nft callback runs for the checker-only repair; require PCP checker and complete native nftables build to pass. Inspect the remaining 943fb workflow statuses to completion.
2. Then resume the NAT-PMP RFC 6886 §3.3 lost-acknowledgement retry audit. The positive-lifetime path needs review for returning an already-assigned external port when a retry carries its original suggestion. Re-read current indexed backend getters, remote-host constraints and permission checks before editing.
3. Firmware L3 requires same-SHA Build, TRX verification and uploaded artifact. Router L4 remains unverified until hardware testing.

## Validation boundary

- No local MIPS build, TRX artifact, router installation or hardware validation is claimed for the current PCP changes.
- Backup branch remains untouched.
