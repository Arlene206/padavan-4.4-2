# Cross-session execution mandate

Continue the same repository work on `main` only. Startup recovery, branch inventory and protected-backup checks were completed earlier; do not repeat them without drift evidence. Implement bounded source defects with regression coverage. For each logical slice, create all blobs, one complete Git tree and one atomic commit; update `main` with `force=false` and `expected_sha` equal to the fetched parent. All completed changes land as one atomic main commit per logical slice. Never create branches or PRs, force-push, or publish partial commits. Check Actions for the exact resulting SHA. PENDING checks do not block independent work. Before context exhaustion, finish the safe slice and preserve an accurate checkpoint. Do not claim a local compile, firmware build, CI result or hardware validation that was not observed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Main immediately before THIS atomic checker follow-up: `542a5dc13f75ce802edb1bfe96510c306b68b695`. The next session must fetch the live main ref.
- Protected archival backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it.
- Startup protocol and one-time recovery are complete. Main-only atomic commits; expected-SHA non-force ref updates.
- Meaningful production source baselines: WDS atomic startup-selector snapshot `49d1dcd7d0ec14871f089049c9a1bb98f1618c04`; transactional WAN6 startup snapshot `b05d71105a31c4e39569565a98ef02a7ca268bc8`.
- L3 production validation remains CONFIRMED on `3b277fbaab8ca63717039dbcacec90a0b6caa1da`: XY-C1 run `51831220389` passed Build, TRX verification and artifact upload. Artifact `17865658984` is 13,030,570 bytes, SHA-256 `64fbdc8931dbd5acad7394d3d2495ba49e0a65ddd5976cb0ad7e6aeda2c316d0`. The same SHA passed IPv6 service-type and GNU89/Werror/ASan/UBSan WAN6 startup-snapshot validation in run `51831220431`.
- Production IPTV bridge-preflight fix: `d957446ed3c2304c0b473d81758d887ab48386e7`. Standalone UDPXY, XUPnPD, proxy-set and IGMPproxy starts now require live LAN readiness, checked AP/router mode and successful `config_bridge()`.
- Checker follow-up `509dc8dbb086e069056d703dfb8cf8b12aa530e2`: exact-head WAN DHCP callback `51837687485`, WAN route `51837687481` and AI handoff `51837687480` passed.
- Checker follow-up `542a5dc13f75ce802edb1bfe96510c306b68b695`: exact-head Firewall Startup `51837945395`, AI handoff `51837945537`, HTTPD security `51837945499`, 802.1x `51837945488`, and triggered MiniUPnP runs `51837945436`, `51837945449`, `51837945481`, `51837945384`, `51837945440`, `51837945503` passed.
- Process inventory/lifecycle run `51837945498` FAILED at `scripts/check_process_lifecycle_integration.py` lines 794 and 953. Both stale assertions still expected IGMPproxy to call the settings-aware launcher with literal bridge status 0. Production correctly performs a checked NVRAM snapshot, calls `iptv_proxy_bridge_preflight_status()`, and passes `bridge_readiness_status`. Earlier in the same job, the IPTV lifecycle serialization/bridge-preflight checker passed. This commit updates both duplicate Process integration assertions and checks snapshot → preflight → launcher ordering.
- XY-C1 run `51837250359` for production SHA `d957446ed3c2304c0b473d81758d887ab48386e7` remains IN_PROGRESS at the last poll: Build XY-C1 active, TRX verification and upload pending. Do not assume a firmware result.
- Physical-router L4 remains NOT VERIFIED.

## Active task

The production IPTV bridge-preflight fix and its targeted checker contracts are complete. The broad Process integration checker contains two additional stale wrapper assumptions (the IGMPproxy lifecycle section and the later IGMPproxy config-publication section). Both must assert the current contract:

1. Read exactly one checked `iptv_proxy_nvram_settings` snapshot.
2. Call `iptv_proxy_bridge_preflight_status()`.
3. Pass its actual `bridge_readiness_status` to `start_igmpproxy_with_settings_locked()`.

This follow-up updates both duplicated source assertions and checks ordering. It changes no production C. The existing Process lifecycle workflow already path-filters `scripts/check_process_lifecycle_integration.py` and `trunk/user/rc/src/net.c`.

## Verification boundary

- This commit changes only the Process integration source-contract checker and handoff/dev-log records; exact-head Actions are PENDING until fetched after publication.
- On base SHA `542a5dc13f75ce802edb1bfe96510c306b68b695`, Process inventory/lifecycle failed at the two obsolete IGMPproxy wrapper assertions. The targeted IPTV lifecycle bridge-preflight checker itself passed earlier in the same job; Firewall Startup and the other listed exact-head regressions passed.
- No local checkout/compiler or complete firmware toolchain was available; no local compile or firmware build is claimed. No physical router test was performed; L4 remains NOT VERIFIED.
- Preserve public RC entry points and GNU89 compatibility. Keep checker scripts and workflow path filters synchronized. Never modify the protected backup.

## Exact first action for the next GPT

1. Fetch live `main`, then inspect the exact-head Process inventory/lifecycle run generated by this checker follow-up. Require both updated wrapper assertions, later process lifecycle source checks, and the preceding C policy binaries to pass. Inspect any remaining failure from its exact job log.
2. Recheck XY-C1 run `51837250359` separately on production SHA `d957446ed3c2304c0b473d81758d887ab48386e7`. Record new L3 evidence only if Build, TRX verification and artifact upload all pass on that same SHA.
3. Continue with a distinct caller-backed P1 network/wireless/router-state defect; do not repeat completed WAN6/WDS snapshot audits without new evidence.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Update this file only when a next-session-critical fact materially changes.
