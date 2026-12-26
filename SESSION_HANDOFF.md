# Cross-session execution mandate

This repository is being developed continuously across GPT conversations. Recover the project once, read this handoff and its cited records, then execute the first source-backed task. An audit is a means, not the default endpoint. Use one logical slice, one atomic main commit. Before context exhaustion, finish the safe slice, commit and verify the exact commit SHA, then leave the next concrete task here. Do not ask the user what to do next.

## Current repository state

- Repository: Arlene206/padavan-4.4-2.
- Development ref: main only. Parent SHA for current macro-normalization correction: 02c5fae854c5b74400388cc2e0247979a6d4fa56; read live main for resulting SHA.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 at 72f4f157a084f8184b9597ca5bf334b8080e5807; do not modify it.
- Recent source work:
  - 70c38bcf85aabf557b98180bb1c21129013b27f3: preserve primary DHCPv6 callback errors across unlock failure.
  - a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724: discard malformed IAADDR/IAPREFIX lifetime options individually.
  - cae05499f0200491ba8aa4fb46f20ce1c1b92257 and 9e76f093030b125c180b49eadfa58ca3d981baff: early callback unlock diagnostics and checker literals.
  - 60a8d450c2156af429eb3babb17f4bc0e31f6bdf: restore required end-of-session checkpoint.
  - 62ee71a7f106e6f607a13c1dfaf06888589c91e7: clear stale DHCPv6 DUID before optional WAN MAC override.
  - 02c5fae854c5b74400388cc2e0247979a6d4fa56: update stale IPv6 macro and LAN IAPP checker contracts; its CRLF normalizer is fixed by the current follow-up.
- Frozen backup remains read-only. Callback retained-lock review already found existing fault-injection coverage for descriptor reuse, poison rejection, retained lock on unlink failure, waiter exclusion and generation recovery.

## Active task

1. Verify the new live main SHA exact-head Actions for WAN DHCP callback and IPv6 service-type after the current line-splice normalizer correction.
2. On parent SHA 62ee71a:
   - WAN DHCP callback run 52018694989 failed only in checker: check_lan_dhcp_deconfig.py expected an obsolete inline IAPP system declaration.
   - IPv6 service-type run 52018695038 passed all C regression steps but its checker failed due unstripped C macro backslash-newline.
   - WAN 6rd run 52018695014 passed.
   - DHCPv6 IA run 52018695072 was in progress at last poll; AI docs 52018695080 and XY-C1 52018695018 were queued.
3. Parent 02c5fae updated the LAN checker ordering contract and the initial macro normalizer, but no exact-head Actions were returned yet. Do not treat parent runs as validation for the new SHA.
4. With checker issues cleared, continue only with a concrete, source-backed IPv6 startup/callback defect.

## Verification boundary

- Parent 62ee WAN callback C tests through LAN DHCP callback policy passed before stale checker assertion; no C failure was reported.
- Parent 62ee IPv6 service-type, WAN6 teardown, PPP WAN IPv6CP, IPv6 boot snapshot, transactional WAN6 startup snapshot and transactional DHCP6 callback snapshot C regressions passed; only checker assertion failed.
- No local checker/C execution, target MIPS/uClibc build, TRX/artifact validation or physical-router test is claimed.
- Exact-head AI handoff and firmware Actions remain unconfirmed until checked on current main.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Before ending a session, inspect the live main ref, relevant exact-head Actions, current handoff, current active task and verification boundary. Record material state changes and the first actionable next task. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If all checkpoint facts and the first action are already accurate, explicitly conclude the check with no file change and no commit; do not create a no-op commit. If a handoff edit is necessary, update it in the same atomic commit as relevant work where practicable.

## Exact first action for the next GPT

Read the live main SHA and query exact-head push Actions for WAN DHCP callback, IPv6 service-type, DHCPv6 IA publication and AI handoff. Inspect failed job logs. Then continue with the first confirmed source-backed IPv6 defect. Re-fetch main before every write; create all changed blobs, one complete tree and one commit, then update main with force=false and exact expected_sha.

## Standing rules

- Modify source, add regression test, commit atomically, then inspect Actions for that exact SHA. PENDING does not block independent work; FAIL requires diagnosis and repair.
- Never force-push. Never create development branches or PRs. Never modify frozen backup.
- Do not claim tests, commits, builds, firmware artifacts or hardware checks unless they were completed.
