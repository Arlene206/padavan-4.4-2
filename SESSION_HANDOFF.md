# Cross-session execution mandate

This repository is being developed continuously across GPT conversations. Recover the project once, read this handoff and its cited records, then execute the first source-backed task. An audit is a means, not the default endpoint. Use one logical slice, one atomic main commit. Before context exhaustion, finish the safe slice, commit and verify the exact commit SHA, then leave the next concrete task here. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development ref: `main` only. The main head immediately before this handoff-integrity correction was `9e76f093030b125c180b49eadfa58ca3d981baff`; this correction is committed as one direct child. Read the live main ref for its resulting SHA.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Recent source commits:
  - `70c38bcf85aabf557b98180bb1c21129013b27f3`: preserve primary DHCPv6 callback errors when session unlock cleanup also fails.
  - `a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724`: discard individual malformed IAADDR/IAPREFIX lifetime options (preferred > valid) as required by RFC 3315 §22.6 and RFC 3633 §10; add policy regression and checker coverage.
  - `cae05499f0200491ba8aa4fb46f20ce1c1b92257`: diagnose stale-generation and non-DHCPv6 callback early-exit unlock failures.
  - `9e76f093030b125c180b49eadfa58ca3d981baff`: correct two source-checker expected log literals from `DHCP6c` to `DHCPv6`.
- Callback session retained-lock review found existing fault-injection coverage for descriptor reuse, poison rejection, failed-unlink lock retention, waiting-process exclusion and later generation recovery. No additional retained-lock defect was established; do not repeat this review without new evidence.

## Active task

1. Verify Actions on the live main SHA. At the last poll for `9e76f093...`:
   - WAN DHCP callback run `52017883723`: QUEUED.
   - DHCPv6 IA publication/delegated-prefix run `52017883647`: QUEUED.
   - HTTPD Authentication/Security run `52017883689`: PASS.
   - AI handoff documentation run `52017883745`: FAIL because this handoff did not contain the mandatory end-of-session accuracy checkpoint. Its log reported: `current handoff does not require an end-of-session accuracy checkpoint`.
2. This commit restores the required handoff structure and exact checkpoint wording. Query the new live main SHA's AI handoff run and relevant DHCPv6 callback/IA runs; inspect logs for failures.
3. After CI is checked, continue a distinct caller-backed P1 task. The DHCPv6 retained-lock path is already covered as described above. A reasonable next investigation is the remaining wireless/network router-state queue only if source inspection identifies a concrete defect; avoid speculative churn and respect the current roadmap.

## Verification boundary

- The source changes above have not been locally compiled or executed in this environment.
- Exact-head host CI for the new handoff correction is pending until Actions starts and completes.
- No MIPS/uClibc firmware build, TRX/artifact verification or physical-router test is claimed for these commits.
- On `9e76f093...`, HTTPD security regression passed. The callback and IA runs were still queued at last poll. The AI handoff failure is a real documentation-contract failure, now corrected but not yet revalidated on the new SHA.
- Do not copy older Actions results forward to a newer commit SHA.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live `main` ref, relevant exact-head Actions, current handoff, current active task and verification boundary. Record any material state change and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is necessary, update it in the same atomic commit as the relevant work where practicable.

## Exact first action for the next GPT

Read the live `main` SHA, query exact-head push Actions for the AI handoff documentation, WAN DHCP callback and DHCPv6 IA publication workflows, and inspect any failed job logs. Then continue with the first confirmed source defect from the current router/network roadmap. Re-fetch `main` before each write; build all changed blobs, one complete Git tree and one commit, then update `main` with `force=false` and the exact `expected_sha`.

## Standing rules

- Modify source, test, commit atomically, then inspect Actions for that exact SHA. PENDING does not block independent work; FAIL requires log-based diagnosis and correction.
- Never force-push. Never create development branches or PRs. Never touch the frozen backup.
- Do not claim tests, commits, builds, firmware artifacts or hardware checks that were not actually performed.
