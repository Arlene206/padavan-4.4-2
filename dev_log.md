## 2026-11-28 — Eliminate predictable SmartDNS route include symlink writes

- Base main SHA: 5c46f3af6d08cb0f044e45a55e658244692543ec. Changed SmartDNS route generation, its shell regression, the source-contract checker, SESSION_HANDOFF.md and dev_log.md.
- Confirmed privileged-file clobber risk: Get_sdns_conf() truncated fixed /tmp/whitelist.conf and /tmp/blacklist.conf before populating them. A local user could pre-create either name as a symlink and redirect the root shell's truncation to another writable file.
- Removed both fixed-path writes and their conf-file references. The existing private mktemp SmartDNS staging config now receives whitelist-ip and blacklist-ip directives directly, preserving directive order while eliminating the attacker-predictable pathname.
- Added a regression that creates both old names as symlinks to sentinel files, invokes Get_sdns_conf(), verifies both targets and links remain unchanged and checks that both directive types appear inline. The source checker now rejects any reintroduction of those fixed paths.
- Existing dnsmasq-lifecycle workflow triggers already cover smartdns.sh, smartdns_config_file.sh and scripts/check_smartdns_dnsmasq_config.py; no workflow edit required. Exact-SHA Actions are pending commit creation.
- Parent 5c46f3a AdGuard config-security #46198653246, Process inventory #46198653302 and AI handoff #46198653281 passed. Its XY-C1 #46198653205 completed host-only validation SUCCESS while Build, TRX and artifact upload were skipped; no L3 claim. Last full L3 remains 9a89a0d.
- No local shell execution or physical-router test is available in this API-only session.

---

