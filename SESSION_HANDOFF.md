# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect live main and backup, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main`: `4d33c54345cb68525323cc31bda157e9da22d77a` (`fix(rc): normalize LAN DNS before foreach`), parent `1bef6e18e09bf041b94fd1322d5fb50d99827469`.
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; unchanged and read-only.
- PR #1 remains closed/unmerged; valid work was ported directly to main at `74b66ff960457379518d13c723c44a3515e6a228`. No complete local checkout is available; use GitHub Git objects for main-only complete-tree atomic commits.

## Completed work and exact-SHA evidence

- Dogcom CLI path guards were committed at `457dbc9efb1af94c7b67bf065f9dd2b7950c4e9e`; CLI host regression #52171229394 PASS.
- DHCP/PPPoE parser guards were committed at `855f04b79706231d988baff9e23fd24c817d4b43`. An intermediate patch failed because of hunk context/count problems (#52172152042, #52172473604); the final minimal three-line tokenization hunks plus `set -euo pipefail` in all three Dogcom workflow shell steps are in `1bef6e18e09bf041b94fd1322d5fb50d99827469`. Exact Dogcom workflow #52172811333 PASS on 1bef: patch application, package build, compiler-warning gate, all CLI invalid-path cases, DHCP and PPPoE blank/whitespace/value-less parser tests.
- Main was advanced by a concurrent, independent LAN fix to `4d33c54345cb68525323cc31bda157e9da22d77a`: normalize NULL `lan_dns` to `""` before passing it to the legacy unparenthesized `foreach` macro. Source-order regression assertions were added to `scripts/check_lan_dhcp_deconfig.py`.
- Exact same-SHA WAN DHCP callback workflow #52173463939 PASS on 4d33, including DHCP interface rollback, static IPTV, altnet/config publication, DHCPv6 publication, file-write status, PPP callback locking/atomic publication, PPP IPv4 state, PPPoE-MWAN link identity, detached-daemon rollback, DHCPv6 generation fencing, LAN DHCP callback status, retry-intent latch and WAN publication ordering.
- Exact 4d33 host actions PASS: NVRAM transaction audit #52173464145; process inventory/lifecycle #52173463858; DNSMasq lifecycle #52173463966; WAN route operation status #52173464142; detect_link #52173463846; AP/router mode #52173464006; MiniUPnP M-SEARCH #52173463849, select bounds #52173463941, NFQUEUE SSDP #52173464066, UDP framing #52173464236, parser whitespace #52173463877, and network/lease input #52173463928; IPv6 service-type #52173463943; workflow/AI handoff #52173464082; Firewall Startup #52173463955; 802.1x #52173464021; LAN bridge settle #52173463873; Samba #52173463964; switch CLI ioctl #52173463960; HTTPD #52173464005; detect_internet #52173464085; wireless radio #52173463870; watchdog signals #52173464014; manual LAN resolver route #52173464166; RTL8367C VLAN #52173463920.
- Exact same-SHA production runs on 4d33: XY-C1 #52173463850 remained `in_progress` at last check with `Build XY-C1` active; TRX verification and artifact upload pending. DBDC #52173464020 had both JCG-Q10Pro/MT7915 and JCG-836PRO/MT7615 cross-build steps `in_progress`; TRX/binary verification and artifact uploads pending. Their setup, board-selection, mirrored udns archive/SHA and firmware-update restore guard steps had passed. Do not claim current-tree L3 until Build, TRX and artifact upload all pass on the same SHA.
- No physical router L4 validation is claimed.

## Active task

- Dogcom parser/CLI L2 is closed on exact SHA 1bef. The LAN DNS macro-precedence fix is committed on 4d33 and its exact-source WAN DHCP callback regression passed.
- P1 boot/service lifecycle review has been resumed. `init.c` setsid error handling correctly allows EPERM only after PID/process-group/session identity validation; required boot environment, device/NVRAM, signal and startup statuses gate router readiness. Reviewed `init_router()`, `start_services_once()`, LAN readiness, firewall/WAN prerequisites, RWFS/Optware, daemon readiness, and shared process/PID-file identity paths; no new distinct reproducible defect was confirmed in that slice. Avoid repeating closed audits without new evidence.
- A scoped RC `foreach` audit found only simple string-buffer identifiers at live call sites. `fill_static_routes()` zero-terminates the buffer before filling and clears it on failure. Optional txqueuelen tuning and the disabled iNIC MII block are not required startup gates.
- Main has no open issues or open PRs. Existing `work/*` branches are historical; do not reuse or mutate them.

## Exact first action for the next GPT

1. Poll exact-source XY-C1 #52173463850 and DBDC #52173464020 for SHA `4d33c54345cb68525323cc31bda157e9da22d77a`. On failure, inspect the failing job log and fix the concrete compiler/build/verification defect; on success require all TRX/binary checks and artifact uploads before recording L3.
2. Continue a distinct P1 network/router-state or service-lifecycle source audit. Do not re-audit the closed DHCP route, DHCPv6 IA cleanup, APCLI/main-AP rollback, WDS/APCLI/DBDC startup, Dogcom parser, or LAN DNS macro slices without new evidence.
3. Preserve main-only atomic complete trees, expected-SHA non-forced ref updates and immutable backup. Record the exact tested SHA for every PASS; no local test, MIPS build, artifact, or hardware result may be claimed unless actually observed.
