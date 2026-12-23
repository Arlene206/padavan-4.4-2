# SESSION_HANDOFF.md

# Cross-session execution mandate

Continue the same repository work across GPT conversations. Recover live Git state once, then execute; do not repeat completed audits or ask the user to choose the next task. Each logical slice is source change → focused regression → required validation → one atomic commit using one complete Git tree → non-forced main fast-forward update with an expected SHA. Use one atomic main commit per logical slice. Before context exhaustion, checkpoint material state accurately so the next GPT can continue without relying on chat history. Never force-push or write to the frozen backup branch.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session must compare this file with live main, relevant exact-SHA Actions, source baseline, verification boundary, blockers and the next executable task. If all facts and the first action are accurate, make no document change and no no-op commit. If facts materially change, update this file once in a consolidated commit.

## Current repository state

- Repository: Arlene206/padavan-4.4-2.
- Source and validation baseline at this checkpoint: main = 09bcf1bb2038504d29483524d90688e2aeedbf9f.
- Frozen backup: backup/pre-plugin-overhaul-2026-11-14 = 72f4f157a084f8184b9597ca5bf334b8080e5807; it remains read-only.
- This checkpoint refresh is a documentation-only child of the source baseline above. Re-read the live main ref before any write; concurrent automation may advance it.
- Relevant recent source commits: c2e4ffe5eb13f490fcf6dc1e06c12bdaa8f80f6e (native nftables UPnP RemoteHost DNAT matching), b3269675a67bb488f49098793145541b81108f34 and e9a22b6e891fbe180d386421a58dd098cd58da99 (safe pinhole description copies and corrected NUL regression literals), de233c4d28ef4c2a5aee5d5354c505273038ab4f (GetPinholeInfo SOAP result regression), and 2bf490ab4033b3bd72195ee37e9cefd119813bbe (signed IPv6 pinhole output-capacity validation). 09bcf1bb2038504d29483524d90688e2aeedbf9f aligns the workflow source contract with the formatter refactor.

## Active task

Continue the MiniUPnP / firewall correctness pass from the just-fixed pinhole path. The latest source fixes are:
- Native nftables DNAT now carries the validated IPv4 RemoteHost source match into the NAT rule as well as the filter rule. Invalid non-wildcard RemoteHost is rejected before rule/timestamp side effects; wildcard compatibility is retained.
- IPv6 pinhole descriptions are copied through a checked signed-capacity helper that safely truncates and always NUL-terminates. Invalid pointers or non-positive capacities fail without writing.
- IPv6 address output is formatted into a bounded local INET6_ADDRSTRLEN buffer, then copied only when the caller's signed capacity can contain the complete address and NUL. Short capacity returns ENOSPC without partial writes.
- GetPinholeInfo now has a dedicated regression for 704 on missing UID, 501 on backend failure and zero on success. No production SOAP mapper change was needed for this test addition.

The latest relevant MiniUPnP Actions on the exact baseline 09bcf1bb2038504d29483524d90688e2aeedbf9f completed successfully: run 51459625850 (miniupnpd atomic configuration publication regression) is PASS, including the nftables RemoteHost DNAT regression and IPv6 pinhole allocation/address policy ASan/UBSan regression. Other exact-head runs PASS: MiniUPnP network/lease text input 51459625785, options parser 51459625891, SSDP M-SEARCH 51459625776, UDP framing 51459625828, NFQUEUE SSDP 51459626192, select-FD bounds 51459625842, HTTPD security 51459625898, 802.1x event-loop/RADIUS 51459625880, and workflow size guard 51459625807.

## Verification boundary

- The AI handoff documentation contract run 51459625711 on 09bcf1bb2038504d29483524d90688e2aeedbf9f FAILED because this file lacked the mandatory checkpoint language and the current-repository/active-task/verification-boundary/first-action headings. This checkpoint refresh addresses that specific contract failure; verify the new exact-SHA run before treating it as resolved.
- XY-C1 firmware validation run 51459403648 is attached to source SHA 2bf490ab4033b3bd72195ee37e9cefd119813bbe, not this later documentation/checker SHA. At the last poll, its job had reached Build XY-C1 and was still IN_PROGRESS; TRX verification and artifact upload had not yet completed. Do not claim firmware PASS, TRX PASS or artifact availability until those steps complete successfully on one SHA.
- NVRAM transaction boundary audit run 51459403579 on SHA 2bf490ab4033b3bd72195ee37e9cefd119813bbe was still IN_PROGRESS at the raw userland ioctl/kernel NVRAM caller audit step. Continue unrelated source work rather than waiting.
- No router hardware validation is claimed.
- The first exact-head runs exposed real ancillary issues and were corrected in later commits: test NUL literal over-escaping, a missing dedicated SOAP result test, and a stale workflow assertion after a helper refactor. Judge current status from live Actions, not historical failures alone.

## Exact first action for the next GPT

1. Read the live main ref and the exact-SHA Actions triggered by this handoff checkpoint; verify whether the AI handoff contract now passes and whether the MiniUPnP regression remains green.
2. Poll XY-C1 run 51459403648 and NVRAM audit 51459403579 on their recorded SHA; inspect logs if either fails. Do not represent their results as belonging to a later SHA.
3. Continue the source-backed MiniUPnP / firewall audit from adjacent backend paths. The signed description and IPv6 output-capacity issue is fixed and its focused regression passed; do not repeat that audit unless a new caller or failure path is found.

## Operating rules

- Work on main only; backup branch remains frozen and read-only.
- Before every write, fetch the live main SHA and use it as both commit parent and expected_sha.
- Create all blobs, one complete Git tree and one commit for each logical task; update main with force=false. Never create per-file half-commits.
- Inspect Actions by exact commit SHA. PASS permits the next task; FAIL requires reading the failing step/log and fixing the root cause; PENDING permits independent work.
- Keep source commits small and atomic. Update dev_log.md with a concise dated record for each material source/CI correction; do not create routine archive snapshots.
- Record exact SHAs, tests and CI outcomes. Never fabricate builds, TRX files, uploaded artifacts or hardware results.