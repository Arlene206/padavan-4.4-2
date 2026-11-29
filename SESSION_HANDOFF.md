# Current continuation checkpoint — 2026-11-29

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`; authorized development branch: `main`.
- Main SHA at the start of this checkpoint: `8714bceb9dcb90f15a12abfcf801220ff7e2fd34`; this handoff/log correction is THIS COMMIT.
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`. Preserve it permanently; do not modify it.
- Project recovery was completed once. Do not repeat startup audits unless a real ref conflict or a missing required file makes recovery necessary.
- Use one complete Git tree and one commit per logical task; update `main` with `force:false` and `expected_sha`. Never force-push, create working branches or use PRs.

# Cross-session execution mandate

Continue the same implementation stream across conversations. Prefer source fixes plus focused regression tests over planning or re-summarization. One logical slice, one atomic main commit. Validate the commit that actually landed against exact-SHA push Actions. PASS continues; FAIL is diagnosed and repaired; PENDING permits other independent tasks. Before context exhaustion, finish a safe slice and leave the exact next action and validation boundary here. Do not ask the user to select the next roadmap task or repeat authorization.

## Active task

### SmartDNS launch argv and checker validation

- Meaningful product-source baseline: `f5a1a24c91ce636e93a547880c2c13abe054d375`. SmartDNS now passes the optional coredump flag as a discrete `-S` argv token only when enabled, rejects invalid selectors, and uses the common `smartdns_launch_process()` helper for initial, fallback and restore launches. Startup launch failures trigger resolver/firewall rollback.
- Checker correction `b6a16fc66dd4c10ffc9ff1d7afc7e767500bbd9e` fixed over-escaped function extraction boundaries. Process inventory/lifecycle #46312630950 PASS on that SHA.
- Checker correction `80249bd189bcc1889575eaa54f4a2f03bb79b73b` aligned the rollback-site count with the two fail-closed launch branches. DNSMasq #46312909512 reached and passed the earlier regression checks before another obsolete inline-restore assertion failed.
- Current source-contract fix `8714bceb9dcb90f15a12abfcf801220ff7e2fd34` now asserts both fixed argv modes in `smartdns_launch_process()`, its use by restore, and launch error propagation. On this exact SHA:
  - DNSMasq lifecycle #46313145368 PASS (all 20 substantive steps, including private atomic Inadyn config, DDNS credential publication/failure gates and daemon-start postconditions).
  - MiniUPnP descriptor-bound regression #46313145383 PASS.
  - AI handoff documentation contract #46313145361 FAIL because SESSION_HANDOFF lacked the mandatory end-of-session accuracy-check section. THIS COMMIT restores that required governance text and records the exact failed run.
- No production firmware source changed in the 8714 checker/handoff correction.

### Firmware verification

- XY-C1 validation run #46312438205 is pinned to product-source SHA `f5a1a24c91ce636e93a547880c2c13abe054d375`.
- Last exact job inspection: Build XY-C1 was IN_PROGRESS; TRX verification and artifact upload were PENDING. Do not claim L3 until Build, TRX verification and artifact upload all PASS for this same product-source SHA. Hardware/L4 remains NOT VERIFIED.

### Previously completed slices — do not re-audit without new failing evidence

- TRGMII RXC scan ceiling: source SHA `5831010b551db91095dcfeace685385eaba08a26`; RAETH regression #46310931104 PASS.
- U2EC scheduler FIFO notification: production `b8b4447eae27cc04c82f1cff434b690a7103fb0c`; checker follow-up `c450b1ce03a42568af1bd54e84163a2d4148892a`; exact U2EC #46309875512 PASS.
- iNIC startup sequencing: production `27cf3ea6341f0891577da31a3cbaf06b63614fb7`; wireless #46305591133 and iNIC signal lifecycle #46305591314 PASS on `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`.
- RC timezone cache refresh: `4a2eed7e8b4a08ea4b1ce9aa4d60a479a22e1a6c`; timezone regression #46305723861 PASS.
- U2EC FIFO path validation #46307907678, U2EC PID-file validation and p910nd lock/PID validation are complete.

## Verification boundary

- SmartDNS exact argv regression: PASS for disabled, enabled, empty and invalid selectors in DNSMasq #46312438186 on product SHA f5a1.
- SmartDNS/DNSMasq source-contract follow-ups: latest complete exact-head DNSMasq #46313145368 PASS on 8714, including config preservation, rollback, port-53 handoff, atomic config, Inadyn and daemon start-result checks.
- AI handoff checker: FAIL on #46313145361 (missing mandatory checkpoint section); this commit adds that required section and preserves the mandatory-check/no-op distinction. New exact-head result is pending.
- MiniUPnP #46313145383 PASS on 8714.
- Product build L3: NOT VERIFIED; #46312438205 is still tied to f5a1 and last observed Build was running with TRX/artifact pending.
- Hardware L4: NOT VERIFIED.

## Exact first action for the next GPT

1. Fetch live `main`, then inspect AI handoff documentation Actions for the exact new SHA. Confirm the mandatory checkpoint contract passes; repair only the first failing contract if it does not.
2. Re-check XY-C1 run #46312438205 for product SHA `f5a1a24c91ce636e93a547880c2c13abe054d375`; inspect Build XY-C1, TRX verification and artifact upload individually. Do not infer L3 from later checker-only commits.
3. Continue a distinct high-priority unfinished stability/security task from `REFACTOR_ROADMAP.md` while unrelated runs are pending. A suitable next candidate is the networkmap daemon PID-file startup path: `networkmap.c:main()` currently logs a failed PID-file publication and continues; inspect callers/contract, then fail closed with a focused regression if still confirmed. Do not repeat completed iNIC, timezone, U2EC FIFO, p910nd or TRGMII slices.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional.

Every session MUST perform an end-of-session handoff accuracy check, even when no source or documentation commit was made. Inspect live repository state and compare it with this file. Verify the meaningful source/test/build baseline, active task, exact-head Actions that affect the active gate, validation boundary, blockers and the exact first action for the next GPT. A relevant exact-head Action changing from PENDING to PASS/FAIL is checkpoint information. If facts changed or became stale, update this file in place; otherwise explicitly conclude that it remains accurate and do not create a no-op commit. The checkpoint is a required verification action, not a requirement to edit or commit every session. The product-source baseline may legitimately predate the live main SHA when later commits only change tests or documentation.

