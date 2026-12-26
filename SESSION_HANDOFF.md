# Session handoff

## Active task

Current branch: `main`  
Current HEAD: `45544a0471877082d2048a13b6227945fedfad24`  
Current tree: `fb1128b3f71999db48cace4376c338902eea319c`  
Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807` (do not move or rewrite).

This session identified and addressed an IPv4 full-tunnel defect in the custom WireGuard launcher. The UI configures peer `AllowedIPs=0.0.0.0/0`, but the custom launcher previously did not install policy routing. The implementation now assigns a free fwmark/table in the reserved range 51820–59999, adds a default route to that table, adds a `not fwmark` rule plus a main-table `suppress_prefixlength 0` rule, and performs fail-closed teardown. A cleanup guard refuses to delete unrelated policy rules if another rule has reused one of the reserved priorities.

Current source checks:
- managed rule ownership guard: present
- conntrack save/restore rules: not present
- `src_valid_mark` handling: not present
- lifecycle test blob: `7ed7c9b92a1382c2386f5db49c4457c0046d4d19`

Latest commits on main:
- `45544a0471877082d2048a13b6227945fedfad24` — test(wireguard): remove duplicated teardown fragment
- `a836deee4483ee747e24b41db9af9b41ce228ac7` — test(wireguard): restore route cleanup assertions
- `260be5f60001fea671254e5aa94c2dafe3899ac9` — test(wireguard): record foreign rule fixture output
- `49fa30ecd068708ed1282d938e6aaf48c1e97418` — fix(wireguard): preserve foreign policy rules on teardown
- `fbee1eed8de9ba35df4b6e46710b5972cfb062cc` — test(wireguard): correct route stub case patterns
- `a462c6bf96ffe6bdac3f1aa29231ed195712d37c` — test(wireguard): match interface probes by argv
- `f375136889c70e4ec9a2767257e0596ab87c7a9c` — test(wireguard): clear stale probe injection state
- `a1cc4e78eccf27563b08ebc02944ab438ea6658e` — test(wireguard): diagnose interface probe fixture

## Verification boundary

Exact-head Actions snapshot for `45544a0471877082d2048a13b6227945fedfad24`:
- Run 51948601167 — WireGuard lifecycle and key staging regression: completed/success; jobs: wireguard-lifecycle=completed/success
- Run 51948601108 — Process lifecycle inventory - 45544a0471877082d2048a13b6227945fedfad24: completed/success; jobs: inventory=completed/success
- Run 51948601164 — Process inventory and lifecycle fail-closed regression: completed/success; jobs: process-lifecycle-regression=completed/success

Do not infer a PASS from a missing run. The WireGuard lifecycle shell regression, process-lifecycle check, private-key staging check, and the XY-C1 firmware/TRX build must be checked against the exact current SHA before claiming completion. The prior known XY-C1 build for commit `77d89723da1093be28bacec0ed30633e88a20be8` passed TRX verification and uploaded artifact `17909333835`; that result does not validate later WireGuard commits.

No physical router, MIPS target, or 4.4 kernel runtime validation was performed in this session.

## Exact first action for the next GPT

Fetch the Actions runs and job logs for exact HEAD `45544a0471877082d2048a13b6227945fedfad24`. Prioritize the WireGuard lifecycle workflow; if it fails, inspect the failing step log and fix the regression before any further feature work. Once it passes, review the current full-tunnel path for correct CONNMARK save/restore and `src_valid_mark=1` behavior (the source currently reports those items as above), ensure the XY-C1 workflow path filters cover `trunk/user/wireguard/**`, then run the exact-SHA XY-C1 firmware build, verify the TRX, and confirm the artifact upload. Do not claim full-tunnel completion until both lifecycle tests and the firmware build pass.

## Mandatory handoff checkpoint

For every logical fix: create all changed blobs, create one complete Git tree, create one commit with the current main SHA as parent, then update `main` with `force=false` and `expected_sha`. Never force-push or update the frozen backup. Check Actions by the resulting SHA; on failure, inspect logs and fix; on pending, continue an independent task. Update this file and prepend `dev_log.md` before handing off again.
