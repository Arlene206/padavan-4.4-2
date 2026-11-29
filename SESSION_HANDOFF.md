# Cross-session execution mandate

Continue the same authorized Padavan maintenance work across cross-conversation sessions. Before context exhaustion, finish the current safe slice, inspect its exact-SHA Actions and leave the next task below. Each logical source/test/workflow slice lands as one atomic main commit: create every changed blob, one complete tree, one commit, then a non-forced compare-and-swap ref update. Finish the safe current slice and inspect its exact-SHA Actions before handing off. Pending CI never blocks independent work.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`.
- Parent SHA for the wireless teardown checker repair: `b91615a87e04f2cf56a8127fe0e67f318fdb53df`.
- Latest production code baseline: `ac9e077136dd43476554e99bda6514a0e613b855`, which adds RT3352 iNIC radio-off startup isolation before bringing `rai0` up; current main also includes checker-only corrections through `b91615a87e04f2cf56a8127fe0e67f318fdb53df`.
- Frozen archive `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; preserve unchanged.
- No local full checkout is mounted. Do not claim full firmware builds or RT3352 hardware L4 unless exact evidence exists.
- Legacy PR #1 remains closed/unmerged; do not import its stale delta blindly.

## Active engineering context

RT3352 iNIC radio-off startup now isolates the switch port and requests `RadioOn=0` before `rai0` interface-up. Its shared policy still attempts power-off when isolation fails and preserves isolation failure as primary. Runtime radio transitions reuse the same helper. Host policy fixtures cover those outcomes.

Two checker repairs have already landed after the source change:
- `1168028e31824b50c5ba11ea3ede3e3cc30920a4` fixed a whitespace-sensitive token in `scripts/check_inicd_signals.py`.
- `b91615a87e04f2cf56a8127fe0e67f318fdb53df` fixed an obsolete direct-`RadioOn=0` expectation in the wireless workflow ordering tuple.

The remaining exact-head wireless-radio run #46297083195 on `b91615a8` failed only in its source contract: it expected `start_inic_mii()` to contain an explicit C `} else {`, although the successful enabled branch returns and the force-disable path correctly follows by fall-through. This repair anchors the same fail-safe cleanup contract to its semantic source comment and preserves ordering checks.

## Verification boundary

- On `1168028e`: iNIC signal lifecycle #46296917128 PASS and AI handoff docs #46296917086 PASS. Wireless-radio #46296917083 exposed an obsolete direct-command expectation.
- On `b91615a8`: MiniUPnP select-descriptor #46297083259 PASS; AI handoff docs #46297083181 PASS; iNIC signal lifecycle is included in the prior exact SHA and checker repair. Wireless-radio #46297083195 FAIL at the stale explicit-else lookup, after all preceding host fixtures passed.
- XY-C1 run #46297083188 was still in checkout/build at last poll; Build XY-C1, TRX verification and artifact upload had not completed. No L3 claim. Older SHA `79a7d909` had a successful XY-C1 Build/TRX/artifact, but it predates newer source changes and does not validate current main.
- No RT3352 physical hardware L4 validation is established.

## Exact first action for the next GPT

1. Fetch live `main` and exact-SHA Actions after this wireless checker repair. Require wireless-radio state and AI handoff docs to PASS; inspect logs if they fail.
2. Continue polling XY-C1 #46297083188 only as evidence for its own source SHA `b91615a8`; verify Build, TRX and artifact upload separately.
3. Continue with an independent stability/security defect outside the completed UDHCP descriptor, DHCP transport and iNIC startup slices. Avoid repeating completed audits.
4. If wireless tests reveal a real regression, fix the source and add a fault-injection regression; do not weaken the contract merely to make CI green.

## Operating rules

- Follow `AI_BOOTSTRAP_PROMPT.md` and `AI_DEVELOPMENT_PROTOCOL.md`; only `main` is writable.
- Re-fetch main SHA/tree before each write; create all blobs and one complete tree, one commit with exact parent, then update `main` non-forced with exact `expected_sha`. Reconcile concurrent changes after a rejected lease.
- No feature/checkpoint branches, PRs, force push, reset/rebase/amend or per-file commits. Preserve the archive branch untouched.
- Keep source/host L1-L2, firmware L3 and hardware L4 evidence distinct. Never claim unrun tests.
- Preserve GPT Session Rotator. Do not ask the user what to do next.

## Mandatory handoff checkpoint

Every session MUST inspect live repository state and compare source baseline, active task, exact-head Actions, validation boundary, blockers and exact first action with this file. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, do not create a no-op commit.
