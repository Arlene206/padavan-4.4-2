# Cross-session execution mandate

Continue the same repository work on `main` only. Startup recovery, branch inventory and protected-backup checks were completed earlier; do not repeat them without drift evidence. Implement bounded source defects with regression coverage. For each logical slice, create all blobs, one complete Git tree and one atomic commit; update `main` with `force=false` and `expected_sha` equal to the fetched parent. All completed changes land as one atomic main commit per logical slice. Never create branches or PRs, force-push, or publish partial commits. Check Actions for the exact resulting SHA. PENDING checks do not block independent work. Before context exhaustion, finish the safe slice and preserve an accurate checkpoint. Do not claim a local compile, firmware build, CI result or hardware validation that was not observed.

## Current repository state

- Repository: `Arlene206/padavan-4.4-2`. Main immediately before THIS atomic commit: `d957446ed3c2304c0b473d81758d887ab48386e7`. The next session must fetch the live main ref.
- Protected archival backup: `backup/pre-plugin-overhaul-2026-11-14` at `72f4f157a084f8184b9597ca5bf334b8080e5807`. Never modify it.
- Startup protocol and one-time recovery are complete. Main-only atomic commits; expected-SHA non-force ref updates.
- Meaningful production source baselines: WDS atomic startup-selector snapshot `49d1dcd7d0ec14871f089049c9a1bb98f1618c04`; transactional WAN6 startup snapshot `b05d71105a31c4e39569565a98ef02a7ca268bc8`.
- L3 production validation remains CONFIRMED on `3b277fbaab8ca63717039dbcacec90a0b6caa1da`: XY-C1 run `51831220389` passed Build, TRX verification and artifact upload. Artifact `17865658984` is 13,030,570 bytes, SHA-256 `64fbdc8931dbd5acad7394d3d2495ba49e0a65ddd5976cb0ad7e6aeda2c316d0`. The same SHA passed IPv6 service-type and GNU89/Werror/ASan/UBSan WAN6 startup-snapshot validation in run `51831220431`.
- The production IPTV bridge-preflight change is commit `d957446ed3c2304c0b473d81758d887ab48386e7`. It was validated by host policy tests, but several exact-head Actions exposed stale source-contract assertions and must not be described as PASS.
- On `d957446ed3c2304c0b473d81758d887ab48386e7`, AI handoff run `51837250307`, AP/router checked consumers `51837250258`, DNSMasq lifecycle `51837250365`, HTTPD security `51837250288`, 802.1x `51837250372`, XUPnPD storage `51837250452`, MiniUPnP packet/parser suites `51837250253`, `51837250260`, `51837250354`, `51837250356`, `51837250371`, `51837250271`, `51837250281`, startup wait `51837250389`, and Process inventory sub-run `51837250453` passed.
- Exact-head failures on `d957446ed3c2304c0b473d81758d887ab48386e7` were:
  - WAN DHCP run `51837250406`, job `160259531195`: all preceding policy binaries passed, including the GNU89/Werror/ASan/UBSan IPTV NVRAM policy and IGMP config publication tests. The final `check_iptv_nvram_status.py` step still expected literal bridge status zero from the old standalone wrapper.
  - Firewall run `51837250369`, job `160259531218`: same stale `check_iptv_nvram_status.py` assertion; the IPTV NVRAM binary was compiled/run immediately before it.
  - Process lifecycle run `51837250426`, job `160259531677`: shared process inventory/lifecycle coverage reached the final IPTV NVRAM snapshot/firmware-mode checker and failed on the same stale assertion. The preceding tests/checkers completed.
  - WAN route run `51837250346`, job `160259531248`: detached-daemon policy binary passed; `check_udpxy_startup.py` then asserted that `start_igmpproxy_locked()` still passed a literal zero to the settings-aware start helper.
- XY-C1 firmware run `51837250359` was still IN_PROGRESS at the last poll on exact SHA `d957446ed3c2304c0b473d81758d887ab48386e7`; Build, TRX verify and artifact upload had not yet reported conclusions. Do not assume a firmware result.

## Active task

The production IPTV fix `d957446ed3c2304c0b473d81758d887ab48386e7` adds `iptv_proxy_bridge_preflight_status()` to confirm live LAN readiness, checked AP/router mode, and successful multicast `config_bridge()` before standalone UDPXY, XUPnPD, proxy-set and IGMPproxy transitions. The settings-aware IGMP startup receives the actual preflight status. The pre-existing C regression `tests/iptv_proxy_nvram_policy.c` compiled and ran successfully in the affected CI workflows.

This atomic follow-up updates only two stale source-contract scripts:
- `scripts/check_iptv_nvram_status.py` now verifies one checked settings snapshot, the bridge preflight, its propagated status, and the AP boot proxy gate in `start_iptv_proxies()`.
- `scripts/check_udpxy_startup.py` now verifies that `start_igmpproxy_locked()` obtains the checked snapshot, performs bridge preflight and passes that status to `start_igmpproxy_with_settings_locked()`, in that order.

No production C source changes are included in this follow-up. The existing WAN DHCP, firewall startup and WAN route workflows already include both relevant checker paths and `trunk/user/rc/src/net.c` in their push/pull path filters.

## Verification boundary

- This commit changes only source-contract checkers and the handoff/dev-log records; exact-head Actions are PENDING until fetched after commit publication.
- The test binaries immediately preceding the failures on `d957446ed3c2304c0b473d81758d887ab48386e7` reported PASS. The workflows themselves remain FAIL due to the obsolete Python assertions, not because those C tests failed.
- No local checkout/compiler or full firmware toolchain was available; no local compile or firmware build is claimed. No physical router test was performed; L4 remains NOT VERIFIED.
- Preserve public RC entry points and GNU89 compatibility. Keep checker scripts and workflow path filters synchronized. Never modify the protected backup.

## Exact first action for the next GPT

1. Fetch live `main`, then inspect exact-head WAN DHCP, Firewall Startup, WAN route and Process lifecycle Actions for this checker follow-up. Require both checkers and the IPTV policy regression to pass; fix any remaining failure from its exact job log.
2. Recheck XY-C1 run `51837250359` for exact SHA `d957446ed3c2304c0b473d81758d887ab48386e7` separately. Only record L3 if Build, TRX verification and artifact upload all pass on that one SHA; otherwise retain the prior confirmed baseline.
3. Continue with a distinct caller-backed P1 network/wireless/router-state defect; do not repeat the completed WAN6/WDS snapshot work without new evidence.

## Mandatory handoff checkpoint

Every session MUST inspect the live repository state and compare it with this handoff before ending or handing off. The checkpoint is mandatory; a document edit is conditional. If all checkpoint facts and the first action remain accurate, explicitly conclude the check with no file change and no commit. Update this file only when a next-session-critical fact materially changes.
