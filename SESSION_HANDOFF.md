# SESSION HANDOFF — 2026-12-25 (VPN containment and firewall boot contracts)

## Cross-session execution mandate

Continue the same development workstream on `main` only. The startup protocol, branch inventory, and protected-backup check were completed earlier in this conversation; do not repeat them without new drift evidence. For each logical slice, modify source and regression coverage, run available tests, create all changed blobs plus one complete Git tree and one atomic main commit, then advance `main` with `force=false` and `expected_sha`. Never force-push, publish partial commits, use a work branch, or create a PR. Inspect push Actions for the exact resulting SHA. PENDING checks do not block independent work; triage every relevant failure. Keep the log newest-first and update this handoff only when the next action or validation boundary changes.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Active branch: `main`; current repair base SHA: `c519a02aebd5211e23a55e955c1b813e067f3746`.
- Protected backup `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; never modify it.
- Required startup recovery and project-document/branch inventory were completed once. Do not repeat broad audit absent drift.
- All engineering changes remain on main with complete-tree, expected-SHA, non-force commits.

## Active task

- Runtime VPN listener authorization/revocation is the source slice. Production SHA `5743b564a259640cb1bd8a48b4c8c56647ec8dac` adds locked AP-mode teardown and disabled VPN start cleanup. VPN lifecycle run `51819445335` passed on that exact production SHA.
- Firewall Startup run `51819867222` on checker descendant `c519a02aebd5211e23a55e955c1b813e067f3746` passed the new remote VPN listener authorization checks but failed later in its embedded boot-source contract at `stdin:124`. It expected `} else if (!is_ap_mode)`, but `services.c` intentionally uses an unconditional else to stop stale VPN listeners for every denied boot state, while `!is_ap_mode` gates only the log message.
- This commit corrects that expectation and requires the unconditional stop plus first-error status aggregation. It does not change service production code.
- No local checkout/toolchain is available; no local test claims.

## Completed source slice

- `d28183aa3add19ea0370a20f01976090298bfcd7` added strict PPPoE manual-mode policy `rc_wan_nvram_pppoe_manual_mode_status()` and GNU89 regression cases for modes 0/1/2, invalid negative/out-of-range values, read errors, and NULL output.
- `5247f7a9aebcea33734e8e62bb610efc7170ccb9` expanded the WAN DNS source checker so it checks the complete PPPoE read-failure branch instead of a fixed 600-character window. Exact-head WAN route run `51815346088` on `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` passed.
- `6e802d44dce59ff80b76dce0a6b2d7d3b612aa6b` moved one validation call into the USB modem RAS branch and removed a duplicate from regular PPP. Both PPPoE paths now validate before AP-client wait/underlay setup; PPTP/L2TP compatibility is retained.
- This handoff's commit fixes only two misspelled references in `scripts/check_modem_wan_start_status.py`: `ppppoe_manual_mode_call` -> `pppoe_manual_mode_call`. The failure was caught by Firewall Startup run `51815346282`, job `160189620716`, step 26. The C UPnP/firewall restart regression and modem policy binary passed before the Python checker raised NameError.

## Verification boundary

- SHA `c519a02aebd5211e23a55e955c1b813e067f3746`: Firewall Startup `51819867222` FAIL only at the stale boot VPN denial branch assertion; preceding firewall policy regressions and remote VPN authorization checker were reached.
- Current commit updates the embedded workflow contract and awaits exact-head Firewall Startup / AI handoff rerun. VPN production source remains `5743b564a259640cb1bd8a48b4c8c56647ec8dac`; its exact VPN lifecycle run passed.
- On `c519a02aebd5211e23a55e955c1b813e067f3746`, MiniUPnP UDP, network/lease, M-SEARCH, options, NFQUEUE, 802.1x and AI handoff passed; MiniUPnP select and HTTPD were in progress at last poll.
- No local checkout/compiler: local tests NOT RUN. XY-C1 firmware L3 and physical-router L4 remain NOT VERIFIED.

## Exact first action for the next GPT

1. Inspect exact-head Firewall Startup Actions for THIS workflow-contract repair; diagnose the first new failure from its log. Check AI handoff and other targeted jobs on the same SHA.
2. Poll remaining unrelated jobs from checker ancestor `c519a02aebd5211e23a55e955c1b813e067f3746` as historical evidence only; they do not supersede checks attached to this commit.
3. Resume a separate P1 RC/PID1 or wireless/router-state defect after the VPN/firewall gate is green. Keep L3/L4 evidence-bounded and never touch the protected backup.

## Stop conditions

Before handing off, ensure the live handoff contains exact active SHA, validation result, blockers, and the next concrete code action. Record any code/documentation commit in `dev_log.md`; never add a documentation-only commit solely to record CI completion. Do not claim production build or hardware success beyond exact evidence.


## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. Verify the meaningful source baseline, active task/progress, relevant exact-head Actions state, validation boundary, unresolved blockers, and exact first action. If any next-session-critical fact is stale or missing, update this handoff in place. If all facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Before context exhaustion, finish the current safe slice, atomically commit it, inspect exact-SHA Actions, and preserve the next concrete action.
