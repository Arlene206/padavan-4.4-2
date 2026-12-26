## 2026-12-26 — Report callback unlock failures on early exits

- Repository: Arlene206/padavan-4.4-2; active ref main only.
- Base main: `a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724` (invalid IA lifetime options are now discarded according to RFC 3315 / RFC 3633).
- Frozen backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged/read-only.

## Completed

1. DHCPv6 callback primary error preservation:
   - Snapshot and LAN/DNS publication errors remain primary if session unlock also fails.
   - Commit: `70c38bcf85aabf557b98180bb1c21129013b27f3`.
2. DHCPv6 IA invalid preferred/valid lifetime handling:
   - IAADDR and IAPREFIX options with preferred > valid lifetime are discarded individually before IA controller mutation; Reply processing continues.
   - Added policy regression and integration source-checker assertions.
   - Commit: `a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724`.
3. Current early-unlock diagnostic slice:
   - Stale-generation and non-DHCPv6 branches now log unlock failures, normalize missing errno to EIO, and preserve cleanup failure errno while keeping successful early returns successful.
   - Added source-order assertions in `scripts/check_dhcp6c_start_presence.py`.

## Validation boundary

- For `a4452a0c...`, DHCPv6 IA push run `52017691467` was queued at last inspection.
- Predecessor callback workflow for `70c38bc...`, run `52017386169`, was also queued at last inspection; it is not a validation result for this follow-up.
- Query exact-head push runs for this new commit (WAN DHCP callback and DHCPv6 IA); inspect logs after completion.
- No local checker/C execution, MIPS/uClibc firmware build, TRX validation or router test is claimed.

## Next task

Continue the callback-session retained-lock recovery audit: verify repeated stop/start after a generation invalidation/unlink failure reuses or safely clears the retained fd without accepting stale callback authority. Add focused fault-injection regression coverage only if a concrete defect is confirmed. Then inspect exact-head Actions and continue other DHCPv6 lifecycle defects.

## Standing invariants

- Re-fetch main before every write; use complete blob/tree/commit and non-force update with exact expected SHA.
- Never force-push, create branches/PRs or modify the frozen backup.
- Report only tests, CI and firmware/hardware levels actually completed.
