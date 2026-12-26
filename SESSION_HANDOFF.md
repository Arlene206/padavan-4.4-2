## 2026-12-26 — DHCPv6 callback and IA status

- Repository: Arlene206/padavan-4.4-2; branch main only.
- Current base: `cae05499f0200491ba8aa4fb46f20ce1c1b92257`; frozen backup `backup/pre-plugin-overhaul-2026-11-14` remains `72f4f157a084f8184b9597ca5bf334b8080e5807`, untouched.
- Completed: callback primary errno preservation (`70c38bcf85aabf557b98180bb1c21129013b27f3)); RFC-compliant discard of malformed IAADDR/IAPREFIX lifetime options with GNU89 policy regression (`a4452a0cdbfd998f2b6fbe1f23fe91b2bc844724)); branch-specific early unlock diagnostics (`cae05499f0200491ba8aa4fb46f20ce1c1b92257`).
- Current correction only updates `scripts/check_dhcp6c_start_presence.py`: two expected log literals in the just-added stale/non-DHCPv6 early-unlock assertions had spelling typos; production C strings were correct.
- `cae05499...` exact push runs were queued at last query, including WAN DHCP callback `52017820344`, DHCPv6 IA `52017820418`, and XY-C1 `52017820427`. They are not validation for this follow-up; query exact-head runs after commit.
- No local host C/Python execution, MIPS/uClibc build, TRX validation or router test has been performed.

## Next tasks

1. Verify the corrected checker on exact-head Actions; inspect logs for genuine failures on the previous and corrected SHAs.
2. Audit retained callback-lock recovery after generation invalidation/unlink failure across repeated stop/start. Add fault-injection regression tests only for a confirmed defect.
3. Continue independently with remaining WAN/DHCPv6 lifecycle defects, committing small atomic slices.

## Standing rules

- Fresh-read main before every write. Build a complete blob/tree/commit and update with `force=false` and exact `expected_sha`; never force-push.
- No development branches/PRs. Never modify the backup branch.
- Keep test/CI/build/hardware claims evidence-based.
