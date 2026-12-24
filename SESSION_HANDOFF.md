# Padavan 4.4 — Session Handoff

## Latest verified checkpoint — 2026-12-24

- Active repository: `Arlene206/padavan-4.4-2`; this source slice is based on main parent `c4832b872179d673dab12164aeb8a56775977897`.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable.
- The ifname warning-placement repair is on main at `c4832b872179d673dab12164aeb8a56775977897`: the MiniUPnP config workflow (`51523150353`) passed every step, including NAT/filter rollback and PCP regressions; the full iptables/nftables daemon build job also passed.
- On that same SHA, M-SEARCH, select descriptor, NFQUEUE, options, network/lease, UDP framing, AI handoff, process lifecycle and 802.1x workflows passed. At the latest inspection, NVRAM audit `51523150471` and XY-C1 validation `51523150523` were still running; XY-C1 had reached the Build XY-C1 step but TRX verification and artifact upload were pending. Do not claim firmware L3 until all three exact-SHA steps pass.
- No physical-router L4 result is claimed.

# Cross-session execution mandate

Continue the same repository development work across GPT conversations. Recover once, then implement a complete safe slice with one atomic main commit. Before context exhaustion, leave a truthful handoff checkpoint and the exact first action. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state before ending. The checkpoint is mandatory; a document edit is conditional. Preserve an accurate handoff without no-op commits.

## Current repository state

- Development branch: `main` only; do not create feature branches or PR detours.
- MAP cleanup owns DNAT/filter only. PCP PEER teardown owns exact seven-field SNAT tuples and metadata.
- Preserve the 20–119 root `dev_log.md` entry window and do not make SHA-only documentation commits.
- PR #1 remains closed and is not a development path. The CA trust-store bootstrap and HMAC helper/test paths are present on main; verify exact live source before revisiting those areas.

## Active task

The current main source slice replaces eight generic nftables rule string writes in `netfilter_nft/nftnlrdr_misc.c` with the typed `nftnl_rule_set_str()` API via `nftnlrdr_compat.h`. This is a compatibility-only cleanup: the eight call sites set only rule table/chain string attributes. Its source contract explicitly parses those call arguments and rejects reintroduction of the deprecated generic setter. The checker was corrected in the immediate follow-up commit to avoid an over-escaped regular-expression pattern.

## Verification boundary

- Parent SHA `c4832b872179d673dab12164aeb8a56775977897` has exact-SHA config and full iptables/nftables daemon build PASS, including the corrected iptables `update_portmapping()` ifname use.
- The typed-setter change is not yet validated on its own commit. The next session must fetch the live main SHA, then inspect that exact SHA's MiniUPnP config workflow and the backend build logs. Confirm the new source contract passes and the nftables build no longer reports `nftnl_rule_set` deprecation warnings.
- The typed `nftnl_rule_set_str()` function is present in libnftnl 1.0.6-era source as well as current headers. The repo's optional nftables makefile uses `pkg-config` to discover the library; the Padavan package path still builds the legacy iptables backend by default.
- At this checkpoint, the parent SHA's NVRAM and XY-C1 workflows were pending. Recheck those exact-SHA results only if useful; do not transfer them to a later commit.
- No physical-router L4 validation is claimed.

## Exact first action for the next GPT

Fetch live `main` and confirm its exact SHA is the direct child of `c4832b872179d673dab12164aeb8a56775977897` titled `fix(miniupnpd): use typed libnftnl rule string setters`. Inspect the new SHA's MiniUPnP config job, typed-setter contract, full iptables/nftables daemon builds, and backend warnings. Then continue an independent source fix rather than waiting on unrelated pending workflows.

## Commit discipline

- Startup recovery was completed for this session. Read `AI_DEVELOPMENT_PROTOCOL.md` only if a rule needs clarification.
- Build all blobs, create one complete tree from freshly fetched main, create one commit with main as sole parent, then update ref with `force:false` and `expected_sha=<observed parent>`.
- On a lease conflict, inspect the new main and reconcile; never force-push. Backup remains read-only.
- Keep `dev_log.md` newest-first, with 20–119 root headings. Avoid no-op commits.
- Before context exhaustion, perform the mandatory handoff accuracy check; change handoff only when the active checkpoint/next task materially changes.
