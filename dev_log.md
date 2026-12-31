## 2026-12-31 — Correct DHCPv6 poison-marker first integration failure

- Beijing time: 2026-12-31 session checkpoint. Parent main SHA: `10bdc22c891b959a23cf973a209da65a2a39f7a0`; corrected source SHA: THIS COMMIT.
- Exact source commit `10bdc22c891b959a23cf973a209da65a2a39f7a0` triggered WAN DHCP callback workflow #52896546298. Existing step "Verify DHCPv6 start rejects RUNNING and UNKNOWN under its callback lock" failed because `scripts/check_dhcp6c_start_presence.py` asserted exactly four callback unlock errno capture sites; the persistent poison-state read failure added a fifth. This was a stale integration contract, not a runtime regression.
- Review of the same exact source found `dhcp6c_main()` had a duplicated `callback_lock_poisoned` local declaration from patch assembly. Removed the duplicate before the compile/test rerun.
- Updated the checker to require five errno-normalized callback unlock paths, six total callback unlock sites, and strict ordering of persistent marker read failure/poisoned callback exits before stale-generation validation. No production behavior changed beyond removal of the duplicate declaration.
- The corrected commit's WAN DHCP callback compile/test and static checker have not yet run. Do not claim PASS until exact SHA Actions complete. Backup `72f4f157a084f8184b9597ca5bf334b8080e5807` unchanged.
- Next: poll this exact SHA and continue the DHCPv6 start-preflight recovery audit.

