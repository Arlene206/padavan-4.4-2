## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Current documentation checkpoint parent: `9e6c3df539604df9ac41905486b50a9c39724370`; fetch live refs before every subsequent write.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only.
- PR #1 remains closed/unmerged. QMI/WMS parser and NVRAM profile directory-fsync changes are complete; NVRAM profile regression passed on `146f5c8`.
- SmartDNS saved-redirect reconciliation is in production source SHA `b13ebe5df8506fee36987e928cc32a0969fb47e3`; checker correction descendants: `f989bde`, `56a081a`, `9e6c3df`.

## Active task

- SmartDNS restart removes old saved firewall rules before stopping the prior daemon or overwriting its resolver tuple. Regression covers mode-2 port replacement (6053→5353), mode2→mode1, mode1→mode2 and failure to delete old rules.
- Exact DNSMasq lifecycle run #46167655699 and AI handoff #46167655697 both PASS on `9e6c3df539604df9ac41905486b50a9c39724370`. The full shell regression and source-contract checker pass after restricting the scanner to shell comments.
- The SmartDNS production source has not changed since `b13ebe5`; this checkpoint/descendant only changes the checker and handoff records.

## Exact-head Actions checkpoint

- Main SHA `9e6c3df539604df9ac41905486b50a9c39724370`: DNSMasq lifecycle #46167655699 SUCCESS; AI handoff #46167655697 SUCCESS.
- Exact production-source XY-C1 workflow #46167232588 remains `IN_PROGRESS` on `b13ebe5df8506fee36987e928cc32a0969fb47e3`. Do not claim L3 until Build XY-C1, TRX verification and artifact upload all succeed on that SHA.
- USB storage hotplug #46167232647, Process inventory #46167232572 and Process lifecycle #46167232573 SUCCESS on `b13ebe5`. These do not replace the pending firmware result.

## Verification boundary

- L1: stale SmartDNS mode-2 firewall ownership on restart / port change fixed in `b13ebe5`.
- L2: exact DNSMasq shell regressions and source contract PASS on `9e6c3df539604df9ac41905486b50a9c39724370`; AI handoff validator PASS on the same SHA.
- L3: XY-C1 Build/TRX/artifact for `b13ebe5` still pending.
- L4: live IPv4/IPv6 TCP/UDP DNS traffic, resolver failover and physical router behavior NOT VERIFIED.

## Exact first action for the next GPT

1. Check XY-C1 run #46167232588 for exact production source SHA `b13ebe5df8506fee36987e928cc32a0969fb47e3`. Require Build, TRX and artifact upload PASS before recording L3; diagnose a failure rather than inheriting a stale result.
2. After the firmware result is established, continue the LAN DHCP live leasefail/renew/NAK/deconfig transition follow-up in roadmap row 366. The advisory `leasefail` behavior is intentional; first prove a specific state-transition defect before changing retry semantics.
3. Continue other independent stability/security work while any CI/build is pending. Do not repeat the completed SmartDNS/NVRAM/QMI/WMS source fixes.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live refs, current main, exact-head Actions, verification limits and the first action before ending. If facts remain accurate, do not create a no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for that exact SHA and leave the next GPT an accurate first action.

- one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update `main` with `force:false` and the expected parent SHA. Preserve executable modes.
- PASS continues; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Never fabricate tests, commits, Build/TRX/artifact results or physical-device checks. L4 remains NOT VERIFIED without hardware evidence.
