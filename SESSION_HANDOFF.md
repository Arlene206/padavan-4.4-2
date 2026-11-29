# Cross-session execution mandate

Continue the same engineering stream on `main`; the next GPT must resume the active task instead of repeating recovery or planning. One logical source/test/workflow slice should be one atomic main commit. Use Git Data APIs to create all blobs, one tree and one commit, then update `main` with a non-forced compare-and-swap against the exact parent SHA. Before context exhaustion, finish the current safe slice, record true test and exact-SHA Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent SHA for this checker repair: `79a7d9095674626ff64cde348f94b90085566a7a`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify, switch to or delete it. Only `main` and this preserved backup branch exist.
- No local repository checkout is mounted. Do not claim a full-tree build, local firmware build or hardware L4.
- Legacy PR #1 remains closed/unmerged; do not import its stale delta. Preserve GPT Session Rotator.

## Active task

The preceding `79a7d9095674626ff64cde348f94b90085566a7a` commit fixed fixed-size `fd_set` descriptor safety in shared UDHCP signal-pipe code, DHCPv4/v6 clients, DHCP server and production DHCPv6. The focused signal-pipe overflow regression #46295599088 passed.

Two exact-SHA workflows on 79a exposed source-checker extraction defects, not C compilation or policy-test failures:
- DHCPv6 IA #46295599111 compiled and ran all GNU89/Werror ASan/UBSan policy binaries successfully, then its checker raised `ValueError`: `function_body()` used `rindex` with the short `udhcp_select_fd_fits_set(` token and selected a later call inside the pair helper instead of the standalone helper definition.
- udhcpc script #46295599075 also compiled and ran its policy binary successfully, then its checker selected the earlier `client6_mainloop()` forward declaration, which has no opening brace.

This atomic correction updates only those checker anchors: the DHCPv6 checker targets the full `static inline int` helper definition; the udhcpc checker includes the newline/open brace so it selects the actual main-loop definition. No production source or test semantics change.

## Verification boundary

On exact SHA `79a7d909`:
- PASS: DHCP server ARP allocation #46295599149; DHCP server DECLINE/RELEASE #46295599076; DHCP self-pipe overflow #46295599088; server select interruption #46295599067; DHCPv6 client wait timestamp #46295599077; DHCPv6 Reply script retry #46295599071; MiniUPnP #46295599085; WAN DHCP callback #46295599081; process fail-closed #46295599078; process inventory #46295599073; USB storage #46295599089; AI handoff docs #46295599070.
- FAIL (checker-only after C fixture binaries passed): DHCPv6 IA #46295599111 and udhcpc script #46295599075, for the extraction causes above.
- IN_PROGRESS at last poll: XY-C1 #46295599086 (Build XY-C1 step) and NVRAM audit #46295599103. TRX verification and artifact upload had not yet been reached; no L3 claim.
- DHCP relay XID fixture on exact SHA `e6037489`, run #46295490044, PASS. No hardware L4 claim.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions for this checker repair; require DHCPv6 IA and udhcpc script workflows to PASS, repairing any genuine remaining failure.
2. Check XY-C1 run #46295599086 for Build completion, TRX verification and artifact upload; inspect NVRAM #46295599103 terminal state.
3. Continue one independent stability/security defect outside the active UDHCP descriptor slice. Do not repeat audits already marked PASS.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect live repository state and compare source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action with this file. The checkpoint is mandatory; a document edit is conditional. If the checkpoint facts and first action remain accurate, do not create a no-op commit.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over, a recorded SHA is older than live main, CI completed, or a conversation is ending. Correct a real validator/governance blocker or materially stale handoff only when it would misdirect the next GPT; do not rewrite accurate documentation.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`. Re-fetch HEAD/tree before every write; create all blobs and one complete tree, then one commit with the exact parent and non-forced `update_ref` using `expected_sha`. Reconcile a rejected lease before retry.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend, or partial multi-file commits.
- Never idle on PENDING Actions; continue independent work. Separate host L1/L2, firmware L3 and hardware L4 evidence.
- Preserve the frozen backup and GPT Session Rotator. Do not ask the user what to do next.
