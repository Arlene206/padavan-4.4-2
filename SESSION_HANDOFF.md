# Cross-session execution mandate

This repository is being developed continuously across GPT conversations. Recover the project once, read this handoff and its cited records, then execute the first source-backed task. An audit is a means, not the default endpoint. Use one logical slice, one atomic main commit. Before context exhaustion, finish the safe slice, commit and verify the exact commit SHA, then leave the next concrete task here. Do not ask the user what to do next.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Development ref: `main` only. Parent SHA for current checker correction: `62ee71a7f106e6f607a13c1dfaf06888589c91e7`; read live main for the resulting SHA.
- Frozen backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`; do not modify it.
- Source work in this session:
  - `70c38bcf85aabf557b98180bb1c21129013b27f3`: preserve primary DHCPv6 callback errors when session unlock cleanup also fails.
  - `a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724`: discard malformed IAADDR/IAPREFIX options whose preferred lifetime exceeds valid lifetime, with policy tests.
  - `cae05499f0200491ba8aa4fb46f20ce1c1b92257`: diagnose stale-generation and non-DHCPv6 callback early-exit unlock failures.
  - `9e76f093030b125c180b49eadfa58ca3d981baff`: repair two early-callback checker log literals.
  - `60a8d450c2156af429eb3babb17f4bc0e31f6bdf`: restore required end-of-session handoff checkpoint after AI docs CI failure.
  - `62ee71a7f106e6f607a13c1dfaf06888589c91e7`: remove stale `/tmp/dhcp6c_duid` before optional WAN-MAC override handling, so BusyBox will not reuse a previous client DUID when the override is absent/invalid. Added a bounded-unlink regression and source ordering assertion.
- The callback retained-lock review found existing tests for descriptor reuse, poison rejection, failed-unlink retention, waiting-process exclusion and generation recovery; no further issue was established.

## Active task

1. Fix and verify the two source-checker failures found on exact SHA `62ee71a7...`:
   - WAN DHCP callback run `52018694989`, job `160837684572`, failed only at `scripts/check_lan_dhcp_deconfig.py:469`: checker expected the old inline declaration `int iappd_status = system(...)`, but current source declares status/errno separately, captures errno, normalizes with `rc_service_start_status_with_errno()`, then logs. The source's updated behavior is correct; checker contract was stale.
   - IPv6 service-type run `52018695038`, job `160837684605`, all C regressions passed but `scripts/check_ipv6_service_type_status.py:173` failed because whitespace compaction retained C macro line-continuation backslashes. Strip `\\\r\n` / `\\\n` before compacting.
2. This commit updates both checkers only; query exact-head WAN DHCP callback and IPv6 service-type Actions after it lands. The IA publication run `52018695072` on SHA 62ee was still IN_PROGRESS at last poll; AI handoff `52018695080`, XY-C1 `52018695018` and process lifecycle `52018695043` were queued. 6rd stability run `52018695014` passed.
3. Once those results are checked, continue with an independently confirmed IPv6 startup/callback defect. No retained-lock audit repetition without new evidence.

## Verification boundary

- On SHA 62ee, the DHCPv6 config, WAN IPv6 teardown, PPP WAN checked-read, IPv6 boot snapshot, WAN IPv6 startup snapshot and DHCPv6 callback snapshot C tests passed before the IPv6 service checker failed.
- WAN DHCP C tests before failure included DHCP lease input policy and LAN DHCP runtime/deconfig metadata/networkmap/ancillary policy. Failure was the stale source assertion described above, not a C test failure.
- WAN 6rd multiple border-relay workflow passed on SHA 62ee.
- DHCPv6 IA publication run `52018695072` had not completed at last poll. AI handoff and other queued exact-head runs are not evidence yet.
- No local tests/checkers, MIPS/uClibc firmware build, TRX validation or physical-router test are claimed.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live `main` ref, relevant exact-head Actions, current handoff, current active task and verification boundary. Record material state changes and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is necessary, update it in the same atomic commit as the relevant work where practicable.

## Exact first action for the next GPT

Read the live `main` SHA and query its exact-head push Actions for WAN DHCP callback, IPv6 service-type, DHCPv6 IA publication and AI handoff. Inspect failed job logs before changing source. Then continue with the first concrete, source-backed IPv6 startup/callback defect. Re-fetch `main` before each write; create all changed blobs, one complete tree and one commit, then update `main` with `force=false` and the exact `expected_sha`.

## Standing rules

- Modify source, test, commit atomically, then inspect Actions for that exact SHA. PENDING does not block independent work; FAIL requires log-based diagnosis and correction.
- Never force-push. Never create development branches or PRs. Never touch the frozen backup.
- Do not claim tests, commits, builds, firmware artifacts or hardware checks that were not actually performed.
