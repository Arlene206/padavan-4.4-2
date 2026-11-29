# Session handoff — 2026-11-30

# Cross-session execution mandate

Continue the same engineering stream on `main`; the next GPT must resume the active task instead of repeating recovery or planning. One logical source/test/workflow slice should be one atomic main commit. Use Git data APIs to create all blobs, one tree and one commit, then update `main` with a non-forced compare-and-swap against the exact parent SHA. Before context exhaustion, finish the current safe slice, record the true test and exact-SHA Actions state, and state one concrete first action.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch is `main`.
- Parent main SHA for this handoff correction: `cbcd9603b9454636d3267fc7886da374da4b98eb`.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains immutable at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify, switch to, or delete it. The only branches are `main` and this preserved backup.
- No local repository checkout is mounted. Do not claim local whole-tree tests, a local firmware build, or hardware L4.
- Legacy PR #1 is closed and unmerged; its stale delta must not be imported without file-by-file comparison to current main.
- Preserve the GPT Session Rotator workflow.

## Active task

The latest production-source commit is `53e853521113cf455b379fdd7e993a278315422f`. DHCPv6 `sock6_init()` now requires packet-info ancillary support before startup: it tries `IPV6_RECVPKTINFO`, then legacy `IPV6_2292PKTINFO` only where the compiled parser supports it, and fails startup if neither option can be enabled.

The DHCPv6 IA publication / required packet-info workflow #46294389901 PASS on `53e85352`. WAN DHCP callback #46294389879, MiniUPnP #46294389918, Process inventory and lifecycle #46294389895, Process lifecycle inventory #46294389969, USB storage #46294389972 and NVRAM transaction audit #46294389876 also PASS on that production SHA.

Two documentation-only corrections followed the production SHA:
- `cbcd9603b9454636d3267fc7886da374da4b98eb` removed a stale phrase from a completed RAETH ledger row to bring `REFACTOR_ROADMAP.md` below its 128 KiB hard limit (131030 bytes after correction). Its AI documentation check #46294638527 then found this handoff had omitted the mandatory end-of-session accuracy checkpoint contract. MiniUPnP #46294638497 PASS.
- This handoff update restores the required checkpoint sections and states without changing source behavior or test expectations. The exact-SHA AI handoff workflow must be checked on the resulting commit.

## Verification boundary

- Production source SHA `53e853521113cf455b379fdd7e993a278315422f`: focused DHCPv6, WAN DHCP, MiniUPnP, process lifecycle, process inventory, storage hotplug and NVRAM workflows PASS.
- XY-C1 firmware run #46294389881 on production SHA `53e85352` was still in the Build XY-C1 step at the last poll; TRX verification and artifact upload were pending. Do not claim firmware L3 until all three production-build stages pass on that source SHA.
- No local checkout/compiler run by this session; no physical router/hardware L4. Exact CI status must be fetched live rather than copied forward from an older checkpoint.
- The documentation validator requires a mandatory end-of-session checkpoint, but does not require an unnecessary file rewrite when facts remain accurate.

## Exact first action for the next GPT

1. Fetch current `main` and exact-SHA Actions. Require AI handoff documentation to PASS on this handoff-correction commit; fix any real failure before claiming success.
2. Check the terminal result of XY-C1 run #46294389881 on production SHA `53e853521113cf455b379fdd7e993a278315422f`; report Build, TRX and artifact separately.
3. Continue a concrete stability/security fix outside the completed DHCPv6 packet-info work. Do not repeat audits already marked PASS; use pending CI time on independent work.

## Mandatory handoff checkpoint

Mandatory handoff checkpoint: Every session MUST inspect live repository state and compare relevant source baseline, active task, exact-head Actions, validation boundary, blockers and the exact first action with this file. The checkpoint is mandatory; a document edit is conditional. If material facts change, update the handoff once in the same atomic slice; if the first action and all checkpoint facts remain accurate, do not create a no-op commit.

## Documentation anti-churn guard

Recovery is read-only by default. Never commit merely because a GPT has taken over, a recorded SHA is older than live main, CI completed, or a conversation is ending. This is not a ban on useful documentation-only work: correct an actual validator/governance blocker or a materially stale handoff when it would misdirect the next GPT. If the current handoff remains accurate, leave it untouched.

## Operating constraints

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`.
- Only write to `main`. Re-fetch its HEAD/tree before every write; build complete blobs and one full tree, then one commit with the exact parent and non-forced `update_ref` using `expected_sha`. Reconcile a rejected lease before retry.
- No feature branches, checkpoint branches, PRs, force push, reset/rebase/amend, or partial multi-file commits.
- Never idle on PENDING Actions; continue independent work. Separate host L1/L2, firmware L3 and hardware L4 evidence.
- Preserve the frozen backup. Do not ask the user what to do next.
