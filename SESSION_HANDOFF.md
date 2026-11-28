## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; active branch: `main`. Parent for the SmartDNS redirect reconciliation slice: `191875127d08cc8ba99e0e969efeba6e974b56ce`; fetch live refs before any subsequent write.
- Frozen archive branch `backup/pre-plugin-overhaul-2026-11-14` remains at `72f4f157a084f8184b9597ca5bf334b8080e5807`; immutable/read-only.
- PR #1 remains closed and unmerged.
- QMI response arena/parser: `7d67423`; generator local declaration: `c6d166e`; WMS odd-digit BCD: `066d7fd`; WMS checker: `ba732e5`; generator executable mode: `36dd227`.
- NVRAM profile directory durability: `2cf0b5d`; fixture counter correction: `146f5c8`. The exact-head NVRAM profile workflow passed on `146f5c8`.
- Handoff validator case-sensitive token correction: `1918751`; exact-head AI handoff run #46166506617 PASS.

## Active task

- SmartDNS DNS ownership during restart had a concrete stale-firewall defect: a saved mode-2 redirect to the old port was not removed when the service restarted in mode 2 with a new port or listener set. Leaving mode 2 also failed to remove the previous mode-2 redirect set. The saved state then described the new port, so a later stop could not match the old rules.
- Added reconciliation using the prior saved mode/port before stopping the existing daemon or replacing the saved resolver tuple. Mode-2 saved rules are removed on every mode-2 restart; mode-1 rules are removed when transitioning away. Cleanup failure preserves the saved tuple and aborts before daemon stop.
- Added shell regressions for old port 6053 to new port 5353, both mode transitions, and injected deletion failure. The Python source checker enforces the lifecycle ordering.

## Exact-head Actions checkpoint

- Parent `191875127d08cc8ba99e0e969efeba6e974b56ce`: exact AI handoff run #46166506617 completed / success. No other workflow result for this docs-only parent was needed; source checks remain inherited only from their own exact source SHAs.
- The SmartDNS source/test/checker commit created from this parent must be checked by exact `head_sha`; expected workflow is DNSMasq lifecycle stability. Do not transfer prior DNSMasq passes from unrelated SHAs.
- Local shell tests and router-level DNS traffic were NOT run in this GitHub-API-only session.

## Verification boundary

- L1: source inspection proved the old saved mode-2 firewall tuple was not reconciled on restart; changes are now staged in this commit.
- L2: shell regression cases and source-order checker added; exact-head Actions pending.
- L3: no matching-source XY-C1 Build/TRX/artifact PASS is claimed.
- L4: physical router DNS ownership and real client traffic NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live main and inspect the exact-head DNSMasq lifecycle workflow for this SmartDNS redirect reconciliation; confirm the firewall regression and Python source checker pass. Diagnose any failure and make an atomic follow-up.
2. On PASS, continue the next independent P1/P2 userland stability/security defect. Do not repeat completed QMI/WMS parser work or the NVRAM profile-directory fsync fix.
3. When checking redirect behavior, verify runtime IPv4/IPv6/TCP/UDP DNS traffic on hardware before making any L4 claim; host CI only proves the scripted contract.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live refs, current main, exact-head Actions, verification limits and the first action before ending. If all checkpoint facts remain accurate, explicitly conclude the checkpoint with no file change and no commit. Do not create a no-op commit.

## Cross-session execution mandate

Before context exhaustion, finish the current bounded source slice, commit atomically, inspect Actions for that exact SHA and leave the next GPT an accurate first action.

- one atomic main commit per logical task: create all blobs, one complete Git tree and one commit, then update `main` with `force:false` and the expected parent SHA. Preserve existing executable file modes.
- PASS continues to the next issue; FAIL requires causal diagnosis and repair; PENDING permits independent work without waiting.
- Do not fabricate tests, commits, build results, firmware artifacts or physical-device checks. L4 must remain explicit when no hardware was tested.
