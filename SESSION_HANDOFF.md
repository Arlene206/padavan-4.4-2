# Cross-session execution mandate

This repository is maintained continuously across ChatGPT conversations. Treat each session as the next bounded work period of the same developer. Spend effort on source fixes, focused regression tests, validation, and small atomic commits rather than repeating completed audits or writing progress-only summaries.

- Recover the live repository state once at session start; do not replay completed audits.
- For each logical slice: inspect the relevant code, make the smallest safe source change, add a regression guard, run the applicable tests, create all blobs and one complete Git tree, create one commit, then move `main` with a non-forced expected-SHA compare-and-swap.
- Never force-push, never publish partial multi-file commits, and never claim tests or Actions passed unless the exact commit SHA proves it.
- A pending independent workflow is not a reason to stop; continue other safe work.
- Before context exhaustion, leave one accurate handoff checkpoint and one atomic main commit for the completed slice.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and record the exact source SHA, current Actions evidence, remaining verification boundary, and the first concrete task for the next session. The checkpoint is mandatory; a document edit is conditional. Keep this file as one compact live checkpoint, not a rolling archive of superseded checkpoints.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Source base for this checkpoint: `fa1d8cdbca7f1bebd5178c32a0795f9f8ef80000`. The commit that updates this checkpoint becomes the next live `main`; read the live ref rather than assuming its SHA from this note.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14`, last confirmed at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Do not move or rewrite it.
- Recent MiniUPnP/NFT work already present on main includes nft rule-builder OOM propagation, fail-closed nft cache refresh and errno propagation, libmnl request errno isolation, lease replay snapshot preservation, and NAT-PMP wildcard protocol/ownership/partial-delete handling. Those slices have dedicated regressions and handoff history in Git; do not repeat their audits without new evidence.
- The latest PCP optional-description change initializes the optional description output before every indexed peer/redirect lookup and before pinhole info lookup. The nft getter may leave an output buffer untouched when userdata is absent.

## Active task

The current PCP source change initializes optional descriptions in `DeletePCPPeer()` and `DeletePCPMap()`. The associated checker initially failed because its string-literal assertion over-escaped the C `'\\0'` initializer. Replace that fragile assertion with a regex over the function body. Also harden all three `inet_n46top()` call sites in PCP address validation/create/delete paths: on conversion failure preserve errno (EIO fallback), set `PCP_ERR_NETWORK_FAILURE`, and return before using the output buffer.

This checkpoint's source update performs those changes in `pcpserver.c` and `scripts/check_miniupnpd_pcp_peer_conntrack.py`. Continue with the exact-SHA CI results, then review remaining PCP address/result-code and peer-delete semantics only where a concrete path remains unguarded.

## Verification boundary

Exact Actions for parent SHA `fa1d8cdbca7f1bebd5178c32a0795f9f8ef80000`:

- MiniUPnP configuration publication #51397078154: FAIL only at `Verify PCP PEER conntrack lookup fail-closed semantics`; earlier C policy/regression steps completed before the source-check assertion.
- nftables callback ownership #51397078224: FAIL at the same PCP source checker.
- AI handoff documentation #51397078164: FAIL at the live handoff/roadmap/archive integrity step because the old `SESSION_HANDOFF.md` exceeded the 65,536-byte contract. This compact checkpoint replaces the accumulated superseded history; immutable Git commits remain available as history.
- HTTPD security #51397078332, UDP receive framing #51397078083, network/lease text safety #51397078460, process inventory #51397078448, and NVRAM audit #51397078278: PASS.
- XY-C1 firmware validation #51397078458: IN_PROGRESS at last poll.
- No full router runtime or firmware-validation PASS is claimed for the parent SHA. Exact workflows for the new checkpoint commit have not yet been observed.

## Exact first action for the next GPT

Read the live `main` ref and this checkpoint once. Fetch Actions for that exact SHA. Require the config regression to pass the PCP optional-description regex and all three `inet_n46top()` failure contracts; require the nft callback workflow to finish its full native nftables build and callback regressions; require the AI handoff documentation contract to pass with this file below 65,536 bytes. Inspect job logs for any real failure and fix it before starting another independent PCP/NAT-PMP slice. Keep the frozen backup unchanged.
