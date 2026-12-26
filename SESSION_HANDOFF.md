## 2026-12-26 — DHCPv6 address-operation errno neutrality

- Repository: Arlene206/padavan-4.4-2; active ref main.
- Source baseline before this slice: d30982b6a1b8e9a46ff0762eb3f3628f98b215ac (WAN DHCP stop diagnostics now expose primary stop and secondary unlock errno separately).
- Frozen backup backup/pre-plugin-overhaul-2026-11-14: 72f4f157a084f8184b9597ca5bf334b8080e5807; read-only.
- Main-only atomic commits; no feature branches, PRs or force-push.

## Current completed slice

- dhcp6c_socket.c::ifaddrconf() now clears errno when a SIOGIFINDEX failure is converted into a benign completed address-removal result by dhcp6c_ia_ifaddr_change_complete().
- The common successful ioctl/close exit also returns errno=0. Existing close-error semantics are unchanged (close failure is ignored after successful address completion); error paths continue preserving the original socket/ioctl error.
- Extended scripts/check_dhcp6c_ia_publication.py to assert the errno reset ordering in both branches. Existing IA publication tests cover duplicate-add and absent-address/interface completion decisions.

## Validation boundary

- Before this new commit, exact d30982b Actions showed DHCPv6 IA publication/delegated-prefix run 52016467686 queued, WAN DHCP callback run 52016467660 queued, XY-C1 firmware validation 52016467740 queued, and process inventory 52016467763 pending. The new socket/checker commit needs its own exact-head IA run.
- No local C/Python execution, firmware L3 build/TRX validation or physical-router L4 test is claimed.

## Next actions

1. Query the exact-head DHCPv6 IA publication/delegated-prefix run and inspect compilation, IA policy tests and checker output; fix any failure.
2. Continue the IA address lifecycle audit around add/remove retries, benign kernel outcomes and cleanup after partial prefix publication.
3. Continue the DHCPv6 callback/session audit in parallel if IA Actions remain queued.

## Standing invariants

- Re-fetch main before every write; create one complete Git tree/commit and update with force=false and expected_sha.
- Never force-push, create feature branches, or modify the frozen backup.
- Do not claim local host tests, target firmware L3 or physical-router L4 validation unless performed.
