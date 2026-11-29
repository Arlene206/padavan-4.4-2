# Cross-session execution mandate

Continue the same engineering stream on `main`; the next GPT must resume the active task instead of repeating recovery or planning. One logical source/test/workflow slice should be one atomic main commit. Use Git data APIs to create all blobs, one tree and one commit, then update `main` with a non-forced compare-and-swap against the exact parent SHA. Before context exhaustion, finish the current safe slice, record true test and exact-SHA Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch is `main`.
- Parent main SHA before the DHCP relay transaction-key fix: `81744678a36c3a43fe35fb4a1c9da22ffe61688e`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, switch to, or delete it.
- Only `main` and the preserved backup branch exist. Preserve the GPT Session Rotator workflow.
- No local repository checkout is mounted. Do not claim a full-tree, firmware, or hardware build without exact evidence.
- Legacy PR #1 is closed and unmerged; do not blindly import its stale delta.

## Active task

DHCP relay XID response matching previously allowed two distinct client-side sockets to create entries with an identical server-visible key: transaction ID, `giaddr`, hardware type/length and all 16 `chaddr` bytes. `xid_find()` cannot see the local client-interface index in a server reply, so the first matching list entry could route the reply to the wrong client interface.

This atomic slice rejects a new transaction when its server-visible reply key is already pending on a different client interface. Same-interface retransmissions continue to refresh the existing mapping; the 1024-entry cap and response routing fields are unchanged. Both `xid_add()` and `xid_find()` now share one full-key comparison policy, with GNU89 regression coverage for each key field and cross-interface ambiguity.

## Verification boundary

- Prior production SHA `53e853521113cf455b379fdd7e993a278315422f`: exact focused DHCPv6 IA, WAN DHCP callback, MiniUPnP, process/lifecycle inventory, USB storage and NVRAM regression workflows PASS.
- Exact documentation correction SHA `81744678a36c3a43fe35fb4a1c9da22ffe61688e`: AI handoff documentation contract #46294825902 and MiniUPnP regression #46294826009 PASS.
- XY-C1 firmware run #46294389881 on production SHA `53e85352` was last observed compiling XY-C1; TRX verification and artifact upload were not yet complete. Check live state; do not claim L3 until all three steps pass on the source SHA. No hardware L4 is claimed.
- No local full checkout is available. The relay policy regression must be checked in Actions on this slice's exact SHA.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions for this transaction-key slice. Require the DHCP relay XID policy and AI handoff documentation workflows to PASS; diagnose/fix any failure.
2. Check whether the XY-C1 Build/TRX/artifact run for the source SHA completed; report each stage separately.
3. Continue with an independent concrete stability/security defect outside completed DHCPv6 packet-info and DHCP relay XID ambiguity coverage. Do not repeat already-passed audits.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect live repository state and compare relevant source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action with this file. The checkpoint is mandatory; a document edit is conditional. If material facts change, update the handoff once in the same atomic slice; if all facts and the first action remain accurate, do not create a no-op commit.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over, a recorded SHA is older than live main, CI completed, or a conversation is ending. This is not a ban on useful documentation-only work: fix a real validator/governance blocker or materially stale handoff when it would misdirect the next GPT. If the current handoff remains accurate, leave it untouched.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`. Re-fetch its HEAD/tree before every write; create complete blobs and one full tree, then one commit with the exact parent and non-forced `update_ref` using `expected_sha`. Reconcile a rejected lease before retry.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend, or partial multi-file commits.
- Never idle on PENDING Actions; continue independent work. Separate host L1/L2, firmware L3 and hardware L4 evidence.
