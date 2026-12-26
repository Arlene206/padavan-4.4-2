# Cross-session execution mandate

This repository is being developed continuously across GPT conversations. Recover the project once, read this handoff and its cited records, then execute the first source-backed task. An audit is a means, not the default endpoint. Use one logical slice, one atomic main commit. Before context exhaustion, finish the safe slice, commit and verify the exact commit SHA, then leave the next concrete task here. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development ref: `main` only. Parent SHA before this DHCPv6 DUID fix: `60a8d450c2156af429eb3babb17f4bc0e31f6bdf`; read live main for the resulting commit SHA.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Recent source commits:
  - `70c38bcf85aabf557b98180bb1c21129013b27f3`: preserve primary DHCPv6 callback errors when session unlock cleanup also fails.
  - `a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724`: discard individual malformed IAADDR/IAPREFIX lifetime options (preferred > valid) as required by RFC 3315 §22.6 and RFC 3633 §10.
  - `cae05499f0200491ba8aa4fb46f20ce1c1b92257`: diagnose stale-generation and non-DHCPv6 callback early-exit unlock failures.
  - `9e76f093030b125c180b49eadfa58ca3d981baff`: correct two early-callback checker log literals to `DHCPv6`.
  - `60a8d450c2156af429eb3babb17f4bc0e31f6bdf`: restore the mandatory handoff checkpoint after exact-head AI documentation CI exposed its omission.
- Callback session retained-lock review found existing fault-injection coverage for descriptor reuse, poison rejection, failed-unlink lock retention, waiting-process exclusion and later generation recovery. No additional retained-lock defect was established.

## Active task

1. Verify Actions for the new live main SHA, especially WAN DHCP callback and AI handoff integrity. The parent `60a8d450...` push run `52018281365` for AI handoff documentation was QUEUED at last poll; the parent DHCP callback/IA source runs `52017883723` / `52017883647` were also still QUEUED. Do not copy those states forward to the new source SHA.
2. The current commit fixes stale DHCPv6 DUID reuse when `wan_hwaddr` is missing/invalid. Confirm the source checker and GNU89 config-file test pass on this exact SHA; inspect and repair real failures.
3. Continue caller-backed IPv6 startup/callback error-propagation work only where a concrete source defect remains. The retained-lock recovery audit has already been performed and has not yielded another defect.

## Verification boundary

- BusyBox `dhcp6c_main()` unconditionally calls `get_duid(DUID_FILE,...)`; `get_duid()` reuses an existing DUID file before it detects the current hardware identity. The RC startup path now clears that file before the optional WAN-MAC override branch.
- Added a C regression for removing an existing prior DUID and for idempotent cleanup when no DUID file exists; added a Python source contract that requires unlink-before-override.
- No local test or source checker was executed here. Exact-head GitHub Actions are the validation gate.
- No MIPS/uClibc firmware build, TRX/artifact verification or physical-router test is claimed.
- On parent `9e76f093...`, HTTPD Authentication/Security passed; WAN callback and DHCPv6 IA workflows were queued. The AI handoff workflow failed because the prior handoff omitted its required checkpoint; the correction is commit `60a8d450...`, whose AI workflow was queued at last poll.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live `main` ref, relevant exact-head Actions, current handoff, current active task and verification boundary. Record material state changes and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is necessary, update it in the same atomic commit as the relevant work where practicable.

## Exact first action for the next GPT

Read the live `main` SHA, query its exact-head push Actions for WAN DHCP callback and AI handoff documentation, and inspect any failed job logs. Then continue with the first confirmed IPv6 startup/callback defect from source. Re-fetch `main` before each write; create all changed blobs, one complete tree and one commit, then update `main` with `force=false` and the exact `expected_sha`.

## Standing rules

- Modify source, test, commit atomically, then inspect Actions for that exact SHA. PENDING does not block independent work; FAIL requires log-based diagnosis and correction.
- Never force-push. Never create development branches or PRs. Never touch the frozen backup.
- Do not claim tests, commits, builds, firmware artifacts or hardware checks that were not actually performed.
