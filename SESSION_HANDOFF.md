# Cross-session execution mandate

Recover once, then execute. Before context exhaustion, finish the current safe slice and update this handoff with the source baseline, exact-SHA test evidence, and the next concrete task. Each logical task uses one atomic main commit: create all changed blobs and one complete Git tree before creating the commit, then advance `main` with a non-forced compare-and-swap using the expected SHA. Do not create development branches or PRs, and never alter the immutable backup.

## Mandatory handoff checkpoint

The checkpoint is mandatory; a document edit is conditional. Every session MUST inspect the live repository state, compare this handoff with the current main SHA and exact-head Actions, and record material changes before ending. If all checkpoint facts and the first action are already accurate, explicitly conclude the checkpoint with no file change and no no-op commit.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`.
- Current `main`: `f98e78484fd5bb0ec26989fc797d1475ac7db10c` (`fix(rc): normalize runtime WAN quiesce retry`).
- Immutable backup `backup/pre-plugin-overhaul-2026-11-14`: `72f4f157a084f8184b9597ca5bf334b8080e5807`; read-only and unchanged.
- PR #1 remains closed/unmerged. Work uses GitHub Git object APIs; no complete local checkout is available.

## Active task

- Exact a158 bridge #52167934674 and WAN route #52167934568 passed their GNU89/ASan/UBSan and checked-WAN-PVID/bridge fault-injection binaries respectively, then failed stale source contracts. Bridge assertion still expected direct `power_all(1)`; WAN assertion still searched for direct `switch_config_vlan(0)`. Both addressed in f98.
- Exact a158 AI docs #52167934526, Wireless radio #52167934596, Firewall Startup #52167934659, HTTPD #52167934699, Switch CLI #52167934593, MiniUPnP suites, 802.1x and workflow size guard PASSed. Process #52167934561 was cancelled after its Optware tests passed; RWFS/Optware readiness and LAN startup source steps were skipped. XY-C1 #52167934525 overall success, but Build XY-C1, TRX and upload steps were skipped (host RWFS/Optware checks passed); this is not firmware artifact validation.
- Exact f98 bridge #52168255499 PASSed. WAN route #52168255440 passed checked WAN-PVID, bridge membership, topology fail-closed and IPv6 disable executables, then failed line 597 because its checker searched for a single-line helper call while production line-wraps `rc_bridge_init_switch_power_status(phy_ports_wan_power, 0)`. This follow-up normalizes whitespace before source-call/order checks.
- Exact f98 Process inventory #52168255489, XY-C1 #52168255691, Wireless DBDC #52168255669 and NVRAM transaction #52168255456 were IN_PROGRESS at last poll; HTTPD Security #52168255417 subsequently PASSed. Other completed f98 runs (manual LAN resolver, MiniUPnP, Samba, watchdog, IPv6 service type, Switch CLI, WAN DHCP callback, RTL8367C VLAN apply, Firewall Startup, AP/router checked consumer, detect_link, detect_internet, 802.1x, AI docs and Wireless radio) PASSed. Re-poll the remaining exact-SHA jobs.
- Older production-input SHA `549050e971202a57b9bc327584ed430d42c82bfd` is fully firmware-validated: XY-C1 #52166221221 passed Build/TRX/artifact upload; DBDC #52166221470 passed both JCG board builds, TRX/binary verification and both artifact uploads. This result applies only to SHA 549. No physical router L4 result is claimed.

## Verification boundary

- Only Actions with `head_sha` exactly matching the commit under test count as evidence.
- Do not treat queued, pending, cancelled or superseded workflows as PASS.
- No local compiler/test, MIPS firmware build, TRX verification, artifact upload or physical router validation is claimed.
- Physical router L4 remains NOT VERIFIED.
## Exact first action for the next GPT

1. Inspect the exact-head WAN route and bridge wait runs for this checker-only commit; require both to PASS on its SHA. Re-poll f98 Process, XY-C1, DBDC and NVRAM runs; HTTPD has now PASSed. Do not treat pending or cancelled workflows as PASS.
2. Verify same-SHA firmware build, TRX and artifact upload for f98 or a later production source on XY-C1 and both DBDC boards. SHA 549 already has full artifacts, but they do not validate later source.
3. Continue the PVID/errno path audit across `restart_switch_config_vlan()`, `full_restart_wan_with_start_status()` and PID-1 notification handling. Confirm negative PVID read statuses are intentionally merged and caller-visible first errors remain intact; add policy regression if a real loss is found. Preserve main-only atomic complete-tree commits, expected-SHA non-forced updates, immutable backup.

